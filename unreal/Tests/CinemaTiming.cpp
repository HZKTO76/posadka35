// Every frame is a possible first E press. Compare to the picture that was
// actually on screen before Advance, including the last frame of each window.
#include "PosadkaCinemaRun.h"
#include "PosadkaHeirRun.h"
#include "PosadkaScoreRun.h"
#include "PosadkaMeetRun.h"
#include "PosadkaLeftRun.h"
#include <cstdio>
#include <initializer_list>

namespace {
struct Scan
{
    int Frames=0,Shown=0,Early=0,Late=0;
    template<class Take,class State>
    void Probe(Take V,int Hz,int Count,bool State::*Accepted)
    {
        for (int I=0; I<Count; ++I)
        {
            const bool Lit=V.Window();
            Take Press=V;
            Press.Advance(1./Hz,0,true);
            const bool Hit=Press.*Accepted;
            ++Frames;
            Shown+=Lit;
            Early+=!Lit && Hit;
            Late+=Lit && !Hit;
            V.Advance(1./Hz,0,false);
        }
    }
    bool Report(int Chapter,int Hz) const
    {
        std::printf("%d,%d,%d,%d,%d,%d\n",Chapter,Hz,Frames,Shown,Early,Late);
        return Shown>0 && Shown<Frames && !Early && !Late;
    }
};
}

int main()
{
    std::puts("chapter,hz,frames,shown,early,late");
    bool Good=true;
    for (int Hz:{30,60,120})
    {
        Scan Cinema,Heir,Score,Meet,Left;
        for (bool Friend:{false,true})
        {
            PosadkaCinema::Take V;
            V.Friend=Friend;
            V.Cut(PosadkaCinema::Phase::Play);
            Cinema.Probe(V,Hz,24*Hz/5,&PosadkaCinema::Take::Hit);
        }
        PosadkaHeir::Take H;
        H.Cut(PosadkaHeir::Phase::Play);
        Heir.Probe(H,Hz,24*Hz/5,&PosadkaHeir::Take::Hit);
        PosadkaScore::Take S;
        S.Cut(PosadkaScore::Phase::Sweep);
        Score.Probe(S,Hz,24*Hz/5,&PosadkaScore::Take::Hit);
        for (int Target:{40,45,50,55})
        {
            PosadkaMeet::Take V;
            V.Cut(PosadkaMeet::Phase::Dial);
            for (int I=0; I<Target/5; ++I) V.Advance(1./Hz,1,false);
            Meet.Probe(V,Hz,2*Hz,&PosadkaMeet::Take::Measured);
        }
        PosadkaLeft::Take L;
        L.Cut(PosadkaLeft::Phase::Beat);
        Left.Probe(L,Hz,12*Hz/5,&PosadkaLeft::Take::Sent);
        Good&=Cinema.Report(64,Hz);
        Good&=Heir.Report(65,Hz);
        Good&=Score.Report(66,Hz);
        Good&=Meet.Report(67,Hz);
        Good&=Left.Report(68,Hz);
    }
    return Good ? 0:1;
}
