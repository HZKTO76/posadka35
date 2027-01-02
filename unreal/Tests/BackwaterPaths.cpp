// №74. Сверяем живой эпизод со старой читкой вплоть до гаража и развязок.
#include "PosadkaBackwaterRun.h"
#include "FlightCheck.h"
#include <limits>

namespace
{
using namespace PosadkaBackwater;
using namespace FlightCheck;
using P=Phase;

// В любом журнале до нажатия E в Review решение остаётся в префиксе.
int Play(const Reading& B,int Hz,bool Hurt)
{
    const double Dt=1./Hz;
    const bool Help=B.First(72);
    Take V;
    V.Begin(B,{true});
    assert(V.Now==P::Course && V.SafeSide()==(Help ? 1:2));
    V.Advance(Dt,V.SafeSide(),false);
    const auto Wait=[&](int Frames,int Direction=0)
    {
        for (int I=0;I<Frames;++I) V.Advance(Dt,Direction,false);
    };
    Wait(12*Hz/5);
    assert(V.Now==P::Approach && V.Aimed);
    Wait(24*Hz/5);
    assert(V.Now==P::Level && std::abs(std::abs(V.Roll)-15.)<1.e-6);
    Wait(5*Hz/4,3-V.SafeSide());
    assert(std::abs(V.Roll)<.21);
    V.Advance(Dt,0,true);
    assert(V.Now==P::Final && V.Levelled && !V.Pick);
    Wait(12*Hz/5);
    assert(V.Now==P::Brace && !V.Braced && !V.Window());
    assert(std::abs(V.Start()-(B.Choice[73]==2 ? .45:.65))<1.e-6);
    const int Last=(145*Hz+99)/100;
    for (int I=1;I<=Last;++I)
    {
        const bool Press=!Hurt && (I==Hz/2 || I==7*Hz/10);
        V.Advance(Dt,0,Press);
        if (I<Last) assert(V.Now==P::Brace && !V.Pick);
        if (I==Hz/2) assert(V.Braced==(!Hurt && B.Choice[73]==2));
    }
    assert(V.Now==P::Splash && V.Pick==(Hurt ? 2:1));
    const auto Resume=V.Progress();
    assert(Resume.Valid(B) && Resume.Save(B,"").size()<=128);
    V.Begin(B,Resume);
    assert(V.Now==P::Splash);
    Wait(72*Hz/5);
    assert(V.Ready() && V.Progress()==Resume);
    return V.Pick;
}

void Cue(int Hz)
{
    for (bool Help:{false,true}) for (bool Convoy:{false,true})
    {
        Reading B;
        while (B.Page<74)
        {
            const int N=B.Page;
            assert(B.Record(N==70 || (N==72 && !Help) || (N==73 && Convoy) ? 2:1,true));
            if (N==70) B.ShowNotice=1;
        }
        const int Start=Convoy ? 45:65;
        const double Dt=1./Hz;
        Take V;
        V.Begin(B,{true,true,false,0});
        assert(V.Now==P::Approach);
        for (int I=0;I<24*Hz/5;++I) V.Advance(Dt,0,false);
        assert(V.Now==P::Level);
        for (double Invalid:{0.,-Dt,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        {
            const auto Before=V;
            V.Advance(Invalid,1,true);
            assert(V.Roll==Before.Roll && V.T==Before.T && V.Clock==Before.Clock && V.Now==P::Level);
        }
        V.Advance(Dt,0,true);
        assert(V.Now==P::Level && !V.Levelled);
        for (int I=0;I<=Hz;++I)
        {
            auto Press=V;
            Press.Advance(Dt,0,true);
            assert((Press.Now==P::Final)==(I==Hz));
            if (I<Hz) V.Advance(Dt,3-V.SafeSide(),false);
        }
        V.Advance(Dt,0,true);
        for (int I=0;I<12*Hz/5;++I) V.Advance(Dt,0,false);
        const int Last=(145*Hz+99)/100;
        for (int I=1;I<=Last;++I)
        {
            assert(V.Now==P::Brace && V.Window()==(100*(I-1)>=Start*Hz));
            for (int N:{-1,0,1,2,3}) for (bool Tab:{false,true})
            {
                auto Press=V;
                Press.Advance(Dt,N,true,Tab);
                const bool Hit=100*(I-1)>=Start*Hz && !Tab && !N;
                assert(Press.Braced==Hit && Press.Pick==(I<Last ? 0:Hit ? 1:2));
                assert(Press.Now==(I==Last ? P::Splash:P::Brace));
                Take Restored;
                Restored.Begin(B,Press.Progress());
                assert(Restored.Now==(I==Last ? P::Splash:P::Final));
                if (I<Last) assert(!Restored.Braced);
            }
            V.Advance(Dt,0,false);
        }
        assert(V.Now==P::Splash && V.Pick==2);
    }
}

struct Report
{
    Totals Flow{};
    int Legacy=0,Rings=0,Tows=0,Mixes=0,Private=0,Threshold=0;
    bool operator==(const Report&) const=default;
};

void Consequences(Reading B,int Hz,bool Discord,Report& Stats)
{
    auto& C=Stats.Flow;
    const auto Funds=B.History().GarageDollars;
    if (Funds==2'000'000) ++Stats.Threshold;
    const bool Convoy=B.Choice[73]==2,Help=B.First(72);
    const bool Rope=B.TowStrap==2 || (B.TowStrap==1 && Help);
    const bool Mix=B.Choice[71]==2 && Help;
    if (Convoy) ++C.Calls;
    if (!B.TowStrap && !B.LastCall) ++Stats.Legacy;
    ++C.Books;
    const auto Old=Beat(B,Hz,Convoy ? .45:.65,C.Early74);
    for (bool Hurt:{false,true})
    {
        auto Shore=B;
        const int Pick=Play(B,Hz,Hurt);
        assert(Pick==(Hurt ? 2:1) && Shore.Record(Pick,true));
        assert(Shore.Encode()==Old[Hurt].Encode() && Shore.OptionsNow().Count()==1+Rope);
        assert(Shore.RopeAtPier()==Rope && Shore.FamilyTake()==Mix);
        auto Disk=Shore.Encode();
        assert(Disk[Disk.size()-2]=='0'+Pick);
        auto Check=Reload(Shore);
        assert(Check.Undo() && Check.Encode()==B.Encode());
        Disk[Disk.size()-2]='3';
        assert(!Check.Decode(Disk) && Check.Encode()==B.Encode());
        Rehearsal R;
        R.Book=Shore;R.Open=true;
        const auto Next=[&](bool Hit,int Digit=0)
        {
            return R.Step(1./Hz,true,false,false,false,Hit,Digit,true,true);
        };
        assert(R.NeedsRing()==Hurt);
        if (Hurt)
        {
            assert(!Next(false,1) && R.Book.Page==75);
            for (int I=0;!R.Ring.InReach(Help);++I) assert(I<6*Hz && !Next(false));
            assert(!Next(true) && R.NeedsRing());
            for (int I=0;R.NeedsRing();++I) assert(I<Hz && !Next(false));
            assert(R.Ring.Caught() && R.Book.Encode()==Shore.Encode());
            ++Stats.Rings;
        }
        for (int Boat=1;Boat<=1+Rope;++Boat)
        {
            auto Rescue=R;
            assert(Rescue.Step(1./Hz,true,false,false,!Rope,false,Rope ? Boat:0,true,true));
            auto Family=Reload(Rescue.Book);
            assert(Family.Page==76 && Family.Choice[75]==Boat && Family.OptionsNow().Count()==2+(Mix || B.LastCall));
            assert((std::string_view(Family.Recall()).find("плеч")!=std::string_view::npos)==Hurt);
            if (Boat==2) ++Stats.Tows;
            for (int Answer=1;Answer<=Family.OptionsNow().Count();++Answer)
            {
                auto Tomorrow=Family;
                assert(Tomorrow.Record(Answer,true));
                auto Copy=Reload(Tomorrow);
                assert(Copy.History().GarageDollars==Funds && Copy.Friendship()==B.Friendship()+(Answer==2 ? -1:1));
                assert(Copy.Undo() && Copy.Encode()==Family.Encode());
                if (Answer==3)
                {
                    if (Mix) ++Stats.Mixes;
                    else {assert(B.LastCall);++Stats.Private;}
                }
                Finish(Tomorrow,Discord,C);
            }
        }
    }
}

Report Check(int Hz)
{
    Report Stats;
    for (int Fund:{1,2,3}) for (bool Discord:{false,true}) for (bool Violent:{false,true})
    for (int Town:{1,2}) for (int Notice:{0,1,2}) for (int Tape:{1,2})
    for (int Mechanic:{1,2}) for (int Strap:{0,1,2})
    {
        Reading B;
        while (B.Page<73)
        {
            const int N=B.Page;
            int Key=N==59 ? Fund:N==70 ? Town:N==71 ? Tape:N==72 ? Mechanic:1;
            if (Violent && N==26) Key=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Key=2;
            assert(B.Record(Key,true));
        }
        B.TowStrap=Strap;B.ShowNotice=Notice;
        assert(B.OptionsNow().Count()==1+(Town==2 && Notice));
        for (int Exit=1;Exit<=B.OptionsNow().Count();++Exit) for (bool Last:{false,true})
        {
            auto Plane=B;
            assert(Plane.Record(Exit,true));
            Plane.LastCall=Last;
            Consequences(Reload(Plane),Hz,Discord,Stats);
        }
    }
    const auto& C=Stats.Flow;
    assert(C.Books==2304 && C.Calls==C.Early74 && C.Calls==576);
    assert(Stats.Threshold && Stats.Legacy && Stats.Rings==C.Books && Stats.Tows && Stats.Private && Stats.Mixes);
    for (unsigned N:C.Result) assert(N);
    return Stats;
}
}

int main()
{
    std::puts("hz,books,legacy,convoy,early74,rings75,tows75,mixes76,private76,garage_2m,trials,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Report First;
    for (int Hz:{30,60,120})
    {
        Cue(Hz);
        const auto Stats=Check(Hz);
        if (Hz==30) First=Stats;
        assert(Stats==First);
        const auto& C=Stats.Flow;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,Stats.Legacy,C.Calls,C.Early74,
            Stats.Rings,Stats.Tows,Stats.Mixes,Stats.Private,Stats.Threshold,C.Trials,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
