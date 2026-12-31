// №52. Экспорт игровых сеток, поз, квитанции, камер и звука без озвучки.
#include "StarletCast.h"
#include "AdvanceReview.h"
#include "PosadkaAdvanceSet.h"
#include "PosadkaAdvanceSound.h"

int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaAdvance;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("advance"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=AdvanceReview::Start(Plan);
        Add(C::Room());Add(C::Bench());Add(C::Woofer());Add(C::Kit());Add(C::Slip());Add(C::Live());
        assert(Part==X::Total);
        if (argc!=7) return 2;
        PosadkaSound::Master Music;
        std::ifstream Song(argv[6],std::ios::binary);
        std::vector<uint8_t> Data(Music.Bytes);
        if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
            !Music.Load(Data.data(),Music.Bytes)) return 3;
        const int Frames=AdvanceReview::Length*120;
        std::ofstream Sound(Out/"advance.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,item,seen,gain,peak,pick,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Fund;
            if (Previous!=V.Now)
            {
                Cue=V.Audible() ? X::Foley::Sound(V,&Music):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;
            }
            std::fill_n(Silence,800,0);
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),Silence);
            Sound.write(reinterpret_cast<const char*>(Silence),1600);
            Offset+=800;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                V.Item,V.Seen,V.Gain,V.Peak(),V.Pick,V.Who(),V.Line());
            AdvanceReview::Next(N,Plan,I,120);
        }
        assert(N.Fund.Ready() && N.Fund.Pick==Plan && N.Fund.Tuned==(Plan==3));
        return Sound ? 0:1;
    }
    const auto N=AdvanceReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
