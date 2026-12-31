// №70 «Заявки до полуночи». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "MidnightReview.h"
#include "PosadkaMidnightSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaMidnight;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>MidnightReview::Length) return 2;
    if (T<0.)
    {
        auto N=MidnightReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Midnight,I),Out/("midnight"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts70.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,item,seen,sent,pick,speaker,line");
        for (int I=0;I<MidnightReview::Length*120;++I)
        {
            const auto& V=N.Midnight;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Item,V.Seen,V.Sent,V.Pick,Actor,Line.Text);
            MidnightReview::Next(N,Plan,I,120);
        }
        assert(N.Midnight.Ready() && N.Midnight.Pick==MidnightReview::Pick(Plan) && N.Midnight.Sent==MidnightReview::Sent(Plan));
        return 0;
    }
    const auto N=MidnightReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
