// №80–84. Сверяем одиночное E с уже показанным кадром, включая стук у боксов.
#include "PosadkaReelRun.h"
#include "PosadkaLineRun.h"
#include "PosadkaGiftRun.h"
#include "PosadkaWharfRun.h"
#include "PosadkaPriceRun.h"
#include <cassert>
#include <cstdio>

namespace
{
struct Scan
{
    int Frames=0,Shown=0,Early=0,Late=0,Mixed=0,Accepted=0;
    void Check(bool Lit,bool Hit)
    {
        ++Frames;Shown+=Lit;
        Early+=!Lit && Hit;Late+=Lit && !Hit;
    }
    template<class Take,class Result>
    void Play(Take V,int Hz,Result Hit)
    {
        const auto Phase=V.Now;
        for (int I=0;V.Now==Phase;++I)
        {
            assert(I<6*Hz && !Hit(V));
            auto Press=V;
            Press.Advance(1.f/Hz,0,true);
            Check(V.Window(),Hit(Press));
            for (int N:{-1,0,1,2,3})
            {
                auto Pair=V;
                Pair.Advance(1.f/Hz,N,true,N==0);
                ++Mixed;Accepted+=Hit(Pair);
            }
            V.Advance(1.f/Hz,0,false);
        }
    }
    void Garage(bool Father,int Hz)
    {
        PosadkaLine::Reading B;
        while (B.Page<81)
        {
            const int N=B.Page;
            assert(B.Record(!Father && (N==45 || N==52) ? 3:N==53 ? 2:1,true));
            if (N==41 && !Father) B.JointCall=true;
            if (N==76 && Father) B.KeyEcho=true;
        }
        assert(B.FatherRow()==Father && B.OptionsNow().Count()==3);
        const auto Step=[&](auto& V,bool E)
        {
            const double Dt=1.f/Hz;
            V.Advance(Dt,Dt);
            // Та же проверка собирается на версии до переноса таймера к сигналу.
            if constexpr (requires { V.Signal(B,E,Dt); }) return V.Signal(B,E,Dt);
            else return V.Signal(B,E);
        };
        PosadkaLine::Run V;
        assert(!Step(V,true) && V.Tap==0.);
        for (int I=0;V.Tap>=0.;++I)
        {
            assert(I<2*Hz);
            auto Press=V;
            Check(V.Window(B),Step(Press,true));
            assert(!Step(V,false));
        }
        assert(V.Retry>0.);
    }
    bool Report(int Page,int Hz,const char* Kind) const
    {
        std::printf("%d,%d,%s,%d,%d,%d,%d,%d,%d\n",Page,Hz,Kind,Frames,Shown,Early,Late,Mixed,Accepted);
        return Frames>Shown && Shown && !Early && !Late && !Accepted;
    }
};
}

int main()
{
    std::puts("chapter,hz,mode,frames,shown,early,late,mixed,mixed_hits");
    bool Good=true;
    for (int Hz:{30,60,120})
    {
        Scan Disk,Photo,Gate,Father,Cafe,Port,Call;
        PosadkaReel::Take R;
        R.Cut(PosadkaReel::Phase::Search);
        Disk.Play(R,Hz,[](const auto& V){return V.Caught;});
        R.Cut(PosadkaReel::Phase::Flash);
        Photo.Play(R,Hz,[](const auto& V){return V.Shot;});
        Gate.Garage(false,Hz);Father.Garage(true,Hz);
        const auto Hit=[](const auto& V){return V.Matched;};
        PosadkaGift::Take G;G.Cut(PosadkaGift::Phase::Listen);
        Cafe.Play(G,Hz,Hit);
        PosadkaWharf::Take W;W.Cut(PosadkaWharf::Phase::Listen);W.Passed=true;W.PassAt=0.;
        Port.Play(W,Hz,Hit);
        PosadkaPrice::Take P;P.Cut(PosadkaPrice::Phase::Listen);
        Call.Play(P,Hz,Hit);
        Good&=Disk.Report(80,Hz,"seat");
        Good&=Photo.Report(80,Hz,"photo");
        Good&=Gate.Report(81,Hz,"gate");
        Good&=Father.Report(81,Hz,"father");
        Good&=Cafe.Report(82,Hz,"cafe");
        Good&=Port.Report(83,Hz,"port");
        Good&=Call.Report(84,Hz,"call");
    }
    return Good ? 0:1;
}
