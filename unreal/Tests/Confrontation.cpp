// Из unreal/ после сборки обычным C++20. Биты профиля и порядок нажатий
// проверяем до, во время и после спора. Нужен assert.
#include "../Source/Posadka35/PosadkaConfrontation.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Beat=Confrontation::Beat;
using Counts=std::array<int,5>;
void Play(const Campaign& Initial,int Hz,bool Skip,int Extra,Counts& Ends)
{
    const auto Before=Initial.Encode();
    Campaign C;
    assert(C.Decode(Before.data(),Before.size()));
    assert(C.Receipt==Initial.Receipt);
    const float Dt=1.f/Hz;
    Confrontation Q;
    const auto Enter=[&]
    {
        Input Drive;
        Drive.Press=true;
        Drive.GarageMetres=1000.;
        assert(!C.Advance(Dt,Drive) && C.Mode==Phase::Scene);
        Drive.Skip=true;
        assert(!C.Advance(Dt,Drive) && C.Mode==Phase::Choice);
    };
    Enter();
    assert(Confrontation::KeepPhoto(C)==C.Caught);
    assert(!Q.Tick(C,Dt,false,false,2)); // no E, no interception
    const auto Send=[&](bool E=false,int Key=0,bool Back=false)
    {
        assert(Q.Tick(C,Dt,E,Back,Key) && C.Encode()==Before);
        assert(C.Final==Ending::Pending);
        const bool Proof=C.Receipt && Q.Now==Beat::Answer && Q.Subject==2 && Q.Time<8.;
        assert(Q.ShowingReceipt(C)==Proof);
        if (Q.Open()) assert(C.Mode==Phase::Choice && Q.Exchange(C).Words && Q.Exchange(C).Speaker);
    };
    const auto Lines=[&]
    {
        for (int I=0;I<2;++I)
        {
            assert(!Q.Answered() && Cut(Q.Time)==I);
            if (!I) assert(std::string_view(Q.Exchange(C).Speaker)==Name(C.Lead));
            if (Q.ShowingReceipt(C))
            {
                const auto Line=Q.Exchange(C);
                const std::string_view Text=Line.Words;
                if (I==0)
                {
                    assert(Text.find("Х 713")!=Text.npos && Text.find("00:12")!=Text.npos);
                    assert(Line.Camera==Shot::Driver);
                }
                else assert(std::string_view(Line.Speaker)=="Гром" && Text.find("двери")!=Text.npos);
                auto Interrupted=C;
                Interrupted.Interrupt();
                assert(!Q.ShowingReceipt(Interrupted));
                Interrupted=C;
                Interrupted.Place=Stop::Shop;
                assert(!Q.ShowingReceipt(Interrupted));
                Interrupted=C;
                Interrupted.Film=true;
                assert(!Q.ShowingReceipt(Interrupted));
                auto Cancel=Q;
                assert(Cancel.Tick(C,Dt,false,true,0) && !Cancel.ShowingReceipt(C) && C.Encode()==Before);
            }
            if (Skip) Send(true);
            else for (int N=0;N<4*Hz;++N) Send(false,N%2 ? 4:3);
            assert(Q.Time==4.*(I+1));
        }
        assert(Q.Answered() && Cut(Q.Time)==2 && !Q.ShowingReceipt(C));
    };
    Send(true,3);
    Send(false,4);
    assert(Q.Now==Beat::Denial);
    for (int Pick:{1,2}) assert(*Q.OptionText(C,Pick));
    assert((std::string_view(Q.OptionText(C,2)).find("накладной")!=std::string_view::npos)==C.Receipt);
    Send(false,C.Film ? 2:1);
    Lines();
    assert(!Q.Matched(C) && !Q.Detour(C));
    Send(false,1);
    assert(Q.Now==Beat::Denial);
    Send(false,C.Film ? 1:2);
    Lines();
    assert(Q.Matched(C) && Q.Detour(C)==C.Clue());
    if (!Extra)
    {
        Send(true);
        assert(!Q.Open());
        if (C.Clue())
        {
            assert(C.Mode==Phase::Travel && C.Place==Stop::Square);
            assert(!Q.Tick(C,Dt,false,false,0) && Q.Target(C)==Stop::Garage);
            Input AtGarage;
            AtGarage.Metres=200.;
            AtGarage.GarageMetres=40.;
            AtGarage.Press=true;
            assert(!C.Advance(Dt,AtGarage) && !C.Framed());
            AtGarage.GarageMetres=20.;
            assert(!C.Advance(Dt,AtGarage) && C.Place==Stop::Garage && Confrontation::KeepPhoto(C));
            AtGarage.Skip=true;
            assert(C.Advance(Dt,AtGarage) && C.Negative && C.Place==Stop::Square);
            Enter();
        }
    }
    else
    {
        Send(false,1);
        assert(Q.Now==Beat::Follow);
        const auto Ask=std::string_view(Q.OptionText(C,2));
        assert((Ask.find("Каспер")!=Ask.npos)==C.Together);
        Send(false,Extra);
        assert(Q.Now==Beat::Coda);
        Lines();
        assert(Q.Detour(C)==C.Clue());
        if (C.Clue())
        {
            auto Preview=C;
            auto Route=Q;
            assert(Route.Tick(Preview,Dt,true,false,0) && Preview.Mode==Phase::Travel);
            assert(!Route.Tick(Preview,Dt,false,false,0) && Route.Target(Preview)==Stop::Garage);
            assert(Preview.Encode()==Before);
        }
        const auto Speaker=std::string_view(Q.Exchange(C).Speaker);
        assert((Speaker=="Каспер")==bool(C.Together && Extra==2));
        Send(false,2,true);
    }
    assert(!Q.Open() && C.Mode==Phase::Choice);
    assert(C.Choices()==2);
    for (int End=1;End<=4;++End)
    {
        Campaign Finish=C;
        Input Pick;
        Pick.Pick=End;
        assert(!Q.Tick(Finish,Dt,false,false,End));
        const bool Allowed=End<=C.Choices();
        assert(Finish.Advance(Dt,Pick)==Allowed);
        if (!Allowed)
        {
            assert(Finish.Mode==Phase::Choice && Finish.Final==Ending::Pending && Finish.Encode()==C.Encode());
            continue;
        }
        const auto Expected=C.Resolve(End);
        assert(Finish.Final==Expected && !Confrontation::KeepPhoto(Finish));
        const auto Data=Finish.Encode();
        for (int Frame=0;Frame<32*Hz;++Frame)
        {
            assert(Finish.Mode==Phase::Scene);
            assert(PhoneTake::Seated(Finish)==(!Finish.Tragedy() || Frame<12*Hz));
            assert(!Finish.Advance(Dt,{}));
        }
        assert(!PhoneTake::Seated(Finish) && Finish.Mode==Phase::Finished);
        assert(Data[3]==2 && Finish.Decode(Data.data(),Data.size()) && Finish.Final==Expected);
        assert(Finish.Live==(End==2) && !Finish.Legacy && Finish.Encode()==Data);
        assert(Finish.Receipt==Initial.Receipt);
        if (Initial.Receipt) assert(Finish.WitnessStopsLive()==(End==2 && C.Together && !C.Caught));
        ++Ends.at(int(Expected));
    }
}

void Lift(int Hz,Hero Driver)
{
    Campaign C;
    C.Lead=Driver;
    C.Place=Stop::Station;
    PhoneTake Take;
    const float Dt=1.f/Hz;
    int Updates=0;
    for (int I=0;I<Hz*10;++I) Updates+=Take.Tick(C,Dt,0,0);
    assert(Updates>=239 && Updates<=241);
    C.Mode=Phase::Brake;
    for (int I=0;I<Hz;++I)
    {
        const auto Previous=Take.Raise();
        assert(Take.Tick(C,Dt,-9,-2));
        assert(Take.Raise()>=Previous && Take.Actor==C.Partner());
        if (I>=Hz/2) assert(Take.Ready());
    }
    C.Caught=true;
    C.Place=Stop::Square;
    C.Mode=Phase::Travel;
    for (int I=0;I<2*Hz;++I)
    {
        Take.Tick(C,Dt,0,0);
        assert(!Take.Ready());
        if (I<Hz*2/5) assert(Take.Raise()==1.f);
        if (I>Hz*6/5) assert(Take.Raise()==0.f);
    }
    assert(C.Swap(0.,true,true));
    assert(Take.Tick(C,Dt,0,0) && Take.Actor==Driver && Take.Raise()==0.f);
    C.Mode=Phase::Scene;
    for (int I=0;I<Hz;++I)
    {
        const float Before=Take.Turn;
        Take.Tick(C,Dt,0,0);
        assert(Take.Turn>=Before && Take.Turn-Before<1.6f*Dt);
    }
    assert(Take.Turn==1.f);
    C.Interrupt();
    for (int I=0;I<Hz;++I) Take.Tick(C,Dt,0,0);
    assert(Take.Turn==0.f);
    assert(!Take.Seated(Stop::End) && !Take.Seated(Stop::Shop));
}
}

int main()
{
    for (int Hz:{30,60,120})
    {
        int Count=0,Garage=0,Proofs=0;
        Counts Ends{},Copies{};
        for (auto Lead:{Hero::Tsarev,Hero::Utyug})
        {
            Lift(Hz,Lead);
            for (auto Driver:{Hero::Tsarev,Hero::Utyug})
            for (bool Film:{false,true}) for (bool Together:{false,true})
            for (bool Caught:{false,true}) for (bool Negative:{false,true})
            {
                if (Negative && !(Film && Together && Caught)) continue;
                Campaign C;
                C.Lead=Lead;
                C.Place=Stop::Square;
                C.StationDriver=Driver;
                C.Caught=Caught;
                C.Film=Film;
                C.Together=Together;
                C.Negative=Negative;
                for (auto JobState:{Job::Missed,Job::Broken,Job::Kept})
                for (bool Skip:{false,true}) for (int Extra:{0,1,2})
                {
                    C.Mix=C.Keys=JobState;
                    C.Compared=Film && JobState==Job::Kept;
                    Play(C,Hz,Skip,Extra,Ends);
                    ++Count;
                    Garage+=int(!Extra && C.Clue());
                }
                // The parts route can carry a proof, with or without a
                // station photo. Test each single broken job independently.
                if (!Film)
                {
                    C.Receipt=true;
                    for (bool Mix:{false,true}) for (bool Skip:{false,true}) for (int Extra:{0,1,2})
                    {
                        C.Mix=Mix ? Job::Broken:Job::Missed;
                        C.Keys=Mix ? Job::Missed:Job::Broken;
                        Play(C,Hz,Skip,Extra,Copies);
                        ++Proofs;
                    }
                }
                Confrontation Q;
                C.Mode=Phase::Choice;
                assert(Q.Tick(C,.1,true,false,0));
                C.Interrupt();
                assert(!Q.Tick(C,.1,false,false,0) && !Q.Open());
            }
        }
        assert(Count==648 && Garage==24 && (Ends==Counts{0,1072,96,96,32}));
        assert(Proofs==192 && (Copies==Counts{0,288,48,48,0}));
        std::printf("%d Hz: %d receipt confrontations, endings=%d/%d/%d/%d\n",
                    Hz,Proofs,Copies[1],Copies[2],Copies[3],Copies[4]);
        std::printf("%d Hz: %d confrontations, %d garage returns, 2 choices and 2 obsolete keys each, endings=%d/%d/%d/%d\n",
                    Hz,Count,Garage,Ends[1],Ends[2],Ends[3],Ends[4]);
    }
}
