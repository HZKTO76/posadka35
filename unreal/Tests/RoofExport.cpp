// №86. Геометрия, позы, камера, лампы и лист монтажа прямо из C++.
#include "StarletCast.h"
#include "RoofReview.h"
#include "PosadkaRoofScene.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaRoof;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>RoofReview::Plans || !std::isfinite(T) || T>RoofReview::Length) return 2;
    if (T<0.)
    {
        auto N=RoofReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("roof_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts86.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,signal,moving,stopped,matched,hit,window,pick,speaker,line");
        for (int I=0;I<RoofReview::Ticks;++I)
        {
            const auto& V=N.Roof;
            const auto Speech=V.Say();
            const auto Actor=Speech.Actor==X::Voice::Utug ? "УТЮГ":Speech.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Speech.Actor==X::Voice::LugMug ? "ЛУГ МУГ":Speech.Actor==X::Voice::Roma ? "РОМА":Speech.Actor==X::Voice::Gosha ? "ГОША":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Signal,int(V.Now==X::Phase::Listen && V.Hit<0.),int(V.Hit>=0.),int(V.Matched),V.Hit,int(V.Window()),V.Pick,Actor,Speech.Text);
            RoofReview::Next(N,Plan,I,120);
        }
        assert(N.Roof.Ready() && N.Roof.Pick==RoofReview::Choice(Plan) && N.Roof.Matched==RoofReview::Hit(Plan));
        return 0;
    }
    auto N=RoofReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
