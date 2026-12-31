// №65. Берег Кубены. Стерео PCM16 LR, 48 кГц. Без музыкальной дорожки.
#pragma once
#include "PosadkaHeirRun.h"
#include "PosadkaCinemaSound.h"
#include "PosadkaSmokeSound.h"

namespace PosadkaHeir::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),PlayMs=2*BeatMs;
inline constexpr int FirstMs=400,InhaleMs=3300,RepeatMs=4000;
static_assert(BeatMs==2400 && RepeatMs+704<PlayMs);
inline int SpanMs(const Take& V){return V.Now==Phase::Play ? PlayMs:V.Parts()*BeatMs;}

namespace Detail
{
namespace Film=PosadkaCinema::Foley;
namespace River=PosadkaCafe::WindowSound;
using River::Add;
using River::Air;
using River::Ms;
using River::Noise;
using River::Pcm;
using River::Place;
using River::Rate;
using River::Soft;
using River::Tau;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaSmoke::YardNoise::Buzz;

// Низкий гул течения у опоры переходит в дробный всплеск у камней.
// Порывы ветра слышны в ветках над левым плечом.
inline Pcm Riverbank(int Span,int Seed)
{
    Pcm Out(2*Span*Ms);
    Air Gust,Leaves,Stream,Wind,Ripple;
    double A=0.,B=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=4)
    {
        const double Gate=Soft(N-8*Ms,98*Ms)*Soft((Span-8)*Ms-N,152*Ms);
        const double Breeze=std::abs(Gust.Band(Noise(Seed+N),.00008,.0012));
        const double Airflow=Wind.Band(Noise(Seed+N+5471),.007,.074);
        const double Branch=Leaves.Band(Noise(Seed-N+8321),.22,.73);
        const double Water=Stream.Band(Noise(Seed+N+98371),.021,.197);
        const double Spray=Ripple.Band(Noise(Seed-N+21571),.09,.57);
        const double Shore=(1381.+24940.*Breeze)*Airflow+(318.+9670.*Breeze)*Branch;
        const double Wave=987.*Water+(361.+1371.*std::abs(Water))*Spray;
        const double Left=Gate*(Shore+.39*Wave),Right=Gate*(.34*Shore+Wave);
        for (int I=0;I<4;++I)
        {
            Out[2*(N+I)]=Add(0,A+(Left-A)*I/4.);
            Out[2*(N+I)+1]=Add(0,B+(Right-B)*I/4.);
        }
        A=Left;B=Right;
    }
    // Рябь разбивается на отдельные пузырьки, частота растёт при всплытии.
    for (int At=243+Seed%516;At+641<Span;At+=1137+int(399.*Noise(Seed+At)))
    {
        const double Side=.62+.29*Noise(Seed+At+341);
        Place(Out,At,621,Side,[At,Wash=Air{}](int I) mutable
        {
            return 1450.*Wash.Band(Noise(I+79*At),.038,.29)*Soft(I,152*Ms)*Soft(621*Ms-I,482*Ms);
        });
        for (int J=0;J<8;++J)
        {
            const double BubbleHz=911.+607.*Noise(Seed+At+37*J);
            Place(Out,At+74+59*J+int(31.*Noise(Seed-At+J)),56,Side,[=](int I)
            {
                const double T=double(I)/Rate;
                return 1290.*std::sin(Tau*BubbleHz*T*(1.+2.4*T))*std::exp(-T/.012);
            });
        }
    }
    return Out;
}

// Из №64 берём изолированный звук с камеры без шума кинобудки.
// Вместе с обоими выдохами сохраняем предшествующий им короткий вдох.
inline const Pcm& Recording()
{
    static const auto Clip=[]()
    {
        Pcm Reel(Film::PlayMs*96);
        Film::Detail::Chuckle(Reel);
        const auto Begin=Reel.begin()+(Film::LaughMs-96)*96;
        return Pcm(Begin,Begin+800*96);
    }();
    return Clip;
}

// Отдельно сводим фон берега. В первом фрагменте слышны только два
// выдоха. После перемотки Рома просит включить и предшествующий вдох.
inline void Replay(Pcm& Out,int At,int Start,int Length)
{
    const auto& Clip=Recording();
    for (int I=-67*Ms;I<(Length+84)*Ms;++I)
    {
        const double Ramp=Soft(I+67*Ms,67*Ms)*Soft((Length+84)*Ms-I,84*Ms);
        for (int Ch:{0,1})
        {
            auto& Value=Out[2*(At*Ms+I)+Ch];
            const double Sound=I>=0 && I<Length*Ms ? Clip[2*(Start*Ms+I)+Ch]:0.;
            Value=Add(0,(1.-.82*Ramp)*Value+Sound);
        }
    }
}

inline Pcm Listen(const Take& V)
{
    static const auto Normal=[]()
    {
        auto Out=Riverbank(PlayMs,8741);
        Tap(Out,54,.04,.32,443.);
        Replay(Out,FirstMs,96,704);
        // Небольшой щелчок отмечает окно ввода даже при промахе.
        Tap(Out,BeatMs,.02,.37,750.);
        return Out;
    }();
    auto Out=Normal;
    if (V.Hit)
    {
        const int At=std::isfinite(V.Lock) && V.Lock>=0. ?
            int(std::lround(std::min(2.8,V.Lock)*1000.)):BeatMs;
        // Фиксатор опускается после смены очередей. Шорох большого
        // пальца и щелчок отпускания заканчиваются до начала вдоха.
        Tap(Out,At+10,-.08,.46,263.);
        Rustle(Out,At+33,216,.07,.94);
        Tap(Out,At+213,-.08,.21,493.);
        Replay(Out,InhaleMs,1,95);
        Replay(Out,RepeatMs,96,704);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (V.Now==Phase::Play) return Listen(V);
    if (!SpanMs(V)) return {};
    auto Out=Riverbank(SpanMs(V),74363*int(V.Now));
    switch (V.Now)
    {
    case Phase::Entry:
        Rustle(Out,184,749,.46,.88);
        if (V.Copy==2) Tap(Out,975,.38,.48,157.,true);
        if (V.Copy==3) Tap(Out,BeatMs+381,.12,.42,493.);
        Tap(Out,2*BeatMs+997,.06,.37,481.);
        break;
    case Phase::Miss:
        Tap(Out,85,.12,.32,371.);
        Rustle(Out,332,557,.08,.72);
        break;
    case Phase::Found:
        Rustle(Out,94,609,-.08,.82);
        Tap(Out,BeatMs+93,.15,.28,331.);
        Rustle(Out,3*BeatMs+318,691,-.39,.94);
        break;
    case Phase::Copying:
        Tap(Out,282,.16,.46,363.);
        if (V.Pick==2) Rustle(Out,604,841,.43,.97);
        else
        {
            if (V.Pick==3) Tap(Out,648,-.12,.37,415.);
            Rustle(Out,BeatMs+339,612,-.13,.84);
            Tap(Out,BeatMs+968,-.09,.24,397.);
        }
        break;
    case Phase::Call:
        Buzz(Out,31,359,-.53);
        Buzz(Out,541,261,-.53);
        Tap(Out,815,-.51,.32,548.);
        Tap(Out,3*BeatMs-451,-.51,.26,428.);
        break;
    default:break;
    }
    return Out;
}

// Меняем очередь только при перемотке. За 8 мс, пока старая дорожка
// затихает, новая плавно выходит на полную громкость с текущего кадра.
inline void Resume(std::vector<int16_t>& Track,const Take& V)
{
    if (V.Now!=Phase::Play || !V.Hit) return;
    const auto Offset=std::min(Track.size(),2*size_t(PosadkaCinema::Foley::Frame(V.T)));
    if (!Offset) return;
    Track.erase(Track.begin(),Track.begin()+Offset);
    constexpr int Fade=8*48;
    for (int I=0;I<std::min(Fade,int(Track.size()/2));++I)
        for (int Ch:{0,1}) Track[2*I+Ch]=int16_t(int(Track[2*I+Ch])*I/Fade);
}
}
