// №77 «Лот без цены». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "LotReview.h"
#include "PosadkaLotSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaLot;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>LotReview::Length) return 2;
    if (T<0.)
    {
        auto N=LotReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Lot,I),Out/("lot"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts77.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,public,family,muted,hit,window,pick,speaker,line");
        for (int I=0;I<LotReview::Length*120;++I)
        {
            const auto& V=N.Lot;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Vika ? "ВИКА":Line.Actor==X::Voice::Anton ? "АНТОН":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.6f,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Public),int(V.Family),int(V.Muted),V.Hit,double(V.Window()),V.Pick,Actor,Line.Text);
            LotReview::Next(N,Plan,I,120);
        }
        assert(N.Lot.Ready() && N.Lot.Pick==LotReview::Choice(Plan));
        return 0;
    }
    const auto N=LotReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
