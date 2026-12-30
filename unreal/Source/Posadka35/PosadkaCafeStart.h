// Выдача Читырки. Зажигание, стартер и первые вспышки четырёхцилиндрового
// мотора. Собственные шумы PCM16 LR, без записей речи, музыки и внешних файлов.
#pragma once
#include "PosadkaEncoreFoley.h"
#include <vector>

namespace PosadkaCafe
{
namespace IgnitionNoise
{
using PosadkaEncore::Detail::Rate;
using PosadkaEncore::Detail::Ms;
using PosadkaEncore::Detail::Noise;
using PosadkaEncore::Detail::Soft;
using PosadkaFirst::FoleyDetail::Add;
using PosadkaFirst::FoleyDetail::Impulses;
using Samples=std::vector<int16_t>;
constexpr double Circle=6.283185307179586;

// Затухающая мода кузова или выхлопной трубы, возбуждаемая вспышкой цилиндра.
struct Resonance
{
    double A,B,Gain,Last=0.,Prev=0.;
    Resonance(double Hz,double Life)
    {
        const double Angle=Circle*Hz/Rate,Loss=std::exp(-1./(Rate*Life));
        A=2.*Loss*std::cos(Angle);
        B=Loss*Loss;
        Gain=std::sin(Angle);
    }
    double Step(double Impulse)
    {
        const double Out=A*Last-B*Prev+Gain*Impulse;
        Prev=Last;
        Last=Out;
        return Out;
    }
};

inline Samples Render(bool Fired,bool Warm)
{
    const int Frames=(Fired ? 1300:Warm ? 1650:1900)*Ms;
    const int Catch=(Fired ? 0:Warm ? 740:1050)*Ms;
    Samples Out(2*Frames);
    static const Impulses Contact;
    Resonance Block(106,.024),Pipe(69,.037),Shield(383,.010),Mount(47,.046);
    std::array<double,1024> Wall{};
    double Turn=0.,Gear=0.,Puff=0.,Slow=0.,Fast=0.,Rustle=0.;
    int Stroke=0;
    for (int I=0;I<Frames;++I)
    {
        const int Age=I-Catch;
        const double W=Noise(I+(Fired ? 841:Warm ? 40008:91870));
        Slow+=.016*(W-Slow);
        Fast+=.19*(W-Fast);
        Rustle+=.43*(W-Rustle);
        // До отпускания ключа стартер проседает на каждом такте сжатия.
        // После отпускания обороты подскакивают, затем садятся на 850.
        const double Load=std::sin(Circle*Turn);
        const double Rpm=Fired ?
            362.+888.*Soft(I,281*Ms)-400.*Soft(I-323*Ms,719*Ms)+14.*Load :
            ((Warm ? 232.:178.)+98.*Soft(Age,208*Ms))*
            Soft(I-43*Ms,(Warm ? 133:205)*Ms)*(1.-.17*Load+.057*Slow);
        Turn+=2.*Rpm/(60.*Rate);
        double Pressure=0.,Fire=0.;
        if (I==Catch || Turn>=1.)
        {
            // Первая вспышка слышна с открытия окна QTE. До отпускания
            // ключа часть тактов ещё проходит вхолостую.
            if (I==Catch) { Turn=0.; Stroke=0; }
            else Turn-=1.;
            const double Force=1.+.12*Noise(6712+Stroke);
            Pressure=720.*Force;
            if (Age>=0)
            {
                constexpr double Uneven[]={1.,.19,.53,0.,.79,.09,.61,.27};
                Fire=Force*(Fired ? 4970.-1510.*Soft(I,792*Ms):7460.*Uneven[Stroke%8]);
                Puff=Fire;
            }
            ++Stroke;
        }
        Puff*=.9972;
        const double Body=Block.Step(Pressure+.71*Fire)+Mount.Step(.34*Fire);
        const double Tail=Pipe.Step(.83*Fire);
        const double Rattle=Shield.Step(.27*Pressure+.18*Fire);
        const double Exhaust=Puff*(Fast-Slow)*1.16;
        double Mechanism=0.;
        if (!Fired)
        {
            // Венец маховика и щётки стартера под импульсной нагрузкой.
            Gear+=Circle*117.*Rpm/(60.*Rate);
            if (Gear>=Circle) Gear-=Circle;
            const double Teeth=std::sin(Gear);
            Mechanism=Soft(I-49*Ms,34*Ms)*(1.-.39*Soft(Age,180*Ms))*(1.-.32*Load)*
                (807.*Teeth+316.*(2.*Teeth*Teeth-1.)+1220.*(Rustle-Fast)+1790.*(Fast-Slow));
        }
        const double Relay=Fired ?
            2100.*Impulses::At(Contact.Latch,I-19*Ms)+1050.*Impulses::At(Contact.Steel,I-38*Ms):
            3880.*Impulses::At(Contact.Latch,I-2*Ms)+6480.*Impulses::At(Contact.Latch,I-42*Ms);
        const double Bay=Body+Mechanism+Rattle+Relay;
        const double Rear=Tail+Exhaust;
        const auto Echo=[&](int Delay){return Wall[(I+1024-Delay)%1024];};
        const double Fade=Soft(I,Fired ? 3*Ms:1*Ms)*Soft(Frames-I-1,(Fired ? 439:31)*Ms);
        Out[2*I]=Add(0,Fade*(Bay+.69*Rear+.13*Echo(747)));
        Out[2*I+1]=Add(0,Fade*(.74*Bay+Rear+.16*Echo(461)));
        Wall[I%1024]=.78*Bay+.65*Rear;
    }
    return Out;
}
}

inline std::vector<int16_t> Crank(bool Warm)
{
    if (Warm)
    {
        static const auto Hot=IgnitionNoise::Render(false,true);
        return Hot;
    }
    static const auto Cold=IgnitionNoise::Render(false,false);
    return Cold;
}

inline std::vector<int16_t> Running()
{
    static const auto Started=IgnitionNoise::Render(true,false);
    return Started;
}
}
