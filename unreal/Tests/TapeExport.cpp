// №93 «Сторона Б». TapeExport каталог номер_звука такт_120_Гц (-1 для сеток).
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "PosadkaTapeSet.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    namespace T=PosadkaTape;
    const fs::path Out=argv[1];
    const int Id=std::atoi(argv[2]),Tick=std::atoi(argv[3]);
    if (Id<49 || Id>51 || Tick< -1 || Tick>720) return 2;
    S::Night N;
    N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        auto B=DeskReview::Book(Plan);
        B.BothNamed=Id==51;
        assert(B.Record(DeskReview::Choice(Plan),true));
        B.Answered=DeskReview::Path(Plan).Matched;
        assert(B.Record(1,false));
        V.Begin(B);
        if (!V.AtTower() || !V.Arrive()) continue;
        const auto Step=[&](int Count,bool Copy=false)
        {
            for (int I=0;I<Count;++I) V.Advance(1./120.,0,Copy && I==2,false);
        };
        Step(1080);
        assert(V.Decide(3,false,false));
        Step(60,Id!=49);
        assert(V.Decide(0,true,false));
        Step(1800);
        assert(V.Now==X::Phase::Tape && V.Cue()==Id);
        Step(Tick);
        break;
    }
    assert(V.AtTape() && V.TapeCue()==Id && !S::ShowWriter(N) && !S::ShowPartner(N));
    N.T=V.T;N.Clock=V.Clock;
    constexpr int Slots[]{PosadkaBog::Walls,PosadkaBog::Driver,T::Studio,T::Supply,T::Pickup,
        T::Pilot,T::Monitor,T::Local,T::Tsarev,T::Utug};
    constexpr int Count=int(std::size(Slots));
    assert(S::PartCount(N)>=X::Splash+int(T::Count));
    for (int I=0;I<S::PartCount(N);++I)
        assert(!S::Visible(N,I) || std::find(std::begin(Slots),std::end(Slots),I-X::Splash)!=std::end(Slots));
    if (Tick<0)
    {
        for (int I=0;I<Count;++I)
            Prop(X::Part(X::Splash+Slots[I],true),Out/("part"+std::to_string(I)+".p35"));
        std::printf("%d\n",Count);
        return 0;
    }
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int J:Slots)
    {
        const auto M=S::Position(N,X::Splash+J);
        std::printf("%f %f %f %f %f %f %d\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,
            int(S::Visible(N,X::Splash+J)));
    }
    for (int I=X::FinalLight;I<X::FlareLight;++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
