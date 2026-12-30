// Четыре варианта показа с одинаковой сеткой ввода. Экспорт в P35M и WALK.
#include "StarletCast.h"
#include "ProofReview.h"
#include "PosadkaProofSet.h"
#include "PosadkaProofProps.h"
#include "PosadkaProofSound.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaProof;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4) return 2;
    if (T<0.)
    {
        Prop(X::Set::Stage(),Out/"proof0.p35");
        int Id=1;
        for (const auto& P:X::Props::Objects())
            Prop(P,Out/("proof"+std::to_string(Id++)+".p35"));
        auto N=ProofReview::Start(Plan);
        const int Frames=32*120;
        std::vector<int16_t> Clip(Frames*800);
        std::ofstream Sound(Out/"proof.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,lit,choice,step,offer,speaker,line,heard,clip,edit,assist");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Proof;
            if (Prev!=V.Now && V.Audible())
            {
                const auto Cue=X::Foley::Sound(V.Sound());
                std::fill(Clip.begin()+I*800,Clip.end(),0);
                std::copy_n(Cue.begin(),std::min(Cue.size(),Clip.size()-I*800),Clip.begin()+I*800);
            }
            Prev=V.Now;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\",%d,%d,%d,%d\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,V.Step,V.Source,V.Who(),V.Line(),V.Heard,V.Clip,V.Edit,int(V.Assist));
            ProofReview::Next(N,Plan,I,120);
        }
        assert(N.Proof.Ready() && N.Proof.Pick==std::min(Plan,3));
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    const auto N=ProofReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
