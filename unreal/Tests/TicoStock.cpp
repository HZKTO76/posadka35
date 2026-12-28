// c++ -std=c++20 -O1 -pipe -pthread unreal/Tests/TicoStock.cpp -o TicoStock && ./TicoStock
// Штатные панели SX после всех операций Lineup, включая кромки стёкол и бамперов.
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include <array>
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Niva::Vec;
using Face=std::array<Vec,3>;

Face Triangle(const FRefinedSection& Mesh,std::size_t I)
{
    const auto Point=[&](int J){return Niva::Point(Mesh.Vertices.at(Mesh.Indices.at(I+J)));};
    return {Point(0),Point(1),Point(2)};
}

// Зазор проекций на единичную ось даёт нижнюю оценку расстояния между
// треугольниками. Проверяем все грани, включая поворот фонаря на крыло.
double Separation(const Face& A,const Face& B)
{
    double Gap=0.;
    const auto Test=[&](Vec N)
    {
        const auto Span=[&](const Face& F)
        {
            return std::minmax({N.Dot(F[0]),N.Dot(F[1]),N.Dot(F[2])});
        };
        const auto [L,R]=Span(A);
        const auto [U,V]=Span(B);
        Gap=std::max({Gap,L-V,U-R});
    };
    Test(Niva::Forward);
    Test(Niva::Right);
    Test(Niva::Up);
    if (Gap>1.) return Gap;
    for (const auto* F:{&A,&B})
        Test(((*F)[1]-(*F)[0]).Cross((*F)[2]-(*F)[0]).Unit());
    for (int I=0;I<3;++I) for (int J=0;J<3;++J)
        Test((A[(I+1)%3]-A[I]).Cross(B[(J+1)%3]-B[J]).Unit());
    return Gap;
}

void TailGap(const FRefinedSection& Lamp,const FRefinedSection& Steel)
{
    double Gap[2]={100.,100.};
    for (std::size_t I=0;I<Lamp.Indices.size();I+=3)
    {
        const auto A=Triangle(Lamp,I);
        const int Side=A[0].Y>0.;
        for (std::size_t J=0;J<Steel.Indices.size();J+=3)
            Gap[Side]=std::min(Gap[Side],Separation(A,Triangle(Steel,J)));
    }
    std::cout<<"Tico SX lens separation >= "<<Gap[0]*10.<<" / "<<Gap[1]*10.<<" mm"<<std::endl;
    for (double D:Gap) assert(D>.20 && D<2.);
}

std::size_t Stock(int Panel)
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Mesh;
    assert(Lineup::Build(PosadkaLineup::Tico,Panel,Parts,Mesh));
    assert(Parts.size()==Mesh.size() && !Parts.empty());
    const FRefinedSection *Lens=nullptr,*Skin=nullptr;
    std::size_t Count=0;
    double Clearance=100.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& M=Mesh[K];
        const auto& S=Parts[K];
        assert(S.Vertices==M.View(S.Material).Vertices && S.Indices==M.View(S.Material).Indices);
        assert(S.NumVertices==M.Vertices.size() && S.NumIndices==M.Indices.size());
        if (S.Material==5) Lens=&M;
        if (S.Material==17) Skin=&M;
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto F=Triangle(M,I);
            const auto N=(F[2]-F[0]).Cross(F[1]-F[0]);
            assert(N.Dot(N)>1.e-13);
            ++Count;
            for (int J=0;J<3;++J)
            {
                const auto& V=M.Vertices[M.Indices[I+J]];
                assert(N.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})>0.);
                if ((Panel!=2 && Panel!=3) || std::abs(F[J].Y)<51.5) continue;
                const Vec P=F[J]-Vec{Panel==2 ? Tico::FH:Tico::RH,0.,Tico::AZ};
                Clearance=std::min(Clearance,std::hypot(P.X,P.Z));
            }
        }
    }
    if (!Panel) { assert(Lens && Skin); TailGap(*Lens,*Skin); }
    if (Panel==2 || Panel==3)
    {
        std::cout<<"Tico SX panel "<<Panel<<" arch radius "<<Clearance<<" cm"<<std::endl;
        assert(Clearance>29.5 && Clearance<=Tico::Opening+.01);
    }
    return Count;
}
}

int main()
{
    std::size_t Total=0;
    for (int I=0;I<15;++I) Total+=Stock(I);
    const auto Combined=Stock(-1);
    std::cout<<"Tico SX stock, 15 panels "<<Total<<", whole body "<<Combined<<" triangles OK\n";
}
