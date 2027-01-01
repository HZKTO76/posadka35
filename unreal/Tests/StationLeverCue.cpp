// Из unreal/ — c++ -std=c++20 -O1 -UNDEBUG Tests/StationLeverCue.cpp -o StationLeverCue
#include "StationDriver.h"
#include <cstdio>

namespace
{
using namespace DriverReview;

// Как в TickStory, рука получает ввод и состояние сразу после Advance.
struct Run
{
    Campaign C;
    Input In;
    PosadkaFace::StationReaction Reaction;
    double Dt,Out,Back;

    Run(bool Utug,int Hz,bool Tripod=false):Dt(1./Hz),Out(Utug ? .43:.40),Back(Utug ? .59:.53)
    {
        C.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        C.Place=Stop::Station;
        In.Plate=NumberView::Rear;
        In.SpeedKmh=Tripod ? 0.:16.;
        In.Tripod=In.TripodHeld=Tripod;
        assert(Step(false)==0 && C.Mode==Phase::Brake && C.Tripod==Tripod);
        In.Tripod=false;
    }
    float Hand() const {return Reaction.Hand(C);}
    float Step(bool Down)
    {
        In.Handbrake=Down;
        const bool Shooting=C.Mode==Phase::Brake;
        const auto Prior=PosadkaFace::Story(C,C.Lead,{},C.Time,false);
        C.Advance(Dt,In);
        const auto Saved=C.Encode();
        Reaction.Tick(C,In,Dt,Shooting && C.Mode!=Phase::Brake ? &Prior:nullptr);
        assert(Hand()>=0.f && Hand()<=1.f && Saved==C.Encode());
        return Hand();
    }
};

void Near(float Actual,double Expected)
{
    assert(std::abs(Actual-std::clamp(Expected,0.,1.))<1.e-6);
}

void Quick(bool Utug,int Hz)
{
    Run R(Utug,Hz);
    // Один кадр нажатия и отпускание до полного ухода с обода.
    const float Tap=R.Step(true);
    Near(Tap,R.Dt/R.Out);
    Near(R.Step(false),Tap-R.Dt/R.Back);
    assert(R.Hand()<Tap && R.Step(false)==0);
    // Ранний ручник работает, но не даёт выиграть QTE. Новое нажатие
    // в середине обратного движения продолжает его от текущей точки.
    for (int I=1;I<=7*Hz/10;++I) Near(R.Step(true),I*R.Dt/R.Out);
    assert(R.C.Brake.Early() && R.C.Brake.Open() && R.C.Brake.Progress()==0.);
    for (int I=1;I<=Hz/5;++I) Near(R.Step(false),1.-I*R.Dt/R.Back);
    const float Mid=R.Hand();
    for (int I=1;I<=Hz/2;++I) Near(R.Step(true),Mid+I*R.Dt/R.Out);
    assert(R.C.Mode==Phase::Brake && R.C.Brake.Progress()==1.);
    // После захвата время сигнала стоит, а рука всё ещё отвечает на ввод.
    const double Stopped=R.C.Brake.Time;
    Near(R.Step(false),1.-R.Dt/R.Back);
    assert(R.C.Brake.Time==Stopped);
    const float Last=R.Hand();
    R.In.SpeedKmh=0.;
    assert(R.Step(false)==Last && R.C.Caught && R.C.Place==Stop::Square);
    for (int I=1;I<=Hz;++I) Near(R.Step(true),Last-I*R.Dt/R.Back);
    assert(R.Hand()==0);
}

void Cancel(bool Utug,int Hz)
{
    Run R(Utug,Hz);
    for (int I=0;I<Hz/5;++I) R.Step(true);
    assert(R.Hand()>0);
    R.C.Interrupt();
    assert(R.Hand()==0 && R.Step(false)==0 && R.C.Mode==Phase::Brake);
    assert(R.Step(true)>0);
    R.In.Skip=true;
    assert(R.Step(true)==0 && R.C.Place==Stop::Paint);
    Run Still(Utug,Hz,true);
    while (Still.C.Mode==Phase::Brake) assert(Still.Step(true)==0);
    assert(Still.C.Caught);
    Run Lost(Utug,Hz,true);
    Lost.In.TripodHeld=false;
    assert(Lost.Step(true)==0 && Lost.C.Place==Stop::Station && Lost.C.Mode==Phase::Travel);
}

void Miss(bool Utug,int Hz)
{
    Run R(Utug,Hz);
    for (int I=0;I<12*Hz/5;++I) assert(R.Step(false)==0);
    float Prior=0;
    while (R.C.Mode==Phase::Brake)
    {
        Prior=R.Hand();
        R.Step(true);
    }
    assert(Prior>0 && Prior<1 && R.Hand()==Prior && R.C.Place==Stop::Paint);
    Near(R.Step(true),Prior-R.Dt/R.Back);
    auto Swapped=R;
    assert(Swapped.C.Swap(0,true,true) && Swapped.Hand()==0);
    assert(Swapped.Step(false)==0 && Swapped.C.Swap(0,true,true) && Swapped.Hand()==0);
    R.In.SpeedKmh=0.;
    assert(R.C.Swap(0,true,true) && R.C.Retake() && R.Hand()==0);
    R.In.SpeedKmh=16.;
    assert(R.Step(false)==0 && R.C.Mode==Phase::Brake && R.C.SecondPass);
    for (int I=0;I<5*Hz/2;++I) assert(R.Step(false)==0);
    R.In.SpeedKmh=0.;
    while (R.C.Mode==Phase::Brake) R.Step(true);
    assert(R.C.Caught && R.Hand()==1);
}

void Routes(bool Utug,int Hz)
{
    for (auto Way:{Route::Caught,Route::Miss,Route::Tripod,Route::Release,Route::Timeout,
                   Route::Skip,Route::Blocked,Route::Rolling,Route::Second,Route::Bypass})
    {
        DriverRun R(Utug,Way,Hz);
        const bool Full=Way==Route::Caught || Way==Route::Second;
        const auto Saved=R.C.Encode();
        Campaign Loaded;
        assert(Loaded.Decode(Saved.data(),Saved.size()) && PosadkaFace::StationReaction{}.Hand(Loaded)==0);
        for (int I=0;I<=Hz;++I)
        {
            if (I) R.Step();
            Near(R.Reaction.Hand(R.C),Full ? 1.-I*R.Dt/(Utug ? .59:.53):0.);
        }
        assert(Saved==R.C.Encode());
    }
}

// Независимые воспроизведения с общими отсчётами через 1/30 секунды.
float Compare(bool Utug,int Hz,bool WaitForStop)
{
    Run Reference(Utug,30),R(Utug,Hz);
    float Error=0;
    int Cut=0,Cut30=0;
    for (int Tick=1;Tick<=2*Hz;++Tick)
    {
        const bool Down=Tick>Hz*3/5;
        if (Tick>=(WaitForStop ? 6*Hz/5:Hz)) R.In.SpeedKmh=0.;
        R.Step(Down);
        if (!Cut && R.C.Caught) Cut=Tick;
        if (Tick%(Hz/30)) continue;
        Reference.In.SpeedKmh=R.In.SpeedKmh;
        Reference.Step(Down);
        if (!Cut30 && Reference.C.Caught) Cut30=Tick/(Hz/30);
        assert(R.C.Caught==Reference.C.Caught);
        if (!Cut) assert(std::abs(R.Hand()-Reference.Hand())<1.e-6f);
        else
        {
            Near(R.Hand(),1.-(Tick-Cut)*R.Dt/R.Back);
            Near(Reference.Hand(),1.-(Tick/(Hz/30)-Cut30)*Reference.Dt/Reference.Back);
        }
        Error=std::max(Error,std::abs(R.Hand()-Reference.Hand()));
    }
    // Возврат начинается с первого шага после склейки. Конец выдержки
    // 0,45 с не кратен 1/30 с, поэтому склейку сверяем по её собственным часам.
    assert(R.C.Caught && Reference.C.Caught && R.Hand()==0);
    const double Shift=Cut30*Reference.Dt-Cut*R.Dt;
    assert(std::abs(Shift-(WaitForStop || Hz==30 ? 0.:1./60.))<1.e-7);
    assert(std::abs(Error-Shift/R.Back)<1.e-6);
    return Error;
}
}

int main()
{
    std::puts("actor,hz,reach_s,return_s,aligned_vs_30,immediate_stop_vs_30");
    for (bool U:{false,true}) for (int Hz:{30,60,120})
    {
        Quick(U,Hz);
        Cancel(U,Hz);
        Miss(U,Hz);
        Routes(U,Hz);
        const float Aligned=Compare(U,Hz,true),Immediate=Compare(U,Hz,false);
        std::printf("%s,%d,%.2f,%.2f,%.7f,%.7f\n",U ? "utug":"hero",Hz,U ? .43:.40,U ? .59:.53,
                    Aligned,Immediate);
    }
}
