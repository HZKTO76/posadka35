// №83. Сетка декораций и проверка положения фигур относительно камеры.
#include "../Source/Posadka35/PosadkaWharfSet.h"
#include "../Source/Posadka35/PosadkaWharfStage.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace G=PosadkaWharf;
using namespace G::Decor;
using PosadkaStory::Handset::Mesh;
Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

std::size_t Review(const Mesh& M,int I)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double Low[3]{1.e4,1.e4,1.e4},High[3]{-1.e4,-1.e4,-1.e4};
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Normal;
        assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-4);
        for (int J=0;J<3;++J)
        {
            const double P=V.Position[J];
            assert(std::isfinite(P));
            Low[J]=std::min(P,Low[J]);High[J]=std::max(P,High[J]);
        }
        for (float A:V.UV) assert(A>=-13.f && A<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
    }
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),N=Cross(Minus(At(M,K+1),A),Minus(At(M,K+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K+J]).Normal;
            D+=Dot(N,{X,Y,Z});
        }
        if (!(D<0. && Dot(N,N)>1.e-15)) std::fprintf(stderr,"part %d at %g %g %g dot %g area %g\n",I,A.X,A.Y,A.Z,D,Dot(N,N));
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const char* Names[]{"study","quay","counter","lamp","archive","hatch","passage","door","host","shadow"};
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Names[I],M.Vertices.size(),M.Indices.size()/3,Bytes,
        Low[0],High[0],Low[1],High[1],Low[2],High[2],Rough,Metal);
    std::fflush(stdout);
    return Bytes;
}
using Props=std::array<Mesh,G::Shadow+1>;

// Лучи от указанных точек по настоящим треугольникам. Учитывается
// сдвиг двери, Гоши и силуэта. Расстояние в сантиметрах.
int FirstHit(const Props& P,Point Eye,Point Target,double Shift)
{
    const auto D=Unit(Minus(Target,Eye));
    int Item=-1;
    double Near=1.e6;
    for (int Part=0;Part<=G::Shadow;++Part)
    {
        const auto A0=G::Shift(Part,Shift,0.);
        const Point From=Minus(Eye,{A0.X,A0.Y,A0.Z});
        const auto& M=P[Part];
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
            const auto H=Cross(D,V);
            const double F=Dot(H,U);
            if (std::abs(F)<1.e-10) continue;
            const auto R=Minus(From,A);
            const double S=Dot(R,H)/F;
            if (S<0. || S>1.) continue;
            const auto K=Cross(R,U);
            const double T=Dot(D,K)/F;
            if (T<0. || T+S>1.) continue;
            const double L=Dot(V,K)/F;
            if (L>0. && L<Near) {Near=L;Item=Part;}
        }
    }
    return Item;
}

void Contacts(const Props& P)
{
    for (const auto& M:P)
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            if (Z>0. && Z<197. && std::abs(Y)<92. && X>-90.) assert(X>=31.);
            if (Z>95. && Z<166. && std::abs(Y)<=60.) assert(X<32. || X>89.);
        }
    for (Point Aim:{Point{218.,117.,132.},Point{247.,130.,168.}})
    {
        assert(FirstHit(P,{83.,35.,164.},Aim,0.)==G::Door);
        assert(FirstHit(P,{83.,35.,164.},Aim,1.)==G::Host);
        assert(FirstHit(P,{151.,96.,142.},Aim,1.)==G::Host);
    }
    assert(FirstHit(P,{-65.,7.,161.},{198.,0.,162.},0.)==G::Shadow);
    G::Take V;
    V.Now=G::Phase::Listen;
    for (int Hz:{30,60,120})
    {
        double Last=-1.,Back=7.;
        for (int I=0;I<=3*Hz;++I)
        {
            V.Clock=V.T=double(I)/Hz;
            const auto D=G::Place(V,G::Door),H=G::Place(V,G::Host);
            assert(D.Y>=Last && D.Y<=117. && D.Y-Last<1.+74./Hz);
            assert(H.X<=Back && H.X>=0. && std::abs(H.Z)<=.27);
            Last=D.Y;
            Back=H.X;
        }
        assert(Last==117. && Back==0.);
    }
    // С фактических камер обоих крупных планов луч идёт в актёра.
    // На соседней реплике проём должен оставаться открытым, а Батя
    // должен находиться в центре служебного окна.
    V.Now=G::Phase::After;
    for (double T:{3.,4.5,5.99,6.,7.5,8.99,12.,13.5,14.99})
    {
        V.T=T;
        const auto Shot=G::Camera(V);
        const auto A=Shot.Eye,B=Shot.Target;
        const auto Hit=FirstHit(P,{A.X,A.Y,A.Z},{B.X,B.Y,B.Z},G::OpenDoor(V));
        assert(Hit==(T<12. ? G::Host:G::Shadow));
    }
}
}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic");
    std::size_t Budget=0;
    Props P;
    for (int I=0;I<G::Bronze;++I)
    {
        P[I]=G::SetPiece(I);
        Budget+=Review(P[I],I);
    }
    Contacts(P);
    assert(Budget<11*1024*1024);
    assert(G::SetPiece(G::Bronze).Vertices.empty());
}
