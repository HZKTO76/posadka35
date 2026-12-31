// №64. Одна запись с камеры и отдельно мастер игрока. Стерео PCM16 LR 48 кГц.
#pragma once
#include "PosadkaCinemaRun.h"
#include "PosadkaLetterSound.h"
#include "PosadkaMarketSound.h"

namespace PosadkaCinema::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),PlayMs=2*BeatMs;
inline constexpr int PaperMs=1600,LaughMs=4000,FadeMs=50;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Parts()*BeatMs;}
inline bool Music(const Take& V){return V.Now==Phase::Play && (!V.Friend || !(V.Seen&1));}
inline int Frame(double Time)
{
    if (!std::isfinite(Time)) return 0;
    return int(std::llround(std::clamp(Time,0.,2.*Seconds)*48000.));
}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Add;
using Cafe::Air;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Pcm;
using Cafe::Place;
using Cafe::Rate;
using Cafe::Soft;
using Cafe::Tau;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMothersYard::Foley::Detail::Letter;

// Проектор над последним рядом. У корпуса слышны вентилятор и слабое
// биение втулки. По другую сторону зала остаётся отражение в стене.
inline Pcm Booth(int Span)
{
    Pcm Out(Span*Ms*2);
    Air Fan,Vent,Bearing;
    double PrevL=0.,PrevR=0.,Rotor=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=6)
    {
        const double Fade=Soft(N-8*Ms,74*Ms)*Soft((Span-8)*Ms-N,94*Ms);
        const double Spin=Bearing.Band(Noise(N+72131),.001,.005);
        Rotor+=6.*Tau*(29.65+3.*Spin)/Rate;
        const double Motor=117.*std::sin(6.*Rotor)+82.*std::sin(2.*Rotor);
        const double Hub=std::max(0.,std::sin(Rotor)-.83);
        const double Draft=(465.+2320.*Hub)*Fan.Band(Noise(N+81883),.06,.76);
        const double Room=821.*Vent.Band(Noise(N+57139),.009,.18);
        const double A=Fade*(.56*(Motor+Draft)+Room),B=Fade*(Motor+Draft+.48*Room);
        for (int I=0;I<6;++I)
        {
            Out[2*(N+I)]=Add(0,PrevL+(A-PrevL)*I/6.);
            Out[2*(N+I)+1]=Add(0,PrevR+(B-PrevR)*I/6.);
        }
        PrevL=A;PrevR=B;
    }
    return Out;
}

// Два неровных выдоха у камеры. Вначале прорывается воздух, потом
// отзывается горло. Второй короче и ниже. Без слов и привязки к актёру.
inline void Chuckle(Pcm& Out)
{
    Place(Out,LaughMs-95,93,.61,[Inhale=Air{}](int N) mutable
    {
        return 1670.*Inhale.Band(Noise(N+5521),.044,.37)*Soft(N,64*Ms)*Soft(93*Ms-N,19*Ms);
    });
    for (bool Second:{false,true})
    {
        const int At=LaughMs+(Second ? 329:0),Span=Second ? 247:284;
        Place(Out,At,Span,.61,[=,Airway=Air{},Chest=Air{},Flutter=Air{},Pulse=0.](int N) mutable
        {
            const double W=Noise(N+97*At);
            const double Push=Soft(N,31*Ms)*Soft(Span*Ms-N,(Span-57)*Ms);
            const double Jitter=Flutter.Band(W,.00063,.0043);
            Pulse+=Tau*((Second ? 96.:113.)+46.*Push+128.*Jitter+25.*W)/Rate;
            const double Airflow=Airway.Band(W,.075,.48);
            const double Throat=Chest.Band(W,.013,.091);
            const double Rasp=.71*std::sin(Pulse)+.36*std::sin(2.*Pulse)+.23*std::sin(4.*Pulse);
            const double Breath=(1660.+790.*std::sin(Pulse))*Airflow+4330.*Throat;
            return (Second ? .82:1.)*Push*(Breath+1850.*Rasp*Soft(N,72*Ms));
        });
    }
    Place(Out,LaughMs+563,138,.61,[Airway=Air{}](int N) mutable
    {
        return 1160.*Airway.Band(Noise(N+11239),.06,.49)*Soft(N,32*Ms)*Soft(138*Ms-N,101*Ms);
    });
}

// Слабый шум микрофона, конверт на столе и два смешка записаны на
// одном канале диска. При отключении музыки его уровень не меняется.
inline Pcm CameraTrack()
{
    auto Out=Booth(PlayMs);
    Place(Out,43,PlayMs-84,.24,[Hiss=Air{}](int N) mutable
    {
        return 251.*Hiss.Band(Noise(N+30973),.052,.73);
    });
    Letter(Out,PaperMs,507,-.57,1.24);
    Tap(Out,PaperMs+353,-.56,.38,165.);
    Chuckle(Out);
    return Out;
}

inline Pcm Playback(const Take& V,const PosadkaSound::Master* Master)
{
    static const auto Disc=CameraTrack();
    auto Out=Disc;
    const int At=Frame(V.Lock);
    if (Music(V) && Master && Master->Ready())
    {
        // Тот же участок, что у ДК. При нажатии продолжаем от текущего
        // кадра, сводим только усилитель музыкальной дорожки на ноль.
        constexpr int Count=PlayMs*Ms;
        Pcm Track(Count*2);
        Master->OnTheBet(Track.data(),Count,8.41);
        for (int N=0;N<Count;++N)
        {
            const double Cut=V.Hit && !V.Friend ? 1.-Soft(N-At,FadeMs*Ms):1.;
            const double Gain=.92*Cut*Soft(N-8*Ms,39*Ms)*Soft(Count-N-8*Ms,97*Ms);
            for (int Ch:{0,1}) Out[2*N+Ch]=Add(Out[2*N+Ch],Gain*Track[2*N+Ch]);
        }
    }
    if (V.Hit && V.Friend && At<(PlayMs-283)*Ms)
    {
        // Двойной ход защёлки стоп-кадра. Диск продолжает играть.
        Tap(Out,At/Ms+9,.47,.54,601.,true);
        Tap(Out,At/Ms+27,.47,.38,372.);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Master=nullptr)
{
    using namespace Detail;
    if (V.Now==Phase::Play) return Playback(V,Master);
    if (!SpanMs(V)) return {};
    auto Out=Booth(SpanMs(V));
    switch (V.Now)
    {
    case Phase::Entry:
        if (V.Sale==1 && !V.Shared) Letter(Out,322,591,-.43,.78);
        else Rustle(Out,311,742,.53,.79);
        Tap(Out,BeatMs+344,.26,.36,329.);
        Tap(Out,2*BeatMs+320,.39,.44,157.,true);
        break;
    case Phase::Found:
        Tap(Out,113,V.Friend ? .48:-.48,.38,543.);
        Rustle(Out,BeatMs+314,551,V.Friend ? -.43:.43,.72);
        break;
    case Phase::Miss:
        Tap(Out,107,V.Friend ? .48:-.48,.41,175.);
        Rustle(Out,617,546,.54,.73);
        break;
    case Phase::Export:
        Tap(Out,209,-.32,.48,341.);
        Tap(Out,BeatMs+174,.26,.35,242.,true);
        if (V.Pick==1) Tap(Out,BeatMs+418,.26,.23,649.);
        if (V.Pick==3) Tap(Out,BeatMs+500,-.26,.41,242.,true);
        Rustle(Out,2*BeatMs+429,704,.47,.82);
        break;
    default:break;
    }
    return Out;
}

// При попадании обновляется уже звучащий отрезок Play. Новая очередь
// начинается от того же кадра с нарастанием за 8 мс, пока старая стихает.
inline void Resume(std::vector<int16_t>& Track,const Take& V)
{
    if (V.Now!=Phase::Play) return;
    const auto First=std::min(Track.size(),2*size_t(Frame(V.T)));
    if (!First) return;
    Track.erase(Track.begin(),Track.begin()+First);
    constexpr int Fade=8*48;
    for (int I=0;I<std::min(Fade,int(Track.size()/2));++I)
        for (int Ch:{0,1}) Track[2*I+Ch]=int16_t(int(Track[2*I+Ch])*I/Fade);
}
}
