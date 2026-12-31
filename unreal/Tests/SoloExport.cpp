// №63 «Сольный выход». Сетка, свет и звук из C++, без файлов голосов.
#include "StarletCast.h"
#include "SoloReview.h"
#include "PosadkaSoloSet.h"
#include "PosadkaSoloSound.h"

int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSolo;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3 || !std::isfinite(T) || T>SoloReview::Length) return 2;
    if (T<0.)
    {
        if (argc!=7) return 2;
        PosadkaSound::Master Music;
        std::ifstream Song(argv[6],std::ios::binary);
        std::vector<uint8_t> Data(Music.Bytes);
        if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
            !Music.Load(Data.data(),Music.Bytes)) return 3;
        auto N=SoloReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Solo,I),Out/("solo"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts63.txt")<<X::Total<<'\n';
        std::ofstream Sound(Out/"solo.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,hits,pick,shared,silent,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        for (int I=0;I<SoloReview::Length*120;++I)
        {
            const auto& V=N.Solo;
            if (Previous!=V.Now)
            {
                Cue=V.Parts() || V.Now==X::Phase::Live ? X::Foley::Sound(V,&Music):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;
            }
            int16_t FrameSound[800]{};
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),FrameSound);
            Sound.write(reinterpret_cast<const char*>(FrameSound),sizeof(FrameSound));
            Offset+=800;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Line.Actor==X::Voice::Utug ?
                "УТЮГ":Line.Actor==X::Voice::Victoria ? "ВИКТОРИЯ":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Window()),V.Hits,V.Pick,int(V.Shared),int(Line.Silent),Actor,Line.Text);
            SoloReview::Next(N,Plan,I,120);
        }
        assert(N.Solo.Ready() && N.Solo.Pick==Plan && N.Solo.Hits==3 && N.Solo.Shared==(Plan!=1));
        Sound.close();
        return Sound ? 0:1;
    }
    const auto N=SoloReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
