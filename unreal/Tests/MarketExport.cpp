// Три варианта показа с одинаковой сеткой ввода. Экспорт в P35M и WALK.
#include "StarletCast.h"
#include "MarketReview.h"
#include "PosadkaMarketSet.h"
#include "PosadkaMarketProps.h"
#include "PosadkaMarketSound.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaMarket;
    const bool Utug=std::atoi(argv[3])!=0;
    const fs::path Out=argv[4];
    const int Plan=std::atoi(argv[5]);
    const double T=std::atof(argv[6]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"market0.p35");
        int Id=1;
        for (const auto& P:X::Props::Objects())
            Prop(P,Out/("market"+std::to_string(Id++)+".p35"));
        PosadkaSound::Master Song;
        std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
        std::vector<uint8_t> Source(Song.Bytes);
        assert(In.read(reinterpret_cast<char*>(Source.data()),Song.Bytes));
        assert(In.peek()==EOF && Song.Load(Source.data(),Song.Bytes));
        auto N=MarketReview::Start(Plan,Utug);
        const int Frames=32*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"market.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,focus,seen,speaker,line");
        int Focus=0;
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Market;
            if ((Prev!=V.Now || Focus!=V.Focus) && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),&Song);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;Focus=V.Focus;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Focus,V.Seen,V.Who(),V.Line());
            MarketReview::Next(N,Plan,I,120);
        }
        assert(N.Market.Ready() && N.Market.Pick==Plan);
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=MarketReview::At(Plan,T,Utug);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
