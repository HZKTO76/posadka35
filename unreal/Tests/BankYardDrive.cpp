// Повтор кинематики BankYardRoad.py на настоящей логике створа и указателя.
#include "PosadkaBankYardFace.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace
{
namespace Y=PosadkaBankYard;
namespace R=Y::Road;
using Y::Event,Y::Leg,Y::Point;

struct Pose { double Time,X,Y,Angle,Kph; };
std::vector<Pose> Read(const std::filesystem::path& Root,const char* Name)
{
    std::ifstream In(Root/("bank-yard-"+std::string(Name)+"-120.csv"));
    std::string Row;
    assert(std::getline(In,Row) && Row=="time_s,x_m,y_m,yaw_rad,kph");
    std::vector<Pose> P;
    while (std::getline(In,Row))
    {
        std::replace(Row.begin(),Row.end(),',',' ');
        std::istringstream S(Row);
        Pose A{};
        assert(S>>A.Time>>A.X>>A.Y>>A.Angle>>A.Kph);
        assert(P.empty() || A.Time>P.back().Time);
        P.push_back(A);
    }
    assert(P.size()>1000);
    return P;
}

void Run(const std::vector<Pose>& Trace,int Hz,int Path,bool Crew)
{
    Y::Order O{Path==0 ? Leg::Approach:Path==1 ? Leg::Across:Leg::Around};
    Y::Run V;
    Y::Reading B;
    B.Choice[37]=Crew ? 3:1;
    double Last=0.,At=0.,Worst=1.,Peak=0.;
    int Pass=0,Count=0,Entered=0,Arrows=0;
    for (std::size_t I=0;;I=std::min(Trace.size()-1,I+120/Hz))
    {
        const auto& P=Trace[I];
        const Point Car{P.X,P.Y};
        const double Dt=I ? P.Time-Last:1./Hz;
        assert(Dt>0. && Dt<1./Hz+.00001);
        Last=P.Time;++Count;
        const Y::Frame F{Car,std::cos(P.Angle),std::sin(P.Angle),P.Kph,170.,true};
        const auto H=V.Guide(O,Car);
        assert(std::isfinite(H.Metres) && H.Metres>=0.);
        if (H.Metres>1.5)
        {
            const double D=Y::Distance(Car,H.Ahead);
            assert(D>.01);
            const double Front=(F.ForwardX*(H.Ahead.X-Car.X)+F.ForwardY*(H.Ahead.Y-Car.Y))/D;
            Worst=std::min(Worst,Front);++Arrows;
        }
        V.Tick(Dt);
        if (O.Travelling())
        {
            V.Drive(O,B,F,Dt);
            if (V.Gate.Entered){++Entered;Peak=std::max(Peak,P.Kph);}
            if (O.Result())
            {
                ++Pass;At=P.Time;
                assert(O.Result()==Path);
                assert(V.Playing==(Path==1 ? Event::Pass:Crew ? Event::Call:Event::NoCall));
            }
            assert(V.Gate.Retry==Y::Miss::None);
        }
        if (I+1==Trace.size()) break;
    }
    assert(Pass==int(Path!=0) && Arrows>Count/2);
    assert(!Path || (Entered>0 && At>0. && At<Last));
    assert(Path!=1 || Peak<=Y::Limit);
    std::printf("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%d,%.5f\n",Hz,Path,Crew,Count,Entered,At,Last,Peak,Arrows,Worst);
    assert(Worst>0.);
}

// Контроль обеих границ. Касание центра, въезд боком и пропуск участка не засчитываются.
void Limits(int Hz)
{
    for (int Case=0;Case<13;++Case)
    {
        Y::Crossing G;
        bool Passed=false;
        for (int I=0;I<=3*Hz;++I)
        {
            double S=-5.+4.*I/Hz;
            const double Side=Case==3 ? 1.951:Case==4 ? 1.949:0.;
            if (Case==6 && S>=-1.) S+=7.;
            if (Case==7) S=-S;
            const bool Middle=I==Hz;
            if (Middle && Case==9) G.Break();
            const double Kph=Case==1 ? 15.:Case==2 && Middle ? 15.001:14.4;
            const double Height=Case==8 ? 155.:Case==10 && Middle ? 154.99:170.;
            const Y::Frame F{Y::Offset({R::Repair.X+Side,R::Repair.Y},R::RepairYaw,S),
                0.,Case==5 ? -1.:1.,Kph,Height,Case!=11 || !Middle};
            if (G.Drive(F,Case==12 && Middle ? 0.:1./Hz,true))
            {
                assert(S>=4.-1.e-6);Passed=true;break;
            }
        }
        assert(Passed==(Case==0 || Case==1 || Case==4 || Case==8));
    }
    for (bool Short:{false,true}) for (double Start:{-3.,0.,4.,15.})
    {
        Y::Run V;
        Y::Order O{Short ? Leg::Across:Leg::Around};
        const auto Gate=Short ? R::Repair:R::Detour;
        const double Yaw=Short ? R::RepairYaw:R::DetourYaw;
        const auto P=Y::Offset(Gate,Yaw,Start);
        const Y::Frame F{P,std::cos(Yaw),std::sin(Yaw),0.,170.,true};
        V.Drive(O,Y::Reading{},F,1./Hz);
        assert(O.Travelling() && V.Gate.Retry==Y::Miss::Line);
        assert(Y::Distance(V.Guide(O,P).Ahead,Y::Offset(Gate,Yaw,-8.))<1.e-6);
    }
    for (int I=1;I<=int(Event::Arrive);++I)
    {
        Y::Run V;V.Say(Event(I));
        int Words=0;
        for (int K=0;K<3*Hz;++K)
        {
            const auto F=Y::Expression(V);
            if (F.Jaw>.01f) ++Words;
            if (!V.Speaking()) assert(F==PosadkaFace::Cue{});
            if (I!=int(Event::Live) && I!=int(Event::Pass)) assert(F.Smile==0.);
            V.Tick(1./Hz);
        }
        assert((Words>0)==(Y::Say(Event(I)).Role==Y::Voice::Utug));
        assert(!V.Speaking());
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::puts("hz,path,crew,frames,inside,passed_s,total_s,peak_gate_kph,arrows,min_forward_dot");
    for (int Hz:{30,60,120})
    {
        Limits(Hz);
        Run(Read(argv[1],"approach"),Hz,0,false);
        Run(Read(argv[1],"across"),Hz,1,false);
        for (bool Crew:{false,true}) Run(Read(argv[1],"around"),Hz,2,Crew);
    }
}
