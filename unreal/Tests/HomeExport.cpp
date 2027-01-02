// Три версии встречи с одинаковой сеткой ввода. Экспорт в P35M и WALK.
#include "StarletCast.h"
#include "HomeReview.h"
#include "PosadkaHomeDesk.h"
#include "PosadkaHomeSound.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaHome;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Desk::Set(),Out/"home.p35");
        Prop(X::Desk::Keys(true),Out/"loan.p35");
        Prop(X::Desk::Keys(false),Out/"own.p35");
        PosadkaSound::Master Song;
        std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
        std::vector<uint8_t> Source(Song.Bytes);
        assert(In.read(reinterpret_cast<char*>(Source.data()),Song.Bytes));
        assert(In.peek()==EOF && Song.Load(Source.data(),Song.Bytes));
        auto N=HomeReview::Start();
        const int Frames=(Plan==3 ? 22:19)*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"home.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Home;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Cue(),&Song,V.Pair);
                assert(I*800+Cue.size()<=Clip.size());
                std::copy(Cue.begin(),Cue.end(),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Choice,V.Who(),V.Line());
            HomeReview::Next(N,Plan,I,120);
        }
        assert(N.Home.Confirm() && N.Home.Choice==Plan);
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=HomeReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
