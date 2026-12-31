// №71 «Слишком громко». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "RelayReview.h"
#include "PosadkaRelaySet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaRelay;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>RelayReview::Length) return 2;
    if (T<0.)
    {
        auto N=RelayReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Relay,I),Out/("relay"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts71.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,band,code,locked,pick,speaker,line");
        for (int I=0;I<RelayReview::Length*120;++I)
        {
            const auto& V=N.Relay;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Anton ? "АНТОН":Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Band,V.Code,int(V.Locked),V.Pick,Actor,Line.Text);
            RelayReview::Next(N,Plan,I,120);
        }
        assert(N.Relay.Ready() && N.Relay.Pick==RelayReview::Pick(Plan) && N.Relay.Assisted==(Plan==3));
        return 0;
    }
    const auto N=RelayReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
