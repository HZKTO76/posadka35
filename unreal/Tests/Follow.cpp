// Standalone input to the walk solver and the two-character pose renderer.
#include "../Source/Posadka35/PosadkaFollow.h"
#include <cassert>
#include <cstdio>
#include <stdexcept>
#include <numbers>
#include <string_view>

using namespace PosadkaFollow;
namespace
{
struct Walker
{
    Point P,V;
    double Yaw=0;
    double Speed() const { return std::hypot(V.X,V.Y); }
    void Move(Order O,double Dt)
    {
        const double A=O.Speed>Speed() ? 1350.:1150.;
        const double X=O.Direction.X*O.Speed-V.X,Y=O.Direction.Y*O.Speed-V.Y;
        const double D=std::hypot(X,Y);
        const double T=D>0. ? std::min(1.,A*Dt/D) : 0.;
        V.X+=X*T;
        V.Y+=Y*T;
        P.X+=V.X*Dt;
        P.Y+=V.Y*Dt;
        if (Speed()>5.)
        {
            const double Angle=std::atan2(V.Y,V.X)*180./std::numbers::pi;
            const double Delta=std::remainder(Angle-Yaw,360.);
            Yaw+=std::clamp(Delta*(1.-std::exp(-12.*Dt)),-420.*Dt,420.*Dt);
        }
    }
};

void Turn(int Hz)
{
    // The player has already turned behind a solid corner before calling.
    // Rectangle inflated by capsule radius, floor at zero.
    Trail F;
    Walker Mate{{0,0,89},{}};
    int Calls=0;
    auto Clear=[&](Point A,Point B)
    {
        ++Calls;
        for (int K=0;K<=120;++K)
        {
            const double T=K/120.;
            if (A.X+(B.X-A.X)*T<=425. && A.Y+(B.Y-A.Y)*T>=75.) return false;
        }
        return true;
    };
    const double Dt=1./Hz;
    Point Lead{};
    for (int I=0;I<14*Hz;++I)
    {
        const double S=std::min(1300.,I*200.*Dt);
        Lead={std::min(S,500.),std::max(0.,S-500.),89.};
        if (I==7*Hz) F.Toggle();
        Calls=0;
        const auto O=F.Step(Dt,Mate.P,Lead,true,false,false,{},Clear);
        assert(Calls<=12);
        const auto Prev=Mate.P;
        Mate.Move(O,Dt);
        if (I<7*Hz) assert(!Mate.Speed());
        if (!Clear(Prev,Mate.P)) throw std::runtime_error("walked through corner");
    }
    const double Gap=std::hypot(Lead.X-Mate.P.X,Lead.Y-Mate.P.Y);
    std::fprintf(stderr,"corner %d Hz, gap=%.1f cm\n",Hz,Gap);
    assert(Gap>112. && Gap<166. && Mate.Speed()<1.);
    F.Reset();
    F.Toggle();
    // A handover 21 m apart starts without breadcrumbs.
    auto Free=[](Point,Point&){return true;};
    assert(F.Step(Dt,{0,0,89},{2100,0,89},true,false,false,{},Free).Speed>0.);
    assert(!F.Step(Dt,{0,0,89},{2100,0,145},false,false,false,{},Free).Speed);
    F.Toggle();
    assert(!F.Step(Dt,{0,0,89},{2100,0,89},true,false,false,{},Free).Speed);
}

double Walk(int Hz,bool Write)
{
    Walker Actors[2]={{{0.,-53.,89.},{}},{{-165.,53.,89.},{}}};
    Trail Guide;
    const double Dt=1./Hz;
    int Rays=0;
    auto Clear=[&](Point,Point&){++Rays;return true;};
    if (Write)
        std::puts("time,tsarev_x,tsarev_y,tsarev_yaw,tsarev_mps,utug_x,utug_y,utug_yaw,utug_mps,lead,phase");
    for (int I=0;I<=10*Hz;++I)
    {
        const int Lead=I<Hz*5 ? 0:1;
        if (I==0 || I==Hz*5)
        {
            assert(Actors[0].Speed()<.01 && Actors[1].Speed()<.01);
            Guide.Reset();
            Guide.Toggle();
        }
        auto& Active=Actors[Lead];
        auto& Other=Actors[1-Lead];
        const double T=I*Dt;
        const bool Going=T<3. || (T>=5. && T<8.);
        if (Write)
        {
            std::printf("%.6f",T);
            for (const auto& W:Actors)
                std::printf(",%.5f,%.5f,%.4f,%.5f",W.P.X*.01,W.P.Y*.01,W.Yaw,W.Speed()*.01);
            std::printf(",%d,%s\n",Lead,Going ? "walk":"rest");
        }
        auto O=Guide.Step(Dt,Other.P,Active.P,true,false,false,{},Clear);
        // The new leader takes a separate line when passing the stationary partner.
        const bool Pass=T>=5. && T<5.65;
        Active.Move({Pass ? Point{.6,.8,0.}:Point{1.,0.,0.},Going ? 200.:0.},Dt);
        Other.Move(O,Dt);
        const auto Gap=std::hypot(Other.P.X-Active.P.X,Other.P.Y-Active.P.Y);
        if (Gap<72. || Other.Speed()>490.01) throw std::runtime_error("collision or speed");
    }
    std::fprintf(stderr,"%d Hz final x=%.2f %.2f cm, probes=%d\n",Hz,Actors[0].P.X,Actors[1].P.X,Rays);
    return Actors[0].P.X;
}
}
int main(int argc,char** argv)
{
    const std::string_view Target=argc==2 ? argv[1] : "60";
    if (argc>2 || (Target!="30" && Target!="60" && Target!="120")) return 2;
    double Reference=0.;
    for (const int Hz:{30,60,120})
    {
        Turn(Hz);
        const auto X=Walk(Hz,Hz==(Target=="30" ? 30 : Target=="60" ? 60:120));
        if (Hz==30) Reference=X;
        assert(std::abs(Reference-X)<10.);
    }
}
