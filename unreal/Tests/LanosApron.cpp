// Запуск из корня репозитория. Стандарт C++20, без редактора и запечённых мешей.
#include "../Source/PosadkaBake/Private/P35LanosApron.h"
#include <cassert>
#include <cstring>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using namespace PosadkaBake::Niva;

struct Mesh
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;

    const FRefinedSection& Get(unsigned Material) const
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return Storage[I];
        assert(false);
        return Storage.front();
    }
};

bool Contains(const FRefinedSection& M,Vec P)
{
    return std::any_of(M.Vertices.begin(),M.Vertices.end(),[&](const FVertex& V)
        {const auto D=Point(V)-P; return D.Dot(D)<1.e-7;});
}

// Если проекция треугольника на YZ попадает в диапазон трубы, оба
// интервала не должны пересечься даже между соседними рядами юбки.
void Exhaust(Vec A,Vec B,Vec C)
{
    if (std::max({A.Y,B.Y,C.Y})< -40. || std::min({A.Y,B.Y,C.Y})> -32.) return;
    for (auto Pair:{std::pair{A,B},std::pair{B,C},std::pair{C,A}})
    {
        auto [U,V]=Pair;
        if (U.Y>V.Y) std::swap(U,V);
        if (V.Y< -40. || U.Y> -32.) continue;
        const auto Height=[&](double Y)
            {return std::lerp(U.Z,V.Z,std::clamp((Y-U.Y)/std::max(1.e-9,V.Y-U.Y),0.,1.));};
        assert(std::min(Height(-40.),Height(-32.))>23.8);
        if (U.Y>=-40.) assert(U.Z>23.8);
        if (V.Y<=-32.) assert(V.Z>23.8);
    }
}

void Check(int Panel,int Style)
{
    const bool Back=Panel==3;
    Mesh M;
    // Внешнее оборудование бампера полностью строится в Lanos::Build.
    M.Storage.emplace_back();
    M.Parts.push_back(M.Storage.back().View(1));
    assert(Lanos::Build(Panel,M.Parts,M.Storage));
    assert(!LanosApron::Apply(Panel,0,M.Parts,M.Storage));
    assert(!LanosApron::Apply(Panel,3,M.Parts,M.Storage));
    assert(!LanosApron::Apply(5,Style,M.Parts,M.Storage));
    const auto Stock=Back ? FRefinedSection{} : M.Get(18);
    assert(LanosApron::Apply(Panel,Style,M.Parts,M.Storage));
    assert(M.Parts.size()==(Back ? 2u : 5u) && M.Parts.size()==M.Storage.size());
    const auto& Metal=M.Get(17);
    const auto& Finish=M.Get(1);
    const double Top=Lanos::Shell::UpperLip(Back);
    for (int S:{-1,1})
    {
        // Обе дуги крыльев и вся плоскость под решёткой или крышкой.
        for (int I=0;I<=22;++I)
            assert(Contains(Metal,Lanos::Shell::Corner(Back,S,I/22.,Top)));
        for (int I=0;I<=(Back ? 35 : 34);++I)
            assert(Contains(Metal,Lanos::Shell::Skirt(Back,S*I/(Back ? 35. : 34.),Top)));
    }
    if (!Back)
    {
        const auto& PlateMesh=M.Get(18);
        assert(Stock.Indices==PlateMesh.Indices && Stock.Vertices.size()==PlateMesh.Vertices.size());
        assert(!std::memcmp(Stock.Vertices.data(),PlateMesh.Vertices.data(),Stock.Vertices.size()*sizeof(FVertex)));
        for (int S:{-1,1})
        {
            const Vec Centre=Style==1 ? Vec{192.50,S*52.80,28.8} : Vec{190.70,S*56.,28.4};
            for (unsigned Material:{3,5})
            {
                const auto& Optic=M.Get(Material);
                std::size_t Samples=0;
                double Ray=-1.e4;
                for (const auto& V:Optic.Vertices)
                {
                    const Vec D=Point(V)-Centre;
                    if (V.Position[1]*S<0.) continue;
                    ++Samples;
                    assert(std::abs(D.Y)<(Style==1 ? 6.4 : 3.9) && std::abs(D.Z)<3.9);
                    if (std::hypot(D.Y,D.Z)<.03) Ray=std::max(Ray,D.X);
                }
                assert(Samples>=200 && Ray>=-.01 && Ray<.57);
            }
        }
    }
    double Bottom=100.;
    std::size_t Count=0;
    for (std::size_t I=0;I<M.Parts.size();++I)
    {
        const auto& P=M.Parts[I];
        const auto& G=M.Storage[I];
        const auto V=G.View(P.Material);
        assert(V.Vertices==P.Vertices && V.Indices==P.Indices && P.NumVertices==G.Vertices.size());
        assert(P.NumIndices==G.Indices.size() && P.NumIndices && P.NumIndices%3==0);
        for (const auto& Vertex:G.Vertices)
        {
            const auto [X,Y,Z]=Point(Vertex);
            assert(std::isfinite(X+Y+Z+Vertex.UV[0]+Vertex.UV[1]));
            assert(std::abs(Y)<83.901 && Z<=Top+.241 && std::abs(X)<203.71);
            assert(std::hypot(X-(Back ? Lanos::BackHub : Lanos::FrontHub),Z-Lanos::HubZ)>Lanos::Opening+.3);
            Bottom=std::min(Bottom,Z);
        }
        for (std::size_t J=0;J<G.Indices.size();J+=3)
        {
            const auto& A=G.Vertices.at(G.Indices[J]);
            const auto& B=G.Vertices.at(G.Indices[J+1]);
            const auto& C=G.Vertices.at(G.Indices[J+2]);
            const auto N=(Point(B)-Point(A)).Cross(Point(C)-Point(A));
            for (const auto R:{A.Normal,B.Normal,C.Normal})
                assert(std::abs(std::hypot(R[0],R[1],R[2])-1.)<.001 && N.Dot({R[0],R[1],R[2]})<0.);
            if (Back) Exhaust(Point(A),Point(B),Point(C));
            ++Count;
        }
    }
    const double Min=Back ? (Style==1 ? 22.26 : 18.80) : (Style==1 ? 17.86 : 15.86);
    assert(std::abs(Bottom-Min)<.05 && Count<42000 && Finish.Indices.size()>18000);
    std::cout<<"Lanos panel "<<Panel<<", style "<<Style<<", "<<Count<<" triangles, z min "<<Bottom<<" cm\n";
}
}

int main()
{
    for (int Panel:{2,3}) for (int Style:{1,2}) Check(Panel,Style);
}
