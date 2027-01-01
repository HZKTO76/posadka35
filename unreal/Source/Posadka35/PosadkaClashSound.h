// №92. Отдельный стереоканал для внешнего плана, салона и выхода из фургона.
// PCM16 LR 48 кГц. Все времена от начала соответствующего плана, мс.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaClash::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// Угловая скорость коленвала меняется с нагрузкой. Поворот единичного
// вектора сохраняет фазу при сбросе газа и не требует таблицы сэмплов.
struct Engine
{
    double X=1.,Y=0.;
    Air Exhaust,Idle;
    double Tick(int I,double Rps,double Load)
    {
        const double Rough=Idle.Band(Noise(I+482419),.00016,.0026);
        const double W=(Rps+34.*Rough)*(.5*Tau/Rate);
        const double A=(1.-W*W)/(1.+W*W),B=2.*W/(1.+W*W);
        const double U=A*X-B*Y;
        Y=A*Y+B*X;
        X=U;
        // У четырёхцилиндрового мотора две вспышки за оборот. Между
        // вспышками слышен низкий гул, на газу проступает шершавый выхлоп.
        const double Fire=2.*X*Y;
        const double Rasp=Exhaust.Band(Noise(I),.006,.070+.105*Load);
        return 183.*Y+411.*Fire+Load*(393.*Fire+319.*Fire*(X*X-Y*Y))+
            (640.+1770.*Load)*(1.+.75*Fire)*Rasp;
    }
};

inline Pcm Pursuit()
{
    constexpr int Duration=8500;
    Pcm Out(Duration*Ms*2);
    Engine Truck,Car;
    Air Tyre[2];
    double Cabin[2]{};
    for (int I=0;I<Duration*Ms;++I)
    {
        const auto Ramp=[I](int At,int Len){return Soft(I-At*Ms,Len*Ms);};
        // Склейки 1001..1004. Двери экранируют высокие частоты. Перед
        // торможением и ударом на основном канале оставляем запас.
        const double Inside=Ramp(2490,80)-Ramp(4070,80)+Ramp(5680,80);
        const double Fade=Ramp(7,101)*(1.-Ramp(7990,498));
        const double Duck=1.-.45*Ramp(3910,268)-.29*Ramp(5010,209)+.28*Ramp(6030,624);
        const double Speed=1.-Ramp(5350,1940);
        const double Gas=Ramp(1420,461)-Ramp(3380,694);
        const double Pull=Ramp(1450,2500);
        const double Rush=Ramp(3050,1250)-Ramp(4560,651);
        const double A=Truck.Tick(I,14.7+16.3*Speed,.38*Speed);
        const double B=Car.Tick(I+977411,14.1+(21.7+14.2*Pull+6.*Gas)*Speed,
                                .17*Speed+.78*Gas+.54*Rush);
        for (int Ch:{0,1})
        {
            const double Road=Tyre[Ch].Band(Noise(I+Ch*1350523+113111),.0027,.136);
            const double Far=Ch ? .98:.71;
            const double Close=Ch ? .31+.43*Rush:.59+.50*Pull;
            const double Airborne=Far*A+Close*B+Speed*(2360.+1120.*Rush)*Road;
            Cabin[Ch]+=.043*(Airborne-Cabin[Ch]);
            Out[2*I+Ch]=Add(0,Fade*Duck*((1.-Inside)*Airborne+.61*Inside*Cabin[Ch]));
        }
    }
    // Правая пара шин ДПС проходит выбоину за 1,05 с до удара. Между
    // осями 249 см, скорость в этот момент 11,6 м/с.
    for (int At:{4199,4414})
        Place(Out,At,145,-.53,[At,Dirt=Air{}](int I) mutable
        {
            const double T=double(I)/Rate;
            return Soft(I,2*Ms)*std::exp(-T*32.)*
                (506.*std::sin(Tau*(112.-142.*T)*T)+1508.*Dirt.Band(Noise(At+I),.021,.26));
        });
    // При разгрузке рессоры на остановке трение идёт рывками.
    Place(Out,6782,652,.38,[Dust=Air{},Strain=Air{},Angle=0.](int I) mutable
    {
        const double Flex=Strain.Band(Noise(I+66377),.0004,.009);
        Angle+=Tau*(347.-146.*Soft(I,561*Ms)+195.*Flex)/Rate;
        const double Creak=(.5+3.*std::abs(Flex))*std::sin(Angle);
        return Soft(I,81*Ms)*Soft(652*Ms-I,163*Ms)*
            (356.*Creak+742.*Dust.Band(Noise(I-65221),.007,.083));
    });
    return Out;
}

// Носок цепляет поверхность, пятка гасит удар. У настила есть длинный
// полый отклик, на асфальте после удара под подошвой остаётся крошка.
inline void Foot(Pcm& Out,int At,double Side,double Force,bool Deck)
{
    const int Length=std::min(312,int(Out.size()/(2*Ms))-At-6);
    Place(Out,At,Length,Side,[=,Grit=Air{},Rubber=Air{},Phase=0.](int I) mutable
    {
        const double T=double(I)/Rate;
        Phase+=Tau*((Deck ? 121.:74.)+.55*(At%27)+39.*std::exp(-T*57.))/Rate;
        const double Thud=std::sin(Phase)+.32*std::sin((Deck ? 2.88:1.81)*Phase);
        const double Sole=Rubber.Band(Noise(At*79+I),.011,.162);
        const double Sand=Grit.Band(Noise(At*917-I),.077,.72);
        const double Heel=Soft(I-11*Ms,5*Ms)*std::exp(-T*21.);
        const double Slide=Soft(I-22*Ms,38*Ms)*std::exp(-T*18.);
        return Force*(Soft(I,Ms)*std::exp(-T*83.)*2810.*Sand+
            Heel*(3120.*Thud+3310.*Sole)+Slide*(Deck ? 1800.:5800.)*Sand);
    });
}

inline Pcm Strap()
{
    Pcm Out(1100*Ms*2);
    // Ремень скользит в скобе, при натяжении цепляется за кромку.
    Place(Out,13,759,-.24,[Cloth=Air{},Leather=Air{},Strands=0.](int I) mutable
    {
        const double Tension=Soft(I,223*Ms)-Soft(I-364*Ms,282*Ms);
        const double Tug=Soft(I-386*Ms,67*Ms)*Soft(736*Ms-I,181*Ms);
        Strands+=Tau*(150.+273.*Tension+510.*Tug)/Rate;
        const double Zip=Cloth.Band(Noise(I-103533),.034,.58);
        const double Drag=Leather.Band(Noise(539217-I),.005,.095);
        return (Tension+.57*Tug)*(1760.*Zip*(1.+.65*std::sin(Strands))+2920.*Drag)+
            Tug*392.*std::sin(.47*Strands+1.4*Drag);
    });
    Foot(Out,620,.34,.72,true);
    Foot(Out,930,-.13,.55,true);
    return Out;
}

inline Pcm Exit()
{
    Pcm Out(4400*Ms*2);
    // Посадки из Acting::Foot. Второй проходит следом на 1,2 с позже.
    // При смене порядка героев сохраняется привязка к очереди выхода.
    for (int Delay:{0,1200})
    {
        const double Pan=Delay ? .39:-.44,Gain=Delay ? .93:1.;
        Foot(Out,Delay+680,Pan*.32,.30,true);
        Foot(Out,Delay+990,Pan*.39,.39,true);
        Foot(Out,Delay+1260,Pan*.63,1.17*Gain,false);
        Foot(Out,Delay+1590,Pan*.70,.65*Gain,false);
        Foot(Out,Delay+1910,Pan,.54*Gain,false);
        Foot(Out,Delay+2180,Pan*.94,.49*Gain,false);
        Foot(Out,Delay+2380,Pan*1.19,.41*Gain,false);
        Foot(Out,Delay+2720,Pan*1.34,.33*Gain,false);
    }
    return Out;
}
}
inline std::vector<int16_t> Sound(int Cue)
{
    switch (Cue)
    {
    case 7:return Detail::Pursuit();
    case 8:return Detail::Strap();
    case 9:return Detail::Exit();
    default:return {};
    }
}
}
