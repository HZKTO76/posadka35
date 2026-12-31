// №45. Экспорт реальных поз и действий в P35M / P35H. Вне UE.
#include "StarletCast.h"
#include "SpareReview.h"
#include "PosadkaSpareSet.h"
#include "PosadkaSpareSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSpare;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4) return 2;
    if (T<0.)
    {
        Prop(X::Set::Yard(),Out/"spare0.p35");
        Prop(X::Set::Desk(),Out/"spare1.p35");
        Prop(X::Set::Ring(),Out/"spare2.p35");
        Prop(X::Set::Spare(),Out/"spare3.p35");
        Prop(X::Set::Coin(),Out/"spare4.p35");
        Prop(X::Set::Recorder(),Out/"spare5.p35");
        Prop(X::Set::Book(),Out/"spare6.p35");
        Prop(X::Set::Glove(),Out/"spare7.p35");
        auto N=SpareReview::Start(Plan);
        const int Frames=38*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"spare.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,take,blue_y,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Change;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound(),V.Jammed);
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%.3f,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,int(V.Recorded()),X::PiecePosition(V,X::Blue).P.Y,V.Who(),V.Line());
            SpareReview::Next(N,Plan,I,120);
        }
        assert(N.Change.Ready() && N.Change.Pick==(Plan==4 ? 1:Plan));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=SpareReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
