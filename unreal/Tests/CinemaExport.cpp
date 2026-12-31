// №64 «Человек за кадром». Сетка, свет и звук из C++, без файлов голосов.
#include "StarletCast.h"
#include "CinemaReview.h"
#include "PosadkaCinemaSet.h"
#include "PosadkaCinemaSound.h"

int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaCinema;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3 || !std::isfinite(T) || T>CinemaReview::Length) return 2;
    if (T<0.)
    {
        if (argc!=7) return 2;
        PosadkaSound::Master Music;
        std::ifstream Song(argv[6],std::ios::binary);
        std::vector<uint8_t> Data(Music.Bytes);
        if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
            !Music.Load(Data.data(),Music.Bytes)) return 3;
        auto N=CinemaReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Cinema,I),Out/("cinema"+std::to_string(I)+".p35"));
        std::ofstream(Out/"parts64.txt")<<X::Total<<'\n';
        std::ofstream Sound(Out/"cinema.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,friend,seen,clean,pick,hit,lock,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        bool Hit=false;
        size_t Offset=0;
        for (int I=0;I<CinemaReview::Length*120;++I)
        {
            const auto& V=N.Cinema;
            if (Previous!=V.Now || (V.Now==X::Phase::Play && Hit!=V.Hit))
            {
                Cue=V.Parts() ? X::Foley::Sound(V,&Music):std::vector<int16_t>{};
                Offset=V.Now==X::Phase::Play ? size_t(2*std::llround(48000.*V.T)):0;
                Hit=V.Hit;Previous=V.Now;
            }
            int16_t FrameSound[800]{};
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),FrameSound);
            Sound.write(reinterpret_cast<const char*>(FrameSound),sizeof(FrameSound));
            Offset+=800;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Line.Actor==X::Voice::Utug ?
                "УТЮГ":Line.Actor==X::Voice::Victoria ? "ВИКТОРИЯ":Line.Actor==X::Voice::Mayor ? "МЭР":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%d,%.5f,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                int(V.Window()),int(V.Friend),V.Seen,V.Clean,V.Pick,int(V.Hit),V.Lock,Actor,Line.Text);
            CinemaReview::Next(N,Plan,I,120);
        }
        assert(N.Cinema.Ready() && N.Cinema.Pick==Plan && N.Cinema.Seen==3 && N.Cinema.Clean==3);
        Sound.close();
        return Sound ? 0:1;
    }
    const auto N=CinemaReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
