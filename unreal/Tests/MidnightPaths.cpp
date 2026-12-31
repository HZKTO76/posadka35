// №70. От кассы до перрона. Проверяем журнал, оба окна и последствия после перезапуска.
#include "PosadkaMidnightRun.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaMidnight;
using PosadkaChapters::Rehearsal;

Reading Reload(const Reading& B)
{
    Reading R;
    const auto S=B.Encode();
    assert(S.size()<=128 && R.Decode(S) && R.Encode()==S && R.Choice==B.Choice);
    assert(B.ShowNotice==R.ShowNotice && B.FlightStub==R.FlightStub);
    return R;
}
struct Totals
{
    int Books=0,Shows=0,Fees=0,Early72=0,Calls=0,Early74=0,Trials=0,Finals=0;
    std::array<unsigned,10> Result{};
    bool operator==(const Totals&) const=default;
};

// Пробуем нажать на каждом кадре, включая последний показанный. Одновременно
// доводим второй прогон до тайм-аута. Оба исхода идут дальше по сценарию.
std::array<Reading,2> Beat(const Reading& B,int Hz,double Start,int& Early)
{
    assert(B.BeatTest());
    const double Dt=1./Hz;
    Rehearsal R;
    R.Open=true;
    R.Book=Reload(B);
    const auto Next=[&](Rehearsal& P,bool Hit)
    {
        return P.Step(Dt,true,false,false,false,Hit,0,true,true);
    };
    assert(!R.Step(Dt,true,false,false,true,false,0,true,true));
    assert(R.Running() && !R.Window());
    Reading Success;
    for (int Frame=1;R.Running();++Frame)
    {
        const bool Hit=double(Frame)/Hz>=Start-1.e-6;
        const bool Last=double(Frame)/Hz>=1.45-1.e-6;
        auto Press=R;
        assert(Frame<=2*Hz && Next(Press,true)==Hit);
        if (Hit)
        {
            assert(Press.Book.Page==B.Page+1 && Press.Book.First(B.Page));
            Success=Press.Book;
        }
        if (Frame==Hz/2 && Hit) ++Early;
        assert(Next(R,false)==Last);
        assert(R.Window()==(Hit && !Last));
        if (Frame==Hz)
        {
            auto Cancel=R;
            assert(!Cancel.Step(Dt,true,false,true,false,false,0,true,true));
            assert(!Cancel.Running() && Cancel.Book.Encode()==B.Encode());
            assert(!Cancel.Step(Dt,true,true,false,false,false,0,true,true));
            assert(!Cancel.Open && Cancel.Book.Encode()==B.Encode());
        }
    }
    assert(R.Book.Page==B.Page+1 && R.Book.Choice[B.Page]==2);
    auto Timeout=Reload(R.Book);
    assert(R.Book.Undo() && R.Book.Encode()==B.Encode());
    return {Reload(Success),Timeout};
}

void Finish(Reading B,bool Discord,Totals& C)
{
    assert(B.Page==75);
    while (B.Page<92)
    {
        const bool Dispute=B.Page==76 || B.Page==90 || B.Page==91;
        assert(B.Record(Discord && Dispute ? 2:1,true));
    }
    for (int Deal:{1,2})
    {
        auto Route=B;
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
    ++C.Trials;
}

// В старом слоте №70 хранится только место показа. Передача голосового
// возможна вместо игры в ритм. Помощь Утюга возможна только после промаха.
Reading Show(const Reading& B,int Hz,int Move,int Method)
{
    Reading R=B;
    assert(R.Record(Move,true));
    const auto Old=R.Encode();
    assert(Old[Old.size()-2]=='0'+Move);
    if (Method)
    {
        Take V;
        V.Begin(B,{3,2,Move,true,false,0});
        assert(V.Now==Phase::Count && V.Stub==B.FlightStub && V.Warned==B.First(69));
        const double Dt=1./Hz;
        if (Method==1)
        {
            for (int I=1;I<=3*Hz/2;++I) V.Advance(Dt,0,I==3*Hz/2);
        }
        if (Method==2)
        {
            V.Advance(Dt,0,true);
            assert(V.Now==Phase::Miss && V.Missed);
            for (int I=0;!V.CanRetry();++I) {assert(I<10*Hz);V.Advance(Dt,0,false);}
            V.Advance(Dt,3,false);
            for (int I=1;I<=3*Hz/2;++I) V.Advance(Dt,0,false);
        }
        if (Method==3) V.Advance(Dt,0,false,true);
        assert(V.Sent==Method && V.Now==Phase::Broadcast && V.Progress().Valid(B));
        Take Restore;
        Restore.Begin(Reload(B),V.Progress());
        assert(Restore.Now==Phase::Broadcast && Restore.Sent==Method);
        for (int I=0;!Restore.Ready();++I) {assert(I<60*Hz);Restore.Advance(Dt,0,false);}
        R.ShowNotice=Restore.Sent==3 ? 2:1;
        Restore.Advance(Dt,0,false,true);
        assert(Restore.Now==Phase::Choose && !Restore.Sent && !Restore.Pick && !Restore.Missed);
    }
    R=Reload(R);
    const auto Saved=R.Encode();
    assert(Saved.size()==Old.size() && (Saved==Old)==!Method);
    auto Probe=R;
    for (char Bad:{'3','k','p'})
    {
        auto Broken=Saved;
        Broken[Broken.size()-2]=Bad;
        assert(!Probe.Decode(Broken) && Probe.Encode()==Saved);
    }
    assert(Probe.Decode(Old) && !Probe.ShowNotice && Probe.FlightStub==B.FlightStub);
    assert(R.Undo() && !R.ShowNotice && R.Encode()==B.Encode());
    assert(R.Undo() && !R.FlightStub && R.Page==69);
    assert(R.Decode(Saved));
    return R;
}

Totals Check(int Hz)
{
    Totals C;
    for (int Fund:{1,2,3}) for (int Told:{1,2}) for (bool Discord:{false,true})
    for (bool Hurt:{false,true}) for (int Warn:{1,2}) for (bool Stub:{false,true})
    {
        Reading B;
        while (B.Page<69)
        {
            const int N=B.Page;
            int Pick=N==59 ? Fund:N==66 ? Told:1;
            if (N==26 && Hurt) Pick=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Pick=2;
            assert(B.Record(Pick,true));
        }
        const int Cash=B.History().GarageDollars;
        assert(B.Record(Warn,true));
        B.FlightStub=Stub;
        B=Reload(B);
        ++C.Books;
        for (int Move:{1,2}) for (int Method:{0,1,2,3})
        {
            const auto After=Show(B,Hz,Move,Method);
            ++C.Shows;
            const int Fee=Cash-After.History().GarageDollars;
            assert(Fee==(Fund==1 && Warn==2 && Move==1 ? 50'000:0));
            if (Fee) ++C.Fees;
            for (int Radio:{1,2})
            {
                auto Run=After;
                assert(Run.Record(Radio,true) && Run.Page==72);
                for (const auto& Hub:Beat(Run,Hz,Stub ? .35:.65,C.Early72))
                {
                    const bool CanCall=Move==2 && Method!=0;
                    assert(Hub.OptionsNow().Count()==(CanCall ? 2:1));
                    auto Bad=Hub;
                    assert(!Bad.Record(CanCall ? 3:2,true));
                    if (CanCall) ++C.Calls;
                    for (int Pick=1;Pick<=Hub.OptionsNow().Count();++Pick)
                    {
                        Rehearsal Player;
                        Player.Open=true;
                        Player.Book=Reload(Hub);
                        assert(Player.Step(1./Hz,true,false,false,!CanCall,false,CanCall ? Pick:0,true,true));
                        auto R=Reload(Player.Book);
                        assert(R.Page==74 && R.Choice[73]==Pick);
                        if (Pick==2)
                        {
                            auto Broken=R.Encode();
                            Broken[Broken.size()-5]='2'; // Лишить звонка основания в №70.
                            assert(!R.Decode(Broken) && R.Encode()==Player.Book.Encode());
                        }
                        for (const auto& Outcome:Beat(R,Hz,Pick==2 ? .45:.65,C.Early74))
                            Finish(Outcome,Discord,C);
                        assert(R.Undo() && R.Encode()==Hub.Encode());
                    }
                }
            }
        }
    }
    for (unsigned N:C.Result) assert(N);
    assert(C.Fees*12==C.Shows && C.Early72==C.Shows);
    assert(C.Early74==C.Calls && C.Calls*2==3*C.Shows);
    assert(C.Trials==2*(4*C.Shows+C.Calls));
    return C;
}
}
int main()
{
    std::puts("hz,books,shows,fee_paid,hit72_at_500ms,offers73,hit74_at_500ms,trials,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Totals First;
    for (int Hz:{30,60,120})
    {
        const auto C=Check(Hz);
        if (Hz==30) First=C;
        assert(First==C);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,C.Shows,C.Fees,C.Early72,C.Calls,C.Early74,C.Trials,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
