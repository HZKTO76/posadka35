// №92. Координаты и камера из игрового дубля, экспорт поз обеих моделей.
// PLAN 1 — Царёв первым, 2 — Утюг, 3 и 4 — без хвата, с повтором рывка.
#include "StarletCast.h"
#include "DeskReview.h"
#include "PosadkaClashParts.h"
#include "PosadkaBendSound.h"
#include "PosadkaClashSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    namespace C=PosadkaClash;
    using namespace StarletReview;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>19.) return 2;
    const auto D=DeskReview::Path(1);
    auto Book=DeskReview::Book(1);
    assert(Book.Record(D.Pick,true));Book.Answered=D.Matched;
    S::Night N;N.Number=92;N.Now=S::Step::Bed;
    auto& V=N.Clash;
    V.Begin(Book,Plan%2==0);
    if (T<0.)
    {
        for (int I=0;I<C::Patrol;++I)
            Prop(C::Part(I),Out/("van"+std::to_string(I)+".p35"));
        std::ofstream Assets(Out/"vehicles.txt");
        Assets<<C::Road::X<<" "<<std::fixed<<C::Road::Y<<" "<<C::Road::Yaw<<"\n";
        for (const char* Name:C::Assets) Assets<<Name<<"\n";
    }
    const auto Signal=[&](int Tick,int Cue)
    {
        const auto A=Cue>=7 ? C::Foley::Sound(Cue):PosadkaBend::Foley::Sound(Cue);
        std::ofstream(Out/("cue"+std::to_string(Cue)+".pcm"),std::ios::binary)
            .write(reinterpret_cast<const char*>(A.data()),2*A.size());
        std::printf("%d,%d\n",Tick,Cue);
    };
    if (T<0.) Signal(0,7);
    for (int I=0;I<(T<0. ? 2280:std::lround(T*120.));++I)
    {
        using P=C::Phase;
        auto& G=V.Game;
        const bool Key=G.Window() && G.T>G.Start()+.11 &&
            (G.Now==P::Brace ? Plan<3:Plan<3 || G.Slipped);
        const bool Switch=V.Transfer() && V.T>=2.88;
        const int Cue=V.Advance(1./120.,Key);
        if (Switch) V.Switch(!G.FirstUtug);
        if (T<0.)
        {
            if (Cue) Signal(I+1,Cue);
            if (Switch) Signal(I+1,8);
            if (Cue==4) Signal(I+1,9);
        }
    }
    if (T<0.) {assert(V.Game.Now==C::Phase::Done);return 0;}
    N.T=V.T;N.Clock=V.Clock;
    const auto Lens=C::Camera(V);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I=0;I<C::Count;++I)
    {
        const auto P=C::Position(V,I);
        std::printf("%f %f %f %f %f %f %d\n",P.X,P.Y,P.Z,P.Yaw,P.Pitch,P.Roll,int(C::Visible(V,I)));
    }
    std::printf("%f\n",V.DoorAngle());
    for (bool Friend:{false,true})
    {
        const auto P=C::Where(V,Friend);
        std::printf("%f %f %f %f\n",P.X,P.Y,P.Z,P.Yaw);
    }
    for (const auto& L:C::Lights(V))
        std::printf("%f %f %f %f %f %f %f\n",L.P.X,L.P.Y,L.P.Z,L.R,L.G,L.B,L.Power);
    if (Lens.Cut!=1001 && Lens.Cut!=1003)
    {
        Cast Actors(argv[1],argv[2]);
        Actors.Place(N,false,Out);Actors.Place(N,true,Out);
    }
}
