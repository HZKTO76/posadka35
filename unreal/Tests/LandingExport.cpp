// №89. Геометрия, позы, камера, лампы и лист монтажа прямо из C++.
#include "StarletCast.h"
#include "LandingReview.h"
#include "PosadkaLandingScene.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaLanding;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>LandingReview::Plans || !std::isfinite(T) || T>LandingReview::Length) return 2;
    if (T<0.)
    {
        auto N=LandingReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("landing_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts89.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,signal,metres,speed,utug,cycle,window,pick,speaker,line");
        for (int I=0;I<LandingReview::Ticks;++I)
        {
            const auto& V=N.Landing;
            const auto Speech=V.Say();
            const auto Actor=Speech.Actor==X::Voice::Utug ? "УТЮГ":Speech.Actor==X::Voice::Tsarev ? "ЦАРЁВ":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%.5f,%.5f,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Signal,V.Metres,V.Speed,int(V.WantsFriend()),V.Cycle(),int(V.Window()),V.Pick,Actor,Speech.Text);
            LandingReview::Next(N,Plan,I,120);
        }
        assert(N.Landing.Ready() && N.Landing.Pick==LandingReview::Choice(Plan));
        return 0;
    }
    auto N=LandingReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowPartner(N) && S::ShowWriter(N)==X::ActorVisible(N.Landing,false));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
