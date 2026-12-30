// DawnSound [0..7] отдаёт один клип PCM16 LR. Без аргументов тест и CSV.
#include "../Source/Posadka35/PosadkaDawnSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaDawn::Foley;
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
    constexpr const char* Names[]={"Knock","Paper","Fare","Foundry","Speaker","Bird","Record","Answer"};
    constexpr int Length[]={2350,1900,2200,2300,2100,950,1000,1100};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::Answer)+1);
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
        assert(Ms==Length[I]);
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        for (const auto& Earlier:Seen) assert(Clip!=Earlier);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Ms),R=Rms(Clip,1,0,Ms);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Ms,Clip.size()/2,Peak,L,R);
        assert(L>=80 && R>=80 && Peak>1500 && Peak<25000);
        if (Cue==Event::Knock || Cue==Event::Answer)
        {
            const int Near=Cue==Event::Knock ? 0:1;
            const int First=Near ? 180:260;
            for (int At:{First,First+280})
            {
                const auto Strike=Rms(Clip,Near,At,At+39);
                assert(Strike>3.*Rms(Clip,Near,At-52,At) && Strike>1.18*Rms(Clip,1-Near,At,At+39));
            }
            if (!Near) assert(Rms(Clip,0,1410,1670)>460.);
        }
        if (Cue==Event::Paper)
            assert(Rms(Clip,0,198,372)>680. && Rms(Clip,1,1134,1190)>620.);
        if (Cue==Event::Fare || Cue==Event::Speaker)
        {
            assert(Rms(Clip,0,133,193)>1090.);
            if (Cue==Event::Fare)
                for (int At:{852,1081,1261,1458}) assert(Rms(Clip,1,At,At+91)>465.);
            else assert(Rms(Clip,1,922,966)>Rms(Clip,0,922,966));
        }
        if (Cue==Event::Foundry)
        {
            for (int At:{240,530})
                assert(Rms(Clip,1,At,At+71)>3.*Rms(Clip,1,At-61,At));
            assert(Rms(Clip,0,1413,1609)>590.);
        }
        if (Cue==Event::Bird) assert(Rms(Clip,1,240,296)>1300.);
        if (Cue==Event::Record)
            assert(Rms(Clip,1,50,89)>620. && Rms(Clip,0,584,715)>260.);
        Seen.push_back(std::move(Clip));
    }
}
