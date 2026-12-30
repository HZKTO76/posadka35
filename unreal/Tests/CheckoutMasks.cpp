// Силуэты во дворе «Старлета». Проверка сеток и кинематики обеих фигур.
#include "PosadkaCheckoutMasks.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <numbers>

namespace
{
using namespace PosadkaCheckout;
using namespace PosadkaCheckout::Masks;
using P=PosadkaFirst::Point;
using PosadkaStory::FirstDeck::Detail::Cross;
using PosadkaStory::FirstDeck::Detail::Minus;
using PosadkaStory::Handset::Point;

int Check(const Mesh& M,int I)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [A,B,C]=V.Normal;
        assert(std::abs(A*A+B*B+C*C-1.f)<1.e-4f);
        for (float T:V.UV) assert(T>=-13.f && T<=-12.f);
        for (float X:V.Position) assert(std::isfinite(X));
    }
    int Wrong=0;
    for (size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K+J]).Position;
            return Point{X,Y,Z};
        };
        const auto A=Read(0),B=Read(1),C=Read(2);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        double Sum=0;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[K+J]].Normal;
            Sum+=X*N.X+Y*N.Y+Z*N.Z;
        }
        if (Sum>=0. || N.X*N.X+N.Y*N.Y+N.Z*N.Z<1.e-13)
        {
            if (Wrong<4) std::fprintf(stderr,"part %d #%zu V %.4f %.4f %.4f dot %.5g\n",I,K/3,A.X,A.Y,A.Z,Sum);
            ++Wrong;
        }
    }
    if (Wrong) std::fprintf(stderr,"part %d wrong %d triangles %zu\n",I,Wrong,M.Indices.size()/3);
    return Wrong;
}

struct Transform
{
    P Position;
    double A,B,C,D;
    explicit Transform(Move M):Position(M.P),A(std::cos(M.Pitch*std::numbers::pi/180.)),
        B(std::sin(M.Pitch*std::numbers::pi/180.)),C(std::cos(M.Yaw*std::numbers::pi/180.)),
        D(std::sin(M.Yaw*std::numbers::pi/180.)) {}
    P World(double X,double Y,double Z) const
    {
        const double U=X*A-Z*B;
        return {Position.X+U*C-Y*D,Position.Y+U*D+Y*C,Position.Z+X*B+Z*A};
    }
};
}
int main()
{
    std::array<Mesh,Count> Models;
    size_t Triangles=0;
    int Wrong=0;
    for (int J=0;J<Count;++J)
    {
        Models[J]=Make(J);
        Wrong+=Check(Models[J],J);
        Triangles+=Models[J].Indices.size()/3;
    }
    std::fprintf(stderr,"CheckoutMasks: %zu triangles, %d bad\n",Triangles,Wrong);
    std::puts("hz,t,near_height_cm,rear_height_cm,min_y_gap_cm,min_gate_gap_cm");
    int Poses=0;
    std::array<std::array<Move,Count>,61> Ref{};
    for (int Hz:{30,60,120}) for (int I=0;I<=2*Hz;++I)
    {
        Take V;
        V.Clock=2.+double(I)/Hz;
        V.Now=V.Clock<2.6 ? Phase::Alarm:Phase::Shutter;
        V.T=V.Clock-(V.Now==Phase::Alarm ? 0.:2.6);
        double Top[2]{},Low[2]{500,500},Front=-800.,A=-200.,B=200.;
        for (int J=0;J<Count;++J)
        {
            const int Rear=J>=Parts;
            const auto M=At(V,J);
            if (I%(Hz/30)==0)
            {
                auto& R=Ref[30*I/Hz][J];
                if (Hz==30) R=M;
                else assert(R.P.X==M.P.X && R.P.Y==M.P.Y && R.P.Z==M.P.Z &&
                            R.Yaw==M.Yaw && R.Pitch==M.Pitch);
            }
            const Transform T(M);
            if (J%Parts==Head)
            {
                // Луч от объектива к прорези маски в плоскости направляющих.
                const auto Eye=T.World(11.,0.,16.);
                const double F=(-218.+36.)/(Eye.X+36.);
                const double CamY=V.Now==Phase::Alarm ? -10.+4.*Smooth((V.T-2.)/.6):-6.;
                assert(F>0. && F<1. && std::abs(CamY+F*(Eye.Y-CamY))<104.);
                const double Z=165.+F*(Eye.Z-165.),Bottom=220.*(1.-V.Closed());
                if (V.Clock<=2.8) assert(Z<Bottom);
                if (V.Clock>=3.6) assert(Z>Bottom);
            }
            for (const auto& Vertex:Models[J].Vertices)
            {
                const auto [X,Y,Z]=Vertex.Position;
                const auto P0=T.World(X,Y,Z);
                if (Rear) B=std::min(B,P0.Y);
                else A=std::max(A,P0.Y);
                Front=std::max(Front,P0.X);
                Top[Rear]=std::max(Top[Rear],P0.Z);
                Low[Rear]=std::min(Low[Rear],P0.Z);
            }
        }
        if (I%(Hz/10)==0)
            std::printf("%d,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,V.Clock,Top[0]+5.,Top[1]+5.,B-A,-218.-Front);
        assert(Low[0]==-5. && Low[1]==-5. && Front<-250. && B-A>12.);
        assert(Top[1]+5.>175.);
        if (V.Clock<2.39) assert(Top[0]+5.>175.);
        if (V.Clock>=3. && V.Clock<=3.13) assert(Top[0]+5.<151.);
        ++Poses;
    }
    std::fprintf(stderr,"CheckoutMasks: %d frames\n",Poses);
    assert(Triangles<=80000 && !Wrong);
}
