// №74 «Вместо взлёта». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "BackwaterReview.h"
#include "PosadkaBackwaterSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaBackwater;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>BackwaterReview::Length) return 2;
    if (T<0.)
    {
        auto N=BackwaterReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Backwater,I),Out/("backwater"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts74.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,side,roll,braced,pick,speaker,line");
        for (int I=0;I<BackwaterReview::Length*120;++I)
        {
            const auto& V=N.Backwater;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Anton ? "АНТОН":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%.5f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Side,V.Roll,int(V.Braced),V.Pick,Actor,Line.Text);
            BackwaterReview::Next(N,Plan,I,120);
        }
        assert(N.Backwater.Ready() && N.Backwater.Pick==(Plan%2 ? 1:2) && N.Backwater.Right());
        return 0;
    }
    const auto N=BackwaterReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(!S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,true,Out);
    Frame(N);
}
