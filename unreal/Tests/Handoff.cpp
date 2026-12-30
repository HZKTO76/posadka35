// From unreal/ with a C++20 compiler. No engine or profile required.
#include "../Source/Posadka35/PosadkaHandoff.h"
#include <cassert>
#include <cstdio>
#include <string_view>

using namespace PosadkaStory;
static void Caption(std::string_view Text)
{
    assert(!Text.empty());
    int Count=0;
    for (unsigned char C:Text) if ((C&0xc0)!=0x80) ++Count;
    assert(Count<=42 && Text.find("эвакуатор")==Text.npos);
}

static void Check(Campaign C,int Hz)
{
    const auto Expected=Handoff(C);
    Caption(Expected.First);
    Caption(Expected.Answer);
    const auto Bytes=C.Encode();
    HandoffTalk T;
    T.Tick(C,0,true,false);
    assert(!T.Words());
    T.Tick(C,0,true,true);
    for (int I=0;I<Hz*7;++I)
    {
        const bool Reply=I*2>=Hz*7;
        assert(T.Words() && T.Speaker()==(Reply ? C.Lead:C.Partner()));
        assert(std::string_view(T.Words())==(Reply ? Expected.Answer:Expected.First));
        T.Tick(C,1./Hz,true,false);
    }
    assert(!T.Words() && C.Encode()==Bytes);
    T.Tick(C,0,true,true);
    assert(!T.Words()); // no repeat at the same stop
    for (int Reason=0;Reason<5;++Reason)
    {
        T={};
        T.Tick(C,0,true,true);
        auto Next=C;
        if (Reason==0) Next.Mode=Phase::Brake;
        if (Reason==1) Next.Mode=Phase::Scene;
        if (Reason==2) Next.Lead=Next.Partner();
        if (Reason==3) T.StopTalking();
        T.Tick(Next,.1,Reason!=4,Reason==2);
        assert(!T.Words());
    }
}

int main()
{
    for (int Hz:{30,60,120})
    {
        int Cases=0;
        for (Hero H:{Hero::Tsarev,Hero::Utyug})
        {
            Campaign C;
            C.Lead=H;
            assert(!Handoff(C).First);
            for (auto S:{Stop::Projector,Stop::Parts,Stop::Shop,Stop::Station,Stop::Paint,Stop::Square})
            {
                C.Place=S;
                const int Variants=S==Stop::Square ? 4 : S==Stop::Parts || S==Stop::Projector ? 1:2;
                for (int I=0;I<Variants;++I)
                {
                    C.Film=S!=Stop::Parts && (S!=Stop::Shop || I==0);
                    C.Together=S!=Stop::Station || I==0;
                    C.StationDriver=I%2 ? C.Lead:C.Partner();
                    C.Caught=S==Stop::Square && I!=2;
                    C.Negative=S==Stop::Square && I==3;
                    Check(C,Hz);
                    ++Cases;
                }
            }
            C.Place=Stop::End;
            assert(!Handoff(C).First);
        }
        std::printf("Handoff %d Hz: %d exchanges, both speakers, interrupted and skipped OK\n",Hz,Cases);
    }
}
