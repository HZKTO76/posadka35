// №68 «Левый канал». Сетка, свет и пульт из C++, без файлов голосов.
#include "StarletCast.h"
#include "LeftReview.h"
#include "PosadkaLeftSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaLeft;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>5 || !std::isfinite(T) || T>LeftReview::Duration(Plan)) return 2;
    if (T<0.)
    {
        auto N=LeftReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Left,I),Out/("left"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts68.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,playing,match,pick,speaker,line");
        for (int I=0;I<LeftReview::Duration(Plan)*120;++I)
        {
            const auto& V=N.Left;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Engineer ?
                "СУДЬЯ":Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Playing,V.Match,V.Pick,Actor,Line.Text);
            LeftReview::Next(N,Plan,I,120);
        }
        if (Plan==5) assert(N.Left.DoorMix);
        assert(N.Left.Ready() && N.Left.Pick==LeftReview::Pick(Plan) && N.Left.Sent && !N.Left.Assist);
        return 0;
    }
    const auto N=LeftReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && !S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Frame(N);
}
