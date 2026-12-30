// Из unreal/ — CLIPS=1 bash Tests/RiverSound.sh Saved/River
#include "../Source/Posadka35/PosadkaRiver.h"
#include "../Source/Posadka35/PosadkaRiverSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaRiver::Cue;
using PosadkaRiver::Sound;
using Pcm=std::vector<int16_t>;
constexpr int Samples=96; // 1 мс стерео PCM
constexpr struct Entry { const char* Name; Cue Event; int Duration; } List[]={
    {"weak",Cue::Weak,1200},{"cable",Cue::Cable,480},{"start",Cue::Start,2400},
    {"locker",Cue::Locker,950},{"keys",Cue::Keys,850},{"warning",Cue::Warning,720},
    {"ambush",Cue::Ambush,2100},{"tap",Cue::Tap,130}};

double Rms(const Pcm& Wave,int Begin,int End,int Channel)
{
    double Sum=0;
    for (int I=Begin*Samples+Channel;I<End*Samples;I+=2)
    {
        double V=Wave.at(I);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Begin)*48));
}

int Peak(const Pcm& Wave,int Begin,int End)
{
    int High=0;
    for (int I=Begin*Samples;I<End*Samples;++I)
        High=std::max(High,std::abs(int(Wave.at(I))));
    return High;
}

void Check()
{
    assert(Sound(Cue(900)).empty());
    std::puts("cue,duration_ms,peak,rms_l,rms_r");
    for (const auto& E:List)
    {
        const auto Out=Sound(E.Event);
        assert(int(Out.size())==E.Duration*Samples && Out==Sound(E.Event));
        assert(!Peak(Out,0,1) && !Peak(Out,E.Duration-1,E.Duration));
        const int Top=Peak(Out,0,E.Duration);
        const double L=Rms(Out,0,E.Duration,0),R=Rms(Out,0,E.Duration,1);
        std::printf("%s,%d,%d,%.2f,%.2f\n",E.Name,E.Duration,Top,L,R);
        assert(Top>3500 && Top<30000 && std::min(L,R)>170.);
        switch (E.Event)
        {
        case Cue::Weak:
            assert(Peak(Out,502,511)>2700 && Peak(Out,1040,1050)>2200);
            assert(Rms(Out,90,380,0)>3.*Rms(Out,600,1090,0));
            break;
        case Cue::Cable:
            assert(Peak(Out,302,318)>Peak(Out,72,91));
            break;
        case Cue::Start:
            assert(Rms(Out,900,1900,1)>1400. && Rms(Out,2200,2400,0)<Rms(Out,900,1900,0));
            break;
        case Cue::Locker:
            assert(Rms(Out,140,160,0)>Rms(Out,140,160,1) && Rms(Out,604,701,0)<Rms(Out,604,701,1));
            break;
        case Cue::Keys:
        {
            const auto Speaker=PosadkaRow::Call(1);
            const auto Private=PosadkaRow::Call(2);
            for (int At:{375,420,540,706})
            {
                const int I=At+5820;
                assert(Peak(Out,At,At+10)>1700 && Peak(Speaker,I,I+10)>1700);
                assert(!Rms(Private,I,I+10,1));
            }
            assert(R>1.3*L);
            break;
        }
        case Cue::Warning:
            assert(R>1.4*L && Peak(Out,55,72)>4200 && Peak(Out,333,350)>4200);
            break;
        case Cue::Tap:
        {
            assert(L>1.4*R && Peak(Out,2,19)>4100 && Peak(Out,120,130)<400);
            const auto Warning=Sound(Cue::Warning);
            // Нажатие в самый момент предупреждения. Второе нажатие
            // на каждом допустимом игровом кадре, без обрезания хвоста.
            for (int Hz:{30,60,120}) for (int F=1;F<Hz;++F)
            {
                PosadkaRiver::Visit Visit;
                assert(!Visit.Knock(0.));
                if (!Visit.Knock(double(F)/Hz)) continue;
                const int Offset=F*96000/Hz;
                assert(Offset>=int(Out.size()));
                for (int At:{0,Offset}) for (int I=0;I<int(Out.size());++I)
                    assert(std::abs(int(Out[I])+Warning.at(At+I))<30000);
            }
            break;
        }
        case Cue::Ambush:
            assert(Rms(Out,14,37,0)>Rms(Out,14,37,1) && Rms(Out,488,511,0)<Rms(Out,488,511,1));
            assert(Peak(Out,14,35)>9700 && Peak(Out,487,514)>9700 && Peak(Out,1500,2000)>410);
            break;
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
