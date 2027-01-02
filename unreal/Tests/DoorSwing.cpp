// Build from unreal/ and pipe the CSV into DoorSweepMesh.py with the 15 baked panels.
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaDoorSwing.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>
namespace
{
using namespace PosadkaDoorway;
constexpr int Model=PosadkaLineup::Torp;
constexpr auto Profile=PosadkaPanels::Profile(Model,PosadkaLineup::Cars[Model].Base);

void Geometry(int I,bool Wide)
{
    auto Axis=Hinge::From(I,PosadkaPanels::Cut[Profile]);
    Axis.Wide=Wide && !Axis.Rear();
    const int S=Axis.Side();
    const auto& P=Axis.Pin;
    const auto Handle=Locate(Model,I<10 ? 8.:-91.,S*148.5);
    assert(Handle.Leaf()==I);
    const Point H{Handle.X,Handle.Y,Handle.Z};
    for (int F=0;F<=24;++F)
    {
        const double T=F/24.;
        const auto Q=Axis.Turn(H,T);
        assert(S*Q.Y>=S*H.Y && std::abs(Q.Z-H.Z)<1.e-8);
        assert(std::abs(std::hypot(Q.X-P.X,Q.Y-P.Y)-std::hypot(H.X-P.X,H.Y-P.Y))<1.e-7);
        // Compare to the actual crash hinge in the car's opposite-handed axes.
        PosadkaPanels::Panel Rack;
        Rack.Pivot={-.01*P.Y,.01*P.Z,.01*P.X};
        Rack.Pitch=std::abs(Axis.Degrees(T))*Hinge::Radians;
        const auto R=Rack.Swing(I,0);
        const auto Check=R.Origin+R.Apply({-.01*H.Y,.01*H.Z,.01*H.X});
        assert(std::abs(Q.X-Check.Z*100.)<.0001 && std::abs(Q.Y+Check.X*100.)<.0001);
        for (int J=0;J<1+int(!Axis.Rear());++J)
        {
            const auto B=Axis.Sweep(T,J!=0);
            std::printf("%d,%d,%.8f,%.8f,%.8f,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f\n",
                I,S,Axis.Degrees(T),P.X,P.Y,J,B.Min.X,B.Min.Y,B.Min.Z,B.Max.X,B.Max.Y,B.Max.Z);
        }
    }
    const auto Wall=[&](double Y)
    {
        return Axis.Free(1.,[&](Bounds B){return S>0 ? B.Max.Y>=Y:B.Min.Y<=-Y;});
    };
    // A wide stroke needs the walker to step back beyond the arc.
    assert((Wall(148.5-33.)<1.)==Axis.Wide);
    assert(Wall(83.)==0.);
    assert(Wall(104.)>0. && Wall(104.)<1.);
    for (int Hz:{30,60,120})
    {
        // Once blocked, pushing farther must keep a stationary leaf.
        for (int Frame=1;Frame<=Hz;++Frame)
        {
            const double Target=Action::Ease(double(Frame)/Hz);
            const double Limit=Axis.Free(Target,[&](Bounds B){return S>0 ? B.Max.Y>=104.:B.Min.Y<=-104.;});
            assert(Limit<=Target);
            if (Limit<Target) assert(Limit==Wall(104.));
        }
    }
    const auto Mirror=Axis.Free(1.,[&](Bounds B){return B.Min.Z>90. && S*(S>0 ? B.Max.Y:B.Min.Y)>=101.;});
    assert(Axis.Rear() ? Mirror==1.:Mirror<1.);
    std::fprintf(stderr,"leaf=%d free=%.3f wall104=%.3f mirror101=%.3f\n",I,Axis.Degrees(1.),Axis.Degrees(Wall(104.)),Axis.Degrees(Mirror));
}

void Timings(int Hz)
{
    const double Dt=1./Hz;
    for (unsigned Mask:{0u,1u,2u,3u,4u,8u,12u})
    {
        Action A;
        const int Open=Mask ? 2*Hz/5:0;
        for (int I=0;I<=Open;++I)
        {
            assert(A.StartExit(Dt,!I,Mask)==(I==Open));
            if (Open) assert(std::abs(A.Stroke()-double(I)/Open)<1.e-6);
        }
        A.Leave(Mask);
        for (int I=0;I<Open+Hz/2;++I)
        {
            const auto Before=A.Stroke();
            if (I<Open) assert(A.Progress()==1.f);
            assert(!A.Step(Dt,false,false,true,true,Mask));
            assert(A.Stroke()<=Before);
        }
        assert(A.Now==Phase::Idle);
        for (int I=0;I<=Open+3*Hz/5;++I)
        {
            assert(A.Step(Dt,!I,false,true,true,Mask)==(I==Open+3*Hz/5));
            if (A.Stroke()>0) assert(A.Progress()==1.f && A.Now==Phase::Approach);
        }
        assert(A.Now==Phase::Idle);
        if (!Mask) continue;
        assert(!A.StartExit(Dt,true,Mask));
        assert(!A.StartExit(Dt,true,Mask) && A.Now==Phase::Idle);
        assert(!A.StartExit(Dt,true,Mask));
        assert(!A.StartExit(.3,false,Mask) && A.Now==Phase::Idle);
        A.Leave(Mask);
        for (int I=0;I<Open/2;++I) assert(!A.Step(Dt,false,false,true,true,Mask));
        const auto T=A.Stroke();
        assert(!A.Step(Dt,true,false,true,true,Mask));
        assert(std::abs(T-A.Stroke())<1.e-6 && A.Progress()==1.f);
        assert(!A.Step(Dt,false,true,true,true,Mask) && !A.Doors);
    }
}
}
int main(int argc,char** argv)
{
    const bool Wide=argc==2 && std::string_view(argv[1])=="--wide";
    if (!Wide && argc!=1) return 1;
    for (int Hz:{30,60,120}) Timings(Hz);
    std::puts("leaf,side,yaw,pin_x,pin_y,part,min_x,min_y,min_z,max_x,max_y,max_z");
    for (int I=8;I<=11;++I) Geometry(I,Wide);
}
