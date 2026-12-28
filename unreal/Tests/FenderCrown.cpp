// Проверка после выгрузки всех 24 машин. Передать корень с папками 0…23
// от базовой версии a27d51e, каждая содержит 15 P35M из Coachwork.
#include "../Source/PosadkaBake/Private/P35FenderCrown.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Coachwork::V3;
namespace fs=std::filesystem;

struct Stats
{
    double Peak[4]{};
    int Moved{},Folds{};
};

inline V3 Position(const FVertex& V) {return {V.Position[0],V.Position[1],V.Position[2]};}
V3 Area(const FSection& Part,unsigned I)
{
    auto P=[&](unsigned K){return Position(Part.Vertex(Part.IndexAt(I+K)));};
    return (P(1)-P(0)).Cross(P(2)-P(0));
}

void Check(const fs::path& Folder,int Id,int Panel,Stats& R)
{
    const int Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=Source ? PosadkaFleet::Cabin(Source).Id : "saray";
    std::ifstream Input(Folder/(Name+"_"+std::to_string(Panel)+".p35"),std::ios::binary|std::ios::ate);
    assert(Input);
    std::vector<std::uint8_t> Bytes(std::size_t(Input.tellg()));
    Input.seekg(0); Input.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
    std::vector<FSection> Original;
    assert(Input && !Parse(Bytes,Original));
    auto Parts=Original;
    std::vector<FRefinedSection> Storage(Parts.size());
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& M=Storage[K]; auto& S=Parts[K];
        M.Vertices.resize(S.NumVertices); M.Indices.resize(S.NumIndices);
        std::memcpy(M.Vertices.data(),S.Vertices,M.Vertices.size()*sizeof(FVertex));
        std::memcpy(M.Indices.data(),S.Indices,M.Indices.size()*sizeof(std::uint32_t));
        S=M.View(S.Material);
    }
    assert(FenderCrown::Apply(Id,Panel,Parts,Storage));
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& A=Original[K]; const auto& B=Parts[K];
        assert(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
        assert(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(std::uint32_t)));
        if (!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex))) continue;
        assert(A.Material==1 || A.Material==0 || A.Material==17 || (A.Material>=19 && A.Material<=23));
        for (unsigned I=0;I<A.NumVertices;++I)
        {
            const auto U=A.Vertex(I),V=B.Vertex(I);
            if (!std::memcmp(&U,&V,sizeof(FVertex))) continue;
            const auto [X,Y,Z]=Position(V);
            assert(X==U.Position[0] && Z==U.Position[2]);
            assert(!std::memcmp(U.UV,V.UV,sizeof(U.UV)) && !std::memcmp(U.Color,V.Color,sizeof(U.Color)));
            const auto N=V.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
            const auto W=FenderCrown::Profile(Id,X>0.);
            const double Lift=std::abs(Y)-std::abs(U.Position[1]);
            assert(Lift>=0. && Lift<W.Depth+.001 && std::abs(Y)<=W.Width+.001);
            assert(Z<W.Top+.001);
            if (A.Material==1) continue;
            if (Lift>.1) ++R.Moved;
            auto& Peak=R.Peak[(X>0. ? 0 : 2)+(Y>0.)];
            Peak=std::max(Peak,Lift);
        }
        for (unsigned I=0;I<A.NumIndices;I+=3)
        {
            const auto Before=Area(A,I),After=Area(B,I);
            if (Before.Dot(Before)>1.e-9 && Before.Dot(After)<=0.)
            {
                const auto P=Position(B.Vertex(B.IndexAt(I)));
                if (++R.Folds<4) std::cerr<<"Fold "<<Id<<' '<<Panel<<' '<<B.Material<<' '<<I<<' '<<P.X<<' '<<P.Y<<' '<<P.Z<<'\n';
            }
        }
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    int Folds=0,Changed=0;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        Stats R;
        for (int Panel=0;Panel<15;++Panel) Check(fs::path(Argv[1])/std::to_string(Id),Id,Panel,R);
        Folds+=R.Folds;
        Changed+=R.Moved;
        std::cout<<Id<<" moved_mm "<<R.Moved<<" folds "<<R.Folds<<" peaks_mm";
        for (double D:R.Peak) { std::cout<<' '<<10.*D; assert(D>.22); }
        std::cout<<std::endl;
        assert(R.Moved>100);
    }
    std::cout<<"24 cars, 96 wings, vertices over 1 mm "<<Changed<<", folds "<<Folds<<std::endl;
    return Folds ? 1 : 0;
}
