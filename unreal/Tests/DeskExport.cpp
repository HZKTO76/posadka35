// №91. Журнал реальных решений и позы по C++ для внешней проверки камер.
#include "StarletCast.h"
#include "DeskReview.h"
#include "PosadkaDeskScene.h"

namespace
{
const char* Actor(PosadkaDesk::Voice Role)
{
    using enum PosadkaDesk::Voice;
    switch (Role)
    {
    case Tsarev:return "ЦАРЁВ";
    case Utug:return "УТЮГ";
    case Prosecutor:return "ЗАНИЖЕННЫЙ БИТ";
    case Ilya:return "ЧЕРЕМНЫХ";
    default:return "";
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaDesk;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>DeskReview::Plans || !std::isfinite(T) || T>DeskReview::Length) return 2;
    if (T<0.)
    {
        auto N=DeskReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("desk_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts91.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,rhythm,roma,copy,utug,matched,turn,pick,speaker,line");
        for (int I=0;I<DeskReview::Ticks;++I)
        {
            const auto& V=N.Desk;
            const auto W=V.Talking() ? V.Say():X::Quiet;
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut && S::ShowPartner(N)==X::ActorVisible(V,true) && S::ShowWriter(N)==X::ActorVisible(V,false));
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Rhythm),int(V.Roma),int(V.CopyHeld),int(S::ShowPartner(N)),int(V.Matched),V.Turn,V.Pick,Actor(W.Actor),W.Text);
            DeskReview::Next(N,Plan,I,120);
        }
        assert(N.Desk.Ready() && N.Desk.Pick==DeskReview::Choice(Plan));
        return 0;
    }
    auto N=DeskReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowPartner(N)==X::ActorVisible(N.Desk,true) && S::ShowWriter(N)==X::ActorVisible(N.Desk,false));
    Actors.Place(N,S::ShowPartner(N),Out);
    Frame(N);
}
