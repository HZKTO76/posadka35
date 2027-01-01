// №80 «Место номер два». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "ReelReview.h"
#include "PosadkaReelCraft.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaReel;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>ReelReview::Plans || !std::isfinite(T) || T>ReelReview::Length) return 2;
    if (T<0.)
    {
        auto N=ReelReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Part(N.Reel,I),Out/("reel"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts80.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,stub,done,caught,shot,hit,window,pick,speaker,line");
        for (int I=0;I<ReelReview::Length*120;++I)
        {
            const auto& V=N.Reel;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                "";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%.6f,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Stub),int(V.Done),int(V.Caught),int(V.Shot),V.Hit,double(V.Window()),V.Pick,Actor,Line.Text);
            ReelReview::Next(N,Plan,I,120);
        }
        assert(N.Reel.Ready() && N.Reel.Pick==ReelReview::Choice(Plan));
        return 0;
    }
    const auto N=ReelReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
