// №48. Экспорт реальных поз и действий в P35M / P35H. Вне UE.
#include "StarletCast.h"
#include "OpenAirReview.h"
#include "PosadkaOpenAirSet.h"
#include "PosadkaOpenAirSound.h"

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaOpenAir;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"openair0.p35");
        Prop(X::Set::Stand(false),Out/"openair1.p35");
        Prop(X::Set::Stand(true),Out/"openair2.p35");
        Prop(X::Set::Coin(),Out/"openair3.p35");
        Prop(X::Set::Strap(),Out/"openair4.p35");
        PosadkaSound::Master Music;
        std::ifstream Song(argv[6],std::ios::binary);
        std::vector<uint8_t> Data(Music.Bytes);
        if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
            !Music.Load(Data.data(),Music.Bytes)) return 3;
        auto N=OpenAirReview::Start(Plan);
        const int Frames=36*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"openair.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,hits,deal,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Concert;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V,&Music);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Hits,V.Deal,V.Who(),V.Line());
            OpenAirReview::Next(N,Plan,I,120);
        }
        assert(N.Concert.Ready() && N.Concert.Pick==(Plan==2 ? 1:2));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=OpenAirReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
