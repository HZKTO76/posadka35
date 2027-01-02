// №79 «Ничего не сказал». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "HaltReview.h"
#include "PosadkaHaltBody.h"
#include <string_view>

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaHalt;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const bool CutsOnly=std::string_view(argv[5])=="--cuts";
    const double T=CutsOnly ? -1.:std::atof(argv[5]);
    if (Plan<1 || Plan>6 || !std::isfinite(T) || T>HaltReview::Length) return 2;
    if (T<0.)
    {
        auto N=HaltReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (!CutsOnly)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(N.Halt,I),Out/("halt"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts79.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,called,done,caught,hit,window,pick,speaker,line");
        for (int I=0;I<HaltReview::Length*120;++I)
        {
            const auto& V=N.Halt;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                "";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.6f,%.6f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Called),int(V.Done),int(V.Caught),V.Hit,double(V.Window()),V.Pick,Actor,Line.Text);
            HaltReview::Next(N,Plan,I,120);
        }
        assert(N.Halt.Ready() && N.Halt.Pick==HaltReview::Choice(Plan));
        return 0;
    }
    const auto N=HaltReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
