// №72. Сравнение с читкой и проверка веток у воды до каждой развязки.
#include "PosadkaCargoRun.h"
#include "FlightCheck.h"

namespace
{
using namespace PosadkaCargo;
using namespace FlightCheck;
using P=Phase;

void Compare(const Reading& B,int Hz,double Start)
{
    Take V;
    V.Begin(B,{true,2,3,true,0});
    assert(V.Now==P::Standby);
    V.Advance(1./Hz,0,true);
    assert(V.Now==P::Call && V.Start()==Start);
    for (int I=1;V.Now==P::Call;++I)
    {
        const bool On=I>=Start*Hz-1.e-6;
        const bool Last=I>=1.45*Hz-1.e-6;
        auto Copy=V;
        Copy.Advance(1./Hz,0,true);
        assert(Copy.Pick==int(On) && (Copy.Now==P::After)==On);
        assert(Copy.CarryClick==(On && !V.Window()));
        for (int N:{-1,0,1,2,3})
        {
            auto Clash=V;
            Clash.Advance(1./Hz,N,true,!N);
            assert(Clash.Pick==(Last ? 2:0));
        }
        V.Advance(1./Hz,0,false);
        assert(V.Window()==(On && !Last) && V.Pick==(Last ? 2:0));
    }
}

struct Report
{
    Totals Flow;
    int Legacy=0,Given=0,Pier=0,Recover=0,Duets=0;
    bool operator==(const Report&) const=default;
};
Report Check(int Hz)
{
    Report All;
    auto& C=All.Flow;
    for (int Fund:{1,2,3}) for (int Warn:{1,2}) for (int Town:{1,2})
    for (int Tape:{1,2}) for (bool Stub:{false,true}) for (bool Tuned:{false,true})
    for (bool Discord:{false,true}) for (bool Hurt:{false,true})
    {
        Reading B;
        while (B.Page<72)
        {
            const int N=B.Page;
            int Key=N==59 ? Fund:N==69 ? Warn:N==70 ? Town:N==71 ? Tape:1;
            if (N==26 && Hurt) Key=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Key=2;
            assert(B.Record(Key,true));
        }
        B.FlightStub=Stub;B.RadioMark=Tuned;B.ShowNotice=Warn;
        B=Reload(B);
        ++C.Books;
        const double Start=Stub ? .35:Tuned ? .5:.65;
        Compare(B,Hz,Start);
        for (const auto& Run:Beat(B,Hz,Start,C.Early72))
        for (int Strap:{0,1,2})
        {
            auto Hub=Run;
            Hub.TowStrap=Strap;
            auto Copy=Reload(Hub);
            const auto State=Hub.Encode();
            const auto At=State.size()-2;
            const int Pick=Hub.Choice[72];
            assert(State[At]==(Strap==1 ? 'r'-1:Strap==2 ? 't'-1:'0')+Pick);
            assert(Copy.Undo() && Copy.Encode()==B.Encode() && !Copy.TowStrap);
            for (char Bad:{'q','v','3'})
            {
                auto Broken=State;
                Broken[At]=Bad;
                assert(!Copy.Decode(Broken) && Copy.Encode()==B.Encode());
            }
            if (!Strap) ++All.Legacy;
            else if (Strap==1) ++All.Given;
            else ++All.Pier;
            for (int Exit=1;Exit<=Hub.OptionsNow().Count();++Exit)
            {
                auto Plane=Hub;
                assert(Plane.Record(Exit,true));
                for (auto Shore:Beat(Plane,Hz,Exit==2 ? .45:.65,C.Early74))
                {
                    const bool Rope=Strap==2 || (Strap==1 && Pick==1);
                    assert(Shore.OptionsNow().Count()==1+Rope);
                    auto Charity=Shore;
                    assert(Charity.Record(2,true)==Rope);
                    if (Rope)
                    {
                        ++All.Recover;
                        auto Broken=Charity.Encode();
                        Broken[At]='s';
                        auto Back=Reload(Charity);
                        assert(!Back.Decode(Broken) && Back.Undo() && Back.Encode()==Shore.Encode());
                        Finish(Charity,Discord,C);
                    }
                    else assert(Charity.Encode()==Shore.Encode());
                    Finish(Shore,Discord,C);
                    auto Music=Shore;
                    assert(Music.Record(1+Rope,true));
                    const bool Duet=Tape==2 && Pick==1;
                    assert(Music.Record(3,true)==Duet);
                    if (Duet) {assert(Reload(Music).Extra(76));++All.Duets;}
                }
            }
        }
    }
    assert(All.Recover*3==C.Trials && All.Duets*6==C.Trials);
    for (unsigned N:C.Result) assert(N);
    return All;
}
}
int main()
{
    std::puts("hz,books,legacy,given,pier,hit72_at_500ms,rope75,duets76,trials,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Report First;
    for (int Hz:{30,60,120})
    {
        const auto R=Check(Hz);
        if (Hz==30) First=R;
        assert(First==R);
        const auto& C=R.Flow;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,R.Legacy,R.Given,R.Pier,C.Early72,R.Recover,R.Duets,C.Trials,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
