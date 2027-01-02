// №69. Развязки, оплата зала и окно оклика в №72 после повторной загрузки.
#include "PosadkaAirliftRun.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaAirlift;
using PosadkaChapters::Rehearsal;
using std::string_view;

Reading Reload(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S) && R.Encode()==S && R.FlightStub==B.FlightStub);
    return R;
}
struct Totals
{
    int Books=0,Trials=0,Fee=0,Early=0,Late=0,Finals=0;
    std::array<unsigned,10> Result{};
    bool operator==(const Totals&) const=default;
};

void Call(const Reading& B,int Hz,Totals& C)
{
    assert(B.Page==72 && B.BeatTest());
    const double Dt=1./Hz;
    Rehearsal Player;
    Player.Open=true;Player.Book=Reload(B);
    const auto Next=[&](Rehearsal& R,bool Hit)
    {
        return R.Step(Dt,true,false,false,false,Hit,0,true,true);
    };
    assert(!Player.Step(Dt,true,false,false,true,false,0,true,true));
    assert(Player.Running() && !Player.Window());
    for (int Tick=1;Player.Running();++Tick)
    {
        const bool Last=Player.Window();
        auto Press=Player;
        const bool Hit=double(Tick-1)/Hz>=(B.FlightStub ? .35:.65)-1.e-6;
        const bool Timeout=double(Tick)/Hz>=1.45-1.e-6;
        assert(Tick<=2*Hz && Next(Press,true)==Hit);
        if (Hit) assert(Press.Book.Page==73 && Press.Book.First(72));
        if (Tick-1==Hz/2)
        {
            assert(Hit==B.FlightStub);
            if (Hit) ++C.Early; else ++C.Late;
        }
        assert(Next(Player,false)==Timeout);
        if (Timeout) assert(Last && Player.Book.Page==73 && !Player.Book.First(72));
    }
    assert(Player.Book.Undo() && Player.Book.Encode()==B.Encode());
}

void Finish(Reading B,bool Discord,Totals& C)
{
    while (B.Page<92)
    {
        const bool Dispute=B.Page==76 || B.Page==90 || B.Page==91;
        assert(B.Record(Discord && Dispute ? 2:1,true));
    }
    for (int Deal:{1,2})
    {
        Reading Route=B;
        assert(Route.Record(Deal,true));
        for (int I=1;I<=Route.OptionsNow().Count();++I)
        {
            auto Final=Route;
            assert(Final.Record(I,true) && Final.Finished());
            auto End=Reload(Final).Result();
            assert(End && int(End->Id)>=1 && int(End->Id)<=10);
            ++C.Result[int(End->Id)-1];
            ++C.Finals;
        }
    }
}

void Window(const Reading& B,int Hz)
{
    Take V;V.Begin(B,{true,true,true});
    assert(V.Now==Phase::Sweep && V.Code==B.Choice[67]);
    const double Dt=1./Hz;
    for (int Tick=1;Tick<=3*Hz;++Tick)
    {
        Take Press=V;
        Press.Advance(Dt,0,true);
        const bool Hit=double(Tick-1)/Hz>=V.Code-.70-1.e-6 && double(Tick-1)/Hz<=V.Code-.30+1.e-6;
        assert(Hit==V.Window());
        assert(Press.Now==(Hit ? Phase::Proof:Phase::Miss) && Press.Copy==Hit);
        assert(Press.Printed==Hit && Press.Missed!=Hit);
        V.Advance(Dt,0,false);
    }
    assert(V.Missed && V.Now==Phase::Miss && V.Audible());
    for (int I=0;I<12*Hz/5;++I) V.Advance(Dt,3,false);
    assert(!V.Audible() && V.Now==Phase::Miss);
    V.Advance(Dt,3,false);
    assert(V.Auto && !V.Copy);
    for (int I=1;I<=V.Code*Hz-Hz/2;++I)
    {
        V.Advance(Dt,0,false);
        assert(V.Copy==(I==V.Code*Hz-Hz/2));
    }
    assert(V.Assist && V.Printed && V.Missed && V.Progress().Valid(B));
}

Totals Check(int Hz)
{
    Totals C;
    for (int Sound:{1,3}) for (int Told:{1,2}) for (int Meet:{1,2,3})
    for (int Fund:{1,2,3}) for (bool Discord:{false,true}) for (bool Hurt:{false,true})
    {
        Reading Base;
        while (Base.Page<68)
        {
            const int N=Base.Page;
            int Pick=N==12 ? Sound:N==59 ? Fund:N==66 ? Told:N==67 ? Meet:N==45 && Meet==3 ? 3:1;
            if (N==26 && Hurt) Pick=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Pick=2;
            assert(Base.Record(Pick,true));
            if (N==41 && Meet==3) Base.JointCall=true;
        }
        for (int Previous=1;Previous<=Base.OptionsNow().Count();++Previous)
        {
            auto B=Base;
            assert(B.Record(Previous,true));
            B=Reload(B);
            ++C.Books;
            Window(B,Hz);
            Take V;V.Begin(B,{});
            assert(V.Memory==(Previous!=3 ? Previous-1:Sound==3 ? 2:3));
            const int Before=B.History().GarageDollars;
            for (int Warn:{1,2}) for (bool Copy:{false,true})
            {
                Reading After=B;
                assert(After.Record(Warn,true));
                const auto Old=After.Encode();
                After.FlightStub=Copy;
                After=Reload(After);
                assert(After.Page==70 && After.First(69)==(Warn==1) && After.Encode().size()==Old.size());
                assert((After.Encode()==Old)==!Copy);
                auto Corrupt=After.Encode();
                Corrupt[Corrupt.size()-2]='l';
                Reading Probe=After;
                assert(!Probe.Decode(Corrupt) && Probe.Encode()==After.Encode());
                assert(Probe.Decode(Old) && !Probe.FlightStub);
                assert(After.Undo() && !After.FlightStub && After.Encode()==B.Encode());
                assert(After.Record(Warn,true));
                After.FlightStub=Copy;
                for (int Move:{1,2})
                {
                    auto R=Reload(After);
                    assert(R.Record(Move,true));
                    R=Reload(R);
                    const auto Fee=Before-R.History().GarageDollars;
                    assert(Fee==(Fund==1 && Warn==2 && Move==1 ? 50'000:0));
                    if (Fee) ++C.Fee;
                    assert(R.Record(1,true));
                    Call(R,Hz,C);
                    Finish(R,Discord,C);
                    ++C.Trials;
                }
            }
        }
    }
    for (unsigned N:C.Result) assert(N);
    assert(C.Early==C.Late && C.Fee && C.Trials==C.Early+C.Late);
    return C;
}
}
int main()
{
    std::puts("hz,books,trials,fee_paid,hit_at_500ms,early_at_500ms,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Totals First;
    for (int Hz:{30,60,120})
    {
        const auto C=Check(Hz);
        if (Hz==30) First=C;
        assert(First==C);
        std::printf("%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,C.Trials,C.Fee,C.Early,C.Late,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
