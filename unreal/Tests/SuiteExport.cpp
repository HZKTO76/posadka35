// №60 «Два люкса». Сетка, свет и звук из C++, без файлов голосов.
#include "StarletCast.h"
#include "SuiteReview.h"
#include "PosadkaSuiteSet.h"
#include "PosadkaSuiteSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSuite;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>2 || !std::isfinite(T) || T>SuiteReview::Length) return 2;
    if (T<0.)
    {
        auto N=SuiteReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Suite,I),Out/("suite"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts60.txt")<<X::Total<<'\n';
        std::ofstream Sound(Out/"suite.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,utug,seen,pick,helped,silent,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        for (int I=0;I<SuiteReview::Length*120;++I)
        {
            const auto& V=N.Suite;
            if (Previous!=V.Now)
            {
                Cue=V.Parts() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;
            }
            int16_t FrameSound[800]{};
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),FrameSound);
            Sound.write(reinterpret_cast<const char*>(FrameSound),sizeof(FrameSound));
            Offset+=800;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Line.Actor==X::Voice::Utug ?
                "УТЮГ":Line.Actor==X::Voice::Vika ? "ВИКА":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Utug),V.Seen,V.Pick,int(V.Helped),int(Line.Silent),Actor,Line.Text);
            SuiteReview::Next(N,Plan,I,120);
        }
        assert(N.Suite.Ready() && N.Suite.Pick==Plan && N.Suite.Helped && N.Suite.Seen==3);
        Sound.close();
        return Sound ? 0:1;
    }
    const auto N=SuiteReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
