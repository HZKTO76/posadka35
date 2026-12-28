// Передать --ten, --eleven, --twelve или --priora и каталог запечённых панелей.
// Проверяем фактический излом граней стекла и оба шва каждой задней стойки.
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <numbers>
#include <string>

namespace
{
using namespace PosadkaBake;
struct V3
{
    double X,Y,Z;
    V3 operator-(V3 P) const { return {X-P.X,Y-P.Y,Z-P.Z}; }
    double Dot(V3 P) const { return X*P.X+Y*P.Y+Z*P.Z; }
    V3 Cross(V3 P) const { return {Y*P.Z-Z*P.Y,Z*P.X-X*P.Z,X*P.Y-Y*P.X}; }
    V3 Unit() const
    {
        const auto L=std::sqrt(Dot(*this));
        assert(L>1.e-8);
        return {X/L,Y/L,Z/L};
    }
};
V3 Read(const float* A) { return {A[0],A[1],A[2]}; }

void Glass(const FSection& M,bool Front)
{
    // Ребро, общее двум треугольникам, задаёт местный угол между плоскостями.
    std::map<std::pair<unsigned,unsigned>,V3> Edges;
    unsigned Pairs=0;
    double Min=1.;
    for (unsigned J=0;J<M.NumIndices;J+=3)
    {
        const unsigned K[]={M.IndexAt(J),M.IndexAt(J+1),M.IndexAt(J+2)};
        const auto V=M.Vertex(K[0]);
        if (Front ? V.Normal[0]<.3f || V.Position[0]<0.f : V.Normal[0]>-.3f || V.Position[0]>-68.f) continue;
        if (std::abs(V.Normal[1])>.5f) continue;
        const auto A=Read(V.Position),B=Read(M.Vertex(K[1]).Position),C=Read(M.Vertex(K[2]).Position);
        const auto N=(C-A).Cross(B-A).Unit();
        assert(N.Dot(Read(V.Normal))>.999);
        for (int I=0;I<3;++I)
        {
            const auto [It,Fresh]=Edges.emplace(std::minmax(K[I],K[(I+1)%3]),N);
            if (!Fresh)
            {
                ++Pairs;
                Min=std::min(Min,It->second.Dot(N));
            }
        }
    }
    const double Bend=std::acos(Min)*180./std::numbers::pi;
    std::cout<<(Front ? "front " : "rear ")<<Bend<<" deg, "<<Pairs<<" shared edges\n";
    assert(Pairs>5000 && Bend<(Front ? .9 : .55));
}

void Pillars(const FSection& M)
{
    constexpr unsigned W=61,H=25;
    unsigned Start[2]{};
    // Найти начало двух продольных сеток по стыку с водостоком.
    for (unsigned I=0;I+W*H<=M.NumVertices;++I)
    {
        const auto V=M.Vertex(I);
        if (V.Position[0]>-80. || V.Position[2]<130. || std::abs(V.Position[1])<53.) continue;
        if (V.UV[0]!=0.f || V.UV[1]!=0.f || M.Vertex(I+W-1).UV[0]!=1.f ||
            M.Vertex(I+(H-1)*W).UV[1]!=1.f) continue;
        auto& P=Start[V.Position[1]>0.];
        assert(!P);
        P=I;
    }
    assert(Start[0] && Start[1]);
    for (unsigned I=0;I<W*H;++I)
    {
        auto Left=M.Vertex(Start[0]+I);
        const auto Right=M.Vertex(Start[1]+I);
        Left.Position[1]*=-1.f;
        Left.Normal[1]*=-1.f;
        for (int K=0;K<3;++K)
        {
            assert(std::abs(Left.Position[K]-Right.Position[K])<.001f);
            assert(std::abs(Left.Normal[K]-Right.Normal[K])<.001f);
        }
    }
    for (auto First:Start)
    {
        for (unsigned J=0;J<H;++J)
        {
            const auto A=M.Vertex(First+J*W);
            if (!(J%2))
            {
                // На стыке каждый исходный узел кромки крыши должен совпадать
                // с узлом стойки и давать один и тот же блик.
                bool Joint=false;
                for (unsigned I=0;I<std::min(Start[0],Start[1]);++I)
                {
                    const auto B=M.Vertex(I);
                    const auto D=Read(B.Position)-Read(A.Position);
                    if (D.Dot(D)<1.e-6 && Read(B.Normal).Dot(Read(A.Normal))>.99999) Joint=true;
                }
                assert(Joint);
            }
            for (unsigned I=1;I<W;++I)
            {
                const auto K=First+J*W+I;
                const auto N=Read(M.Vertex(K).Normal);
                assert(N.Dot(Read(M.Vertex(K-1).Normal))>.98);
                if (J==H-1)
                {
                    const auto B=M.Vertex(First+I);
                    const auto D=Read(M.Vertex(K).Position)-Read(B.Position);
                    assert(D.Dot(D)<1.e-6 && N.Dot(Read(B.Normal))>.99999);
                }
            }
        }
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==3);
    const std::string Mode=argv[1];
    const bool Wagon=Mode=="--eleven",Hatch=Mode=="--twelve";
    assert(Mode=="--ten" || Mode=="--priora" || Wagon || Hatch);
    bool Front=false,Rear=false,Posts=false;
    for (int Panel:{0,14})
    {
        if (Panel==14 && !Hatch) continue;
        const auto Path=std::filesystem::path(argv[2])/("partner_"+std::to_string(Panel)+".p35");
        std::ifstream F(Path,std::ios::binary);
        assert(F);
        const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(F),{}};
        std::vector<FSection> Mesh;
        assert(!Parse(Data,Mesh));
        for (const auto& M:Mesh)
        {
            if (Panel==0 && M.Material==21 && !Wagon) { Pillars(M); Posts=true; }
            if (M.Material!=2) continue;
            if (Panel==0) { Glass(M,true); Front=true; }
            if (!Wagon && Panel==(Hatch ? 14 : 0)) { Glass(M,false); Rear=true; }
        }
    }
    assert(Front && (Wagon || (Rear && Posts)));
}
