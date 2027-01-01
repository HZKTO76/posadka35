// №93. После жертвы Царёва. Заказ Утюга. Камера, положение, телефон, свет, P35H.
// StayExport PosadkaData Utug каталог <46..48> <такт 120 Гц, -1 для выгрузки сеток>
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    const fs::path Out=argv[3];
    const int Id=std::atoi(argv[4]),Tick=std::atoi(argv[5]);
    if (Id<46 || Id>48 || Tick< -1 || Tick>1080) return 2;
    S::Night N;
    N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    {
        auto B=DeskReview::Book(Plan);
        assert(B.Record(DeskReview::Choice(Plan),true));
        B.Answered=DeskReview::Path(Plan).Matched;
        assert(B.Record(1,false));
        V.Begin(B);
        if (!V.AtTower() || !V.Arrive()) continue;
        const auto Step=[&](int Count)
        {
            for (int I=0;I<Count;++I) V.Advance(1./120.,0,false,false);
        };
        Step(1080);
        assert(V.Decide(2,false,false));
        Step(60);
        assert(V.Decide(0,true,false));
        Step(1800);
        assert(V.Now==X::Phase::Order && V.Cue()==45);
        if (Id>46 && V.Known!=(Id==48)) continue;
        for (int I=0;I<Tick;++I) V.Advance(1./120.,0,Id>46 && I==186,false);
        break;
    }
    assert(V.AtStay() && !S::ShowWriter(N) && S::ShowPartner(N));
    if (Tick>186) assert(V.RunCue()==Id);
    N.T=V.T;N.Clock=V.Clock;
    constexpr int Start=X::Splash+PosadkaStay::Handset;
    constexpr int Slots[]{X::Splash,X::Splash+1,X::Splash+2,Start,Start+1,Start+2,Start+3,Start+4};
    constexpr int Count=int(std::size(Slots));
    for (int I=0;I<S::PartCount(N);++I)
        assert(!S::Visible(N,I) || std::find(std::begin(Slots),std::end(Slots),I)!=std::end(Slots));
    if (Tick<0)
    {
        for (int I=0;I<Count;++I)
            Prop(X::Part(Slots[I],true),Out/("part"+std::to_string(I)+".p35"));
        std::printf("%d\n",Count);
        return 0;
    }
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I:Slots)
    {
        const auto M=S::Position(N,I);
        std::printf("%f %f %f %f %f %f %d\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,int(S::Visible(N,I)));
    }
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,true,Out);
    const auto U=S::Partner(N);
    std::printf("%f %f %f %f\n",U.X,U.Y,U.Z,U.Yaw);
    for (int I=X::FinalLight;I<X::FlareLight;++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
