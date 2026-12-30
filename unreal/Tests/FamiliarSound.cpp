// №32. Без аргументов проверяет все события, по имени или номеру выдаёт PCM16 LR.
#include "../Source/Posadka35/PosadkaFamiliarSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaFamiliar::Foley;

double Rms(const std::vector<int16_t>& A,int Ch,int Start,int End)
{
    double Sum=0.;
    for (int I=Start*48;I<End*48;++I)
    {
        const double Value=A.at(2*I+Ch);
        Sum+=Value*Value;
    }
    return std::sqrt(Sum/((End-Start)*48));
}

void Timing(const std::vector<int16_t>& Clip,Event Cue)
{
    auto Right=[&](int Begin,int End){return Rms(Clip,1,Begin,End);};
    switch (Cue)
    {
    case Event::Ring:
        assert(Right(145,322)>800. && Right(568,700)==0. && Right(844,983)>800.);
        break;
    case Event::Lift:
        assert(Right(98,121)>Right(282,311) && Right(246,269)>Right(341,400));
        break;
    case Event::Knock:
        assert(Right(44,96)>800. && Right(291,524)==0. && Right(524,575)>1100.);
        assert(Rms(Clip,0,44,96)>Right(44,96)*1.15);
        break;
    case Event::Bus:
        assert(Right(65,187)>1000. && Right(295,388)==0. && Right(447,543)>1000.);
        break;
    case Event::Wheels:
        for (int At:{33,166,677,810}) assert(Right(At,At+35)>1.8*Right(440,645));
        break;
    case Event::Laundry:
        assert(Right(23,73)>2.*Right(410,693) && Right(866,1204)>200.);
        break;
    case Event::Static:
        assert(Right(37,132)>800. && Right(249,353)==0. && Right(401,513)>800.);
        break;
    case Event::Hangup:
        assert(Right(87,205)>1300. && Right(242,283)==0. && Right(411,442)>150.);
        break;
    }
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Ring","Lift","Knock","Bus","Wheels","Laundry","Static","Hangup"};
    constexpr int Length[]={1400,460,800,800,1300,1500,660,600};
    constexpr int Count=sizeof(Names)/sizeof(*Names);
    static_assert(Count==int(Event::Hangup)+1 && Count==sizeof(Length)/sizeof(*Length));
    if (argc!=1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<Count;++I)
            if (std::string_view(argv[1])==Names[I] || std::string_view(argv[1])==std::to_string(I))
            {
                const auto Clip=Sound(Event(I));
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r");
    for (int I=0;I<Count;++I)
    {
        const auto Clip=Sound(Event(I));
        assert(Clip.size()==size_t(Length[I])*96 && Length[I]<1600 && Clip==Sound(Event(I)));
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const auto L=Rms(Clip,0,0,Length[I]),R=Rms(Clip,1,0,Length[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Length[I],Clip.size()/2,Peak,L,R);
        assert(Peak>1250 && Peak<23500 && L>80. && R>80.);
        for (int Ch:{0,1})
            assert(Rms(Clip,Ch,0,5)==0. && Rms(Clip,Ch,Length[I]-10,Length[I])==0.);
        Timing(Clip,Event(I));
    }
}
