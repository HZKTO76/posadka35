// StarletSound [0..10] отдаёт один клип PCM16 LR. Без аргументов тест и CSV.
#include "../Source/Posadka35/PosadkaStarletSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaStarlet::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& A,int Ch,int Start,int Stop)
{
    double Energy=0.;
    for (int I=Start*48;I<Stop*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/((Stop-Start)*48));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Bell","Repair","Bandage","Key","Knock","Answer","Zip","Bronze","Disk","Record","Hush"};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::Hush)+1);
    if (argc!=1)
    {
        if (argc==2)
            for (int I=0;I<Count;++I)
                if (std::string_view(argv[1])==std::to_string(I))
                {
                    const auto Clip=Sound(Event(I));
                    return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
                }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::vector<Pcm> Seen;
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        auto Clip=Sound(Cue);
        assert(Clip==Sound(Cue) && Clip.size()%96==0);
        const int Ms=int(Clip.size()/96);
        assert(Ms>=450 && Ms<=1200);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R);
        assert(L>=80 && R>=80 && Peak>1500 && Peak<25000);
        if (Cue==Event::Knock || Cue==Event::Answer)
        {
            const int Near=Cue==Event::Answer ? 0:1;
            const double Pause=Rms(Clip,Near,240,315);
            for (const int At:{35,315})
            {
                const double Strike=Rms(Clip,Near,At,At+33);
                assert(Strike>5*Pause && Strike>1.3*Rms(Clip,1-Near,At,At+33));
            }
        }
        if (Cue==Event::Zip)
        {
            assert(Rms(Clip,0,20,140)>Rms(Clip,1,20,140));
            assert(Rms(Clip,0,620,750)<Rms(Clip,1,620,750));
        }
        Seen.push_back(std::move(Clip));
    }
}
