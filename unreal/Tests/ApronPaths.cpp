// №73. Перебор границ сигнала, исправления указателя и всех решений семьи.
#include "PosadkaApronRun.h"
#include "FlightCheck.h"
#include <limits>

namespace
{
using namespace PosadkaApron;
using namespace FlightCheck;
using P=Phase;

void Cue(int Hz)
{
    Reading B;
    while (B.Page<73) assert(B.Record(1,true));
    Take V;
    V.Begin(B,{true});
    const double Dt=1./Hz;
    V.Advance(0.,0,true);
    V.Advance(std::numeric_limits<double>::infinity(),0,true);
    V.Advance(-Dt,0,true);
    assert(V.Now==P::Standby && !V.T);
    V.Advance(Dt,0,true);
    for (int I=1;I<=12*Hz/5;++I)
    {
        const bool Shown=20*(I-1)>=16*Hz && 20*(I-1)<37*Hz;
        const bool On=20*I>=16*Hz && 20*I<37*Hz;
        const bool End=I==12*Hz/5;
        assert(V.Window()==Shown);
        for (int N:{-1,0,1,2,3})
        {
            auto Copy=V;
            Copy.Advance(Dt,N,true);
            const bool Hit=!N && (On || Shown);
            assert(Copy.Mute==(Hit ? 1:End ? 2:0));
            assert(std::abs(Copy.RunoutSeconds-(Hit ? I*Dt:0.))<1.e-7);
            if (Hit)
            {
                Take Resume;
                Resume.Begin(B,Copy.Progress());
                assert(Resume.Now==P::Cut && !Resume.RunoutSeconds);
            }
            assert((Copy.Now==P::Cut)==(Hit || End));
            auto Clash=V;
            Clash.Advance(Dt,N,true,true);
            assert(Clash.Mute==(End ? 2:0));
        }
        V.Advance(Dt,0,false);
        assert(V.Window()==On);
    }
    assert(V.Mute==2 && V.Now==P::Cut);
    for (int I=0;I<36*Hz/5;++I) V.Advance(Dt,0,false);
    assert(V.Now==P::Guide && V.Mechanic && V.Exit()==1);
    V.Advance(Dt,2,false);
    for (int I=0;I<6*Hz/5;++I) V.Advance(Dt,1,true);
    assert(V.Now==P::Guide && V.Side==2 && !V.Guided);
    V.Advance(Dt,2,false);
    assert(V.Now==P::Guide);
    V.Advance(Dt,1,false);
    assert(V.WasWrong && V.Now==P::Turn);
    for (int I=0;I<6*Hz/5;++I) V.Advance(Dt,0,false);
    assert(V.Now==P::Call && V.Right() && V.Guided && !V.Heard);
}
struct Report
{
    Totals Flow{};
    int Legacy=0,Lost=0,Last=0,Track=0,Private=0;
    bool operator==(const Report&) const=default;
};

Report Check(int Hz)
{
    Cue(Hz);
    Report All;
    auto& C=All.Flow;
    for (int Fund:{1,2,3}) for (bool Discord:{true,false}) for (bool Hurt:{true,false})
    for (int Town:{1,2}) for (int Notice:{0,1,2}) for (int Tape:{1,2})
    for (int Mechanic:{1,2}) for (int Strap:{0,1,2})
    {
        Reading B;
        while (B.Page<73)
        {
            const int N=B.Page;
            int Key=N==59 ? Fund:N==70 ? Town:N==71 ? Tape:N==72 ? Mechanic:1;
            if (N==26 && Hurt) Key=2;
            if (Discord && (N==4 || N==22 || N==24 || N==49)) Key=2;
            assert(B.Record(Key,true));
        }
        B.TowStrap=Strap;B.ShowNotice=Notice;
        B=Reload(B);
        const bool Convoy=Town==2 && Notice!=0;
        assert(B.OptionsNow().Count()==1+Convoy);
        ++C.Books;
        for (int Exit=1;Exit<=1+Convoy;++Exit) for (int Timing:{0,1,2})
        {
            auto Plane=B;
            assert(Plane.Record(Exit,true));
            Plane.LastCall=Timing==1;
            if (Timing==0) ++All.Legacy;
            else if (Timing==1) ++All.Last;
            else ++All.Lost;
            const auto Disk=Plane.Encode();
            const auto Pos=Disk.size()-2;
            assert(Disk[Pos]==(Timing==1 ? 'v'-1:'0')+Exit);
            auto Copy=Reload(Plane);
            assert(Copy.Undo() && Copy.Encode()==B.Encode() && !Copy.LastCall);
            auto Bad=Disk;
            for (char Ch:{'3','u','x','w'})
            {
                if (Ch=='w' && Convoy) continue;
                Bad[Pos]=Ch;
                assert(!Copy.Decode(Bad) && Copy.Encode()==B.Encode());
            }
            if (Exit==2) ++C.Calls;
            for (auto Pier:Beat(Plane,Hz,Exit==2 ? .45:.65,C.Early74))
            for (int Rope=1;Rope<=Pier.OptionsNow().Count();++Rope)
            {
                auto Family=Pier;
                assert(Family.Record(Rope,true));
                const bool Mix=Tape==2 && Mechanic==1;
                assert(Family.OptionsNow().Count()==2+(Mix || Timing==1));
                for (int Choice=1;Choice<=Family.OptionsNow().Count();++Choice)
                {
                    auto Tomorrow=Family;
                    assert(Tomorrow.Record(Choice,true));
                    auto Read=Reload(Tomorrow);
                    if (Choice==3)
                    {
                        if (Mix) ++All.Track;
                        else
                        {
                            ++All.Private;
                            Bad=Read.Encode();
                            Bad[Pos]=char('0'+Exit);
                            assert(!Read.Decode(Bad) && Read.Encode()==Tomorrow.Encode());
                        }
                        assert(std::string_view(Read.Recall()).find(Mix ? "номер":"не гнал")!=std::string_view::npos);
                    }
                    assert(Read.Undo() && Read.Encode()==Family.Encode());
                    Finish(Tomorrow,Discord,C);
                }
            }
        }
    }
    assert(All.Track && All.Private && C.Calls==C.Early74);
    for (unsigned N:C.Result) assert(N);
    return All;
}
}
int main()
{
    std::puts("hz,books,legacy,late,last_call,convoy,early74,track76,private76,trials,finals,end1,end2,end3,end4,end5,end6,end7,alt1,alt2,alt3");
    Report First;
    for (int Hz:{30,60,120})
    {
        const auto R=Check(Hz);
        if (Hz==30) First=R;
        assert(First==R);
        const auto& C=R.Flow;
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",Hz,C.Books,R.Legacy,R.Lost,R.Last,C.Calls,C.Early74,R.Track,R.Private,C.Trials,C.Finals);
        for (unsigned N:C.Result) std::printf(",%u",N);
        std::puts("");
    }
}
