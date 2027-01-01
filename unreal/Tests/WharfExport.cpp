// №83. Геометрия, позы, камера, лампы и лист монтажа прямо из C++.
#include "StarletCast.h"
#include "WharfReview.h"
#include "PosadkaWharfScene.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaWharf;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>WharfReview::Plans || !std::isfinite(T) || T>WharfReview::Length) return 2;
    if (T<0.)
    {
        auto N=WharfReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("wharf_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts83.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,tape,sample,passed,matched,hit,window,pick,speaker,line");
        for (int I=0;I<WharfReview::Ticks;++I)
        {
            const auto& V=N.Wharf;
            const auto Speech=V.Say();
            const auto Actor=Speech.Actor==X::Voice::Utug ? "УТЮГ":Speech.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Speech.Actor==X::Voice::Batya ? "БАТЯ":Speech.Actor==X::Voice::Gosha ? "ГОША":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Tape),int(V.Sample),int(V.Passed),int(V.Matched),V.Hit,int(V.Window()),V.Pick,Actor,Speech.Text);
            WharfReview::Next(N,Plan,I,120);
        }
        assert(N.Wharf.Ready() && N.Wharf.Pick==WharfReview::Choice(Plan) && N.Wharf.Matched==WharfReview::Hit(Plan));
        return 0;
    }
    auto N=WharfReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
