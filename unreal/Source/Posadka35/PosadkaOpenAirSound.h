// №48 «Сорванный куплет». Стерео PCM16 LR, 48 кГц.
// Мастер игрока звучит только на проверке кабеля до обрыва.
// У открытой сцены слышны отдельные ряды зрителей, ветер в кронах и настил.
#pragma once
#include "PosadkaOpenAirRun.h"
#include "PosadkaSpareSound.h"
#include "PosadkaProofSound.h"
#include "PosadkaMaster.h"

namespace PosadkaOpenAir::Foley
{
inline constexpr int StartMs=200,UnplugMs=2000;
inline constexpr int SignalMs(int I){return I<0 || I>=3 ? -1:int(Take::Beat(I)*1000.);}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaProof::Foley::Detail::Microphone;

// В длинных сериях округляем к ближайшему целому с половиной от нуля,
// сохраняя насыщение PCM16. Входом служит только сумма ограниченных шумов.
inline int16_t MixPcm(int16_t A,double V)
{
    return int16_t(std::clamp(int(A)+int(V+std::copysign(.5,V)),-32768,32767));
}

inline Pcm Rows(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    for (int Side:{-1,1})
    {
        // На дальней стороне площадки нет ярких высоких частот.
        // Гул рядов и движение листвы обновляем с частотой 12 кГц.
        Air Tree,Wind,Group,Swell;
        const int Key=24179*Side+int(P)*10319;
        const int Channel=Side<0 ? 0:1;
        double Prev=0.;
        for (int N=8*Ms;N<(Span-8)*Ms;N+=4)
        {
            const double Fade=Soft(N-8*Ms,123*Ms)*Soft((Span-8)*Ms-N,164*Ms);
            const double Front=Swell.Band(Noise(Key-3913+N),.0001,.001);
            const double Breath=Wind.Band(Noise(Key+737-N),.00017,.00083);
            const double Leaf=Tree.Band(Noise(Key+317-N),.27,.87);
            const double Murmur=Group.Band(Noise(Key+4117+N),.034,.36);
            const double Level=P==Phase::Drop ? .42:P==Phase::Play ? 1.26:1.;
            const double Next=Fade*((441.+21400.*std::abs(Breath))*Leaf+
                Level*(1080.+51700.*std::abs(Front))*Murmur);
            for (int I=0;I<4;++I)
                Out[2*(N+I)+Channel]=MixPcm(0,Prev+.25*I*(Next-Prev));
            Prev=Next;
        }
    }
    return Out;
}

// Ладонь и долетающие чуть позже пальцы, короткое отражение от крыши.
// У дальних рук смягчены атака и верхняя полоса.
inline void Clap(Pcm& Out,int At,double Side,double Gain,int Seed,bool Near)
{
    const int Delay=157+int(88.*Noise(Seed+153));
    // У всех рук одинаковые огибающие, но свои задержка и шумы.
    // Для полутора сотен хлопков за песню рассчитываем спад только раз.
    constexpr int FramesPerClap=118*Ms;
    struct Decay {double Body,Tip,Roll;};
    static const auto Bank=[](){
        std::array<std::array<Decay,FramesPerClap>,2> Shape{};
        for (int I:{0,1}) for (int N=0;N<FramesPerClap;++N)
        {
            const double A=std::exp(-N/(I ? 378.:536.));
            Shape[I][N]={A+.11*std::exp(-N/1690.),A*(I ? 1.32:.61),
                Soft(N,12)*Soft(FramesPerClap-1-N,5*Ms)};
        }
        return Shape;
    }();
    // Панорама Place. Для ближнего уха нет ни ослабления, ни задержки.
    Air Palm,Fingers;
    const double FarGain=1.-.49*std::abs(Side);
    const int Lag=int(std::abs(Side)*25.);
    if (At<0 || At*Ms+Lag+FramesPerClap>int(Out.size()/2)) return;
    int CloseEar=At*Ms*2+int(Side>0.);
    int FarEar=(At*Ms+Lag)*2+int(Side<=0.);
    for (int N=0;N<FramesPerClap;++N,CloseEar+=2,FarEar+=2)
    {
        const double V=Palm.Band(Noise(Seed+N),.068,Near ? .84:.62);
        const double W=Fingers.Band(Noise(Seed+N+39181),.24,.89);
        const auto& E=Bank[Near][N];
        const double Rise=N>=Delay+53 ? 1.:Soft(N-Delay,53);
        const double Strike=Gain*(E.Body*V+Rise*E.Tip*W)*E.Roll;
        Out[CloseEar]=MixPcm(Out[CloseEar],Strike);
        Out[FarEar]=MixPcm(Out[FarEar],Strike*FarGain);
    }
    if (Near)
        Place(Out,At+21,93,-Side,[=,Roof=Air{}](int N) mutable
        {
            return .22*Gain*Roof.Band(Noise(Seed+N),.04,.36)*std::exp(-N/778.);
        });
}

inline void Hands(Pcm& Out,int At,int Count,int Spacing)
{
    for (int I=0;I<Count;++I)
    {
        const int Seed=At*31+2731*I;
        const int Lag=I*Spacing+int(Noise(Seed+17)*.76*Spacing);
        const double Gain=3510.+1020.*Noise(Seed-27);
        Clap(Out,At+Lag,.93*Noise(Seed+531),Gain,Seed,false);
    }
}

inline void TestLead(Pcm& Out,const PosadkaSound::Master* Master)
{
    if (Master && Master->Ready())
    {
        // Две миллисекунды на спуск усилителя. Извлекаем только участок
        // из разрешённого r02, без изменений темпа и высоты.
        constexpr int Block=480;
        for (int At=StartMs;At<UnplugMs;At+=10)
        {
            int16_t Source[Block*2]{};
            Master->OnTheBet(Source,Block,3.2+.001*(At-StartMs));
            for (int I=0;I<Block;++I)
            {
                const int Frame=At*Ms+I;
                const double Gain=.78*Soft(Frame-StartMs*Ms,34*Ms)*Soft(UnplugMs*Ms-Frame,2*Ms);
                for (int Ch:{0,1})
                {
                    auto& S=Out[2*Frame+Ch];
                    S=Add(S,Gain*Source[I*2+Ch]);
                }
            }
        }
    }
    // При потере контакта разряжается вход пульта. Щелчок есть и без мастера.
    Place(Out,UnplugMs,116,.13,[Lead=Air{}](int N) mutable
    {
        const double Pop=std::sin(Tau*84.*N/Rate)*std::exp(-N/931.);
        const double Arc=Lead.Band(Noise(N+878),.072,.81)*std::exp(-N/229.);
        return 7820.*Pop+12490.*Arc;
    });
    Tap(Out,UnplugMs+119,.58,.51,162.,true);
    Rustle(Out,2530,596,.57,.79);
}

// Первый удар в записи с телефона Утюга. Сохраняем дребезг стола и
// короткое отражение из №45, без второго оборота пятака.
inline void Change(Pcm& Out,int At)
{
    static const auto Head=[](){
        namespace Spare=PosadkaSpare::Foley;
        constexpr int First=Spare::CueMs(Spare::Event::Listen)*2*Ms;
        std::array<int16_t,172*2*Ms> Clip{};
        Pcm Tape(4000*Ms*2);
        Spare::Detail::Replay(Tape);
        std::copy_n(Tape.begin()+First,Clip.size(),Clip.begin());
        return Clip;
    }();
    for (size_t I=0;I<Head.size();++I)
    {
        auto& S=Out[2*At*Ms+I];
        S=Add(S,Head[I]*Soft(int(Head.size()-I),2*Ms*13));
    }
}

inline void Prompt(Pcm& Out,int At,int Index,bool Single,bool Coin)
{
    // Рука поднимается до удара. В паузе убираем фон, чтобы вступление
    // читалось даже без мастера. Ответ трибун следует за маркером.
    Rustle(Out,At-530,392,.44,.67);
    for (int I=-87*Ms;I<201*Ms;++I)
    {
        const double Gain=Soft(-I-24*Ms,63*Ms)+Soft(I-134*Ms,67*Ms);
        for (int Ch:{0,1})
        {
            auto& S=Out[(At*Ms+I)*2+Ch];
            S=Add(0,Gain*S);
        }
    }
    if (Coin) Change(Out,At);
    else if (Single) Clap(Out,At,.36,18300.,15901+Index*851,true);
    else Tap(Out,At,Index==1 ? -.36:.36,1.18,153.,true);
    if (Single) Hands(Out,At+206,7+Index*2,13);
    else Tap(Out,At+391,Index==1 ? .35:-.35,.51,107.);
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Master=nullptr)
{
    using namespace Detail;
    const bool Mix=V.Coin && V.Pick==2;
    switch (V.Now)
    {
    case Phase::Entrance:
    {
        auto Out=Rows(V.Now,6000);
        Shoes(Out,135,-.57,.82);
        Shoes(Out,689,-.28,1.02);
        Hands(Out,1110,21,36);
        if (V.Tow)
        {
            Tap(Out,2117,.57,.77,132.,true);
            Rustle(Out,2241,786,.51,1.21);
        }
        Microphone(Out,3542,-.35);
        if (!V.Single) Microphone(Out,4427,.38);
        else Clap(Out,4782,.38,7700.,1783,true);
        Tap(Out,5453,-.14,.51,116.);
        return Out;
    }
    case Phase::Check:
    {
        auto Out=Rows(V.Now,4000);
        Tap(Out,76,-.33,.56,527.,true);
        TestLead(Out,Master);
        return Out;
    }
    case Phase::Drop:
    {
        auto Out=Rows(V.Now,2000);
        Tap(Out,107,.34,.77,384.,true);
        Microphone(Out,375,-.37);
        Rustle(Out,1113,528,.46,.83);
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Rows(V.Now,6000);
        for (int I=0;I<3;++I) Prompt(Out,SignalMs(I),I,V.Single,Mix);
        return Out;
    }
    case Phase::Miss:
    {
        auto Out=Rows(V.Now,2000);
        Shoes(Out,84,-.51,.78);
        Rustle(Out,646,521,-.36,.83);
        Tap(Out,1511,.53,.57,137.);
        return Out;
    }
    case Phase::Play:
    {
        auto Out=Rows(V.Now,8000);
        for (int I=0;I<3;++I)
        {
            const int At=2000*I;
            if (Mix) Change(Out,At+107);
            if (V.Single)
            {
                // Утюг жестом поднимает ряды. Начинает ближний ряд справа.
                Clap(Out,At+409,.44,12700.,17213+At,true);
                Hands(Out,At+501,12+4*I,17);
                Hands(Out,At+1154,10+3*I,14);
            }
            else
            {
                const double Pan=I==1 ? .37:-.37;
                Rustle(Out,At+148,417,Pan,.57);
                Microphone(Out,At+728,Pan);
            }
        }
        Hands(Out,6128,59,27);
        return Out;
    }
    case Phase::Offer:
    {
        auto Out=Rows(V.Now,6000);
        Hands(Out,67,20,31);
        Shoes(Out,1474,.74,.66);
        Shoes(Out,2036,.52,.78);
        Rustle(Out,2571,738,.29,.82);
        Tap(Out,3753,-.36,.65,304.,true);
        Shoes(Out,5039,-.34,.61);
        return Out;
    }
    default:return {};
    }
}
}
