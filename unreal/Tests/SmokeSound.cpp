// Из unreal/ — CLIPS=1 bash Tests/SmokeSound.sh Saved/SmokeSound
#include "../Source/Posadka35/PosadkaSmokeSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaSmoke::Cue;
using PosadkaSmoke::Sound;
using Pcm=std::vector<int16_t>;
constexpr int Ms=96;
constexpr struct Entry { const char* Name; Cue Event; int End; } List[]={
    {"ring",Cue::Ring,2000},{"roma",Cue::Roma,4800},{"neighbours",Cue::Neighbours,4800},
    {"bag",Cue::Bag,1400},{"fire",Cue::Fire,4000},{"signal",Cue::Signal,650},
    {"cough",Cue::Cough,1200},{"safe",Cue::Safe,2500},{"ward",Cue::Ward,3000}};

int Peak(const Pcm& Wave,int Begin,int End)
{
    int High=0;
    for (int I=Begin*Ms;I<End*Ms;++I) High=std::max(High,std::abs(int(Wave.at(I))));
    return High;
}
double Rms(const Pcm& Wave,int Begin,int End,int Channel=0)
{
    double Sum=0.;
    for (int I=Begin*Ms+Channel;I<End*Ms;I+=2)
    {
        const double V=Wave.at(I);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48*(End-Begin)));
}

void Check()
{
    assert(Sound(Cue{-1}).empty());
    std::puts("event,duration_ms,peak,rms_l,rms_r,edge_delta_l,edge_delta_r");
    for (const auto& E:List)
    {
        const auto S=Sound(E.Event);
        assert(int(S.size())==E.End*Ms && S==Sound(E.Event));
        const int Max=Peak(S,0,E.End);
        const double L=Rms(S,0,E.End),R=Rms(S,0,E.End,1);
        const auto Gap=[&](int C){return std::abs(int(S[C])-int(S[S.size()-2+C]));};
        std::printf("%s,%d,%d,%.2f,%.2f,%d,%d\n",E.Name,E.End,Max,L,R,Gap(0),Gap(1));
        assert(Max<28000 && Max>3800 && std::min(L,R)>145.);
        if (E.Event!=Cue::Fire) assert(!Peak(S,0,1) && !Peak(S,E.End-1,E.End));
        switch (E.Event)
        {
        case Cue::Ring:
            assert(!Peak(S,675,1130) && L>R);
            for (int Start:{7,380,1134,1507}) assert(Peak(S,Start,Start+280)>4500);
            break;
        case Cue::Roma:
        {
            const auto Other=Sound(Cue::Neighbours);
            assert(std::equal(S.begin(),S.begin()+1200*Ms,Other.begin()));
            assert(Peak(S,1370,1395)>4000 && Rms(S,3350,3900)>800.);
            assert(Rms(S,3350,3900)>Rms(Other,3350,3900));
            break;
        }
        case Cue::Neighbours:
            assert(Peak(S,2626,2642)>6300 && Peak(S,3381,3391)>4500);
            assert(Rms(S,1570,1730)>3.*Rms(S,3140,3370));
            break;
        case Cue::Bag:
            assert(Rms(S,235,580,1)>Rms(S,235,580));
            assert(Peak(S,833,853)>5300 && Peak(S,1153,1173)>4100);
            break;
        case Cue::Fire:
            assert(Gap(0)<220 && Gap(1)<220);
            for (int N=0;N<4000;N+=80) for (int C:{0,1})
                assert(Rms(S,N,N+80,C)>420. && Rms(S,N,N+80,C)<1780.);
            break;
        case Cue::Signal:
            assert(Peak(S,40,54)>5200 && Peak(S,318,332)>3900 && R>L);
            break;
        case Cue::Cough:
            assert(R>L && Peak(S,232,426)>6300 && Peak(S,629,838)>5700);
            break;
        case Cue::Safe:
            assert(Rms(S,1720,2000)>3.*Rms(S,204,680) && L>R);
            break;
        case Cue::Ward:
            for (int At:{1230,1969,2708}) assert(Rms(S,At,At+99)>9.*Rms(S,At-99,At));
            break;
        }
    }
    const auto Loop=Sound(Cue::Fire);
    // Сигнал и кашель поверх огня, в том числе прямо на стыке.
    for (Cue Alert:{Cue::Cough,Cue::Signal})
    {
        const auto Voice=Sound(Alert);
        for (int Hz:{30,60,120}) for (int Frame:{1,2,7,13})
        {
            const int Back=Frame*96000/Hz;
            for (size_t I=0;I<Voice.size();++I)
                assert(std::abs(int(Voice[I])+Loop[(I+Loop.size()-Back)%Loop.size()])<30000);
        }
    }
}
}

int main(int argc,char** argv)
{
    if (argc==1) {Check();return 0;}
    if (argc!=2) return 2;
    for (const auto& E:List) if (std::string_view(argv[1])==E.Name)
    {
        const auto Out=Sound(E.Event);
        return std::fwrite(Out.data(),2,Out.size(),stdout)==Out.size() ? 0:1;
    }
    return 2;
}
