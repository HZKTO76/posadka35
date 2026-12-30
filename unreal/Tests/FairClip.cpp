// Сигналы и раскадровка проверки. Время пути сжато, время у кассы 1:1.
#include "DelightsReview.h"
#include "../Source/Posadka35/PosadkaFair.h"
#include "../Source/Posadka35/PosadkaFairSound.h"
#include <algorithm>
#include <cstdio>
#include <fstream>

int main(int argc,char** argv)
{
    using namespace PosadkaFair;
    using namespace PosadkaFair::Foley;
    if (argc!=2) return 2;
    auto B=DelightsReview::History(3);
    assert(B.Record(3,true));
    B.DelightsPass=true;
    Trip Ride;
    Ride.Pilot=2;
    Ride.Cut(Phase::Arrival);
    std::vector<int16_t> Track(16*96000);
    const auto Add=[&](int Frame,const auto& Clip)
    {
        const size_t K=Frame*800;
        assert(K+Clip.size()<=Track.size());
        std::copy(Clip.begin(),Clip.end(),Track.begin()+K);
    };
    Add(0,Sound(Event::Door));
    Add(360,Sound(Event::Arrival));
    Add(13*120,Sound(Event::Clinic));
    std::puts("tick,shot,lit,progress,phase");
    for (int I=360;I<13*120;++I)
    {
        const int K=I-360;
        const auto Before=Ride.Now;
        if (K==3*120) {assert(Ride.Choose(B,3));Add(I,Sound(Event::Relay));}
        else if (K==4*120)
        {
            assert(Ride.Choose(B,1));
            Add(I,Handoff(Ride.Patient(),Ride.Pilot,Ride.Cue()));
        }
        else Ride.Advance(1./120.,K==4*120+178);
        if (Before!=Ride.Now && Ride.Now==Phase::Decide) Add(I+1,Sound(Event::Door));
        if (Before!=Ride.Now && Ride.Now==Phase::Loaded) Add(I,Sound(Event::Good));
        if (I%10==0)
            std::printf("%d,%d,%d,%.5f,%d\n",I,Shot(Ride),Ride.Lit(),
                Ride.Now==Phase::Call ? Ride.T/(Ride.Cue()+.25):-1.,int(Ride.Now));
    }
    assert(Ride.Now==Phase::Run && Ride.Patient() && Ride.Route==3 && Ride.Pilot==2);
    std::ofstream Out(argv[1],std::ios::binary);
    Out.write(reinterpret_cast<const char*>(Track.data()),std::streamsize(Track.size()*2));
    return Out ? 0:1;
}
