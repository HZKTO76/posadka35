// №51. Экспорт игровых сеток, поз, движения фейдеров, камер и звука без озвучки.
#include "StarletCast.h"
#include "StudioReview.h"
#include "PosadkaStudioPhones.h"
#include "PosadkaStudioSound.h"

int main(int argc,char** argv)
{
    if (argc!=6 && argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaStudio;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("studio"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=StudioReview::Start(Plan);
        Add(C::Room());Add(C::Desk());Add(C::Slider());Add(C::Slider());
        Add(C::Credits(true));Add(C::Credits(false));Add(C::Headphones());
        assert(Part==X::Total);
        // Без пути к треку доступны постановка, сетки и CSV, без фиктивного звука.
        PosadkaSound::Master Music;
        std::ofstream Sound;
        if (argc==7)
        {
            std::ifstream Song(argv[6],std::ios::binary);
            std::vector<uint8_t> Data(Music.Bytes);
            if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
                !Music.Load(Data.data(),Music.Bytes)) return 3;
            Sound.open(Out/"studio.s16",std::ios::binary);
            if (!Sound) return 1;
        }
        const int Frames=StudioReview::Length*120;
        std::puts("tick,phase,elapsed,cut,friend,heard,left,right,pick,speaker,line");
        auto Previous=X::Phase::Idle;
        bool Handling=false;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Studio;
            if (Sound.is_open() && (Previous!=V.Now || Handling!=V.Handling()))
            {
                Handling=V.Handling();
                Cue=Handling ? X::Foley::Transfer(V.TransferFrom):
                    V.Audible() ? X::Foley::Sound(V,&Music):std::vector<int16_t>{};
                Offset=Handling ? 2*size_t((V.Clock-V.TransferStart)*48000):0;
                Previous=V.Now;
            }
            if (Sound.is_open())
            {
                std::fill_n(Silence,800,0);
                if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),Silence);
                Sound.write(reinterpret_cast<const char*>(Silence),1600);
                Offset+=800;
            }
            std::printf("%d,%d,%.5f,%d,%d,%d,%.4f,%.4f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Friend),V.Heard,V.Fader(false),V.Fader(true),V.Pick,V.Who(),V.Line());
            StudioReview::Next(N,Plan,I,120);
        }
        assert(N.Studio.Ready() && N.Studio.Pick==Plan && N.Studio.Mixed);
        return argc==6 || Sound ? 0:1;
    }
    const auto N=StudioReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
