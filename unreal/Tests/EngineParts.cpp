// c++ -std=c++20 -O2 unreal/Tests/EngineParts.cpp -o engine
// node tools/test/unreal-style.mjs ./engine unreal/Content/PosadkaData --layers unreal/Content/PosadkaData/meshes
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaEngineParts.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <fstream>
#include <iterator>

using namespace PosadkaPerf;

static void CheckMeshes(const std::string& Folder)
{
    std::vector<std::vector<std::uint8_t>> Seen;
    for (int I=0; I<EngineParts::Count; ++I)
    for (int L=0; L<4; ++L)
    {
        const auto Id=EngineParts::Model(I,L);
        assert(Id==std::string(I==0 ? "mod_air_" : "mod_boost_")+std::to_string(L));
        std::ifstream Input(Folder+"/"+Id+".p35",std::ios::binary);
        if (!Input) std::cerr<<"Missing "<<Id<<"\n";
        assert(Input);
        std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
        std::vector<PosadkaBake::FSection> Sections;
        assert(!PosadkaBake::Parse(Bytes,Sections) && !Sections.empty());
        assert(std::find(Seen.begin(),Seen.end(),Bytes)==Seen.end());
        Seen.push_back(std::move(Bytes));
        // Узлы внутри отсека в координатах кузова. Отступаем от начала карт арок (78 см)
        // и не попадаем под пол даже при полном занижении и клевке носа.
        int Tris=0;
        for (const auto& S:Sections)
        {
            Tris+=int(S.NumIndices/3);
            for (std::uint32_t J=0; J<S.NumVertices; ++J)
            {
                const auto V=S.Vertex(J);
                assert(V.Position[0]>60 && V.Position[0]<220 && std::abs(V.Position[1])<78 &&
                       V.Position[2]>24 && V.Position[2]<140);
            }
        }
        assert(Tris>0);
        std::cout<<Id<<" "<<Tris<<" triangles\n";
    }
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stickers;
    const auto Base=PosadkaFixture::Read(Stickers);
    assert(Base.Find("hood")->Options[6].Mesh=="mod_hood_6");
    if (Argc==3 && std::string(Argv[1])=="--layers") CheckMeshes(Argv[2]);
    else if (Argc!=1) return 2;

    for (int Cover=0; Cover<=6; ++Cover)
    for (int Air=0; Air<=3; ++Air)
    for (int Boost=0; Boost<=3; ++Boost)
    {
        auto C=Base;
        C.Installed.at("hood")=Cover;
        C.Performance.Level[0]=3-Air;
        C.Performance.Level[4]=3-Boost;
        const bool Bare=Cover==6;
        Editor E;
        Bonnet Hood;
        const auto Current=[&]{return EngineParts::Resolve(C,E,Hood);};
        const EngineParts Old{{3-Air,3-Boost},true}, Wanted{{Air,Boost},true}, Hidden{};
        assert(Current()==(Bare ? Old : Hidden));
        const auto Original=PosadkaGarageSave::Encode(C,Stickers);
        E.Open(C);
        E.Focus=0;
        E.Change(Air);
        E.Focus=4;
        E.Change(Boost);
        assert(Current().Visible==Bare && Current().Level==Wanted.Level);
        if (!Bare) Hood.Move(E.OpenHood(),.1);
        assert(Current()==Wanted);
        E.Comparing=true;
        assert(Current()==Old);
        E.Comparing=false;
        assert(Current()==Wanted);
        assert(PosadkaGarageSave::Encode(C,Stickers)==Original);
        const auto Draft=E.Draft;
        assert(!E.Close(C,false) && Current()==Old);
        Hood.Move(false,.1);
        assert(Current()==(Bare ? Old : Hidden));

        E.Open(C);
        E.Draft=Draft;
        E.SetTab(1);
        assert(Current().Visible==Bare && Current().Level==Wanted.Level);
        assert(E.Close(C,true));
        const auto Save=PosadkaGarageSave::Encode(C,Stickers);
        assert(!Save.empty() && Save!=Original);
        C=Base;
        assert(PosadkaGarageSave::Restore(Save,C,Stickers) && C.Performance==Draft);
        assert(Current()==(Bare ? Wanted : Hidden));

        // В каталоге капотов показываем установленные уровни при временном снятии крышки.
        C.Focus(C.SectionOf("hood"));
        C.Pick(Bare ? 0 : 6);
        assert(Current()==(Bare ? Hidden : Wanted));
        C.Comparing=true;
        assert(Current()==(Bare ? Wanted : Hidden));
        C.Close();
        assert(Current()==(Bare ? Wanted : Hidden));
    }
    std::cout<<"Engine parts OK, 7 hoods x 16 builds, preview, compare, cancel, apply, reload\n";
}
