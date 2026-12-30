// №31. Сохранение, все кадры передачи, скорость и развилки в мотеле.
#include "DelightsReview.h"
#include "../Source/Posadka35/PosadkaFair.h"
#include "../Source/Posadka35/PosadkaFairSound.h"
#include <cstdio>

namespace
{
using namespace PosadkaFair;
using PosadkaChapters::Reading;
int MaxSlot=0,Rejected=0,Loads=0,Ends=0,Paths=0;

void Reload(const Reading& R)
{
    const auto S=R.Encode();
    Reading V;
    MaxSlot=std::max(MaxSlot,int(S.size()));
    assert(V.Decode(S) && S.size()<=128 && V.Encode()==S && V.Choice==R.Choice);
    assert(R.FairKey==V.FairKey && R.DelightsPass==V.DelightsPass);
    ++Loads;
}
void CheckSlot(const Reading& B,int Pilot,int Route,bool Smooth)
{
    Trip Ride;
    Ride.Pilot=Pilot;Ride.Route=Route;Ride.Careful=Smooth;
    Ride.Cut(Route ? Phase::Run:Phase::Out);
    const auto S=Ride.Save(B,B.Encode());
    assert(S.starts_with("F31/") && S.size()<128);
    Trip Copy;
    Reading R;
    struct Legacy
    {
        bool Load(std::string_view State,Reading& Book) const {return Book.Decode(State);}
    } Previous;
    assert(Copy.Load(S,R,Previous));
    assert(R.Encode()==B.Encode() && Copy.Pilot==Pilot && Copy.Route==Route && Copy.Careful==Smooth && Copy.Now==Ride.Now);
    const auto Fail=[&](std::string_view Broken)
    {
        assert(!Copy.Load(Broken,R,Previous) && R.Encode()==B.Encode() && Copy.Save(R,"")==S);
        ++Rejected;
    };
    for (size_t I=0;I<S.size();++I) Fail(S.substr(0,I));
    for (int I:{4,5,6,7})
    {
        auto Other=S;
        Other[I]='9';
        Fail(Other);
    }
    if (!Ride.Patient()) {auto Other=S;Other[6]='0';Fail(Other);}
    if (B.OptionsNow().Count()==2)
    {
        for (char C:{'3','4'}) {auto Other=S;Other[5]=C;Fail(Other);}
    }
    assert(Copy.Load(B.Encode(),R,Previous) && !Copy.Active() && !Copy.Pilot);
}

void WithoutViki()
{
    // В столовой была драка. Нельзя подставить ответ Вики из другого журнала.
    Reading B;
    while (B.Page<31) assert(B.Record(B.Page==26 ? 2:1,true));
    assert(B.OptionsNow().Count()==2);
    Reload(B);
    for (int Pilot:{1,2})
    {
        Trip V;
        V.Pilot=Pilot;V.Cut(Phase::Decide);
        assert(!V.Choose(B,3) && V.Now==Phase::Decide && !V.Route);
        for (int Route:{0,1,2}) CheckSlot(B,Pilot,Route,true);
    }
    auto Shift=B;
    assert(!Shift.Decode("K/"+B.Encode()) && Shift.Encode()==B.Encode());
    assert(Shift.Record(1,true));
    Shift.FairKey=true;
    Reload(Shift);
    assert(Shift.OptionsNow().Count()==1 && Shift.Record(1,true));
    assert(Shift.OptionsNow().Count()==3 && Shift.SoundCheck());
    assert(Shift.Record(3,true) && Shift.Undo() && Shift.Undo() && Shift.Undo());
    assert(Shift.Encode()==B.Encode());
}

void Timing(int Hz)
{
    int Samples=0,Accepted=0;
    for (int Pilot:{1,2}) for (int Route:{1,2,3,4})
    {
        Trip V;
        V.Pilot=Pilot;V.Route=Route;V.Cut(Phase::Call);
        const int Time=(Pilot==1 ? 1620:1250)+(Route>=3 ? 230:0);
        assert(std::abs(V.Cue()*1000.-Time)<1.e-6);
        const auto P=Foley::Handoff(V.Patient(),Pilot,V.Cue());
        const auto Q=Foley::Handoff(V.Patient(),3-Pilot,V.Cue());
        assert(P.size()==Q.size() && P!=Q && P.size()>=size_t(96*(Time+250)));
        // Сигнал различается по рисунку, всё перед ним — одно открытие застёжки.
        const auto At=[&](int I){return 96*(Time+I);};
        assert(std::equal(P.begin(),P.begin()+At(-565),Q.begin()));
        assert(std::equal(P.begin()+At(-166),P.end(),Q.begin()+At(-166)));
        for (int I=0;I<=3*Hz;++I)
        {
            const bool Hit=I*1000>=(Time-250)*Hz && I*1000<(Time+250)*Hz;
            auto Tap=V;
            if (Tap.Now==Phase::Call)
            {
                Tap.Advance(1./Hz,true);
                assert((Tap.Now==Phase::Loaded)==Hit);
                assert(Hit || Tap.Now==Phase::Miss);
                Accepted+=Hit;
            }
            else assert(!Hit && Tap.Now==Phase::Miss);
            ++Samples;
            V.Advance(1./Hz,false);
        }
        for (int Type=0;Type<4;++Type)
        {
            Trip D;
            D.Route=Route;D.Cut(Phase::Run);
            assert(!D.Drive(1./Hz,0.,0.,false));
            int Lost=0;
            for (int I=1;I<=Hz;++I)
            {
                const double Speed=(Type==0 ? 5.49:5.51)*std::min(I,Type==1 ? Hz/5-1:Hz)/Hz;
                if (D.Drive(1./Hz,Type==3 ? 0.:Speed,Type==3 ? Speed:0.,false)) Lost=I;
            }
            assert(Lost==(Type>=2 && Route%2 ? Hz/5:0));
        }
    }
    std::fprintf(stderr,"Fair timing %d Hz: %d frames, %d hits\n",Hz,Samples,Accepted);
}

int Finish(Reading H)
{
    int Outcomes=0;
    for (int Plan=0;Plan<4;++Plan)
    {
        auto B=H;
        while (B.Page<92)
        {
            const int P=B.Page;
            const bool Fall=Plan==3 && (P==45 || P==49 || P==66 || P==76 || P==90 || P==91);
            assert(B.Record(P==59 ? (Plan==1 ? 2:3):Fall || (Plan==2 && P==44) ? 2:1,true));
        }
        for (int Site:{1,2})
        {
            auto Scene=B;
            assert(Scene.Record(Site,true));
            for (int Final=1;Final<=Scene.OptionsNow().Count();++Final)
            {
                auto O=Scene;
                assert(O.Record(Final,true) && O.Result());
                Reload(O);
                Outcomes|=1<<(int(O.Result()->Id)-1);
                ++Ends;
            }
        }
    }
    return Outcomes;
}
}

int main()
{
    WithoutViki();
    for (int Hz:{30,60,120}) Timing(Hz);
    int All=0,WithKey=0;
    std::puts("past12,mix,club,ticket,route,careful,key,choices32,exits33,finishes");
    for (int Past:{1,2}) for (int Mix:{1,2,3}) for (int Club:{1,2,3}) for (bool Ticket:{false,true})
    {
        auto B=DelightsReview::History(Mix);
        if (Past==2)
        {
            // Другой допустимый журнал. Двенадцатое решение влияет на доверие
            // даже после спасения кассира. В этот раз в журнале есть и рейс №22.
            B.Choice[12]=2;
            B.WestPass=15;
        }
        if (Club>B.OptionsNow().Count() || (Ticket && Club==2)) continue;
        assert(B.Record(Club,true));B.DelightsPass=Ticket;
        Reload(B);
        for (int Pilot:{1,2}) CheckSlot(B,Pilot,0,true);
        for (int Route:{1,2,3,4}) for (bool Calm:{true,false})
        {
            if ((Route>2 && B.OptionsNow().Count()<3) || (!Calm && !(Route%2))) continue;
            for (int Pilot:{1,2}) CheckSlot(B,Pilot,Route,Calm);
            auto At=B;
            assert(At.Record(std::min(Route,3),true));
            At.FairKey=Calm && Route%2;
            Reload(At);
            if (Route==2)
            {
                Reading RejectedSlot;
                assert(!RejectedSlot.Decode("K/"+At.Encode()));
                ++Rejected;
            }
            int Exits=0,Outcomes=0;
            for (int Answer=1;Answer<=At.OptionsNow().Count();++Answer)
            {
                auto H=At;
                assert(H.Record(Answer,true));
                Reload(H);
                if (At.FairKey)
                {
                    assert(H.SoundCheck());
                    if (Answer==1) assert(std::string_view(H.OptionsNow().C).find("кухню")!=std::string_view::npos);
                }
                for (int Exit=1;Exit<=H.OptionsNow().Count();++Exit)
                {
                    auto Next=H;
                    assert(Next.Record(Exit,true));
                    Reload(Next);
                    Outcomes|=Finish(Next);
                    ++Paths;++Exits;
                    while (Next.Page>31) assert(Next.Undo());
                    assert(!Next.FairKey && B.Encode()==Next.Encode());
                }
            }
            All|=Outcomes;
            if (At.FairKey) WithKey|=Outcomes;
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",B.Choice[12],Mix,Club,Ticket,Route,Calm,At.FairKey,At.OptionsNow().Count(),Exits,Outcomes);
        }
    }
    std::fprintf(stderr,"FairPaths: %d routes through 33, %d finals, mask %x/%x, %d loads, %d rejected, max %d bytes\n",
        Paths,Ends,All,WithKey,Loads,Rejected,MaxSlot);
    assert(All==1023 && WithKey==1023 && MaxSlot<=128);
}
