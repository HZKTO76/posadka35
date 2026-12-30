// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror Tests/KrosCue.cpp -o KrosCue
// ./KrosCue > cue.csv
#include "../Source/Posadka35/PosadkaKrosCue.h"
#include "../Source/Posadka35/PosadkaCarryCamera.h"
#include "../Source/Posadka35/PosadkaCarryStep.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaStory;
static_assert(KrosCue::Duration==PosadkaCarry::Duration);

bool Has(std::string_view Line,std::string_view Word)
{
    return Line.find(Word)!=std::string_view::npos;
}

void Edges(Hero Lead)
{
    KrosCue C;
    C.Reset(Lead);
    for (double Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(C.Advance(Dt,true) && !C.Early() && C.Time==0.);
    assert(Has(C.Line(),Lead==Hero::Tsarev ? "Царёв":"Утюг"));
    C.Advance(C.Signal-.000001,false);
    assert(!C.Open());
    C.Advance(.01,true);
    assert(C.Early() && Has(C.Prompt(),"Отпусти"));
    C.Advance(1.,true);
    assert(C.Result()==Outcome::Waiting);
    C.Advance(.01,false);
    C.Advance(.3,true);
    assert(C.Result()==Outcome::Success);
    const std::string_view Success=C.Line();
    const double Before=C.Time;
    assert(C.Advance(.1,false,false,true) && C.Time>Before); // R после удачного шага

    C.Reset(Lead);
    C.Advance(C.Deadline,false);
    assert(!C.Open() && C.Result()==Outcome::Miss && Success!=C.Line());
    assert(Has(C.Prompt(),"R") && Has(C.Prompt(),"Backspace"));
    C.Advance(.1,true);
    assert(C.Result()==Outcome::Miss);
    assert(C.Advance(.1,true,false,true) && C.Time==0. && C.Early());
    C.Advance(3.,true);
    assert(C.Result()==Outcome::Miss);
    C.Advance(.01,false,false,true);
    C.Advance(C.Signal,false);
    assert(C.Open() && Has(C.Prompt(),Lead==Hero::Tsarev ? "подскажи":"сделай"));
    C.Advance(.01,true);
    assert(C.Result()==Outcome::Success);

    for (double T:{.4,1.6,4.5,10.2})
    {
        C.Reset(Lead);
        C.Advance(T,false);
        assert(!C.Advance(.01,false,true,true) && C.Skipped && C.Finished());
        assert(!*C.Line() && !*C.Prompt() && !C.Advance(1.,true,false,true));
    }
    C.Reset(Lead);
    C.Advance(C.Deadline-.000001,false);
    C.Advance(.1,true);
    assert(C.Result()==Outcome::Success);
    C.Reset(Lead);
    C.Advance(.4,false);
    C.Advance(2.1,true);
    assert(C.Result()==Outcome::Miss); // длинный кадр накрыл всё окно
    assert(!C.Advance(100.,false) && C.Time==C.Duration && !C.Skipped);
}

void Run(Hero Lead,int Hz,bool Held)
{
    KrosCue C;
    C.Reset(Lead,Held);
    const double Dt=1.f/Hz;
    int OpenFrames=0,Steps=0;
    bool Air[2]{};
    for (int I=0;I<Hz*12;++I)
    {
        assert(!C.Finished() && Has(C.Prompt(),"Backspace") && *C.Line());
        if (C.Open()) ++OpenFrames;
        const double Previous=C.Actors();
        const bool Play=C.Advance(Dt,Held || I==Hz*3/2);
        assert(Play==(I+1<Hz*12));
        const double T=C.Actors(),Rate=(T-Previous)/Dt;
        assert(Rate>.26 && Rate<1.44 && C.Camera()==T);
        if (!Held || C.Time<C.Deadline || C.Time>=7.5) assert(T==C.Time);
        const auto Pose=PosadkaCarry::At(float(T));
        for (int J=0;J<2;++J)
        {
            const bool Raised=Pose.Ankles[J].Z>PosadkaCarry::Step::End[J].Z+.01f;
            if (!Air[J] && Raised) ++Steps;
            Air[J]=Raised;
        }
        assert(!Air[0] || !Air[1]);
        if (I+1==Hz*4)
        {
            assert(std::abs(C.Time-T-(Held ? .55:0.))<1.e-6);
            assert(Air[1]==Held); // после задержки второй ботинок ещё в воздухе
        }
        if ((I+1)%(Hz/30)) continue;
        const auto View=PosadkaCarry::WalkingCamera(float(C.Camera()));
        assert(std::isfinite(View.Eye.X+View.Aim.Z+View.Lens));
        std::printf("%s,%d,%s,%d,%.8f,%.8f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
            Lead==Hero::Tsarev ? "tsarev":"utyug",Hz,Held ? "held":"tap",(I+1)/(Hz/30),
            C.Time,T,Pose.Root.X,Pose.Ankles[0].Z,Pose.Ankles[1].Z,View.Eye.Z,View.Lens);
    }
    assert(C.Result()==(Held ? Outcome::Miss:Outcome::Success));
    assert(OpenFrames==(Held ? Hz*6/5:Hz*3/10+1));
    assert(Steps==2 && !Air[0] && !Air[1] && C.Finished() && !C.Skipped);
    assert(!C.Advance(.1,false,false,true));
}
}

int main()
{
    std::puts("hero,hz,input,frame30,time_s,pose_s,root_x_cm,shoe_a_z_cm,shoe_b_z_cm,eye_z_cm,lens_mm");
    for (Hero Lead:{Hero::Tsarev,Hero::Utyug})
    {
        Edges(Lead);
        for (int Hz:{30,60,120})
            for (bool Held:{false,true}) Run(Lead,Hz,Held);
    }
}
