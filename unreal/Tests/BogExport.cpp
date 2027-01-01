// №93. Только игровая сцена «Болота», без подстановки рисунков на монитор.
// BogExport каталог номер_звука такт_120_Гц (-1 выгружает геометрию)
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    const fs::path Out=argv[1];
    const int Id=std::atoi(argv[2]),Tick=std::atoi(argv[3]);
    if (Id<41 || Id>44 || Tick< -1 || Tick>720) return 2;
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
        const auto Step=[&](int Count,bool Feed=false)
        {
            for (int I=0;I<Count;++I) V.Advance(1./120.,0,Feed && I==2,false);
        };
        Step(1080);
        assert(V.Decide(1,false,false));
        Step(60,Id!=41);
        assert(V.Decide(0,true,false));
        if (V.Delivery()!=Id) continue;
        Step(1800);
        assert(V.Now==X::Phase::Bog && V.Cue()==Id);
        Step(Tick);
        break;
    }
    assert(V.AtBog() && V.Delivery()==Id && !S::ShowWriter(N) && !S::ShowPartner(N));
    N.T=V.T;N.Clock=V.Clock;
    const int Count=S::PartCount(N)-X::Splash;
    assert(Count==PosadkaBog::Count);
    if (Tick<0)
    {
        for (int I=0;I<Count;++I)
            Prop(X::Part(X::Splash+I,true),Out/("part"+std::to_string(I)+".p35"));
        std::printf("%d\n",Count);
        return 0;
    }
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I=X::Splash;I<S::PartCount(N);++I)
    {
        const auto M=S::Position(N,I);
        std::printf("%f %f %f %f %f %f %d\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,int(S::Visible(N,I)));
    }
    for (int I=X::FinalLight;I<X::FlareLight;++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
