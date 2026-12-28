// c++ -std=c++20 -O3 -Wall -Wextra -Werror -pedantic Tests/TorpSeats.cpp -o TorpSeats
// ./TorpSeats Saved/Contact/final/3
// Статическая посадка обеих фар 2114. Номера панелей соответствуют torp_K.p35.
// Считаем пары треугольников со сквозным пересечением, без касаний в вершинах.
#include "ReleaseMesh.h"

namespace
{
using namespace ReleaseMesh;
constexpr int Neighbours[]={0,4,8,9,1,2,7};
enum Slot { Housing,Lens,Source,Count };
using Lamp=std::array<PanelMesh,Count>;

Lamp ReadLamp(const fs::path& Path,int Side)
{
    Lamp Parts;
    const auto Bytes=Read(Path);
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
    for (const auto& S:Sections)
    {
        auto& Part=Parts[S.Material==5 ? Lens : S.Material==3 ? Source : Housing];
        const unsigned Start=unsigned(Part.Rest.size());
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            Part.Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
        }
        for (unsigned I=0;I<S.NumIndices;I+=3)
            Part.Faces.push_back({Start+S.IndexAt(I),Start+S.IndexAt(I+1),Start+S.IndexAt(I+2)});
    }
    for (auto& Part:Parts)
    {
        if (Part.Faces.empty()) throw std::runtime_error("missing lamp section in "+Path.string());
        Part.Split(0,unsigned(Part.Faces.size()));
        Part.Bounds.resize(Part.Faces.size());
        Part.Now.resize(Part.Rest.size());
        Part.Update(nullptr,{});
        const auto& B=Part.Tree.front().Bounds;
        if (Side*B.Lo.Y<=0. || Side*B.Hi.Y<=0.) throw std::runtime_error("wrong lamp side in "+Path.string());
    }
    return Parts;
}

bool Check(const fs::path& Root)
{
    const auto File=[&](int K){return Root/("torp_"+std::to_string(K)+".p35");};
    const Lamp Lamps[]={ReadLamp(File(5),-1),ReadLamp(File(6),1)};
    for (int I=0;I<Count;++I)
    {
        const auto& L=Lamps[0][I].Tree.front().Bounds;
        const auto& R=Lamps[1][I].Tree.front().Bounds;
        // Проверяем габариты в см, без зависимости от порядка обхода треугольников.
        const Point Lo{L.Lo.X,-L.Hi.Y,L.Lo.Z},Hi{L.Hi.X,-L.Lo.Y,L.Hi.Z};
        if ((Lo-R.Lo).Length()>.01 || (Hi-R.Hi).Length()>.01)
            throw std::runtime_error("asymmetric lamp bounds");
    }
    std::cout<<"panel,other,housing,lens_5,source_3,pairs\n";
    unsigned Total=0;
    for (int K:Neighbours)
    {
        PanelMesh Other;
        Other.Load(File(K));
        Other.Update(nullptr,{});
        for (int I=0;I<2;++I)
        {
            std::cout<<5+I<<','<<K;
            unsigned Pairs=0;
            for (const auto& Part:Lamps[I])
            {
                const unsigned N=Part.Count(Other);
                std::cout<<','<<N;
                Pairs+=N;
            }
            std::cout<<','<<Pairs<<'\n';
            Total+=Pairs;
        }
    }
    if (Total) std::cerr<<"TorpSeats: "<<Total<<" crossing triangle pairs\n";
    return !Total && bool(std::cout);
}
}

int main(int argc,char** argv)
try
{
    if (argc!=2) return 2;
    return Check(argv[1]) ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<"TorpSeats: "<<Error.what()<<'\n';
    return 2;
}
