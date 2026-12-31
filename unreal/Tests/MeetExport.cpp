// №67 «Ниже некуда». Сетка, свет и ход подвески из C++, без файлов голосов.
#include "StarletCast.h"
#include "MeetReview.h"
#include "PosadkaMeetSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaMeet;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3 || !std::isfinite(T) || T>MeetReview::Length) return 2;
    if (T<0.)
    {
        auto N=MeetReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Meet,I),Out/("meet"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts67.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,drop_mm,target_mm,pick,speaker,line");
        for (int I=0;I<MeetReview::Length*120;++I)
        {
            const auto& V=N.Meet;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Engineer ?
                "СУДЬЯ":Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.DropMm(),V.Target,V.Pick,Actor,Line.Text);
            MeetReview::Next(N,Plan,I,120);
        }
        assert(N.Meet.Ready() && N.Meet.Pick==Plan && N.Meet.Measured && !N.Meet.Assist);
        return 0;
    }
    const auto N=MeetReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(!S::ShowWriter(N));
    Actors.Place(N,true,Out);
    Frame(N);
}
