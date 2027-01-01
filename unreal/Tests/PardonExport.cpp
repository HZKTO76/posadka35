// №90. Журнал реальных решений и позы по C++ для внешней проверки камер.
#include "StarletCast.h"
#include "PardonReview.h"
#include "PosadkaPardonScene.h"

namespace
{
const char* Actor(PosadkaPardon::Voice Role)
{
    using enum PosadkaPardon::Voice;
    switch (Role)
    {
    case Tsarev:return "ЦАРЁВ";
    case Utug:return "УТЮГ";
    case Gosha:return "ГОША";
    case Officer:return "ПОЛИЦИЯ";
    case Ilya:return "ЧЕРЕМНЫХ";
    default:return "";
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaPardon;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>PardonReview::Plans || !std::isfinite(T) || T>PardonReview::Length) return 2;
    if (T<0.)
    {
        auto N=PardonReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("pardon_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts90.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,rescue,roma,heard,utug,sample,held,pick,speaker,line");
        for (int I=0;I<PardonReview::Ticks;++I)
        {
            const auto& V=N.Pardon;
            const auto W=V.Say();
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut && S::ShowPartner(N)==V.WantsFriend() && S::ShowWriter(N)!=V.WantsFriend());
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Rescue,int(V.Roma),int(V.Heard),int(V.WantsFriend()),V.Sample,V.Held,V.Pick,Actor(W.Actor),W.Text);
            PardonReview::Next(N,Plan,I,120);
        }
        assert(N.Pardon.Ready() && N.Pardon.Pick==PardonReview::Choice(Plan));
        return 0;
    }
    auto N=PardonReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowPartner(N)==X::ActorVisible(N.Pardon,true) && S::ShowWriter(N)==X::ActorVisible(N.Pardon,false));
    Actors.Place(N,N.Pardon.WantsFriend(),Out);
    Frame(N);
}
