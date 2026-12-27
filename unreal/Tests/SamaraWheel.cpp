// ./SamaraWheel [unreal/Content/PosadkaData]
// Проверяем совместимость с исходной колонкой и хватом водителя.
#include "../Source/PosadkaBake/Private/P35SamaraWheel.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Niva::Vec;
using Niva::Point;

Vec Local(const FVertex& V)
{
    const auto Centre=PosadkaFleet::Cabin(0).Pivot;
    const auto [X,Y,Z]=Point(V)-Vec{Centre.X,Centre.Y,Centre.Z};
    return {X*std::cos(.42)+Z*std::sin(.42),Y,Z*std::cos(.42)-X*std::sin(.42)};
}

struct Ring
{
    double L[2]{},H[2]{},D[2]{},Back=0.;
    unsigned Samples[2]{};
    void Add(const FVertex& V)
    {
        const auto [X,Y,Z]=Local(V);
        const int Side=Y>0.;
        const double R=std::hypot(Y,Z);
        Back=std::max(Back,X);
        if (R<15.8) return;
        L[Side]=std::max(L[Side],std::abs(Y));
        H[Z>0.]=std::max(H[Z>0.],std::abs(Z));
        if (std::abs(Z)<4.)
        {
            D[Side]=std::max(D[Side],std::abs(X));
            ++Samples[Side];
        }
    }
};

Ring Reference(const std::filesystem::path& Root)
{
    std::ifstream F(Root/"meshes"/"saray_steering.p35",std::ios::binary|std::ios::ate);
    assert(F);
    std::vector<std::uint8_t> Bytes(std::size_t(F.tellg()));
    F.seekg(0);
    assert(F.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Source;
    assert(!Parse(Bytes,Source));
    assert(Source.size()==1 && Source[0].Material==1);
    assert(Source[0].NumVertices==PosadkaFleet::SteeringVertices);
    Ring R;
    for (unsigned I=0;I<Source[0].NumVertices;++I) R.Add(Source[0].Vertex(I));
    return R;
}
}

int main(int argc,char** argv)
{
    const auto Old=Reference(argc>1 ? argv[1] : "unreal/Content/PosadkaData");
    FRefinedSection S;
    assert(SamaraWheel::Build(S));
    const auto Mesh=S.View(1);
    assert(Mesh.Material==1 && Mesh.NumVertices>10000 && Mesh.NumIndices%3==0);
    Ring R;
    unsigned Badge=0,Spoke[2]{},Grip[2]{};
    for (const auto& V:S.Vertices)
    {
        R.Add(V);
        const auto [X,Y,Z]=Local(V);
        const double Radius=std::hypot(Y,Z);
        assert(std::isfinite(X+Y+Z));
        assert(V.UV[0]<-12.f && V.UV[1]<=-12.f && V.Color[3]==255);
        assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.0001);
        if (V.Color[0]==0xb7 && V.Color[1]==0xb9)
        {
            assert(X< -1.24 && Y>.4 && Y<4. && Z< -1.8 && Z> -3.1);
            ++Badge;
        }
        if (std::abs(Y)>8.5 && Radius<15.5)
        {
            assert(Z< -4. && Z> -8.8);
            ++Spoke[Y>0.];
        }
        // Исполнение с двумя спицами: снизу и над накладкой нет третьей.
        assert(Radius>16.3 || (Z>=-8.8 && Z<5.));
        if (std::abs(Z)<.01 && std::abs(Y)>16.5 && std::abs(Radius-18.2)<.02)
            ++Grip[Y>0.];
    }
    assert(Badge>60);
    for (int J=0;J<2;++J)
    {
        assert(Grip[J]>=2 && Spoke[J]>150 && R.Samples[J]>80);
        assert(std::abs(R.L[J]-Old.L[J])<.09);
        assert(std::abs(R.H[J]-Old.H[J])<.09);
        assert(std::abs(R.D[J]-Old.D[J])<.12);
    }
    assert(std::abs(R.Back-Old.Back)<.0001);
    for (std::size_t I=0;I<S.Indices.size();I+=3)
    {
        auto V=[&](std::size_t K){return S.Vertices.at(S.Indices.at(I+K));};
        const auto A=Point(V(0)),B=Point(V(1)),C=Point(V(2)),N=(C-A).Cross(B-A);
        assert(N.Dot(N)>1.e-17);
        for (int J=0;J<3;++J)
        {
            const auto P=V(J);
            assert(N.Dot({P.Normal[0],P.Normal[1],P.Normal[2]})>0.);
        }
    }
    std::cout<<"SamaraWheel: two spokes, width "<<R.L[0]+R.L[1]<<" cm, shaft "<<R.Back
             <<" cm, "<<Mesh.NumVertices<<" vertices, "<<Mesh.NumIndices/3<<" triangles OK\n";
}
