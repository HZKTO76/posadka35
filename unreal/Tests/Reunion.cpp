// From unreal/: c++ -std=c++20 -O2 Tests/Reunion.cpp -o Saved/reunion
#include "../Source/Posadka35/PosadkaReunion.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
#include <set>
#include <string>

using namespace PosadkaReunion;

void Wait(Life& L,Situation S,int Hz,int Frames)
{
    S.Switched=false;
    for (int I=0;I<Frames;++I)
    {
        L.Tick(1./Hz,S,0);
        assert(!L.Now().Active());
    }
}
void Pass(Life& L,Situation S,unsigned Seed)
{
    S.Switched=true;
    L.Tick(0,S,Seed);
}
int main()
{
    std::set<std::string> Lines;
    std::puts("hz,hero,context,beat,paired,duration_s,cases");
    int Cases=0;
    for (int Hz:{30,60,120}) for (bool U:{false,true})
    {
        const auto Dt=1./Hz;
        Situation Away{true,false,false,false,U,false,false,false,1800.};
        Life Pending;
        Wait(Pending,Away,Hz,90*Hz-1);
        auto Early=Pending;
        Pass(Early,Away,0);
        assert(!Early.Now().Active());
        Wait(Pending,Away,Hz,1);
        auto Near=Away;
        Near.Clear=true;
        Near.Gap=210.;
        auto Expired=Pending;
        Wait(Expired,Near,Hz,30*Hz);
        Pass(Expired,Near,0);
        assert(!Expired.Now().Active());
        Life Visible;
        Wait(Visible,Near,Hz,120*Hz);
        Pass(Visible,Near,0);
        assert(!Visible.Now().Active());
        auto Wall=Near;
        Wall.Clear=false;
        Life Hidden;
        Wait(Hidden,Wall,Hz,90*Hz);
        Pass(Hidden,Wall,1);
        assert(Hidden.Now().Active() && !Hidden.Now().Pair && !Hidden.Now().Answer);
        for (int Reason=0;Reason<5;++Reason)
        {
            auto L=Pending;
            auto S=Near;
            if (Reason==0) S.Present=false;
            if (Reason==1) S.Cancel=true;
            if (Reason==2) S.Gap=3001.;
            if (Reason==3) S.Gap=80.;
            if (Reason==4) S.Gap=std::numeric_limits<double>::quiet_NaN();
            Pass(L,S,0);
            assert(!L.Now().Active());
        }
        for (int Env=0;Env<8;++Env) for (bool Pair:{false,true})
        {
            auto S=Pair ? Near:Away;
            S.Rain=Env&1; S.ByCar=Env&2; S.Night=Env&4;
            std::array<int,4> Counts{};
            for (unsigned Seed=0;Seed<840;++Seed)
            {
                auto L=Pending;
                Pass(L,S,Seed);
                assert(L.Now().Active());
                ++Counts.at(L.Now().Beat);
            }
            assert(Counts[0]*(S.Rain ? 2:1)==Counts[1]*(S.Night ? 2:1));
            assert(Counts[0]*(S.ByCar ? 2:1)==Counts[2]*(S.Night ? 2:1) && Counts[1]==Counts[3]);
            for (int B=0;B<4;++B)
            {
                auto L=Pending;
                if (Pair) Wait(L,S,Hz,4*Hz);
                Pass(L,S,B);
                const auto& M=L.Now();
                assert(M.Active() && M.Beat==B && M.Pair==Pair && M.Opening && M.Utug==U);
                Lines.insert(M.Opening);
                if (M.Answer) Lines.insert(M.Answer);
                for (int Reason=0;Reason<5;++Reason)
                {
                    auto Interrupted=L;
                    auto Next=S;
                    if (Reason==0) Next.Cancel=true;
                    if (Reason==1) Next.Present=false;
                    if (Reason==2) Next.Utug=!U;
                    if (Reason==3) Next.Switched=true;
                    if (Reason==4) { if (!Pair) continue; Next.Clear=false; }
                    Interrupted.Tick(Dt,Next,0);
                    assert(!Interrupted.Now().Active());
                }
                for (int I=0;I<(Pair ? 6:3)*Hz;++I)
                {
                    assert(M.Active() && M.Words() && M.SpeakerUtug()==(I>=3*Hz ? !U:U));
                    L.Tick(Dt,S,0);
                }
                assert(!M.Active() && !M.Words());
                Pass(L,S,B);
                assert(!M.Active());
                Wait(L,Away,Hz,90*Hz);
                for (int Seed=0;Seed<8;++Seed)
                {
                    auto Again=L;
                    Pass(Again,S,Seed);
                    assert(Again.Now().Active() && Again.Now().Beat!=B);
                }
                std::printf("%d,%s,%d,%d,%d,%d,%d\n",Hz,U ? "utug":"hero",Env,B,int(Pair),Pair ? 6:3,Counts[B]);
                ++Cases;
            }
        }
    }
    assert(Lines.size()==32);
    std::fprintf(stderr,"%d scene paths, %zu lines, timing, choice, visibility, cancellation and no repeats OK\n",Cases,Lines.size());
}
