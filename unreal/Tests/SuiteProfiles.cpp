// №60. В отдельную тестовую копию Win64 переносится только поле journal.
// Из unreal/ при включённых проверках:
// c++ -std=c++20 -O1 -pipe -UNDEBUG -ISource/Posadka35 Tests/SuiteProfiles.cpp -o Saved/SuiteProfiles
// Saved/SuiteProfiles > Saved/suite-profiles.csv
#include "PosadkaSuiteRun.h"
#include "PosadkaFundRun.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
using namespace PosadkaSuite;

struct Previous
{
    bool Load(std::string_view Bytes,Reading& B){return B.Decode(Bytes);}
};

Reading Route(int Club,bool Echo)
{
    Reading B;
    while (B.Page<60)
    {
        const int Choice=B.Page==59 ? Club:(B.Page==53 || B.Page==54) ? 2:1;
        if (!B.Record(Choice,true)) std::abort();
        if (B.Page==29) B.DawnEcho=Echo;
    }
    assert(B.History().GarageDollars==Reading::BankShare(Club,false,false,false));
    return B;
}

void Listen(Take& V,int Hz)
{
    const auto Before=V.Now;
    const int Frames=V.Parts()*12*Hz/5;
    for (int I=0;I<Frames;++I)
    {
        assert(V.Now==Before && V.Audible());
        V.Advance(1./Hz,0,false);
    }
    assert(V.Now!=Before || V.Ready());
}

// Доводим индикатор до заданного времени. При дробной границе последний
// кадр короче, чем 1/Hz. Часы сцены напрямую не переставляем.
void Tap(Take& V,int Hz,double Elapsed)
{
    const double Dt=1./Hz;
    assert(V.Now==Phase::Signal && !V.Tapping);
    V.Advance(Dt,0,true);
    assert(V.Tapping && !V.Miss && !V.OnBeat() && V.T==0.);
    const auto Point=V.Progress();
    while (Elapsed>Dt+1.e-9)
    {
        V.Advance(Dt,0,false);
        assert(V.Tapping && V.Progress()==Point);
        Elapsed-=Dt;
    }
    const double Before=V.T,Clock=V.Clock;
    for (double Bad:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        V.Advance(Bad,0,true);
        assert(V.Tapping && V.T==Before && V.Clock==Clock && V.Progress()==Point);
    }
    V.Advance(Elapsed,0,false);
    // После последнего зелёного кадра игра уже сбросила серию.
    // Следующее E станет первым ударом новой пары.
    if (V.Tapping) V.Advance(Dt,0,true);
}

void CheckSignal(Take Wait,int Hz)
{
    const auto Point=Wait.Progress();
    for (double Edge:{.61,.99}) for (double Delta:{-.001,0.,.001})
    {
        auto V=Wait;
        const double Time=Edge+Delta;
        Tap(V,Hz,Time);
        const bool Hit=Time>=.61 && Time<=.99;
        assert(V.Helped==Hit && V.Miss!=Hit && !V.Tapping);
        if (!Hit)
        {
            assert(V.Now==Phase::Signal && V.Progress()==Point && V.T==0.);
            auto Retry=V;
            Retry.Advance(1./Hz,0,true);
            assert(Retry.Tapping && !Retry.Miss && Retry.T==0.);
            Tap(V,Hz,.8);
        }
        assert(V.Now==Phase::Support && V.Helped && V.Reply==1);
    }
    Wait.Advance(1./Hz,0,true);
    Wait.Advance(4.,0,false);
    assert(Wait.T==.1 && Wait.Tapping);
    for (int I=0;I<Hz;++I) Wait.Advance(1./Hz,0,false);
    assert(!Wait.Tapping && Wait.Miss && Wait.Progress()==Point);
    Wait.Advance(1./Hz,1,false);
    assert(Wait.Now==Phase::Night && !Wait.Miss && Wait.Progress()==Point);
}

Order Reach(const Reading& B,Phase Target,bool Partner,int Pick,int Reply,int Hz)
{
    Take V;
    V.Begin(B,{},Partner);
    const std::string_view Intro=V.Say(2).Id;
    assert(Intro==(V.Club==1 ? "m60_stash":V.Club==2 ? "m60_weld":"m60_friday"));
    if (Target==Phase::Entry) return V.Progress();
    Listen(V,Hz);
    for (int Card=0;Card<2;++Card)
    {
        assert(V.Now==Phase::Desk && V.Utug==(Partner!=bool(Card)));
        const int Key=V.Utug ? 2:1;
        V.Advance(1./Hz,Key,false);
        assert(V.Now==Phase::Card);
        Listen(V,Hz);
        if (Target==Phase::Desk) return V.Progress();
    }
    assert(V.Now==Phase::Choose && V.Seen==3);
    if (Target==Phase::Choose) return V.Progress();
    V.Advance(1./Hz,Pick,false);
    assert(V.Now==Phase::Answer);
    Listen(V,Hz);
    assert(V.Now==Phase::Night && V.Say().Silent==(Pick==2));
    if (Target==Phase::Night) return V.Progress();
    Listen(V,Hz);
    assert(V.Now==Phase::Signal);
    if (Reply==1)
    {
        CheckSignal(V,Hz);
        Tap(V,Hz,.8);
    }
    else V.Advance(1./Hz,2,false);
    assert(V.Now==Phase::Support && V.Reply==Reply);
    return V.Progress();
}

void Finish(const Reading& B,Take V,int Hz)
{
    const auto Saved=V.Progress();
    assert(V.Helped==(V.Reply==1) && V.Say().Silent==(V.Pick==2));
    if (V.Helped) assert(std::string_view(V.Say(1).Id).ends_with("_ward")==B.DawnEcho);
    Listen(V,Hz);Listen(V,Hz);
    assert(V.Ready() && V.Progress()==Saved);
    auto Next=B;
    if (!Next.Record(V.Pick,true)) std::abort();
    Next.SuiteKnock=V.Helped;
    const auto Text=Next.Encode();
    assert(Text==B.Encode().substr(0,B.Encode().size()-1)+char((V.Helped ? 'V'-1:'0')+V.Pick)+".");
    Reading Restored;
    assert(Restored.Decode(Text) && Restored.Encode()==Text && Restored.Page==61);
    assert(Restored.Choice[60]==V.Pick && Restored.SuiteKnock==V.Helped && Restored.DawnEcho==V.Echo);
    assert(Restored.Friendship()==B.Friendship()+int(V.Helped));
    assert(Restored.History().GarageDollars==B.History().GarageDollars);
    assert(Restored.Undo() && !Restored.SuiteKnock && Restored.Encode()==B.Encode());
}

void Snapshot(const char* Scene,bool Echo,int Club,Phase Target=Phase::Entry,bool Partner=false,int Pick=0,int Reply=0)
{
    const auto Book=Route(Club,Echo);
    const auto Saved=Reach(Book,Target,Partner,Pick,Reply,60);
    const auto Text=Saved.Save(Book,Book.Encode());
    Reading B;
    Order O;
    PosadkaFund::Order Fund;
    Previous Older;
    if (Text.size()>128 || !O.Load(Text,B,Fund,Older)) std::abort();
    assert(!Fund.Active() && O==Saved && B.Page==60 && B.Encode()==Book.Encode());
    assert(O.Save(B,B.Encode())==Text && O.Pick==Pick && O.Reply==Reply);
    const auto Resume=Target==Phase::Night ? Phase::Answer:Target;
    for (int Hz:{30,60,120})
    {
        assert(Reach(B,Target,Partner,Pick,Reply,Hz)==O);
        Take V;
        V.Begin(B,O,Partner);
        assert(V.Now==Resume && V.Progress()==O && V.Club==Club && V.Echo==Echo);
        if (Target==Phase::Desk) assert(V.Utug!=Partner && O.Seen==(Partner ? 2:1));
        if (Target==Phase::Night)
        {
            Listen(V,Hz);
            assert(V.Now==Phase::Night && V.Say().Silent==(Pick==2) && V.Progress()==O);
        }
        if (Reply) Finish(B,V,Hz);
    }
    // У отеля V и W ещё не записаны. Итоговый код появится после подтверждения.
    const char Code=Reply ? char((Reply==1 ? 'V'-1:'0')+Pick):'-';
    std::printf("%s%s,%s,%d,%d,%d,%d,%d,%d,%c,%.6f,%.6f,%s\n",Scene,Echo ? "_echo":"",
        Partner ? "Utug":"Tsarev",Club,int(Echo),O.Seen,int(O.Utug),Pick,Reply,Code,Venue.X,Venue.Y,Text.c_str());
}
}

int main()
{
    std::puts("scene,lead,club,echo,seen,utug,pick,reply,after_confirm,x_m,y_m,journal");
    for (bool Echo:{false,true})
    {
        Snapshot("entry_cash",Echo,1);
        Snapshot("entry_club",Echo,2);
        Snapshot("entry_friday",Echo,3);
        Snapshot("desk_voronov",Echo,1,Phase::Desk,true);
        Snapshot("desk_sokolov",Echo,1,Phase::Desk);
        Snapshot("choose",Echo,1,Phase::Choose);
        Snapshot("night_403",Echo,1,Phase::Night,false,1);
        Snapshot("night_704",Echo,1,Phase::Night,true,2);
        Snapshot("answer_403",Echo,1,Phase::Support,false,1,1);
        Snapshot("answer_704",Echo,1,Phase::Support,true,2,1);
        Snapshot("skip_403",Echo,1,Phase::Support,false,1,2);
        Snapshot("skip_704",Echo,1,Phase::Support,true,2,2);
    }
}
