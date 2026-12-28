// Из unreal — c++ -std=c++20 -O2 Tests/TyreBake.cpp -o Saved/TyreBake
// Saved/TyreBake Content/PosadkaData/meshes
#include "../Source/PosadkaBake/Private/P35WheelTrim.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
using namespace PosadkaBake;
namespace fs=std::filesystem;

void Original(const fs::path& Folder)
{
    int Count=0;
    std::size_t Vertices=0,TyreVertices=0,Triangles=0,TyreTriangles=0;
    std::cout<<"model,vertices,tyre_vertices,triangles,tyre_triangles,added_triangles,flange_cm\n";
    for (const auto* Family:{"klassik","torp","granit","partner","klin","dps"})
    for (const auto* Corner:{"fl","fr","rl","rr"})
    {
        const std::string Name=std::string(Family)+"_wheel_"+Corner;
        std::ifstream In(Folder/(Name+".p35"),std::ios::binary);
        const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
        std::vector<FSection> S;
        assert(!Parse(Data,S));
        FRefinedSection Baked;
        assert(WheelTrim::Bake(Name,S,Baked));
        assert(S.size()==1 && S[0].Material==1 && !Baked.Vertices.empty());
        const bool Steel=Name.starts_with("klassik_");
        FRefinedSection Parts[2];
        assert(TyreFlex::StockWheelSections(S[0],Steel,Parts));
        auto& W=S[0];
        assert(Parts[0].Vertices.size()+Parts[1].Vertices.size()==W.NumVertices);
        assert(Parts[0].Indices.size()+Parts[1].Indices.size()==W.NumIndices);
        // Каждый исходный угол треугольника сохраняется побайтно и в том же порядке.
        std::size_t P[2]{};
        for (unsigned I=0;I<W.NumIndices;++I)
        {
            const auto V=W.Vertex(W.IndexAt(I));
            const bool Tyre=V.Color[0]<=7 && V.Color[0]==V.Color[1] && V.Color[1]==V.Color[2];
            const auto& M=Parts[Tyre];
            const auto& U=M.Vertices.at(M.Indices.at(P[Tyre]++));
            assert(!std::memcmp(&V,&U,sizeof(V)));
        }
        // Полное совпадение с отдельной заводской резиной.
        std::vector<FRefinedSection> Storage;
        std::vector<FSection> Rim,Tyre;
        assert(FactoryRim::Split(W,Steel ? 2 : 0,Steel,Storage,Rim,Tyre));
        assert(Tyre.size()==1 && Tyre[0].NumIndices==P[1]);
        for (unsigned I=0;I<P[1];++I)
        {
            const auto V=Tyre[0].Vertex(Tyre[0].IndexAt(I));
            const auto& U=Parts[1].Vertices.at(Parts[1].Indices.at(I));
            assert(!std::memcmp(&V,&U,sizeof(V)));
        }
        FRefinedSection Flex;
        assert(TyreFlex::Build(Parts[1].View(1),Corner[1]=='r' ? 1 : -1,Flex));
        assert(Flex.Indices.size()==P[1]+3*4608);
        FRefinedSection Bad[2];
        assert(!TyreFlex::StockWheelSections(W,!Steel,Bad));
        FRefinedSection WrongMask[2];
        Baked.Vertices[0].UV[0]=0.f;
        assert(!TyreFlex::StockWheelSections(W,Steel,WrongMask));
        ++Count;
        Vertices+=W.NumVertices;
        TyreVertices+=Parts[1].Vertices.size();
        Triangles+=W.NumIndices/3;
        TyreTriangles+=P[1]/3;
        std::cout<<Name<<','<<W.NumVertices<<','<<Parts[1].Vertices.size()<<','<<W.NumIndices/3<<','<<P[1]/3<<",4608,"<<(Steel ? 19.1 : 22.1)<<'\n';
    }
    std::cerr<<Count<<" stock wheels, "<<Vertices<<" vertices incl "<<TyreVertices<<" rubber, "
             <<Triangles<<" triangles incl "<<TyreTriangles<<" rubber. PASS\n";
}

void Replacement(const fs::path& Folder)
{
    int Count=0,Printed=0,Total=0,Max=0;
    double Error=0.;
    std::cout<<"model,added_triangles,print_error_cm\n";
    for (auto& Path:fs::directory_iterator(Folder))
    {
        const auto Name=Path.path().stem().string();
        if (!Name.starts_with("mod_tyre_")) continue;
        std::ifstream In(Path.path(),std::ios::binary);
        const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
        std::vector<FSection> Parts;
        assert(!Parse(Data,Parts));
        FRefinedSection Out;
        assert(WheelTrim::Bake(Name,Parts,Out));
        ++Count;
        if (Parts.size()!=2) continue;
        auto PrintedFace=Parts[1];
        const auto Start=Out.Indices.size();
        assert(TyreFlex::SupportTyrePrint(Out,PrintedFace));
        const int Added=int(Out.Indices.size()-Start)/3;
        Max=std::max(Max,Added);
        Total+=Added;
        ++Printed;
        assert(Added<=256);
        // Обход совпадает: каждый отпечатанный треугольник должен иметь
        // пару на исходной боковине, отстоящую только по Y на 0,85 мм.
        const auto Rub=Out.View(Parts[0].Material);
        std::map<std::pair<int,int>,std::vector<unsigned>> Hits;
        auto Key=[](FVertex V){return std::pair{int(std::lround(V.Position[0]*10.)),int(std::lround(V.Position[2]*10.))};};
        for (unsigned I=0;I<Rub.NumIndices;I+=3)
            Hits[Key(Rub.Vertex(Rub.IndexAt(I)))].push_back(I);
        double Worst=0.;
        for (unsigned I=0;I<PrintedFace.NumIndices;I+=3)
        {
            double D=100.;
            const auto First=PrintedFace.Vertex(PrintedFace.IndexAt(I));
            for (unsigned J:Hits[Key(First)])
            {
                double Dist=0.;
                for (unsigned K=0;K<3;++K)
                {
                    const auto A=PrintedFace.Vertex(PrintedFace.IndexAt(I+K));
                    const auto B=Rub.Vertex(Rub.IndexAt(J+K));
                    Dist=std::max(Dist,std::hypot(double(A.Position[0]-B.Position[0]),
                        A.Position[1]-B.Position[1]-std::copysign(.085,A.Position[1]),double(A.Position[2]-B.Position[2])));
                }
                D=std::min(D,Dist);
            }
            Worst=std::max(Worst,D);
        }
        std::cout<<Name<<','<<Added<<','<<Worst<<'\n';
        Error=std::max(Error,Worst);
    }
    std::cerr<<"Total "<<Count<<", printed "<<Printed<<", max extra triangles "<<Max<<", total extra "<<Total<<", max error cm "<<Error<<'\n';
    assert(Count==88 && Printed==64 && Error<.0001);
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    Original(Argv[1]);
    Replacement(Argv[1]);
}
