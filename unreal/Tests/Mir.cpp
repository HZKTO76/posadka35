// C++20 from unreal/. Validate the full locomotive pair, export just the sign.
#include "P35KharovskLocomotive.h"
#include "P35Mir.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"
namespace
{
using namespace StadiumTests;
using Train=KharovskLocomotive::Storage;

void Same(const FSection& X,const FSection& Y)
{
    Check(X.Material==Y.Material && X.NumVertices==Y.NumVertices && X.NumIndices==Y.NumIndices);
    Check(!std::memcmp(X.Vertices,Y.Vertices,X.NumVertices*sizeof(FVertex)));
    Check(!std::memcmp(X.Indices,Y.Indices,X.NumIndices*sizeof(uint32_t)));
}

void Run(const fs::path& Root,const fs::path& Baseline,const fs::path& Out,bool Verify)
{
    const auto City=Load(Root/"city_18.p35"),Detail=Load(Root/"detail_18.p35");
    Mir::Storage Sign;
    Mesh Parts;
    Check(!Parse(Detail,Parts) && !Mir::Prepare("detail_18",Parts,Sign));
    for(const std::string Name:{"city_18","detail_18"})
    {
        const bool IsCity=Name=="city_18";
        const auto Reference=Load(Baseline/(Name+".p35"));
        Mesh Expected;
        Train Assembly;
        Check(!Parse(Reference,Expected));
        Check(KharovskLocomotive::Prepare(Name,IsCity ? City : Detail,IsCity ? Detail : City,Parts,Assembly));
        Check(Parts.size()==Expected.size());
        const auto Base=Parts;
        if(IsCity) Check(!Mir::Prepare(Name,Parts,Sign));
        else
        {
            Check(Mir::Prepare(Name,Parts,Sign));
            Check(!Mir::Prepare(Name,Parts,Sign));
            const auto Reject=[&](Mesh Invalid)
            {
                Mir::Storage Other;
                Check(!Mir::Prepare(Name,Invalid,Other));
            };
            auto Bad=Base;Bad.pop_back();Reject(Bad);
            Bad=Base;Bad[27].NumIndices-=3;Reject(Bad);
            Bad=Base;Bad[27].Material=145;Reject(Bad);
            Bad=Base;Bad[27].Vertices=nullptr;Reject(Bad);
            Mir::Storage Moved=Sign;
            Moved.Label[0].UV[1]+=.01f;
            Bad=Base;Bad[27].Vertices=reinterpret_cast<const uint8_t*>(Moved.Label.data());Reject(Bad);
            auto Second=Base;
            Mir::Storage Other;
            Check(Mir::Prepare(Name,Second,Other));
            Same(Second[27],Parts[27]);
            Same(Second[6],Parts[6]);
        }
        const StreetLamps::Layout Layout(Name,Parts);
        Train Lit(Parts.size());
        for(size_t K=0;K<Parts.size();++K)
        {
            const auto Final=Layout.Prepare(Name,Parts[K],Lit[K].V,Lit[K].I);
            if(!IsCity && K==6)
            {
                Check(Base[K].NumVertices==Expected[K].NumVertices && Base[K].NumIndices==Expected[K].NumIndices);
                const auto Count=Base[K].NumVertices;
                const auto Start=Base[K].NumIndices;
                Check(Final.NumVertices==Count+836 && Final.NumIndices==Start+370*3);
                Check(!std::memcmp(Final.Vertices,Expected[K].Vertices,Count*sizeof(FVertex)));
                Check(!std::memcmp(Final.Indices,Expected[K].Indices,Start*sizeof(uint32_t)));
                std::vector<uint32_t> Local;
                for(uint32_t J=Start;J<Final.NumIndices;++J)
                {
                    const auto I=Final.IndexAt(J);
                    Check(I>=Count && I<Final.NumVertices);
                    Local.push_back(I-Count);
                }
                const FSection Extra{71,836,370*3,Final.Vertices+Count*sizeof(FVertex),
                    reinterpret_cast<const uint8_t*>(Local.data())};
                const auto Path=Out/"MirMetal.p35";
                if(Verify)
                {
                    const auto Saved=Load(Path);
                    Mesh Test;
                    Check(!Parse(Saved,Test) && Test.size()==1);
                    Same(Test[0],Extra);
                }
                else Save(Path,{Extra});
                continue;
            }
            if(IsCity || K!=27)
            {
                Check(Base[K].Vertices==Parts[K].Vertices && Base[K].Indices==Parts[K].Indices);
                Same(Final,Expected[K]);
                continue;
            }
            Same(Base[K],Expected[K]);
            Check(Base[K].Indices==Parts[K].Indices);
            for(uint32_t I=0;I<4;++I)
            {
                auto A=Expected[K].Vertex(I);
                const auto B=Final.Vertex(I);
                A.Position[2]-=6.f;
                Check(!std::memcmp(&A,&B,sizeof(FVertex)));
            }
            const auto FileName=Out/"MI144.p35";
            if(Verify)
            {
                const auto Saved=Load(FileName);
                Mesh Test;
                Check(!Parse(Saved,Test) && Test.size()==1);
                Same(Test[0],Final);
            }
            else Save(FileName,{Final});
        }
        std::cout<<Name<<" checked "<<Parts.size()<<" sections, "<<Layout.Lamps.size()<<" lamps.\n";
    }
    std::cout<<"MI144 Z -60 mm, MI71 +370 triangles, eight bad inputs rejected.\n";
}
}
int main(int Argc,char** Argv)
{
    Run(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/Cab/Mechanism",
        Argc>3 ? Argv[3] : "Saved/Mir/After",Argc>4);
}
