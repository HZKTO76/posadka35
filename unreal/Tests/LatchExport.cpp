// №44. Экспорт реальных поз и действий в P35M / P35H. Вне UE.
#include "StarletCast.h"
#include "LatchReview.h"
#include "PosadkaLatchSet.h"
#include "PosadkaLatchSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaLatch;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"latch0.p35");
        Prop(X::Set::Counter(),Out/"latch1.p35");
        Prop(X::Set::Tray(),Out/"latch2.p35");
        auto N=LatchReview::Start(Plan);
        const int Frames=28*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"latch.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,called,tray_x,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Knock;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),V.Neighbour);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.3f,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,int(V.Called),X::PiecePosition(V,X::Tray).X,V.Who(),V.Line());
            LatchReview::Next(N,Plan,I,120);
        }
        assert(N.Knock.Ready() && N.Knock.Pick==std::min(3,Plan));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=LatchReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
