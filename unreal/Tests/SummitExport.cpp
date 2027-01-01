// №93. Экспорт реальной постановки на 120 Гц, выбор и повторный заход.
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    using P=X::Phase;
    const fs::path Out=argv[3];
    const int Route=std::atoi(argv[4]);
    const bool Final=Route>=5;
    const bool Inside=Route>=3 && !Final;
    const int Plan=Final ? Route-4:Inside ? Route-2:Route;
    const double Time=std::atof(argv[5]);
    if (Plan<1 || Plan>2 || !std::isfinite(Time) || Time>75.) return 2;
    S::Night N;
    N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    for (int I=1;I<=DeskReview::Plans;++I)
    {
        auto Book=DeskReview::Book(I);
        assert(Book.Record(DeskReview::Path(I).Pick,true));
        Book.Answered=DeskReview::Path(I).Matched;
        assert(Book.Record(Plan,false));
        if (Final && Book.History().Bond!=PosadkaChapters::Trust::Split) {V.Begin(Book);assert(V.Arrive());break;}
        if (!Final && Book.Extra(86)==(Plan==2) && (!Inside || Plan==1 || Book.Extra(91))) {V.Begin(Book);break;}
    }
    assert(V.Active());
    if (Time<0.)
    {
        assert(S::PartCount(N)==(V.AtTower() ? X::Splash+int(PosadkaTape::Count):V.CanMeet() ? X::Total:V.CanReach() ? X::Yard+1:V.AtBridge() ? X::Yard:X::Splash));
        if (Time==-1.)
        {
            for (int I=0;I<S::PartCount(N);++I)
                Prop(X::Part(I,V.DealMade,V.CanReach()),Out/("summit_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts93.txt")<<S::PartCount(N)<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,offset_cm,speed_cm_s,ready,attempts,friend,taps,code,voice");
    }
    const int End=Time<0. ? 9000:int(std::lround(Time*120.));
    for (int I=0;I<End;++I)
    {
        if (Time<0.) std::printf("%d,%d,%.4f,%d,%.3f,%.3f,%d,%d,%d,%d,%d,%s\n",I,int(V.Now),V.T,
            S::Camera(N).Cut,V.Offset,V.Speed,int(V.Ready()),V.Attempts,int(V.Pass),V.Taps,int(V.CodeUsed),V.Speak().Key);
        if (Final)
        {
            if (V.Now==P::Wave || V.Now==P::Stairs) break;
            if (V.Now==P::Select && V.T>=3.) assert(V.Decide(Plan==1 ? 3:2,false,false));
            else if (V.Now==P::Confirm && V.T>=1.5) assert(V.Decide(0,true,false));
            else V.Advance(1./120.,0,false,false);
            N.T=V.T;N.Clock=V.Clock;
            continue;
        }
        if (V.Now==P::Done || V.Now==P::End) break;
        if (V.Interior())
        {
            V.Advance(1./120.,V.Now==P::Choice && V.T>=1. ? (Plan==1 ? -1:1):0,
                V.Now==P::Chime && !V.Pressed && V.T>=1.65,false);
            N.T=V.T;N.Clock=V.Clock;
            continue;
        }
        if (V.Now==P::Relay && V.T>1.) V.Handover(true);
        const int Axis=std::abs(V.Offset+.31*V.Speed)<16. ? 0:V.Offset+.31*V.Speed>0. ? -1:1;
        const bool Retry=Plan==2 && !V.Attempts;
        const bool Hit=V.Now==P::Hold ? (Retry ? V.T>.5:V.Ready() && V.T>2.1):
            V.Now==P::Listen && V.T>=V.BeatAt();
        V.Advance(1./120.,Retry ? 0:Axis,Hit,V.Now==P::Listen && V.Known && V.T>.83);
        if (Inside && V.Now==P::End) assert(V.EnterOffice());
        N.T=V.T;N.Clock=V.Clock;
    }
    if (Time<0. && Final) {assert(V.Now==(Plan==1 ? P::Stairs:P::Wave));return 0;}
    if (Time<0.) {assert(V.Now==(Inside ? P::Done:P::End) && V.CodeUsed==(Plan==2));return 0;}
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);Actors.Place(N,true,Out);
    Frame(N);
}
