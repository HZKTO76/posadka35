// №93. Длительность ожидания в выборе не должна менять реакцию на выстрел.
// Контроль по реальным позам на двух границах окна E и на стыках плана.
#include "StarletCast.h"
#include "PosadkaPlayout.h"
#include "BridgeRig.h"

namespace
{
using namespace StarletReview;
namespace X=PosadkaSummit;
using Phase=X::Phase;
struct Runs
{
    int Count=0,Accepted=0,Frames=0,Checks=0;
    double Worst=0.;
    void Play(const Cast& Actors,int Hz,int Press,double Wait)
    {
        X::Take V;
        V.Now=Phase::Done;
        V.Past.Bond=V.Bond=PosadkaChapters::Trust::InSync;
        assert(V.Arrive());
        const float Dt=1.f/Hz;
        const auto Skip=[&](int Steps)
        {
            for (int I=0;I<Steps;++I) V.Advance(Dt,0,false,false);
        };
        Skip(9*Hz+int(Wait*Hz));
        assert(V.Now==Phase::Select && V.Decide(1,false,false));
        Skip(Hz);
        assert(V.Decide(0,true,false) && V.WaveEnding==4);
        Skip(6*Hz);
        assert(V.Now==Phase::Wave && V.Cue()==27);
        PosadkaPlayout::Tail Audio;
        Audio.Arm(12.);
        const bool Sync=Press>=0 && 100*Press>=132*Hz && 100*Press<=198*Hz;
        int Flashes=0,Steps=0;
        bool Lit=false,Flinch=false,Watch=false,Reply=false;
        while (V.Now==Phase::Wave)
        {
            assert(Steps<13*Hz && V.Pass && V.Pick==1);
            const bool Flash=PosadkaWave::Flash(V)>0;
            Flashes+=Flash && !Lit;
            Lit=Flash;
            if (V.T>2.16 && V.T<=2.20)
            {
                const auto F=X::Face(V,true);
                assert((F.Pitch<-.08f)==Sync);
                Reply=true;
            }
            if (V.T>4.96 && V.T<5.69)
            {
                Bones B{};
                const auto Closed=X::Pose(V,true,Actors.Gait,Actors.Pilot,B.data());
                if (V.T>=4.99 && V.T<5.04) Flinch|=Closed>.98f;
                if (V.T>=5.2 && V.T<=5.61)
                {
                    assert(X::Camera(V).Cut==1086 && Closed<.05f);
                    Worst=std::max(Worst,double(Closed));
                    Watch=true;
                    ++Frames;
                }
            }
            // Повтор нажатия в середине окна не должен исправить ранний промах.
            const bool Key=Steps==Press || (Press>=0 && Press<1.32*Hz && Steps==int(1.65*Hz));
            if (V.T>=1.98 && V.T<=10. && Steps%Hz==0)
            {
                auto Replay=V;
                assert(Replay.Arrive() && !Replay.Rhythm && !Replay.WaveEnding && !Replay.TriedBeat);
                ++Checks;
            }
            V.Advance(Audio.Step(V.T,Dt),0,Key,false);
            ++Steps;
        }
        assert(Steps==12*Hz+int(std::ceil(.08*Hz)) && !Audio.End);
        assert(V.Now==Phase::LastFrame && V.Rhythm==Sync && V.WaveEnding==4);
        assert(Flashes==2 && Reply && Flinch && Watch);
        ++Count;
        Accepted+=Sync;
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    Cast Actors(argv[1],argv[2]);
    BridgeRig(Actors.Writer);BridgeRig(Actors.Pilot);
    std::puts("hz,passes,sync,watch_frames,lids_max,restarts");
    for (int Hz:{30,60,120})
    {
        Runs R;
        const int Open=int(std::ceil(1.32*Hz)),Close=int(std::floor(1.98*Hz));
        for (double Wait:{0.,.63,2.94,7.21,11.48,15.7,2506.25})
            for (int Press:{-1,Open-1,Open,Close,Close+1}) R.Play(Actors,Hz,Press,Wait);
        assert(R.Count==35 && R.Accepted==14);
        std::printf("%d,%d,%d,%d,%.5f,%d\n",Hz,R.Count,R.Accepted,R.Frames,R.Worst,R.Checks);
    }
}
