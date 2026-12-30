// Все сигналы №32 на валидных журналах. Решения при закрытой калитке,
// неявные выходы, повтор №32 и перенос благодарности Данка через главу.
#include "DelightsReview.h"
#include "PosadkaFamiliar.h"
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaFamiliar;
int Longest=0,Loads=0,Branches=0,Endings=0,Denied=0;

void Check(const Reading& B)
{
    const auto S=B.Encode();
    Longest=std::max(Longest,int(S.size()));
    Reading C;
    assert(S.size()<=128 && C.Decode(S) && C.Encode()==S && C.Page==B.Page &&
        C.Relay32==B.Relay32 && C.Choice==B.Choice);
    ++Loads;
}

void Reject(Reading B,const std::string& S)
{
    const auto Before=B.Encode();
    assert(!B.Decode(S) && B.Encode()==Before);
    ++Denied;
}

int Ends(Reading B)
{
    int Mask=0;
    for (int Route:{0,1,2,3})
    {
        auto R=B;
        while (R.Page<92)
        {
            const int N=R.Page;
            const bool Clash=Route==3 && (N==45 || N==49 || N==66 || N==76 || N==90 || N==91);
            assert(R.Record(N==59 ? (Route==1 ? 2:3):(Clash || (Route==2 && N==44)) ? 2:1,true));
        }
        for (int Site:{1,2})
        {
            auto S=R;
            assert(S.Record(Site,true));
            for (int I=1;I<=S.OptionsNow().Count();++I)
            {
                auto F=S;
                assert(F.Record(I,true) && F.Result());
                Mask|=1<<(int(F.Result()->Id)-1);
                Check(F);
                ++Endings;
            }
        }
    }
    return Mask;
}

void Windows()
{
    for (int Hz:{30,60,120}) for (int Offset=0;Offset<2;++Offset)
    for (auto Part:{Phase::Listen,Phase::Answer})
    {
        const int Center=Part==Phase::Answer ? 1004:3200+Offset*165;
        for (int Frame=0;Frame<=4*Hz;++Frame)
        {
            Call V;V.Late=8*Offset;V.Cut(Part);
            for (int I=0;I<Frame;++I) V.Tick(1.f/Hz,false);
            const bool Inside=Frame*1000>=(Center-220)*Hz && Frame*1000<(Center+220)*Hz;
            assert(V.Lit()==Inside);
            if (V.Now!=Phase::Miss) V.Tick(1.f/Hz,true);
            assert(V.Now==(!Inside ? Phase::Miss:Part==Phase::Answer ? Phase::Decide:Phase::Pass));
        }
    }
}
}

int main()
{
    Windows();
    int Exits=0,Unlocked=0,All=0,Helped=0;
    std::puts("west,horns,lera,fair,key,relay,choice,exit,options33,loans35,finals");
    for (int West:{0,12,15}) for (int Horn:{0,1}) for (int Lera:{0,1})
    for (int Route:{1,2,3}) for (int Key:{0,1}) for (int Relay:{0,1})
    {
        if (Key && Route==2) continue;
        auto B=DelightsReview::History(3);
        if (!Horn) {B.Choice[25]=1;B.Choice[28]=1;}
        B.WestPass=West;
        if (West==15) B.Choice[12]=2;
        assert(B.Record(3,true));B.DelightsPass=bool(Lera);
        assert(B.Record(Route,true));B.FairKey=bool(Key);
        Check(B);
        Reject(B,"R/"+B.Encode());
        const bool Studio=Key || (West==12 && Route!=2);
        const int Count=1+Horn+(Studio && Lera);
        assert(B.OptionsNow().Count()==Count);
        Call V;V.Relay=bool(Relay);
        for (int I=1;I<=Count;++I)
        {
            const auto H=V.Preview(B,I);
            Check(H);
            assert(H.Relay32==bool(Relay) && H.Page==33);
            Reject(H,"R/R/"+(Relay ? H.Encode().substr(2):H.Encode()));
            const bool Bus=Horn && I==2 && Route!=2;
            const bool Side=Lera && (!Studio || I==2+Horn) && !Bus;
            const Exit Wanted=Bus ? Exit::Bus:Side ? Exit::Laundry:Key ? Exit::Wheels:
                Studio ? Exit::Kitchen:Relay ? Exit::Ramp:Horn && I==2 ? Exit::Locked:Exit::Front;
            assert(Way(H)==Wanted);
            Exits|=1<<int(Wanted);
            const bool Escape=Bus || Side || Studio || Relay;
            assert(H.OptionsNow().Count()==2+Escape);
            if (Escape)
            {
                const char* Sign=Bus ? "автобус":Side ? "прачечную":Key ? "колёс":Studio ? "сиреной":"пандусу";
                assert(std::string_view(H.OptionsNow().C).find(Sign)!=std::string_view::npos);
            }
            int Loans=0,Mask=0;
            for (int Rescue=1;Rescue<=2+Escape;++Rescue)
            {
                auto D=H;
                assert(D.Record(Rescue,true) && D.Record(1,true));
                const bool Loan=Relay && Rescue==3;
                assert(D.OptionsNow().Count()==2+Loan);
                for (int Part=1;Part<=2+Loan;++Part)
                {
                    auto A=D;
                    assert(A.Record(Part,true));
                    Check(A);
                    const int Seen=Ends(A);
                    if (Part==3)
                    {
                        ++Loans;++Unlocked;Helped|=Seen;
                        assert(std::string_view(A.Recall()).find("Данка")!=std::string_view::npos);
                        Reject(A,A.Encode().substr(2));
                    }
                    ++Branches;
                    Mask|=Seen;
                    while (A.Page>32) assert(A.Undo());
                    assert(A.Encode()==B.Encode() && !A.Relay32);
                }
            }
            All|=Mask;
            std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",West,Horn,Lera,Route,Key,Relay,I,
                int(Wanted),2+Escape,Loans,Mask);
        }
    }
    std::fprintf(stderr,"FamiliarPaths: %d continuations, %d loans, %d endings, masks %x %x %x, %d loads, %d rejected, max %d bytes\n",
        Branches,Unlocked,Endings,Exits,All,Helped,Loads,Denied,Longest);
    assert(Exits==127 && All==1023 && Helped==1023 && Longest<=128 && Unlocked);
}
