// ShiftSound [0..9] отдаёт один клип PCM16 LR. Без аргументов тест и CSV.
#include "../Source/Posadka35/PosadkaShiftSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaShift::Foley;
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
    constexpr const char* Names[]={"Service","Paper","Slide","Catch","Spill","Stamp","Call","Scuffle","Tear","Latch"};
    constexpr int Duration[]={2300,480,1700,1000,1500,800,1300,1100,2300,1300};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::Latch)+1);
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
        assert(Ms==Duration[I]);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R);
        assert(L>=80 && R>=80 && Peak>1500 && Peak<25000);
        if (Cue==Event::Slide)
        {
            // Перед хватом чашка перемещается справа налево, без удара о пол.
            assert(Rms(Clip,1,65,339)>1.35*Rms(Clip,0,65,339));
            assert(Rms(Clip,0,1230,1630)>1.28*Rms(Clip,1,1230,1630));
            assert(Rms(Clip,0,1520,1648)>160. && Peak<11000);
        }
        if (Cue==Event::Catch || Cue==Event::Spill)
        {
            const bool Caught=Cue==Event::Catch;
            assert((Rms(Clip,0,36,132)>330.)==Caught);
            assert((Rms(Clip,0,401,578)>650.)!=Caught);
            if (!Caught)
                assert(Rms(Clip,0,157,207)>3100. && Rms(Clip,0,775,933)>170.);
        }
        if (Cue==Event::Call)
        {
            const double Quiet=Rms(Clip,1,391,447);
            for (int At:{51,492}) assert(Rms(Clip,1,At,At+59)>5.*Quiet);
        }
        if (Cue==Event::Tear)
        {
            assert(Rms(Clip,1,90,276)>1600.);
            for (int At:{590,932,1350,1620,2045})
                assert(Rms(Clip,1,At,At+45)>270.);
        }
        if (Cue==Event::Scuffle) assert(R>1.3*L);
        if (Cue==Event::Latch) assert(Rms(Clip,1,480,530)>2.*Rms(Clip,1,352,448));
        Seen.push_back(std::move(Clip));
    }
}
