// №69 «Без посадочного». Сетка, свет и пропуск из C++, без файлов голосов.
#include "StarletCast.h"
#include "AirliftReview.h"
#include "PosadkaAirliftSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaAirlift;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>AirliftReview::Length) return 2;
    if (T<0.)
    {
        auto N=AirliftReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Airlift,I),Out/("airlift"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts69.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,lit,code,copy,pick,speaker,line");
        for (int I=0;I<AirliftReview::Length*120;++I)
        {
            const auto& V=N.Airlift;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":
                Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Lit(),V.Code,int(V.Copy),V.Pick,Actor,Line.Text);
            AirliftReview::Next(N,Plan,I,120);
        }
        assert(N.Airlift.Ready() && N.Airlift.Pick==AirliftReview::Pick(Plan) && N.Airlift.Copy==(Plan!=4) && !N.Airlift.Assist);
        return 0;
    }
    const auto N=AirliftReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(!S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,true,Out);
    Frame(N);
}
