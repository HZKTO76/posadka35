// №43 «За стенкой». Две синхронные записи из мастерской и их разность.
// PCM16 LR 48 кГц. Слышны предметы, реплики идут в субтитрах.
#pragma once
#include "PosadkaWallTiming.h"
#include "PosadkaLetterSound.h"

namespace PosadkaWall::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMothersYard::Foley::Detail::Clunk;
using PosadkaMothersYard::Foley::Detail::Step;

constexpr int Span=5000,Lead=72,KeysMs=3340,ReplyMs=4220;
constexpr double Match=.8;

// Три касания связки о верстак справа. Слева в ответ стучат
// по пустой стальной стойке. Резонанс трубы длиннее звона ключей.
inline void Objects(Pcm& Track)
{
    static const Impulses Bank;
    Place(Track,KeysMs,420,.67,[](int N)
    {
        const auto Ring=[&](int Delay){return Impulses::At(Bank.Steel,N-Delay*Ms);};
        const int T=N-104*Ms;
        return 10240.*Ring(0)+7390.*Ring(31)+8120.*Ring(104)+4830.*Ring(132)+
            5420.*Ring(243)+3760.*Ring(292)+5090.*Impulses::At(Bank.Sheet,T);
    });
    Place(Track,ReplyMs,490,-.62,[](int N)
    {
        const double T=double(N)/Rate;
        return 5930.*Impulses::At(Bank.Latch,N)+3940.*Impulses::At(Bank.Sheet,N-1547)+
            4790.*std::sin(Tau*358.*T)*std::exp(-T/.084)+
            3470.*std::sin(Tau*857.*T)*std::exp(-T/.057)+
            1520.*std::sin(Tau*1967.*T)*std::exp(-T/.023);
    });
}

struct Pair
{
    Pcm Wall,Pipe;
    Pair():Wall(2*Span*Ms),Pipe(2*Span*Ms)
    {
        Objects(Wall);
        // Те же обороты и выпуск, что во дворе №42. Компрессор ближе,
        // забор воздуха ненадолго перекрывается. Обе точки слышат один
        // и тот же сброс давления и разные призвуки помещения.
        Air Valve,Leak[2],Dust[2];
        constexpr int Fall=CueMs(Event::Wall)*Ms;
        for (int I=0;I<Span*Ms;++I)
        {
            const double Fade=Soft(I-11*Ms,89*Ms)*Soft((Span-12)*Ms-I,153*Ms);
            const double Load=1.-.91*Soft(I-Fall+183*Ms,183*Ms)*Soft(Fall+323*Ms-I,226*Ms);
            const double Angle=Tau*24.4*(I+1)/Rate;
            const double Pulse=std::max(0.,std::sin(.47*Angle)-.68);
            const double Hiss=Valve.Band(Noise(I+149),.009,.103);
            const double Motor=3.7*Load*(759.*std::sin(2.*Angle)+449.*std::sin(4.*Angle)+
                Pulse*(13400.*Hiss+1810.*std::sin(7.*Angle)));
            for (int Ch:{0,1})
            {
                const int K=2*I+Ch;
                const double Close=Motor*(Ch ? 1.:.81);
                const double Room=Leak[Ch].Band(Noise(K+71231),.015,.24);
                const double PipeAir=Dust[Ch].Band(Noise(K+13921),.009,.18);
                const double Trace=Wall[K];
                // По металлу звук двигателя доходит на 1,5 мс раньше.
                // На трубу также слабо передаётся звук удара о стойку.
                if (I>=Lead) Pipe[K-2*Lead]=Add(0,Fade*(Close/Match+284.*PipeAir+.074*Trace));
                Wall[K]=Add(0,Fade*(Close+363.*Room+Trace));
            }
        }
    }
};

inline const Pair& Mics()
{
    static const Pair Both;
    return Both;
}

// Вычитание выполняется уже на записанных 16-битных каналах.
// При подмешивании инвертированной трубы коэффициент плавно
// нарастает за 170 мс. В остатке слышны и шумы микрофонов.
inline int16_t Residual(const Pair& R,int K,double Amount)
{
    return Add(R.Wall[K],-Match*Amount*R.Pipe[K-2*Lead]);
}

inline Pcm NullMotor()
{
    const auto& R=Mics();
    auto Out=R.Wall;
    constexpr int At=CueMs(Event::Difference)*Ms;
    for (int I=At-170*Ms;I<Span*Ms;++I)
    {
        const double Amount=Soft(I-At+170*Ms,170*Ms);
        for (int Ch:{0,1}) Out[2*I+Ch]=Residual(R,2*I+Ch,Amount);
    }
    return Out;
}

// Шорох у забора, два тихих фоновых плана в ремзоне.
inline Pcm Bed(int Length,int Seed)
{
    Pcm Out(2*Length*Ms);
    for (int Ch:{0,1})
    {
        Air Trees,Fan;
        for (int I=0;I<Length*Ms;++I)
        {
            const double V=Noise(I+Seed+Ch*13373);
            const double Level=Soft(I-12*Ms,115*Ms)*Soft((Length-18)*Ms-I,139*Ms);
            Out[2*I+Ch]=Add(0,Level*(611.*Trees.Band(V,.042,.32)+1370.*Fan.Band(V,.002,.046)));
        }
    }
    return Out;
}

// На прослушивании и в обоих монтажах сохраняем ту же разность.
// В коротком варианте Царёв закрывает канал до ответа Дюши.
inline Pcm Listen(Event E)
{
    const bool Live=E==Event::Voices;
    auto Out=Bed(Live ? 8000:4000,57203);
    const auto& R=Mics();
    constexpr int Start=KeysMs-160;
    const int End=E==Event::Edit ? ReplyMs-159:ReplyMs+656;
    const int From=Live ? 1180:580;
    for (int I=Start*Ms;I<End*Ms;++I)
    {
        const double Amount=Soft(I-Start*Ms,99*Ms)*Soft(End*Ms-I,131*Ms);
        for (int Ch:{0,1})
        {
            auto& S=Out[2*(I+(From-Start)*Ms)+Ch];
            S=Add(0,S*(1.-Amount)+Amount*Residual(R,2*I+Ch,1.));
        }
    }
    if (Live)
    {
        Clunk(Out,217,-.28,.48);
        Step(Out,3763,.58,.77);
        Step(Out,4273,.36,.64);
        PosadkaMothersYard::Foley::Detail::Letter(Out,5376,541,-.35,.52);
        Clunk(Out,6871,.52,.43);
    }
    else Clunk(Out,3089,-.31,.42);
    return Out;
}

inline Pcm Slip()
{
    auto Out=Bed(2000,41901);
    const auto& R=Mics();
    for (int Ch:{0,1})
    {
        double Muffled=0.;
        for (int I=0;I<910*Ms;++I)
        {
            const double Gain=Soft(I-14*Ms,39*Ms)*Soft(903*Ms-I,671*Ms);
            Muffled+=.022*(R.Wall[2*(I+371*Ms)+Ch]-Muffled);
            auto& Sample=Out[2*I+Ch];
            Sample=Add(Sample,1.17*Gain*Muffled);
        }
    }
    Clunk(Out,147,.32,.58);
    Step(Out,917,-.23,.77);
    return Out;
}

inline Pcm Street(bool Leaving)
{
    auto Out=Bed(Leaving ? 3200:4000,Leaving ? 270017:57710);
    if (Leaving)
    {
        Step(Out,193,-.23,1.02);
        Step(Out,657,.09,.89);
        Step(Out,1138,.26,.73);
        Step(Out,1663,.45,.54);
        Step(Out,2178,.62,.41);
    }
    else
    {
        Step(Out,217,-.57,.61);
        Step(Out,788,-.24,.84);
        Clunk(Out,1741,.35,.44,true);
        Clunk(Out,2882,.23,.37);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event E)
{
    switch (E)
    {
    case Event::Arrival:case Event::Walk:return Detail::Street(E==Event::Walk);
    case Event::Wall:return Detail::Mics().Wall;
    case Event::Pipe:return Detail::Mics().Pipe;
    case Event::Difference:return Detail::NullMotor();
    case Event::Miss:return Detail::Slip();
    case Event::Voices:case Event::Full:case Event::Edit:return Detail::Listen(E);
    default:return {};
    }
}
}
