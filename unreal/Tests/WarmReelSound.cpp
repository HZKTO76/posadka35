// №37. Вывод CSV или одного события по имени в PCM16 LR 48 кГц.
// Как в объединённой единице компиляции UE, объявить движение ключа
// до звуковой функции Keys. Обе подсистемы должны компилироваться вместе.
#include "PosadkaWarmStage.h"
#include "PosadkaWarmSound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using PosadkaWarm::Event;
using PosadkaWarm::Foley::Sound;
using PosadkaCafe::WindowSound::Pcm;

double Rms(const Pcm& Track,int Start,int End,int Side)
{
    double Sum=0.;
    for (int I=48*Start;I<48*End;++I)
    {
        const double V=Track.at(2*I+Side);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Start)*48));
}

// В том числе участки без шума, чтобы после склейки не запустился
// вокзальный гудок из ветки по умолчанию.
void VerifyCuts()
{
    using PosadkaWarm::Phase;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3})
    {
        PosadkaWarm::Take V;
        V.Cut(Phase::Choose);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Greeting);
        const Event Expected[]={Event::Greeting,Event::Unbox,Event::Ponder,Event::Vow,Event::Call,Event::Squint,
            Pick==1 ? Event::Erase:Event::TakeOne,Event::Watch};
        size_t At=0;
        for (int I=0;I<36*Hz && V.Filming();++I)
        {
            const bool Quiet=V.Now==Phase::Edit;
            assert(V.Audible()!=Quiet);
            if (!V.T && !Quiet)
            {
                assert(At<std::size(Expected) && V.Sound()==Expected[At]);
                const auto Audio=Sound(V.Sound());
                const auto Frames=std::lround(V.Duration(V.Now)*48000.);
                if (V.Now==Phase::Ponder) assert(Audio.empty());
                else assert(Audio.size()==size_t(2*Frames));
                ++At;
            }
            V.Advance(1./Hz,V.Now==Phase::Edit ? Pick:0,false);
        }
        assert(V.Now==Phase::Wait && V.Pick==Pick && At==std::size(Expected));
    }
}

void Verify(const Pcm& Track,Event Cue,int Side)
{
    const auto Level=[&](int A,int B){return Rms(Track,A,B,Side);};
    switch (Cue)
    {
    case Event::Greeting:
        assert(Level(90,144)>1400. && !Level(230,2300) && Level(2450,2800)>480.);
        break;
    case Event::Unbox:
        assert(Level(60,430)>620. && Level(1300,1700)>190. && !Level(3100,4300));
        assert(Level(2040,2540)>490. && Level(4450,4790)>490.);
        for (int At:{1940,2630,4310,4950})
            assert(Level(At,At+15)>745.);
        break;
    case Event::Vow:
        assert(Level(2440,2470)>2.*Level(2000,2300));
        break;
    case Event::Call:
        for (int Hz:{30,60,120}) for (int At:{0,540,1860,1960,2020,2110,2450})
        {
            const int Frame=At*Hz/1000;
            const int Start=Frame*(48000/Hz);
            int Peak=0;
            for (int I=Start;I<Start+2*(48000/Hz);++I)
                Peak=std::max(Peak,std::abs(int(Track[2*I+Side])));
            assert(Peak>(At==2110 ? 2300:450));
        }
        assert(Level(0,1)>0. && Level(35,273)>1200. && !Level(355,540));
        assert(Level(568,805)>1200. && !Level(1150,1860) && Level(2390,2740)>390.);
        // Импульсы проверяем независимо от сетки кадров. Натяг кольца
        // звучит сильнее, чем колебание после переноса к ладони.
        assert(Level(1860,1875)>420.);
        assert(Level(1960,1967)>2.*Level(1944,1959));
        assert(Level(2020,2036)>3.*Level(2000,2020));
        assert(Level(2110,2121)>3.*Level(2090,2110));
        assert(Level(2450,2457)>Level(2427,2447));
        assert(Level(2110,2121)>Level(2450,2461));
        break;
    case Event::Squint:
        assert(Level(13,22)>590. && !Level(100,1010) && Level(1150,1510)>260. && !Level(1865,2350));
        break;
    case Event::TakeOne:
        for (int At:{96,518}) assert(Level(At,At+11)>2.*Level(At-50,At));
        assert(Level(3410,3540)>1.6*Level(2700,3110));
        break;
    case Event::Erase:
        assert(Level(179,436)>500. && Level(878,920)>850. && !Level(1120,1640));
        assert(Level(3110,3610)>2.*Level(1770,1980));
        break;
    case Event::Watch:
        assert(Level(1370,1700)>1.3*Level(280,730) && Level(2530,2810)>1.3*Level(3600,4160));
        break;
    default:assert(false);
    }
}
}

int main(int argc,char** argv)
{
    struct Clip { Event Cue;const char* Name;int Ms; };
    constexpr Clip Clips[]={
        {Event::Greeting,"Greeting",3600},{Event::Unbox,"Unbox",5200},
        {Event::Vow,"Vow",3200},{Event::Call,"Call",3200},
        {Event::Squint,"Squint",2350},{Event::TakeOne,"TakeOne",3800},
        {Event::Erase,"Erase",3800},{Event::Watch,"Watch",4600}};
    if (argc>2) return 2;
    if (argc==1) VerifyCuts();
    if (argc==1) std::puts("name,duration_ms,frames,peak,rms_l,rms_r");
    for (const auto& C:Clips)
    {
        if (argc>1 && std::string_view(argv[1])!=C.Name) continue;
        const auto Audio=Sound(C.Cue);
        if (argc==2) return std::fwrite(Audio.data(),sizeof(int16_t),Audio.size(),stdout)==Audio.size() ? 0:1;
        const PosadkaSound::Master Blank;
        assert(Audio==Sound(C.Cue,&Blank) && Audio.size()==size_t(C.Ms)*96);
        int Peak=0;
        for (const auto V:Audio) Peak=std::max(Peak,std::abs(int(V)));
        const double L=Rms(Audio,0,C.Ms,0),R=Rms(Audio,0,C.Ms,1);
        std::printf("%s,%d,%zu,%d,%.2f,%.2f\n",C.Name,C.Ms,Audio.size()/2,Peak,L,R);
        std::fflush(stdout);
        assert(Peak>2400 && Peak<24000 && L>120. && R>120. && std::abs(L-R)>1.);
        for (int Ch:{0,1})
        {
            assert(!Rms(Audio,C.Ms-8,C.Ms,Ch));
            Verify(Audio,C.Cue,Ch);
        }
    }
    return argc==1 ? 0:2;
}
