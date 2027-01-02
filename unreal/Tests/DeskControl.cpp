// №91. Проверка длинного кадра, окна стука и повторного звонка после ответа.
#include "DeskReview.h"
#include <cstdio>
#include <limits>

namespace X=PosadkaDesk;
using P=X::Phase;
int main()
{
    std::puts("hz,plan,interrupt,matched,choice,turn_ms,seconds,save_size");
    int Rows=0;
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    for (bool Interrupt:{false,true})
    {
        const auto Path=DeskReview::Path(Plan);
        const auto B=DeskReview::Book(Plan);
        const auto Disk=B.Encode();
        X::Take V;
        V.Begin(B,{});
        const auto Tick=[&](bool E=false,bool Enter=false){V.Advance(1./Hz,0,E,false,Enter);};
        const auto Wait=[&](int Count){while (Count-->0) Tick();};
        const auto Play=[&](){Tick(false,true);};
        const auto Invalid=[&]()
        {
            const auto Prior=V.Progress();
            const double Clock=V.Clock,T=V.T,Turn=V.Turn;
            for (auto D:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
            {
                V.Advance(D,2,false);
                V.Advance(D,0,true);
                assert(Prior==V.Progress() && Clock==V.Clock && T==V.T && Turn==V.Turn);
            }
        };
        const auto FinishKnock=[&]()
        {
            const auto Accepted=V.Progress();
            if (V.PendingPick || V.PendingCopy)
            {
                assert(Accepted.Valid(B) && V.Now==P::Choice);
                assert(Accepted.Now==(V.PendingPick ? P::Answer:P::Copy));
                const auto Saved=Accepted.Save(B,Disk);
                X::Take Restored;
                Restored.Begin(B,X::Order::From(X::Order::Codes.find(Saved.at(2))));
                assert(Restored.Progress()==Accepted && !Restored.Strike && !Restored.ImpactCue);
            }
            for (int I=0;I<Hz && (V.PendingPick || V.PendingCopy);++I) Tick();
            assert(!V.PendingPick && !V.PendingCopy && V.Progress()==Accepted);
        };
        const auto PlayAndReturn=[&]()
        {
            const bool Won=V.Matched;
            assert(V.Now==P::Choice && V.CanPlay()==Path.CopyHeld);
            Play();
            if (Path.CopyHeld)
            {
                FinishKnock();
                assert(V.Now==P::Copy && V.Matched==Won && V.Progress().Valid(B));
                const auto Saved=V.Progress().Save(B,Disk);
                assert(Saved.size()==Disk.size()+3 && Saved[2]==(Won?'U':'D'));
                Invalid();
                V.Advance(.5,0,false);
                assert(V.T==.5);
                if (Interrupt) Play();
                else Wait(Hz*8+Hz/2);
            }
            assert(V.Now==P::Choice && V.Matched==Won && V.Reply.Matched()==Won);
        };
        Invalid();
        // Три длинных кадра не разводят субтитр и звук.
        V.Advance(.6,0,false);V.Advance(.7,0,false);V.Advance(1.,0,false);
        assert(!V.Talking() && V.Part()==0);
        V.Advance(.7,0,false);assert(V.Part()==1 && V.Talking());
        Wait(15*Hz);
        PlayAndReturn();
        if (Path.Rhythm)
        {
            Tick(true);assert(V.SoundCue==1 && !V.CanPlay());
            Play();assert(V.Now==P::Choice);
            Wait(Hz);Tick(true);
            assert(V.SoundCue==2 && !V.CanPlay());
            Play();Tick(true);
            assert(V.SoundCue==4 && !V.Matched);
            PlayAndReturn();
            Tick(true);Wait(Hz);Tick(true);Wait(Hz/3-1);Tick(true);
            assert(V.SoundCue==3 && V.Matched);
            PlayAndReturn();
        }
        V.Advance(1./Hz,Path.Pick,false);FinishKnock();
        assert(V.Matched==(Path.Pick==1 && Path.Rhythm) && V.Now==P::Answer);
        Wait(12*Hz);assert(V.Now==P::Paper);
        V.Advance(9.,0,true);
        assert(V.Turn==.1 && V.Now==P::Paper);
        Invalid();Wait(Hz/2);assert(!V.Turn);
        for (int I=1;I<=Hz;++I)
        {
            Tick(true);assert(V.Now==(I<Hz ? P::Paper:P::Exit));
        }
        Wait(9*Hz);
        assert(V.Ready() && V.Pick==Path.Pick && B.Encode()==Disk);
        std::printf("%d,%d,%d,%d,%d,1000,%.6f,%zu\n",Hz,Plan,Interrupt,V.Matched,V.Pick,
                    V.Clock,V.Progress().Save(B,Disk).size());
        ++Rows;
    }
    assert(Rows==144);
}
