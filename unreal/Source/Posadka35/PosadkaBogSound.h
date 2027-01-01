// №93. Пустой гараж после сдачи у башни. PCM16 LR 48 кГц.
// У монитора слышны те же события, что на улице. Речи и музыки нет.
#pragma once
#include "PosadkaStairsSound.h"
#include <array>

namespace PosadkaBog::Foley
{
using PosadkaCafe::WindowSound::Pcm;
inline constexpr int StartMs=500,SaveMs=4800,RomaMs=5100,CaseMs=5500;
inline constexpr int SpanMs(int Id){return Id>=41 && Id<=44 ? 6000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaBend::Foley::Detail::Strike;
inline constexpr int FromMs=3000,LengthMs=SaveMs-StartMs;
static_assert(FromMs+LengthMs<=PosadkaStairs::Foley::SpanMs(24));

// Оригинал стерео до фильтра. Единственный источник для колонок и экрана.
inline const Pcm& Excerpt()
{
    static const auto Clip=[]
    {
        const auto Track=PosadkaStairs::Foley::Sound(24);
        const auto First=Track.begin()+2*FromMs*Ms;
        return Pcm(First,First+2*LengthMs*Ms);
    }();
    return Clip;
}

// Вентилятор системного блока справа. Слышны лопасти и люфт втулки.
// Снаружи слева направо проходит машина, в стену проникает только низ.
inline Pcm Garage()
{
    constexpr int Count=SpanMs(41)*Ms;
    Pcm Out(Count*2);
    Air Draft[2],Bearing,Fan,Street;
    double Angle=0.;
    for (int I=0;I<Count;++I)
    {
        const double Fade=Soft(I-5*Ms,116*Ms)*Soft(Count-5*Ms-I,324*Ms);
        const double Spin=17.8+8.*Bearing.Band(Noise(I+6387),.00017,.0011);
        Angle+=Tau*Spin/Rate;
        const double Motor=81.*std::sin(7.*Angle)+43.*std::sin(3.*Angle);
        const double Vent=(498.+61.*std::sin(Angle))*Fan.Band(Noise(I-3781),.024,.175);
        const double Pass=Soft(I-483*Ms,2120*Ms)*Soft(5098*Ms-I,2340*Ms);
        const double Tyres=1520.*Pass*Street.Band(Noise(518301-I),.0021,.037);
        const double Across=Soft(I-1262*Ms,2860*Ms);
        for (int Ch:{0,1})
        {
            const double Room=Draft[Ch].Band(Noise(719374+I+19543*Ch),.008,.085);
            Out[I*2+Ch]=Add(0,Fade*(479.*Room+(Ch ? 1.:.54)*(Motor+Vent)+
                (Ch ? .47+.53*Across:1.-.53*Across)*Tyres));
        }
    }
    // Секундная стрелка ходит и после отключения линии. В железную
    // банку под трубой с небольшим интервалом падают две капли.
    for (int K=0;K<6;++K)
    {
        const int At=276+1000*K;
        Strike(Out,At,-.72,K%2 ? 884.:976.,.123,.011);
        Strike(Out,At+14,-.72,537.,.046,.008);
    }
    for (int At:{1382,1756})
    {
        Place(Out,At,97,-.28,[At](int I)
        {
            const double T=double(I)/Rate;
            return 1240.*std::exp(-74.*T)*std::sin(Tau*(1120.+At%317)*T*(1.+12.*T));
        });
        Strike(Out,At+2,-.28,384.,.059,.041);
    }
    return Out;
}

// Громкая связь сводит оба канала в один. При 48 кГц полоса линии
// примерно 300–3400 Гц. За пределом динамика пики сжимаются плавно.
inline void Playback(Pcm& Out)
{
    const auto& Raw=Excerpt();
    constexpr int Count=LengthMs*Ms;
    Pcm Call(Count);
    Air Line;
    double Low=0.;
    for (int I=0;I<Count;++I)
    {
        const double X=Line.Band(.5*(Raw[2*I]+Raw[2*I+1]),.04,.37);
        Low+=.53*(X-Low);
        Call[I]=Add(0,2.15*Low/(1.+std::abs(Low)/11200.));
    }
    // Ближние динамики и отражения от стола, ворот и задней стены.
    // Ограничиваем хвост тем же окном, что видно на экране.
    const auto Path=[&](int Delay,double Side,double Gain,double Filter)
    {
        Place(Out,StartMs+Delay,LengthMs-Delay,Side,[&Call,Gain,Filter,Y=0.](int I) mutable
        {
            Y+=Filter*(Call[I]-Y);
            return Gain*Y;
        });
    };
    Path(0,-.72,.69,1.);
    Path(0,.73,.71,.94);
    Path(4,.36,.139,.58);
    Path(13,-.85,.125,.37);
    Path(22,.81,.087,.25);
    Path(43,-.61,.064,.19);
    Path(67,.41,.036,.11);

    Strike(Out,StartMs,.37,1362.,.24,.012);
    Strike(Out,StartMs+8,.37,481.,.11,.013);
    Strike(Out,SaveMs,.46,617.,.27,.019);
    Strike(Out,SaveMs+13,.46,1194.,.13,.012);
    Strike(Out,SaveMs+62,.51,247.,.19,.026);
}

// Короткий электронный отклик прочтения. У второго адресата более
// глухой импульс, источники на столе разведены в стерео.
inline void Read(Pcm& Out,bool Case)
{
    const int At=Case ? CaseMs:RomaMs;
    const double Side=Case ? .44:-.31;
    Place(Out,At,258,Side,[Case](int I)
    {
        const double T=double(I)/Rate;
        const double Phase=Tau*(Case ? 879.:1183.)*T*(1.+.093*std::exp(-T*53.));
        return Soft(I,2*Ms)*std::exp(-T*23.)*(3530.*std::sin(Phase)+722.*std::sin(Phase*1.99));
    });
    Strike(Out,At+2,Side,198.,.12,.028);
}
}

// 96 одинаковых интервалов по 2150 стереокадров. Один масштаб для
// обоих каналов сохраняет разницу между шагами и выстрелами.
inline const std::array<float,96>& Peaks()
{
    static const auto Bars=[]
    {
        const auto& Raw=Detail::Excerpt();
        std::array<float,96> Values{};
        constexpr int Width=2*Detail::LengthMs*Detail::Ms/96;
        static_assert(Width==2*2150 && Width*96==2*Detail::LengthMs*Detail::Ms);
        int High=1;
        for (std::size_t I=0;I<Raw.size();++I)
        {
            const auto Level=std::abs(int(Raw[I]));
            auto& Bar=Values[I/Width];
            Bar=std::max(Bar,float(Level));
            High=std::max(High,Level);
        }
        for (auto& Bar:Values) Bar/=float(High);
        return Values;
    }();
    return Bars;
}

inline Pcm Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    auto Out=Detail::Garage();
    if (Id>=42) Detail::Playback(Out);
    if (Id>=43) Detail::Read(Out,false);
    if (Id==44) Detail::Read(Out,true);
    return Out;
}
}
