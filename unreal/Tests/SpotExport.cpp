// Три варианта показа с одинаковой сеткой ввода. Экспорт в P35M и WALK.
#include "StarletCast.h"
#include "SpotReview.h"
#include "PosadkaSpotSet.h"
#include "PosadkaSpotSound.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSpot;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"dk.p35");
        Prop(X::Set::Flag(true),Out/"guest.p35");
        Prop(X::Set::Flag(false),Out/"owner.p35");
        PosadkaSound::Master Song;
        std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
        std::vector<uint8_t> Source(Song.Bytes);
        assert(In.read(reinterpret_cast<char*>(Source.data()),Song.Bytes));
        assert(In.peek()==EOF && Song.Load(Source.data(),Song.Bytes));
        auto N=SpotReview::Start(Plan);
        const int Frames=22*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"spot.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Spot;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),&Song);
                assert(I*800+Cue.size()<=Clip.size());
                std::copy(Cue.begin(),Cue.end(),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Who(),V.Line());
            SpotReview::Next(N,Plan,I,120);
        }
        assert(N.Spot.Ready() && N.Spot.Pick==(Plan==2 ? 2:1));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=SpotReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
