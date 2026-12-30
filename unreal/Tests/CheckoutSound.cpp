// №33. Проверяем окна звука по отсчётам и ближайший кадр ввода.
// Без аргументов выводит CSV, по имени события — PCM16 LR.
#include "../Source/Posadka35/PosadkaCheckoutSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaCheckout::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Begin,int End,int Ch)
{
    double Sum=0.;
    for (int Frame=48*Begin;Frame<48*End;++Frame)
    {
        const double V=Clip.at(2*Frame+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

void Marks(const Pcm& Clip,Event E)
{
    const int At=CueMs(E);
    if (At)
    {
        // Рабочая команда начинается точно в нужную миллисекунду.
        for (int Ch:{0,1})
        {
            assert(Rms(Clip,At-42,At,Ch)==0.);
            assert(Rms(Clip,At,At+1,Ch)>150.);
            assert(Rms(Clip,At,At+35,Ch)>1000.);
        }
        for (int Hz:{30,60,120})
        {
            const int Step=48000/Hz;
            const int Visible=(At*48+Step-1)/Step;
            const auto Begin=Clip.begin()+2*(Visible-1)*Step;
            const auto End=Clip.begin()+2*Visible*Step;
            assert(std::all_of(Begin,Clip.begin()+96*At,[](auto X){return X==0;}));
            assert(std::any_of(End,End+2*Step,[](int X){return std::abs(X)>1100;}));
        }
    }
    if (E==Event::Alarm)
    {
        assert(Rms(Clip,200,400,0)>Rms(Clip,200,400,1));
        assert(Rms(Clip,650,830,1)>Rms(Clip,650,830,0));
        for (int I:{850,1400,1819,2115}) assert(Rms(Clip,I,I+32,0)>400.);
    }
    if (E==Event::Impact)
        for (int I:{42,417,918}) assert(Rms(Clip,I,I+40,0)>1200.);
    if (E==Event::Bus || E==Event::Wheels || E==Event::Laundry)
    {
        using Prior=PosadkaFamiliar::Foley::Event;
        const auto Source=PosadkaFamiliar::Foley::Sound(E==Event::Bus ? Prior::Bus:
            E==Event::Laundry ? Prior::Laundry:Prior::Wheels);
        assert(std::equal(Source.begin(),Source.end(),Clip.begin()+96*124));
    }
    if (E==Event::Clear)
    {
        assert(Rms(Clip,21,61,0)>Rms(Clip,21,61,1));
        assert(Rms(Clip,267,307,1)>Rms(Clip,267,307,0));
        assert(Rms(Clip,1860,2100,0)>800.);
    }
    if (E==Event::Home)
        for (int I:{355,653,925,1178,1503}) assert(Rms(Clip,I,I+42,1)>450.);
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Alarm","Shutter","Impact","Bag","Front","Bus",
        "Laundry","Kitchen","Wheels","Ramp","Clear","Home"};
    constexpr int Times[]={0,1350,0,0,1250,1550,1800,1400,1700,1300,0,0};
    constexpr int Duration[]={2600,1900,1350,1200,2500,2500,2500,2500,2500,2500,2300,1900};
    constexpr int Count=int(Event::Home)+1;
    static_assert(std::size(Times)==Count && std::size(Duration)==Count && std::size(Names)==Count);
    if (argc>1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<Count;++I)
            if (std::string_view(argv[1])==Names[I])
            {
                const auto Clip=Sound(Event(I));
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    for (int I:{-1,Count}) assert(!CueMs(Event(I)) && Sound(Event(I)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,frame30,frame60,frame120");
    for (int I=0;I<Count;++I)
    {
        const auto Clip=Sound(Event(I));
        const int At=CueMs(Event(I)),Span=Duration[I];
        assert(At==Times[I] && Clip.size()==size_t(96*Span) && Clip==Sound(Event(I)));
        int Peak=0;
        for (int V:Clip) Peak=std::max(Peak,std::abs(V));
        const auto Left=Rms(Clip,0,Span,0),Right=Rms(Clip,0,Span,1);
        const auto Frame=[At](int Hz){return At ? (At*Hz+999)/1000:-1;};
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d,%d\n",
            I,Names[I],Span,Clip.size()/2,Peak,Left,Right,At,Frame(30),Frame(60),Frame(120));
        assert(Peak>2000 && Peak<24000 && Left>80. && Right>80.);
        for (int Ch:{0,1})
            assert(!Rms(Clip,0,5,Ch) && !Rms(Clip,Span-10,Span,Ch));
        Marks(Clip,Event(I));
    }
}
