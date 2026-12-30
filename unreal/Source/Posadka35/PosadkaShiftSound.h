// №26. «Дежурная смена». Отдельные шумы сцены, 48 кГц PCM16 LR.
// В скольжении нет падения. Остановку или пролив запускает исход действия.
#pragma once
#include "PosadkaStarletSound.h"

namespace PosadkaShift::Foley
{
enum class Event { Service, Paper, Slide, Catch, Spill, Stamp, Call, Scuffle, Tear, Latch };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaStarlet::Foley::Detail::Click;

// Общий отклик стакана, тонкой ложечки и никелированного подстаканника.
// При хвате высокие составляющие быстро гаснут.
inline void Spoon(Pcm& Out,int At,double Pan,double Gain,bool Held=false)
{
    static const auto Rattle=[]
    {
        std::array<float,226*Ms> Body{};
        Strike(Body,0,983,.043,2010.);
        Strike(Body,0,2874,.055,3720.);
        Strike(Body,2*Ms,4690,.047,2490.);
        Strike(Body,0,6321,.018,1210.);
        Strike(Body,19*Ms,1489,.032,1410.);
        return Body;
    }();
    Place(Out,At,226,Pan,[=](int N)
    {
        return Gain*(Rattle[N]+1510.*Impulses::At(Material().Steel,N))*
            (Held ? Soft(79*Ms-N,68*Ms):1.);
    });
}

inline void Thump(Pcm& Out,int At,double Pan,double Gain)
{
    Place(Out,At,230,Pan,[=,Room=Air{}](int N) mutable
    {
        const double Wood=Room.Band(Noise(At*29+N),.013,.21);
        return Gain*(4780.*Wood+4420.*std::sin(Tau*124.*N/Rate)+2110.*std::sin(Tau*317.*N/Rate))*
            std::exp(-N/1750.);
    });
}

inline Pcm Counter()
{
    Pcm Out(2*2300*Ms);
    // В дальней части кафе по-прежнему работает кофемашина.
    Espresso(Out);
    for (auto& Value:Out) Value=int16_t(.58*Value);
    Place(Out,9,2270,.29,[Vent=Air{}](int N) mutable
    {
        return Soft(N,70*Ms)*Soft(2270*Ms-N,220*Ms)*
            (2350.*Vent.Band(Noise(N+463),.009,.116)+384.*std::sin(Tau*98.7*N/Rate));
    });
    // Колокольчик на пружине над входом. Три всё более слабых касания.
    std::array<float,458*Ms> Bell{};
    Strike(Bell,0,1924,.096,4170.);
    Strike(Bell,0,3708,.074,3050.);
    Strike(Bell,2*Ms,5198,.036,1490.);
    Click(Out,401,.78,3120.,Material().Latch);
    for (int At:{472,702,858})
        Place(Out,At,458,.71,[&](int N){return Bell[N]*(At==472 ? .86:At==702 ? .49:.23);});
    return Out;
}

inline Pcm Receipt(bool Write)
{
    Pcm Out(2*Ms*(Write ? 2300:480));
    // При перевороте слышны две складки чека. При отрыве рвутся волокна.
    Place(Out,14,336,-.26,[=,Edge=Air{}](int N) mutable
    {
        const double Dust=Edge.Band(Noise(N+7124),.26,.92);
        const double Fibres=Write ? .69+.32*std::sin(N*.113+.21*Noise(N)):
            .22+Soft(135*Ms-std::abs(N-118*Ms),132*Ms)+.55*Soft(56*Ms-std::abs(N-227*Ms),54*Ms);
        return (Write ? 7090.:5420.)*Dust*Fibres*Soft(N,54*Ms)*Soft(336*Ms-N,Write ? 12*Ms:93*Ms);
    });
    Fabric(Out,173,295,.26,3280.);
    if (!Write) return Out;
    Click(Out,348,.32,2430.,Material().Sheet);
    // Стержень касается бумаги, перо меняет направление и дважды отрывается.
    constexpr int Moves[]={587,664,810,923,1054,1342,1491,1610,1693,1836,2031};
    for (int At:Moves)
    {
        const int Span=55+int(25.*(1.+Noise(At)));
        const double Pan=(At-1220)*.00064;
        Place(Out,At,Span,Pan,[=,Tip=Air{}](int N) mutable
        {
            const double Speed=Soft(N,Span*Ms/3)*Soft(Span*Ms-N,Span*Ms/2);
            return Speed*(4310.*Tip.Band(Noise(At*251+N),.091,.63)+
                520.*std::sin(Tau*(1230.+235.*Speed)*N/Rate));
        });
    }
    Click(Out,2180,.56,1950.,Material().Latch);
    return Out;
}

inline Pcm Slide()
{
    Pcm Out(2*1700*Ms);
    // Гранёный стакан едет к Утюгу. Под дном неровная кромка ламината.
    Air Drag;
    double Phase=0.;
    for (int N=0;N<1700*Ms;++N)
    {
        const double Progress=Soft(N,1700*Ms);
        const double Pan=.76-1.37*Progress;
        const double Speed=.94-.42*Progress+.08*std::sin(.0006*N);
        Phase+=Tau*(146.+137.*Speed)/Rate;
        const double Grain=Drag.Band(Noise(N+9726),.043,.43);
        const double Grind=Soft(N,52*Ms)*Soft(1700*Ms-1-N,49*Ms)*
            ((2190.+2380.*Speed)*Grain+790.*std::sin(Phase)+423.*std::sin(2.56*Phase));
        Out[2*N]=Add(0,Grind*(1.-.35*Pan));
        Out[2*N+1]=Add(0,Grind*(1.+.35*Pan));
    }
    Spoon(Out,43,.72,.83);
    Spoon(Out,173,.67,.42);
    Spoon(Out,549,.41,.31);
    Spoon(Out,1060,-.16,.31);
    Spoon(Out,1431,-.55,.34);
    return Out;
}

inline Pcm Stop(bool Caught)
{
    Pcm Out(2*Ms*(Caught ? 1000:1500));
    if (Caught)
    {
        Fabric(Out,6,342,-.65,4690.);
        Thump(Out,46,-.55,.65);
        Spoon(Out,56,-.58,.81,true);
        Spoon(Out,142,-.54,.33,true);
        Spoon(Out,617,-.33,.29,true);
        return Out;
    }
    // Падение. Удар, ложка отдельно скачет по кафелю, чай растекается.
    Thump(Out,152,-.63,1.13);
    Spoon(Out,162,-.61,1.22);
    Spoon(Out,353,-.34,.65);
    for (int At:{287,461,574,661,727})
        Click(Out,At,(At-432)*.002,6130.*(950-At)/700.,Material().Steel);
    Place(Out,182,940,-.51,[Spray=Air{},Stream=Air{}](int N) mutable
    {
        const double Airflow=Spray.Band(Noise(N+1552),.095,.68);
        const double Wash=Stream.Band(Noise(N),.008,.26);
        return Soft(N,40*Ms)*Soft(940*Ms-N,801*Ms)*(3990.*Airflow+5730.*Wash);
    });
    for (int I=0;I<48;++I)
    {
        const int At=296+int(490.*(1.+Noise(I+354)));
        const double Hz=1130.+654.*Noise(62+I);
        Place(Out,At,87,.86*Noise(I+417),[=](int N)
        {
            const double T=double(N)/Rate;
            return 2340.*std::exp(-T*95.)*std::sin(Tau*Hz*T*(1.+6.4*T));
        });
    }
    return Out;
}

inline Pcm Desk(bool Ring)
{
    Pcm Out(2*Ms*(Ring ? 1300:800));
    if (Ring)
    {
        // Узнаваемый звонок администратора из №23.
        const auto Bell=PosadkaStarlet::Foley::Sound(PosadkaStarlet::Foley::Event::Bell);
        for (int At:{6,447}) for (size_t I=0;I<Bell.size();++I)
        {
            auto& V=Out[2*At*Ms+I];
            V=Add(V,(At==6 ? .79:.94)*Bell[I]);
        }
    }
    else
    {
        // Возвратная пружина оснастки и удар резинового штампа по столу.
        Click(Out,51,.17,2960.,Material().Latch);
        Click(Out,197,.21,3590.,Material().Sheet);
        Thump(Out,209,.2,1.04);
        Click(Out,239,.19,5610.,Material().Latch);
        Fabric(Out,290,378,.12,2350.);
        Click(Out,471,.25,4510.,Material().Sheet);
        Click(Out,561,.22,2360.,Material().Latch);
    }
    return Out;
}

inline Pcm Exit(bool Door)
{
    Pcm Out(2*Ms*(Door ? 1300:1100));
    if (Door)
    {
        Place(Out,17,490,.73,[Hinge=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            return Soft(N,121*Ms)*(1280.*std::sin(Tau*T*(767.-315.*T))+2230.*Hinge.Band(Noise(N),.075,.52));
        });
        Thump(Out,477,.62,1.39);
        Click(Out,493,.64,6720.,Material().Sheet);
        Click(Out,529,.63,5920.,Material().Latch);
        Thump(Out,586,-.37,.29);
        Click(Out,882,.66,2360.,Material().Steel);
    }
    else
    {
        Fabric(Out,20,415,.66,5180.);
        Fabric(Out,181,718,.74,6490.);
        Thump(Out,272,.67,.72);
        Thump(Out,627,.87,.81);
        Click(Out,695,.79,3370.,Material().Sheet);
        Fabric(Out,676,397,.53,3940.);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Service: return Detail::Counter();
    case Event::Paper: case Event::Tear: return Detail::Receipt(Cue==Event::Tear);
    case Event::Slide: return Detail::Slide();
    case Event::Catch: case Event::Spill: return Detail::Stop(Cue==Event::Catch);
    case Event::Stamp: case Event::Call: return Detail::Desk(Cue==Event::Call);
    case Event::Scuffle: case Event::Latch: return Detail::Exit(Cue==Event::Latch);
    default:return {};
    }
}
}
