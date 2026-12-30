#include "../Source/Posadka35/PosadkaWalkTalk.h"
#include <cassert>
#include <cstdio>
#include <string_view>
using namespace PosadkaStory;
int main()
{
    int Runs=0;
    for (auto Hz:{30,60,120}) for (auto S:{Stop::Shop,Stop::Station,Stop::Square})
    for (auto Lead:{Hero::Tsarev,Hero::Utyug}) for (bool Branch:{false,true})
    {
        Campaign C;
        C.Lead=Lead;
        C.Place=S;
        C.Negative=C.Film=C.Together=Branch;
        const auto Bytes=C.Encode();
        WalkTalk Talk;
        const double Dt=1./Hz;
        Talk.Tick(C,Dt,true,231.);
        assert(!Talk.Words());
        Talk.Tick(C,Dt,true,230.);
        const auto E=OnFoot(C);
        for (int I=0;I<7*Hz;++I)
        {
            const bool First=2*I<7*Hz;
            assert(Talk.Words() && Talk.Speaker()==(First ? Lead:C.Partner()));
            assert(std::string_view(Talk.Words())==(First ? E.First:E.Answer));
            Talk.Tick(C,Dt,true,270.);
        }
        Talk.Tick(C,Dt,true,100.);
        assert(!Talk.Words() && C.Encode()==Bytes);
        for (int I=0;I<5;++I)
        {
            Talk={};
            Talk.Tick(C,Dt,true,200.);
            auto Copy=C;
            if (I==0) Copy.Mode=Phase::Scene;
            if (I==1) Copy.Lead=C.Partner();
            if (I==2) Talk.StopTalking();
            Talk.Tick(Copy,Dt,I!=3,I==4 ? 381.:211.);
            assert(!Talk.Words());
        }
        ++Runs;
    }
    std::printf("WalkTalk %d exchanges, 5 interruptions each, profile unchanged\n",Runs);
}
