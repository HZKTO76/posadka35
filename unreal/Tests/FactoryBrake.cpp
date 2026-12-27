// c++ -std=c++20 -O2 unreal/Tests/FactoryBrake.cpp -o FactoryBrake
// FactoryBrake [unreal/Content/PosadkaData [папка ступиц [модель для проверки панели в Blender]]]
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaBake;
using Vec=Coachwork::V3;
using Index=std::uint32_t;
namespace fs=std::filesystem;
using Rig=std::array<FRefinedSection,4>;

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](Index V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(Index(Parts.size()));
    for(const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    Out.close();
    assert(Out);
}

std::array<double,3> Center(const std::string& World,const std::string& Wheel)
{
    auto I=World.find('"'+Wheel+'"');
    assert(I!=std::string::npos);
    I=World.find(R"("position")",I);
    assert(I!=std::string::npos);
    I=World.find('[',I);
    assert(I!=std::string::npos);
    std::array<double,3> Result{};
    const char* Cursor=World.c_str()+I+1;
    for (auto& X:Result)
    {
        char* Next=nullptr;
        X=std::strtod(Cursor,&Next);
        assert(Next!=Cursor && (*Next==',' || *Next==']'));
        Cursor=Next+1;
    }
    return Result;
}

void Inspect(const FRefinedSection& Brake,int Side)
{
    constexpr Index Original=648*3;
    assert(Brake.Vertices.size()>Original && Brake.Indices.size()>Original);
    auto Point=[](const float* V){return Vec{V[0],V[1],V[2]};};
    Vec Center{};
    double Radius=0.;
    int Red=0;
    for(Index I=0;I<Brake.Vertices.size();++I)
    {
        const auto& V=Brake.Vertices[I];
        const auto P=Point(V.Position),N=Point(V.Normal);
        assert(std::abs(N.Dot(N)-1)<1.e-4 && Side*P.Y<0. && Side*P.Y>-6.16);
        assert(V.Color[3]==255 && V.UV[0]<=-12 && V.UV[1]<=-12);
        if (I>=Original) continue;
        if (V.Color[0]==93 && V.Color[1]==2 && V.Color[2]==3)
        {
            Center.X+=P.X; Center.Y+=P.Y; Center.Z+=P.Z; ++Red;
        }
        else Radius=std::max(Radius,std::hypot(P.X,P.Z));
    }
    assert(Red==1080 && std::abs(Center.X/Red+8.5*Side)<.0001 &&
           std::abs(Center.Y/Red+3.4*Side)<.0001 && std::abs(Center.Z/Red-7.2)<.0001);
    assert(std::abs(Radius-12.8)<.001);
    for(Index I=Original;I<Brake.Indices.size();I+=3)
    {
        const auto& A=Brake.Vertices.at(Brake.Indices[I]);
        const auto& B=Brake.Vertices.at(Brake.Indices[I+1]);
        const auto& C=Brake.Vertices.at(Brake.Indices[I+2]);
        const auto P=Point(A.Position),N=(Point(B.Position)-P).Cross(Point(C.Position)-P);
        assert(N.Dot(N)>1.e-9);
        for(const auto* V:{&A,&B,&C}) assert(N.Dot(Point(V->Normal))<0.);
    }
}

void Test(const fs::path& Root,const std::string& World,const std::string& Id,int Model,
          const fs::path& Output,bool Panel)
{
    std::ifstream In(Root/"panels"/(Id+"_0.p35"),std::ios::binary);
    assert(In);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    const auto Source=Parts;
    const auto& S=Source.at(1);
    Rig Hubs;
    FRefinedSection Body;
    assert(!FactoryBrake::Split(0,Parts,Body,Hubs));
    assert(!FactoryBrake::Split(7,Parts,Body,Hubs));
    assert(FactoryBrake::Split(Model,Parts,Body,Hubs));
    assert(Parts.size()==Source.size());
    for(std::size_t I=0;I<Parts.size();++I)
        if(I!=1) assert(Parts[I].Vertices==Source[I].Vertices && Parts[I].Indices==Source[I].Indices);
    assert(Parts[1].Material==1 && Parts[1].Vertices==Body.View(1).Vertices);
    constexpr const char* Ends[]={"fl","fr","rl","rr"};
    std::array<std::array<double,3>,4> Wheel{};
    for(int K=0;K<4;++K)
    {
        Wheel[K]=Center(World,Id+"_wheel_"+Ends[K]);
        Inspect(Hubs[K],K%2 ? 1:-1);
        if (!Output.empty()) Write(Output/(Id+"_brake_"+std::to_string(K)+".p35"),{Hubs[K].View(1)});
    }
    // Обратная сборка в координатах world.json. Сверяем все углы всех
    // исходных граней, в том числе порядок, нормали, UV и цвет покрытия.
    Index Counts[5]{};
    for(Index I=0;I<S.NumIndices;++I)
    {
        const auto A=S.Vertex(S.IndexAt(I));
        int K=0;
        for(;K<4;++K)
        {
            const auto& C=Wheel[K];
            if (std::hypot(A.Position[0]-C[0],A.Position[2]-C[2])<17. &&
                std::abs(A.Position[1]-C[1])<12.) break;
        }
        const auto& Data=K==4 ? Body:Hubs[K];
        auto B=Data.Vertices.at(Data.Indices.at(Counts[K]++));
        if(K!=4) for(int J=0;J<3;++J)
        {
            assert(std::abs(B.Position[J]+Wheel[K][J]-A.Position[J])<.00002);
            B.Position[J]=A.Position[J];
        }
        assert(!std::memcmp(&A,&B,sizeof(FVertex)));
    }
    for(int K=0;K<4;++K) assert(Counts[K]==648*3);
    assert(Counts[4]==Body.Indices.size());
    assert(Body.Vertices.size()+4*648*3==S.NumVertices);
    // Неизвестный комплект и повторный вызов не публикуют частичный результат.
    FRefinedSection Empty;
    Rig Missing;
    assert(!FactoryBrake::Split(Model,Parts,Empty,Missing));
    assert(Empty.Vertices.empty() && Missing[0].Vertices.empty() && Parts[1].Vertices==Body.View(1).Vertices);
    std::vector<std::vector<FVertex>> Fitted;
    const auto Seats=Coachwork::SeatRails(Model,Parts,Fitted);
    assert(Seats==48 || Seats==72);
    std::vector<FRefinedSection> Refined;
    FRefinedSection Arches;
    assert(Arch::Fit(Model,Parts,Arches));
    assert(RefineBody(Parts,Refined,6.,Arch::Detail(Model)));
    assert(Coachwork::ShapeBody(Model,Refined));
    Coachwork::MarkGlass(Parts,Refined);
    if(Panel) Write(Output/(Id+"_0.p35"),Parts);
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    const fs::path Output=Argc>2 ? Argv[2] : "";
    if(!Output.empty()) fs::create_directories(Output);
    std::ifstream In(Root/"runtime/world.json");
    const std::string World(std::istreambuf_iterator<char>(In),{});
    int Model=0;
    for(const std::string Id:{"klassik","klin","torp","partner","granit","dps"})
        Test(Root,World,Id,++Model,Output,Argc>3 && Id==Argv[3]);
    std::cout<<"Factory brakes OK: 6 bodies, 24 hubs, 15552 triangles transferred\n";
}
