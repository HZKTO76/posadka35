// №43. Экспорт постановки, действий и звука из C++ игры, вне UE.
#include "StarletCast.h"
#include "WallReview.h"
#include "PosadkaWallSet.h"
#include "PosadkaWallProps.h"
#include "PosadkaWallSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaWall;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>2) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"wall0.p35");
        int Id=1;
        for (const auto& P:X::Props::Objects())
            Prop(P,Out/("wall"+std::to_string(Id++)+".p35"));
        auto N=WallReview::Start(Plan);
        const int Frames=40*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"wall.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,mask,hit,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Dub;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound());
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Mask,int(V.Hit),V.Who(),V.Line());
            WallReview::Next(N,Plan,I,120);
        }
        assert(N.Dub.Mask==7 && N.Dub.Ready() && N.Dub.Pick==Plan);
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=WallReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
