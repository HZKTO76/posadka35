// c++ -std=c++20 -O2 unreal/Tests/MatizCabin.cpp -o MatizCabin && ./MatizCabin
#include "../Source/PosadkaBake/Private/P35MatizCabin.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
std::size_t Check(int Panel)
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    assert(MatizCabin::Build(Panel,Parts,Storage));
    if (Panel>0 && (Panel<10 || Panel>13))
    {
        assert(Parts.empty() && Storage.empty());
        return 0;
    }
    assert(Storage.size()==1 && Parts.size()==1 && Parts[0].Material==1);
    const auto& M=Storage.front();
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    int Rear[2]{},Front[2]{},Vents[4]{};
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Niva::Point(M.Vertices.at(M.Indices[I+J]));};
        const auto Face=(At(1)-At(0)).Cross(At(2)-At(0));
        assert(Face.Dot(Face)>1.e-12);
        for (int J=0;J<3;++J)
        {
            const auto& V=M.Vertices[M.Indices[I+J]];
            const auto [X,Y,Z]=At(J);
            const auto N=Niva::Vec{V.Normal[0],V.Normal[1],V.Normal[2]};
            assert(std::abs(N.Dot(N)-1.)<1.e-5 && Face.Dot(N)<0.);
            assert(V.UV[0]<=-12.f && V.UV[1]<=-12.f && V.Color[3]==255);
            assert(X> -120. && X<80.5 && std::abs(Y)<70. && Z>21. && Z<139.);
            if (std::abs(Y)>50.8)
            {
                const double Hub=X>0. ? 105.75 : -128.75;
                assert(std::hypot(X-Hub,Z-26.6)>32.);
            }
            if (Panel>0)
            {
                assert((Panel%2 ? Y : -Y)>55.);
                if (Panel>=12) assert(X< -35. && X> -93.-27.*Niva::Smooth(59.,89.,Z));
                else assert(X> -35. && X<73.);
                continue;
            }
            if (X< -85. && Z>88. && std::abs(Y)<48.) ++Rear[Y>0.];
            if (X> -36. && X< -17. && Z>108.) ++Front[Y>0.];
            constexpr double Centres[]={-56.16,-5.62,5.62,56.16};
            for (int K=0;K<4;++K)
            {
                const double Z0=K==1 || K==2 ? 85.66 : 79.75;
                const double X0=K==1 || K==2 ? 48.95 : 52.09;
                if (X<X0 && X>X0-.82 && std::hypot(Y-Centres[K],Z-Z0)<4.61) ++Vents[K];
            }
        }
    }
    if (Panel<=0)
    {
        assert(Front[0] && Front[1] && Rear[0] && Rear[1]);
        for (auto Count:Vents) assert(Count>120);
    }
    return M.Indices.size()/3;
}
}
int main()
{
    std::size_t Total=0;
    for (int I=0;I<15;++I) Total+=Check(I);
    assert(Total==Check(-1));
    std::vector<PosadkaBake::FRefinedSection> Storage(2);
    std::vector<PosadkaBake::FSection> Parts{Storage[0].View(17),Storage[1].View(1)};
    for (int I:{0,10,11,12,13}) assert(PosadkaBake::MatizCabin::Build(I,Parts,Storage));
    assert(Parts.size()==2 && Parts[0].Material==17 && !Parts[0].NumIndices);
    assert(Parts[1].Material==1 && Parts[1].NumIndices==Total*3);
    assert(Parts[1].Vertices==reinterpret_cast<const std::uint8_t*>(Storage[1].Vertices.data()));
    for (auto I:Storage[1].Indices) assert(I<Parts[1].NumVertices);
    std::cout<<"Matiz interior: "<<Total<<" triangles, 4 independent door trims\n";
}
