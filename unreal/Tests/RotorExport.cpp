// №88. Геометрия, позы, камера, лампы и лист монтажа прямо из C++.
#include "StarletCast.h"
#include "RotorReview.h"
#include "PosadkaRotorScene.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaRotor;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>RotorReview::Plans || !std::isfinite(T) || T>RotorReview::Length) return 2;
    if (T<0.)
    {
        auto N=RotorReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        if (T==-1.)
        {
            for (int I=0;I<X::Total;++I)
                Prop(X::Part(I),Out/("rotor_"+std::to_string(I)+".p35"));
            std::ofstream(Out/"parts88.txt")<<X::Total<<'\n';
        }
        std::puts("tick,phase,elapsed,cut,signal,drift,speed,smooth,steady,locked,pick,speaker,line");
        for (int I=0;I<RotorReview::Ticks;++I)
        {
            const auto& V=N.Rotor;
            const auto Speech=V.Say();
            const auto Actor=Speech.Actor==X::Voice::Utug ? "УТЮГ":Speech.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Speech.Actor==X::Voice::Roma ? "РОМА":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%.5f,%.5f,%d,%.6f,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Signal,V.Offset,V.Speed,int(V.Smooth),V.Steady,int(V.Locked()),V.Pick,Actor,Speech.Text);
            RotorReview::Next(N,Plan,I,120);
        }
        assert(N.Rotor.Ready() && N.Rotor.Pick==RotorReview::Choice(Plan) && N.Rotor.Smooth==RotorReview::Smooth(Plan));
        return 0;
    }
    auto N=RotorReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && S::ShowPartner(N)==X::Aboard(N.Rotor));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
