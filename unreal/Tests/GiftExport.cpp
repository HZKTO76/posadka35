// №82. Геометрия, позы, камера, лампы и лист монтажа прямо из C++.
#include "StarletCast.h"
#include "GiftReview.h"
#include "PosadkaGiftScene.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaGift;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>GiftReview::Plans || !std::isfinite(T) || T>GiftReview::Length) return 2;
    if (T<0.)
    {
        auto N=GiftReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("gift_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts82.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,tape,sample,matched,hit,window,pick,speaker,line");
        for (int I=0;I<GiftReview::Ticks;++I)
        {
            const auto& V=N.Gift;
            const auto Speech=V.Say();
            const auto Actor=Speech.Actor==X::Voice::Utug ? "УТЮГ":Speech.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Speech.Actor==X::Voice::Batya ? "БАТЯ":Speech.Actor==X::Voice::Roma ? "РОМА":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Tape),int(V.Sample),int(V.Matched),V.Hit,int(V.Window()),V.Pick,Actor,Speech.Text);
            GiftReview::Next(N,Plan,I,120);
        }
        assert(N.Gift.Ready() && N.Gift.Pick==GiftReview::Choice(Plan) && N.Gift.Matched==GiftReview::Hit(Plan));
        return 0;
    }
    auto N=GiftReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
