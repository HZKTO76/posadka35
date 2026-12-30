// №13 и №14, PCM16 LR 48 кГц. Единственная музыка — переданный r02.
// Реплики остаются в субтитрах. Звуки жестов и предметов даны по времени сцены.
#pragma once
#include "PosadkaCafeFoley.h"
#include "PosadkaMaster.h"

namespace PosadkaRow
{
namespace Venue
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Read;
constexpr int Stop=5800*Ms,Length=12*Rate;

inline const Impulses& Metal()
{
    static const Impulses Bank;
    return Bank;
}

inline const auto& Car()
{
    static const PosadkaEncore::Detail::Sounds Bank;
    return Bank;
}

// Отдельные хлопки ладоней на площадке. Плотность и сторона зависят от того,
// куда передали микрофон. Запас до короткого отражения от стены ДК.
inline void Hands(Pcm& Wave,int Start,int Span,int Count,double Side,double Level)
{
    for (int K=0;K<Count;++K)
    {
        const int Seed=Start+K*134;
        const int Begin=Start*Ms+int(.5*Span*Ms*(1.+Noise(Seed)));
        const double Pan=std::clamp(Side+.73*Noise(Seed+1),-1.,1.);
        const double Strength=Level*(1.+.41*Noise(Seed+2));
        Air Filter;
        for (int N=0;N<64*Ms && Begin+N+41*Ms<Length;++N)
        {
            const double Hiss=Filter.Band(Noise(Seed*23+N),.095,.76);
            const double Hit=Strength*Hiss*Soft(N,12)*Soft(64*Ms-N,64*Ms)*
                (1.+.86*Soft(7*Ms-N,6*Ms)+.59*Soft(3*Ms-std::abs(N-11*Ms),2*Ms));
            for (int C=0;C<2;++C)
            {
                auto& Dry=Wave[2*(Begin+N)+C];
                auto& Echo=Wave[2*(Begin+N+41*Ms)+1-C];
                const double V=Hit*(1.+(C ? .55:-.55)*Pan);
                Dry=Add(Dry,V);
                Echo=Add(Echo,.21*V);
            }
        }
    }
}

// Ладонь на двери Читырки. В ближнем канале слышна обшивка,
// за ней откликается полость кузова из «На спор».
inline void Panel(Pcm& Wave,int At,double Side,double Level)
{
    const auto& Body=Car().Body;
    for (int N=0;N<int(Body.size()) && At*Ms+N<Length;++N)
    {
        const double Hit=Level*(Body[N]+3100.*Impulses::At(Metal().Sheet,N));
        const int I=2*(At*Ms+N);
        Wave[I]=Add(Wave[I],(1.-.43*Side)*Hit);
        Wave[I+1]=Add(Wave[I+1],(1.+.43*Side)*Hit);
    }
}

inline void DoorAndKeys(Pcm& Out,int Start,double Level)
{
    Place(Out,Start,350,.85,[=](int N){return Level*1.65*Read(Car().Door,N);});
    for (int Delay:{335,380,500,666})
        Place(Out,Start+Delay,85,.81,[=](int N)
        {
            return Level*(Delay==335 ? 9630.:5620.)*Metal().Steel[N];
        });
}

inline void Socket(Pcm& Wave,int At,double Side,double Level)
{
    Place(Wave,At,112,Side,[=](int N)
    {
        return Level*(Impulses::At(Metal().Latch,N)+.43*Impulses::At(Metal().Steel,N-491)
                +.28*Impulses::At(Metal().Sheet,N-1312));
    });
}
}

inline std::vector<int16_t> Front(const PosadkaSound::Master* Song,int Pick,bool Refusal)
{
    using namespace Venue;
    if (Pick<1 || Pick>3) return {};
    Pcm Out(2*Length);
    if (Song && Song->Ready())
    {
        // Возврат от стены с противоположной стороны. Идём с конца,
        // чтобы в задержку попал чистый сигнал, без повторного отражения.
        Song->OnTheBet(Out.data(),Stop,7.);
        for (int I=Stop-1;I>=0;--I) for (int C=0;C<2;++C)
        {
            const int J=I-(C ? 46:37)*Ms;
            const double Echo=J<0 ? 0.:Out[J*2+1-C]*.22;
            const double Gate=Soft(I,87*Ms)*Soft(Stop-1-I,4*Ms);
            Out[2*I+C]=Add(0,Gate*(1.34*Out[2*I+C]+Echo));
        }
    }
    const bool Away=Refusal && Pick!=2;
    // Два ряда в куртках, шорох обуви и толчок в штекер справа.
    for (int C=0;C<2;++C)
    {
        Air Coat,Floor;
        for (int N=0;N<Length;++N)
        {
            const double Airflow=Coat.Band(Noise(N+C*720346),.009,.095);
            const double Shoes=Floor.Band(Noise(N+C*88351+920041),.057,.29);
            const double Shift=Soft(N-Stop,287*Ms)*Soft(7610*Ms-N,974*Ms);
            const double Fade=Soft(N,76*Ms)*Soft((Away ? 8460*Ms:Length)-1-N,730*Ms);
            auto& V=Out[2*N+C];
            V=Add(V,Fade*(1410.*Airflow+3320.*Shift*Shoes));
        }
    }
    Hands(Out,458,850,16,-.35,1660.);
    Hands(Out,3380,1690,27,.21,1880.);
    Socket(Out,5800,.85,14200.);
    Hands(Out,6042,414,9,.36,1510.);
    Panel(Out,6495,-.64,.72);
    Panel(Out,6773,-.64,.57);
    if (Away)
    {
        // Утюг отворачивается, дёргает провод и уходит с правой стороны.
        Socket(Out,7350,.49,5650.);
        Panel(Out,7580,.65,.37);
        Panel(Out,8002,.94,.17);
    }
    return Out;
}

// Тот же ноль, что у Front. В 7,1 с режим отбрасывает начало волны.
// До 7,35 с тишина, поэтому запуск не обрезает атаку.
inline std::vector<int16_t> Handoff(int Pick)
{
    using namespace Venue;
    if (Pick<1 || Pick>3) return {};
    Pcm Out(2*Length);
    const double Side=Pick==1 ? .71:Pick==2 ? -.67:0.;
    Socket(Out,7350,Side,9750.);
    Place(Out,7358,319,Side,[Coat=Air{}](int N) mutable
    {
        return 4340.*Coat.Band(Noise(N+81304),.021,.32)*Soft(N,46*Ms)*Soft(319*Ms-N,239*Ms);
    });
    if (Pick==2)
    {
        Panel(Out,7792,Side,.61);
        Hands(Out,8190,1500,14,Side,1660.);
    }
    else
    {
        Panel(Out,7770,.70,.81);
        Panel(Out,8048,.70,.65);
        Hands(Out,8230,3085,Pick==3 ? 133:68,.18,1910.);
        if (Pick==3)
        {
            // В первый ряд ушёл второй микрофон. Ответ приходит с двух сторон.
            Panel(Out,9242,-.82,.78);
            Panel(Out,9520,.93,.76);
            Hands(Out,9500,1963,72,-.46,2180.);
        }
    }
    return Out;
}

inline std::vector<int16_t> Call(int Pick)
{
    using namespace Venue;
    if (Pick<1 || Pick>3) return {};
    const bool Open=Pick==1;
    Pcm Out(2*Frames);
    Socket(Out,95,-.65,7100.);
    // Телефон вибрирует на столе дважды. Затем на линии слышен
    // слабый узкополосный фон. В личном разговоре левое ухо у трубки.
    for (int At:{214,806})
        Place(Out,At,397,-.39,[Phase=0.](int N) mutable
        {
            const double Spin=Soft(N,74*Ms)*Soft(397*Ms-N,88*Ms);
            Phase+=Tau*158.*Spin/Rate;
            return Spin*(1940.*std::sin(Phase)+820.*std::sin(2.*Phase)+930.*Noise(N));
        });
    Socket(Out,1420,Open ? .34:-.64,6750.);
    Place(Out,1430,8100,Open ? .29:-.79,[Line=Air{}](int N) mutable
    {
        return 910.*Line.Band(Noise(N+100420),.044,.33)*Soft(N,90*Ms)*Soft(8100*Ms-N,206*Ms);
    });
    if (Open)
    {
        // Дверь захлопнулась на 6,0 с, затем связка ключей дважды касается замка.
        DoorAndKeys(Out,5860,1.);
    }
    Socket(Out,9550,-.50,8020.);
    if (!Open) for (size_t I=1;I<Out.size();I+=2) Out[I]=0;
    return Out;
}

// Короткий контроль записанного фрагмента из памяти микрофона.
// При переключении на громкую связь в 6,7 с сама дверь уже прозвучала.
inline std::vector<int16_t> Capture()
{
    using namespace Venue;
    Pcm Out(2*Frames);
    Socket(Out,6820,-.23,9850.);
    DoorAndKeys(Out,7070,.82);
    Socket(Out,7894,-.23,5410.);
    return Out;
}
}
