// №71. Двойной стук и пробный дубль, журнал и проверка каждого кадра сигнала.
#include "PosadkaRelayRun.h"
#include "FlightCheck.h"

namespace
{
using namespace PosadkaRelay;
using namespace FlightCheck;
using P=Phase;

int Sweep(const Reading& B,int Hz)
{
    Take V;
    V.Begin(B,{true});
    const double Dt=1./Hz;
    assert(V.Now==P::Dial && V.Code==1+!B.First(66)+!B.First(70));
    int Wins=0;
    for (int Band=1;Band<=3;++Band)
    {
        auto Listen=V;
        Listen.Advance(Dt,Band,false);
        assert(Listen.Now==P::Listen && Listen.Band==Band);
        for (int Frame=1;Frame<=3*Hz;++Frame)
        {
            auto Hit=Listen;
            Hit.Advance(Dt,0,true);
            const bool Good=Band==V.Code && Frame-1>=8*Hz/5 && Frame-1<=2*Hz;
            assert(Good==Listen.Window());
            assert((Hit.Now==P::Find)==Good && Hit.Locked==Good);
            assert(Hit.Missed!=Good && !Hit.Assisted && Hit.Progress().Valid(B));
            if (Good) ++Wins;
            auto Clash=Listen;
            Clash.Advance(Dt,0,true,true);
            assert(!Clash.Locked);
            Listen.Advance(Dt,0,false);
            assert(Listen.Window()==(Band==V.Code && Frame>=8*Hz/5 && Frame<=2*Hz));
        }
        assert(Listen.Now==P::Miss && Listen.Missed && !Listen.CanRetry());
        for (int I=0;I<12*Hz/5;++I)
        {
            assert(Listen.Audible());
            Listen.Advance(Dt,0,false,true);
        }
        assert(Listen.CanRetry() && !Listen.Audible());
        Listen.Advance(Dt,0,false,true);
        assert(Listen.Auto && Listen.LastBand==Band && Listen.Band==V.Code);
        for (int I=0;I<9*Hz/5;++I) Listen.Advance(Dt,0,true);
        assert(Listen.Now==P::Find && Listen.Locked && Listen.Assisted);
    }
    return Wins;
}

struct Report
{
    Totals Flow{};
    int Mix=0,Legacy=0,Direct=0,Help=0;
    bool operator==(const Report&) const=default;
};

Report Check(int Hz)
{
    Report Reported;
    auto& C=Reported.Flow;
    for (int Fund:{1,2,3}) for (int Warn:{1,2})
    for (int Told:{1,2}) for (int Town:{1,2}) for (int Notice:{0,1,2})
    for (bool Stub:{true,false}) for (bool Discord:{true,false}) for (bool Hurt:{true,false})
    {
        Reading B;
        while (B.Page<71)
        {
            const int N=B.Page;
            int Pick=N==59 ? Fund:N==66 ? Told:N==69 ? Warn:N==70 ? Town:1;
            if (N==26 && Hurt) Pick=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Pick=2;
            assert(B.Record(Pick,true));
        }
        B.ShowNotice=Notice;B.FlightStub=Stub;
        B=Reload(B);
        assert(Sweep(B,Hz)==2*Hz/5+1);
        ++C.Books;
        for (int Pick:{1,2}) for (int Method:{0,1,2})
        {
            Reading Run=B;
            assert(Run.Record(Pick,true));
            if (Method==0) ++Reported.Legacy;
            if (Method==1) {Run.RadioMark=true;++Reported.Direct;}
            if (Method==2) ++Reported.Help;
            const auto State=Run.Encode();
            assert(State[State.size()-2]==(Method==1 ? 'p'-1:'0')+Pick);
            auto Copy=Reload(Run);
            assert(Copy.Undo() && Copy.Encode()==B.Encode() && !Copy.RadioMark);
            for (char Broken:{'o','r','3'})
            {
                auto Invalid=State;
                Invalid[Invalid.size()-2]=Broken;
                assert(!Copy.Decode(Invalid) && Copy.Encode()==B.Encode());
            }
            const double Start=Stub ? .35:Method==1 ? .5:.65;
            for (auto Hub:Beat(Run,Hz,Start,C.Early72))
            {
                const bool CanCall=Town==2 && Notice;
                assert(Hub.OptionsNow().Count()==1+CanCall);
                C.Calls+=CanCall;
                for (int Exit=1;Exit<=1+CanCall;++Exit)
                {
                    auto Car=Hub;
                    assert(Car.Record(Exit,true));
                    for (const auto& Shore:Beat(Car,Hz,Exit==2 ? .45:.65,C.Early74))
                    {
                        auto Track=Reload(Shore);
                        assert(Track.Record(1,true) && Track.Page==76);
                        const bool Duet=Pick==2 && Hub.First(72);
                        assert(Track.OptionsNow().Count()==2+Duet);
                        assert(Track.Record(3,true)==Duet);
                        if (Duet)
                        {
                            assert(Reload(Track).Extra(76) && Track.Undo());
                            ++Reported.Mix;
                        }
                        Finish(Shore,Discord,C);
                    }
                }
            }
        }
    }
    assert(Reported.Mix*4==C.Trials && C.Early72==4*C.Books && C.Early74==C.Calls);
    for (unsigned N:C.Result) assert(N);
    return Reported;
}
}
int main()
{
    std::puts("hz,books,old,own,help,hit72_at_500ms,offers73,hit74_at_500ms,trials,mix76,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Report First;
    for (int Hz:{30,60,120})
    {
        const auto R=Check(Hz);
        if (Hz==30) First=R;
        assert(First==R);
        const auto& C=R.Flow;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,R.Legacy,R.Direct,R.Help,C.Early72,C.Calls,C.Early74,C.Trials,R.Mix,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
