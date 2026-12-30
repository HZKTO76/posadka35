// Контрольная сетка и звук одного дубля. Никаких моделей из движка не выгружаем.
#include "StarletCast.h"
#include "CheckoutReview.h"
#include "PosadkaCheckoutSound.h"
#include "PosadkaStarletRoom.h"
#include <algorithm>

int main(int argc,char** argv)
{
    if (argc!=5) return 2;
    using namespace StarletReview;
    namespace X=CheckoutReview;
    const fs::path Out=argv[3];
    const double T=std::atof(argv[4]);
    if (T<0.)
    {
        Prop(S::Room::Desk(),Out/"desk.p35");
        Prop(PosadkaCheckout::Set::Frame(),Out/"frame.p35");
        Prop(PosadkaCheckout::Set::Shutter(),Out/"shutter.p35");
        Prop(PosadkaRiver::Props::Satchel(true),Out/"satchel.p35");
        for (int I=0;I<PosadkaCheckout::Masks::Count;++I)
            Prop(PosadkaCheckout::Masks::Make(I),Out/("mask"+std::to_string(I)+".p35"));
        auto N=X::Start();
        const auto B=X::Book();
        std::vector<int16_t> Clip;
        std::ofstream Sound(Out/"checkout.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,closure,lit,choice,speaker,line");
        auto Prev=X::Phase::Idle;
        for (int I=0;I<12*120;++I)
        {
            auto& V=N.Escape;
            const auto View=S::Camera(N);
            if (Prev!=V.Now)
            {
                const auto Cue=X::Foley::Sound(V.Sound());
                const size_t Begin=I*800;
                Clip.resize(std::max(Clip.size(),Begin+Cue.size()));
                for (size_t J=0;J<Cue.size();++J)
                    Clip[Begin+J]=PosadkaCafe::WindowSound::Add(Clip[Begin+J],Cue[J]);
                Prev=V.Now;
            }
            std::printf("%d,%d,%.5f,%d,%.6f,%d,%d,%d,\"%s\"\n",I,int(V.Now),V.T,View.Cut,V.Closed(),
                int(V.Lit()),V.Choice,int(V.FriendSpeaks()),V.Line());
            X::Next(N,B,I,120);
        }
        assert(N.Escape.Now==X::Phase::Clear && N.Escape.Choice==3);
        Clip.resize(12*96000);
        Sound.write(reinterpret_cast<const char*>(Clip.data()),std::streamsize(Clip.size()*2));
        return Sound ? 0:1;
    }
    if (T>=12.) return 2;
    const auto N=X::At(T);
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
