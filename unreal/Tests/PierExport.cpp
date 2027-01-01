// №75 «Дыши, брат». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "PierReview.h"
#include "PosadkaPierSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaPier;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>PierReview::Length) return 2;
    if (T<0.)
    {
        auto N=PierReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Pier,I),Out/("pier"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts75.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,hurt,range_m,caught,pick,speaker,line");
        for (int I=0;I<PierReview::Length*120;++I)
        {
            const auto& V=N.Pier;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Anton ? "АНТОН":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%.5f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Hurt),V.Ring.Travel(),int(V.Ring.Caught()),V.Pick,Actor,Line.Text);
            PierReview::Next(N,Plan,I,120);
        }
        assert(N.Pier.Ready() && N.Pier.Pick==(Plan<=2 ? 2:1));
        return 0;
    }
    const auto N=PierReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
