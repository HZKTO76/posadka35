// На входе запечённая панель partner_0.p35 универсала или каталог с ней.
// Все расстояния в сантиметрах. Формулы крыши и дуг из запекания не используются.
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <cassert>
#include <compare>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>

namespace
{
using namespace PosadkaBake;

struct Vec
{
    double X,Y,Z;
    auto operator<=>(const Vec&) const=default;
    Vec operator-(Vec B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    double Dot(Vec B) const {return X*B.X+Y*B.Y+Z*B.Z;}
    Vec Cross(Vec B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
};
Vec Read(const float* P) {return {P[0],P[1],P[2]};}

// Вертикальный луч до верхнего пересечения с треугольниками эмали.
struct Roof
{
    struct Face {Vec A,U,V; double Det;};
    std::vector<Face> Faces;
    explicit Roof(const FSection& Paint)
    {
        auto P=[&](unsigned I){return Read(Paint.Vertex(Paint.IndexAt(I)).Position);};
        for (unsigned I=0;I<Paint.NumIndices;I+=3)
        {
            const auto A=P(I),B=P(I+1),C=P(I+2);
            if (std::max({A.Z,B.Z,C.Z})<128. || std::min({A.X,B.X,C.X})> -15. ||
                std::max({A.X,B.X,C.X})< -150.) continue;
            const auto U=B-A,V=C-A;
            const double Det=U.Cross(V).Z;
            if (std::abs(Det)>1.e-8) Faces.push_back({A,U,V,Det});
        }
    }
    double Gap(Vec P) const
    {
        double Z=0.;
        for (const auto& [A,U,V,Det]:Faces)
        {
            const auto D=P-A;
            const double S=D.Cross(V).Z/Det;
            if (S< -1.e-6 || S>1.000001) continue;
            const double T=U.Cross(D).Z/Det;
            if (T>= -1.e-6 && S+T<=1.000001) Z=std::max(Z,A.Z+S*U.Z+T*V.Z);
        }
        assert(Z>135. && Z<=142.01);
        return P.Z-Z;
    }
};

bool OnRail(Vec P)
{
    return P.X> -150. && P.X< -15. && std::abs(P.Y)>42. && std::abs(P.Y)<53.25 && P.Z>136.;
}

void Check(const FSection& Trim,const Roof& Skin)
{
    using Edge=std::pair<Vec,Vec>;
    std::set<Edge> Edges;
    std::map<Vec,Vec> Lip;
    std::vector<Vec> Sides[2];
    double Top=0.,Clearance=100.;
    for (unsigned I=0;I<Trim.NumVertices;++I)
    {
        const auto V=Trim.Vertex(I);
        const auto P=Read(V.Position),N=Read(V.Normal);
        if (!OnRail(P)) continue;
        assert(std::abs(N.Dot(N)-1.)<1.e-5);
        Sides[P.Y>0.].push_back({P.X,std::abs(P.Y),P.Z});
        Top=std::max(Top,P.Z);
        const double D=Skin.Gap(P);
        if (P.X>= -137.71 && P.X<= -33.99) Clearance=std::min(Clearance,D);
        if (D<0.) Lip.emplace(P,Vec{});
    }
    assert(std::abs(Top-146.)<.01 && Clearance>2.65 && Clearance<2.8);
    for (auto& Side:Sides) std::sort(Side.begin(),Side.end());
    assert(Sides[0].size()==Sides[1].size());
    for (std::size_t I=0;I<Sides[0].size();++I)
    {
        const auto D=Sides[0][I]-Sides[1][I];
        assert(D.Dot(D)<1.e-6);
    }

    // Совпадающие координаты объединяют раздельные фаски и стыки муфт.
    for (unsigned I=0;I<Trim.NumIndices;I+=3)
    {
        const auto A=Trim.Vertex(Trim.IndexAt(I)),B=Trim.Vertex(Trim.IndexAt(I+1)),C=Trim.Vertex(Trim.IndexAt(I+2));
        const auto P=Read(A.Position),Q=Read(B.Position),R=Read(C.Position);
        if (!OnRail(P) && !OnRail(Q) && !OnRail(R)) continue;
        assert(OnRail(P) && OnRail(Q) && OnRail(R));
        const auto N=(R-P).Cross(Q-P);
        assert(N.Dot(N)>1.e-13 && N.Dot(Read(A.Normal))>0. && N.Dot(Read(B.Normal))>0. && N.Dot(Read(C.Normal))>0.);
        for (const auto& E:{Edge{P,Q},Edge{Q,R},Edge{R,P}})
        {
            assert(!Edges.contains(E));
            Edges.insert(E);
            const auto& [U,V]=E;
            if (Lip.contains(U) && U.X==V.X && U.Y==V.Y && V.Z>U.Z) Lip[U]=V;
            if (Lip.contains(V) && U.X==V.X && U.Y==V.Y && U.Z>V.Z) Lip[V]=U;
        }
    }
    // Единственные незамкнутые рёбра сетки лежат под эмалью. Ищем их
    // по обходу граней, независимо от порядка вершин и секций в файле.
    std::map<Vec,Vec> Next;
    for (const auto& [A,B]:Edges) if (!Edges.contains({B,A}))
    {
        assert(Lip.contains(A) && Lip.contains(B) && !Next.contains(A));
        Next.emplace(A,B);
    }
    assert(Next.size()==Lip.size());
    unsigned Feet=0;
    while (!Next.empty())
    {
        const auto Start=Next.begin()->first;
        const bool Front=Start.X> -80.;
        const unsigned Bit=1u<<(2*Front+(Start.Y>0.));
        assert(!(Feet&Bit));
        Feet|=Bit;
        auto A=Start;
        int Count=0;
        double X=0.,Y=0.;
        do
        {
            const auto B=Next.at(A),C=Lip.at(A),D=Lip.at(B);
            Next.erase(A);
            assert(Edges.contains({C,D}) || Edges.contains({D,C}));
            // Проверяем и участки между вершинами, где под прокладкой
            // может проходить шов старой и новой частей крыши.
            for (int I=0;I<12;++I)
            {
                const double T=I/12.;
                const Vec P{std::lerp(A.X,B.X,T),std::lerp(A.Y,B.Y,T),std::lerp(A.Z,B.Z,T)};
                const double Low=Skin.Gap(P),High=Low+std::lerp(C.Z,D.Z,T)-P.Z;
                assert(std::abs(Low+.12)<.015 && std::abs(High-.10)<.015);
            }
            ++Count;
            X+=A.X;
            Y+=A.Y;
            A=B;
        } while (A!=Start);
        assert(Count>=20 && std::abs(X/Count-(Front ? -23.5 : -144.2))<.05 && std::abs(std::abs(Y/Count)-50.4)<.05);
    }
    assert(Feet==15);
    std::cout<<"2111: 4 feet, "<<Edges.size()/3<<" triangles, top "<<Top<<" cm, clearance "<<10.*Clearance<<" mm\n";
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==2);
    std::filesystem::path File=Argv[1];
    if (std::filesystem::is_directory(File)) File/="partner_0.p35";
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In && In.tellg()>0);
    std::vector<std::uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    const FSection* Trim=nullptr;
    const FSection* Paint=nullptr;
    for (const auto& Part:Parts)
    {
        if (Part.Material==1) Trim=&Part;
        if (Part.Material==21) Paint=&Part;
    }
    assert(Trim && Paint);
    Check(*Trim,Roof(*Paint));
}
