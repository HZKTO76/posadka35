// №72 «Чемодан на двоих». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "CargoReview.h"
#include "PosadkaCargoSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaCargo;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>CargoReview::Length) return 2;
    if (T<0.)
    {
        auto N=CargoReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Cargo,I),Out/("cargo"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts72.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,strap,side,mask,pick,speaker,line");
        for (int I=0;I<CargoReview::Length*120;++I)
        {
            const auto& V=N.Cargo;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Anton ? "АНТОН":Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Strap,V.Side,V.Mask,V.Pick,Actor,Line.Text);
            CargoReview::Next(N,Plan,I,120);
        }
        assert(N.Cargo.Ready() && N.Cargo.Pick==CargoReview::Pick(Plan) && N.Cargo.Strap==CargoReview::Strap(Plan));
        return 0;
    }
    const auto N=CargoReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(!S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,true,Out);
    Frame(N);
}
