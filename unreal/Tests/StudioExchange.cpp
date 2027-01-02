// №51. Нажатия в каждый кадр передачи. Входы идут в Take, без UE и звука.
#include "../Source/Posadka35/PosadkaStudioProps.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStudio;

struct Run
{
    int Hz,Frames;
    double Step;
    int Queued=0,Instant=0,Returns=0,Both=0;
    double Peak=0.;

    explicit Run(int Rate): Hz(Rate),Frames(26*Rate/10),Step(1./Rate) {}

    void Try(Take V,int Command,int Delay)
    {
        const auto Saved=V.Progress();
        const auto Wanted=Command==1 ? Phase::Cue:Command==2 ? Phase::Mix:Phase::Listen;
        const bool Early=Delay*100<12*Hz;
        V.Advance(Step,Command,!Command);
        if (Early) ++Instant;
        else
        {
            ++Queued;
            for (int I=Delay+1;I<Frames;++I)
            {
                assert(V.Passing() && V.Now==Phase::Desk && V.NextChannel==Wanted);
                assert(V.Progress()==Saved && !V.Audible() && !V.Assisted);
                V.Advance(Step,0,false);
            }
        }
        assert(!V.Passing() && V.NextChannel==Phase::Idle && V.Now==Wanted && !V.T);
        assert(V.Heard==3 && V.Friend==Saved.Friend && V.Assisted==(Command==2));
        if (Wanted==Phase::Cue)
        {
            for (int I=0;I<2*Hz;++I) V.Advance(Step,0,false);
            V.Advance(Step,0,true);
            assert(V.Now==Phase::Mix && !V.Assisted);
        }
    }
    void Return(Take V,int Delay)
    {
        const auto Initial=V.TransferFrom;
        const auto Before=Place(V,Phones);
        V.Advance(Step,0,false,true);
        assert(V.Friend==Initial && V.NextChannel==Phase::Idle);
        const auto After=Place(V,Phones);
        assert(std::hypot(Before.X-After.X,Before.Y-After.Y,Before.Z-After.Z)<95.*Step);
        if (Delay*100<12*Hz)
        {
            assert(!V.Passing());
            return;
        }
        ++Returns;
        for (int I=Delay+1;I<Frames;++I) V.Advance(Step,0,false);
        assert(V.Passing() && V.TransferFrom!=Initial && Handoff::Time(V)==0.);
        for (int I=0;I<Frames;++I) V.Advance(Step,0,false);
        assert(!V.Passing() && V.Now==Phase::Desk && V.Heard==3 && V.Friend==Initial);
    }

    void Inspect(bool Friend,bool Card)
    {
        Take V;
        V.Clock=19.65;
        V.Friend=Friend;V.Heard=3;V.Mixed=Card;
        V.Cut(Card ? Phase::Choose:Phase::Desk);
        V.Advance(Step,0,false,true);
        assert(!V.Mixed && V.Friend!=Friend && V.TransferFrom==Friend);
        auto Prior=Place(V,Phones);
        for (int I=Card ? 0:1;I<Frames;++I)
        {
            assert(V.Passing() && V.Now==Phase::Desk && !V.Audible());
            assert(std::abs(Handoff::Time(V)-I*Step)<1.e-6);
            for (int Key:{0,1,2}) Try(V,Key,I);
            Return(V,I);
            const auto P=Place(V,Phones);
            const auto L=Handoff::Grip(V,false),R=Handoff::Grip(V,true);
            assert(P.Z>=106.30 && P.Z<=135. && std::abs(P.Y)<=4.);
            if (P.Z>106.30) assert(L==1.f || R==1.f);
            if (L==1.f && R==1.f) ++Both;
            Peak=std::max(Peak,Hz*std::hypot(P.X-Prior.X,P.Y-Prior.Y,P.Z-Prior.Z));
            Prior=P;
            V.Advance(Step,0,false);
        }
        assert(!V.Passing() && !V.Audible() && V.Heard==3 && V.Friend!=Friend);
        const auto Rest=Place(V,Phones);
        assert(Rest.X==46. && Rest.Y==0. && Rest.Z==106.30);
        assert(Peak<95.);
    }
};
}

int main()
{
    std::puts("hz,frames,queued,instant,returns,both_frames,peak_cm_s");
    for (int Hz:{30,60,120})
    {
        Run R(Hz);
        for (bool F:{false,true}) for (bool Card:{false,true}) R.Inspect(F,Card);
        assert(R.Both>=4*Hz*.12 && R.Queued==3*R.Returns);
        std::printf("%d,%d,%d,%d,%d,%d,%.3f\n",Hz,R.Frames,R.Queued,R.Instant,R.Returns,R.Both,R.Peak);
    }
}
