// №41. Экспорт постановки, действий и звука из C++ игры, вне UE.
#include "StarletCast.h"
#include "DuetReview.h"
#include "PosadkaDuetSet.h"
#include "PosadkaDuetProps.h"
#include "PosadkaDuetSound.h"

int main(int argc,char** argv)
{
    if (argc!=8) return 2;
    using namespace StarletReview;
    namespace X=PosadkaDuet;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const bool Partner=std::atoi(argv[5])!=0;
    const double T=std::atof(argv[6]);
    if (Plan<1 || Plan>6) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(false),Out/"duet0.p35");
        Prop(X::Set::Stage(true),Out/"duet1.p35");
        int Id=2;
        for (const auto& P:X::Props::Objects())
            Prop(P,Out/("duet"+std::to_string(Id++)+".p35"));
        PosadkaSound::Master Music;
        std::ifstream Song(argv[7],std::ios::binary);
        std::vector<uint8_t> Data(Music.Bytes);
        if (!Song.read(reinterpret_cast<char*>(Data.data()),Music.Bytes) || Song.peek()!=EOF ||
            !Music.Load(Data.data(),Music.Bytes)) return 3;
        auto N=DuetReview::Start(Plan,Partner);
        const int Frames=28*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"duet.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,hits,edit,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Showcase;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),&Music);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Hits,V.Edit,V.Who(),V.Line());
            DuetReview::Next(N,Plan,I,120);
        }
        assert(N.Showcase.Ready() && N.Showcase.Pick==std::min(Plan,3));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=DuetReview::At(Plan,Partner,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
