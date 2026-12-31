// №66 «Старые счёты». Сетка, свет и звук из C++, без файлов голосов.
#include "StarletCast.h"
#include "ScoreReview.h"
#include "PosadkaScoreSet.h"
#include "PosadkaScoreSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaScore;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>2 || !std::isfinite(T) || T>ScoreReview::Length) return 2;
    if (T<0.)
    {
        auto N=ScoreReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Score,I),Out/("score"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts66.txt")<<X::Total<<'\n';
        std::ofstream Sound(Out/"score.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,copy,seen,help,pick,hit,lock,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        bool Hit=false;
        size_t Offset=0;
        for (int I=0;I<ScoreReview::Length*120;++I)
        {
            const auto& V=N.Score;
            if (Previous!=V.Now || (V.Now==X::Phase::Sweep && Hit!=V.Hit))
            {
                Cue=V.Parts() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=V.Now==X::Phase::Sweep ? size_t(2*std::llround(48000.*V.T)):0;
                Hit=V.Hit;Previous=V.Now;
            }
            int16_t FrameSound[800]{};
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),FrameSound);
            Sound.write(reinterpret_cast<const char*>(FrameSound),sizeof(FrameSound));
            Offset+=800;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Line.Actor==X::Voice::Utug ?
                "УТЮГ":Line.Actor==X::Voice::Anton ? "АНТОН":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%d,%.5f,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Window()),V.Copy,int(V.Seen),int(V.Help),V.Pick,int(V.Hit),V.Lock,Actor,Line.Text);
            ScoreReview::Next(N,Plan,I,120);
        }
        assert(N.Score.Ready() && N.Score.Pick==Plan && N.Score.Seen==3 && !N.Score.Help);
        Sound.close();
        return Sound ? 0:1;
    }
    const auto N=ScoreReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(!S::ShowWriter(N));
    Actors.Place(N,true,Out);
    Frame(N);
}
