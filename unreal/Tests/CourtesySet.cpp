// №55. Грани, ступени и зазоры в лестничном зале «Рубежа».
#include "../Source/Posadka35/PosadkaCourtesySet.h"
#include <cassert>
#include "../Source/Posadka35/PosadkaCourtesyStage.h"
#include <set>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaCourtesy;
namespace Set=X::Set;
struct Extent {double X0,X1,Y0,Y1,Z0,Z1;};
Extent Bounds[Set::Count];

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name,int Index)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
        X0=std::min(X0,double(X));X1=std::max(X1,double(X));
        Y0=std::min(Y0,double(Y));Y1=std::max(Y1,double(Y));
        Z0=std::min(Z0,double(Z));Z1=std::max(Z1,double(Z));
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),N=Cross(Minus(At(M,I+1),A),Minus(At(M,I+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            D+=Dot(N,{X,Y,Z});
        }
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    Bounds[Index]={X0,X1,Y0,Y1,Z0,Z1};
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}
// Первое пересечение луча с геометрией сцены в долях отрезка.
using Parts=std::array<Mesh,Set::Count>;
double Hit(const Parts& Scene,Point Eye,Point Aim)
{
    const auto Ray=Minus(Aim,Eye);
    double Best=1.e4;
    for (const auto& M:Scene) for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto W=Minus(Eye,A),H=Cross(Ray,V),Q=Cross(W,U);
        const double Det=Dot(U,H);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(W,H)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::min(Best,D);
    }
    return Best;
}

void Floors(const Parts& Scene)
{
    const auto Height=[&](double U,double V,double Z)
    {
        const double H=Hit(Scene,{U,V,Z+40.},{U,V,Z});
        assert(std::abs(H-1.)<.0013);
    };
    for (double V:{-45.,40.}) for (double S:{-8.,8.})
    {
        Height(0.,V+S,0.);
        Height(13.,V+S,0.);
    }
    Height(98.,40.,0.);
    // Обе кромки и середина марша. Между ними видны все десять проступей.
    for (int I=0;I<10;++I) for (double V:{-103.,20.,141.})
        Height(155.+I*31.,V,16.+16.*I);
    for (double V:{-118.,158.})
    {
        const double H=Hit(Scene,{246.,V,179.},{246.,V,154.});
        assert(H>.72 && H<.90);
    }
    // Указатели за плечами остаются открыты со стороны камеры.
    for (double Y:{-188.,-64.,0.,64.,185.})
    {
        const double K=Hit(Scene,{115.,0.,159.},{-240.,Y,173.});
        assert(K>.92 && K<1.);
    }
}

Point AsPoint(PosadkaFirst::Point P){return {P.X,P.Y,P.Z};}

void Framing(const Parts& Scene)
{
    // Подвижный объектив не пересекает настенные объекты и поручни.
    // По одному контрольному кадру на каждый монтажный план.
    std::set<int> Tested;
    for (int N=int(X::Phase::Entry);N<=int(X::Phase::Review);++N)
    {
        X::Take V;
        V.Now=X::Phase(N);
        V.Pick=V.Now==X::Phase::Leave ? 2:1;
        const int Steps=V.DurationMs() ? V.DurationMs()*120/1000:360;
        for (int I=0;I<Steps;++I)
        {
            V.T=I/120.;
            const auto View=X::Camera(V);
            const auto P=AsPoint(View.Eye),Q=AsPoint(View.Target);
            assert(P.X>0. && P.X<137. && std::abs(P.Y)<102. && P.Z>45. && P.Z<207.);
            if (!Tested.insert(View.Cut).second) continue;
            assert(Hit(Scene,P,Q)>1.);
            const auto Gaze=Unit(Minus(Q,P)),Right=Unit(Cross({0.,0.,1.},Gaze)),Up=Cross(Gaze,Right);
            const double H=std::tan(View.Fov*Pi/360.);
            for (double A:{-1.,1.}) for (double B:{-1.,1.})
            {
                const auto Ray=Plus(Gaze,Plus(Scale(Right,A*H),Scale(Up,B*H/2.39)));
                const double K=Hit(Scene,P,Plus(P,Scale(Ray,1250.)));
                assert(K>.017 && K<1.);
            }
        }
    }
    assert(Tested.size()>=10);
}
}

int main()
{
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_roughness,max_metal");
    const Parts Scene{Set::Piece(0),Set::Piece(1)};
    const auto A=Check(Scene[0],"landing",0);
    const auto B=Check(Scene[1],"detail",1);
    assert(A+B<5'000'000);
    assert(Set::Piece(-1).Vertices.empty() && Set::Piece(Set::Count).Vertices.empty());
    Floors(Scene);
    Framing(Scene);
}
