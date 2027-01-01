// №76 «Тишина в эфире». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "SilenceReview.h"
#include "PosadkaSilenceSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSilence;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>SilenceReview::Length) return 2;
    if (T<0.)
    {
        auto N=SilenceReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Silence,I),Out/("silence"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts76.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,hurt,monitor,motor,fade,warning,pick,speaker,line");
        for (int I=0;I<SilenceReview::Length*120;++I)
        {
            const auto& V=N.Silence;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.6f,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Hurt),V.Monitor,V.Motor,V.Fade,V.Warning,V.Pick,Actor,Line.Text);
            SilenceReview::Next(N,Plan,I,120);
        }
        assert(N.Silence.Ready() && N.Silence.Pick==SilenceReview::Choice(Plan));
        return 0;
    }
    const auto N=SilenceReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
