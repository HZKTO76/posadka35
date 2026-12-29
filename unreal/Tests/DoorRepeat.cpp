// c++ -std=c++20 -O2 Tests/DoorRepeat.cpp -o DoorRepeat
// ./DoorRepeat Content/PosadkaData/runtime > doors.csv
// -DREPORT_ONLY позволяет снять исходную траекторию на старой версии.
#include "DoorTrial.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace DoorTrial;

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

#ifndef REPORT_ONLY
void MultipleContacts()
{
    // Самое быстрое пересечение идёт вдоль листа. Следующие два
    // нагружают одну и ту же дверь снаружи.
    struct Corner final : Scene
    {
        bool Trace(Vec A,Vec B,Plane& P) const override
        {
            P={(A+B)*.5,A.Y<.4 ? Vec{0.,0.,-1.}:Vec{-1.,0.,0.}};
            return true;
        }
    } World;
    LeafTrail Trail;
    const Vec Points[]={{0.,.27,0.},{0.,.57,0.},{0.,.9,0.},{0.,.57,.4}};
    int Tried=0,Accepted=0;
    const auto Strike=[&](Vec,Vec N,double Speed)
    {
        ++Tried;
        if (!N.X) return false;
        Check(std::abs(Speed-10.)<1.e-6,"edge speed");
        ++Accepted;
        return true;
    };
    for (int I=0;I<4;++I)
        Trail.Sweep(World,.01,Points,[I](Vec P){return P+Vec{.10*I,0,.20*I};},
                    [](Vec V){return V;},Strike);
    Check(Tried==2 && Accepted==1,"grazing hit masked edge or repeated load");
}

void LocalCases()
{
    int Leaves=0;
    for (int Variant=0;Variant<PosadkaLineup::Count;++Variant)
    {
        const int Model=Profile(Variant,PosadkaLineup::Cars[Variant].Base);
        const auto& H=Cut[Model];
        for (int Id=8;Id<=12;++Id)
        {
            if ((Model==7 || Model==8 || Model==13) && (Id==10 || Id==11))
            {
                Rack Panels;
                const double S=Id==10 ? 1.:-1.;
                Panels.Hit(Model,{S*H.Side,.57,H.Back},{-S,0.,0.},25.,.06);
                Check(!Panels.Active(),"rear door on a three-door car");
                continue;
            }
            ++Leaves;
            const bool Boot=Id==12;
            const double Side=Id%2 ? -1.:1.;
            const double Z=Boot ? -Shapes[Model].DeckEdge+.03 : (Id<10 ? H.Middle:H.Back)+.055;
            const Vec Skin=Boot ? Vec{.14,H.Bottom+.06,Z}:Vec{H.Side*Side,.56,Z};
            const Vec N=Boot ? Vec{0.,0.,1.}:Vec{-Side,0.,0.};
            Panel Leaf;
            const auto Apply=[&](Vec Site,Vec Force,double Width)
            {
                Leaf.Hit(Model,Id,Site,Force,18.,Width);
            };
            for (double Y:{.015,H.Roof+.38})
            {
                Apply({Skin.X,Y,Skin.Z},N,1.2);
                Check(!Leaf.Moving,"vertical miss excited mount");
            }
            Apply(Skin,N,.12);
            Check(Leaf.Moving && Leaf.Joint[0].Speed>0.,"closed latch not loaded");
            // Задаём известную позу. Так тест прямого импульса не зависит
            // от смятия узлов под петлями и накопленной вытяжки.
            Leaf.Axis.Mode=1;
            Leaf.Joint[0].Broken=true;
            Leaf.Pitch=.91;
            for (int Lost:{0,1,2})
            {
                Leaf.Joint[1].Broken=Lost==1;
                Leaf.Joint[2].Broken=Lost==2;
                const int Pin=Lost==1 ? 2:1;
                const auto R=Leaf.Local(Id);
                const Vec Edge=R.Origin+R.Apply(Skin),Face=R.Apply(N);
                const auto Before=Leaf.Joint[Pin].Speed;
                const double Start=Leaf.Rate;
                Apply(Skin,N,.04);
                Apply(Edge+R.Up*1.8,Face,.04);
                if (Boot)
                {
                    const double Bend=H.Top<=H.Belt+.25 ? H.Top-.06:H.Belt;
                    Apply(R.Origin+R.Apply({0.,Bend,Z-.48}),Face,.04);
                }
                Check(Before==Leaf.Joint[Pin].Speed && Start==Leaf.Rate,"direct load in empty aperture");
                Apply(Edge,Face,.045);
                Check(Leaf.Joint[Pin].Speed>Before && Leaf.Rate<Start,"edge should close");
                const auto Closing=Leaf.Rate;
                Apply(Edge,Face*(-1.),.045);
                Check(Leaf.Rate>Closing,"inner hit should open");
            }
            if (Boot)
            {
                const double Bend=H.Top<=H.Belt+.25 ? H.Top-.06:H.Belt;
                const auto R=Leaf.Local(Id);
                const Vec Top{0.,.5*(H.Top+Bend),Leaf.Center.Z};
                const double Old=Leaf.Rate;
                Apply(R.Origin+R.Apply(Top),R.Apply({0.,-1.,0.}),.04);
                Check(Leaf.Rate<Old,"hit on upper deck");
            }
            Leaf.Axis.Mode=2;
            const double Free=Leaf.Rate;
            Apply(Skin,N,1.);
            Check(Leaf.Rate==Free,"reloaded detached panel");
        }
    }
    std::cerr<<PosadkaLineup::Count<<" variants, "<<Leaves<<" leaves, 3 hinge states\n";
}
#endif

struct Report
{
    int Mask,Mode;
    double Angle,Edge,Height,Along;
};

Report Record(const Rack& Parts,const Stand& Case)
{
    const int I=Case.Door();
    const Pose R=Parts.Get(I,{});
    const Vec Tip=R.Origin+R.Apply({.83*Case.Side,.57,-.16});
    return {Parts.Broken(I),R.Mode,std::atan2(-R.Forward.X*Case.Side,R.Forward.Z)*180./3.141592653589793,
            Tip.X*Case.Side,Tip.Y,Tip.Z};
}

Report Run(Bodies& Car,Trial Test,int Fps,double Side,double Yaw=0.,double Bank=0.)
{
    Car.Repair();
    auto& Rack=Car.Panels();
    Stand Case;
    Case.Test=Test;
    Case.Side=Side;
    Case.Yaw=Yaw;
    Case.Bank=Bank;
    Check(Rack.Broken(Case.Door())==0 && !Rack.Active(),"repair");
    double Remainder=0.;
    int Step=0;
    for (int FrameIndex=0;FrameIndex<3*Fps/5;++FrameIndex)
    {
        Remainder+=double(1.f/Fps);
        while (Remainder>=Tick)
        {
            Case.Advance(Car,Step++);
            Remainder-=Tick;
        }
        if (Step%4!=0) continue;
        const auto R=Record(Rack,Case);
        const char* Names[]={"control","aperture","post","hinge"};
        std::cout<<Names[int(Test)]<<','<<Fps<<','<<Side<<','<<Yaw<<','<<Bank<<','<<Step<<','
                 <<R.Mask<<','<<R.Mode<<','<<R.Angle<<','<<R.Edge<<','<<R.Height<<','<<R.Along
                 <<','<<Case.Rays<<','<<Case.Hits<<'\n';
        if (Step==Second) Check(R.Mask==1 && R.Mode==1 && R.Angle>26.,"first impact");
    }
    const auto End=Record(Rack,Case);
    Check(Step==72,"clock");
#ifndef REPORT_ONLY
    if (Test==Trial::Post) Check(Case.Hits==1 && End.Angle<22. && End.Mask==1,"pole contact");
    else if (Test==Trial::Hinge) Check(End.Mask==7 && End.Mode>=2 && Rack.Frozen(Case.Door()),"hinge separation");
    else Check(End.Mask==1 && End.Mode==1 && End.Angle>35.,"phantom hinge loss");
#endif
    return End;
}

#ifndef REPORT_ONLY
void ClockCases(Bodies& Car)
{
    for (int Fps:{30,60,120})
    {
        Car.Repair();
        Stand Case;
        Case.Yaw=1.13;
        Case.Bank=.036;
        Case.Advance(Car,0);
        double Left=0.;
        Frame Prev=Case.At(0);
        // Подшаг статического контакта для гражданской машины и ДПС.
        // У игрока выше задаётся та же сетка времени через аккумулятор.
        for (int I=1;I<=Fps/2;++I)
        {
            const Frame Now=Case.At(I*(120/Fps));
            Advance(Left,1.f/Fps,Car.Shell(),Car.Panels(),Prev,Now,Case);
            Prev=Now;
        }
        const Report Interpolated=Record(Car.Panels(),Case);
        Check(Case.Hits==1 && Interpolated.Mask==1,"clock missed pole");
        Car.Repair();
        Stand Reference;
        for (int I=0;I<=60;++I) Reference.Advance(Car,I);
        const Report Fixed=Record(Car.Panels(),Reference);
        Check(std::abs(Interpolated.Angle-Fixed.Angle)<.0001,"clock speed drift");
    }
    // Через столб переносим уже открытую дверь целиком. История
    // координат не должна создавать удар при скачке базовой позы.
    Car.Repair();
    Stand Case;
    for (int I=0;I<30;++I) Case.Advance(Car,I);
    Case.Advance(Car,42);
    Check(!Case.Hits,"teleport loaded hinge");
    Car.Repair();
    for (int I=0;I<10;++I) Car.Panels().Step(Tick,Car.Shell(),Case.At(I),&Case);
    Check(!Car.Panels().Active() && !Case.Hits,"repair left stale collision");
}
#endif

void Cost(Bodies& Car)
{
    using Clock=std::chrono::steady_clock;
    for (Trial Test:{Trial::Control,Trial::Post})
    {
        std::vector<double> Samples;
        int Queries=0;
        for (int Repeat=0;Repeat<=12;++Repeat)
        {
            Car.Repair();
            Stand Case;
            Case.Test=Test;
            Case.Advance(Car,0);
            for (int Step=1;Step<=72;++Step)
            {
                auto& Parts=Car.Panels();
                Car.Shell().Step(Tick);
                const auto F=Case.At(Step);
                const auto Begin=Clock::now();
                Parts.Step(Tick,Car.Shell(),F,&Case);
                const auto End=Clock::now();
                if (Repeat) Samples.push_back(std::chrono::duration<double,std::micro>(End-Begin).count());
            }
            if (Repeat) Queries+=Case.Rays;
        }
        std::sort(Samples.begin(),Samples.end());
        std::cerr<<(Test==Trial::Control?"control":"post")<<" samples "<<Samples.size()
                 <<" p50_us "<<Samples[Samples.size()/2]<<" p95_us "<<Samples[Samples.size()*95/100]
                 <<" p99_us "<<Samples[Samples.size()*99/100]<<" peak_us "<<Samples.back()<<" rays_per_step "<<double(Queries)/Samples.size()<<'\n';
    }
}
}

int main(int Count,char** Arg)
{
    Check(Count==2 || (Count==3 && std::string(Arg[2])=="--cost"),"runtime directory [--cost]");
    Bodies Car;
    std::ifstream In(std::string(Arg[1])+"/torp.soft",std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    Check(Car.Load(3,Data) && Car.Select(3,3),"torp");
    std::cout<<"case,fps,side,yaw,roll,step,mask,mode,yaw_deg,reach_m,height_m,along_m,rays,contacts\n"<<std::setprecision(12);
    std::cerr<<"rack "<<sizeof(Rack)<<" panel "<<sizeof(Panel)<<'\n';
#ifndef REPORT_ONLY
    MultipleContacts();
    LocalCases();
    ClockCases(Car);
#endif
    if (Count==3) { Cost(Car); return 0; }
    for (double Side:{1.,-1.})
    {
        for (int Fps:{30,60,120})
        {
            [[maybe_unused]] const auto Empty=Run(Car,Trial::Aperture,Fps,Side);
            [[maybe_unused]] const auto Control=Run(Car,Trial::Control,Fps,Side);
            [[maybe_unused]] const auto Post=Run(Car,Trial::Post,Fps,Side);
            [[maybe_unused]] const auto Turned=Run(Car,Trial::Post,Fps,Side,1.13,.036);
            Run(Car,Trial::Hinge,Fps,Side);
#ifndef REPORT_ONLY
            Check(std::abs(Empty.Angle-Control.Angle)<1.e-6,"frame changed mount");
            Check(std::abs(Post.Angle-Turned.Angle)<1.e-6,"world/body mismatch");
#endif
        }
    }
}
