// «Первый ряд». Нерегулярные капли по жестяным воротам и кассетный
// механизм. Только шумы сцены, без звуковых файлов. PCM16, 48 кГц, LR.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace PosadkaFirst
{
// UE consumes the queue in packets. A new packet need not start on a
// game-frame boundary. Resync only after a discontinuity longer than the buffer.
inline double Packet(double& Next,double Clock,int Queued,int Count)
{
    constexpr double Hz=48000.;
    const double Wanted=Clock+double(Queued)/Hz;
    if (Next<0. || std::abs(Wanted-Next)>.06) Next=Wanted;
    const double Start=Next;
    Next+=Count/Hz;
    return Start;
}

namespace FoleyDetail
{
constexpr int Rate=48000,End=12*Rate,Contact=5400*48,Transport=5600*48;
constexpr int Touch=10160*48,Pass=10390*48;

// Индекс в дубле вместо изменяемого состояния. Перемотка и разные
// размеры пакетов дают одни и те же капли с теми же хвостами.
inline uint32_t Scatter(uint32_t I)
{
    I=I*747796405u+2891336453u;
    I=((I>>((I>>28)+4))^I)*277803737u;
    return (I>>22)^I;
}
inline double Noise(int I)
{
    return double(Scatter(uint32_t(I))>>8)/8388608.-1.;
}

inline double Soft(int I,int Length)
{
    const double T=std::clamp(double(I)/Length,0.,1.);
    return T*T*(3.-2.*T);
}

// Короткие отклики материалов. На жестяном полотне дольше
// слышна низкая мода. У защёлки быстрый удар и глухой корпус.
struct Impulses
{
    static constexpr int Size=4096;
    using Tail=std::array<float,Size>;
    Tail Sheet{},Latch{},Steel{};

    static void Ring(Tail& Out,double Hz,double Seconds,double Level)
    {
        const double W=6.283185307179586*Hz/Rate;
        const double Loss=std::exp(-1./(Rate*Seconds));
        const double A=2.*Loss*std::cos(W),B=Loss*Loss;
        double Last=Level*std::sin(W),Prev=0.;
        for (auto& V:Out)
        {
            V+=float(Last);
            const double Next=A*Last-B*Prev;
            Prev=Last;
            Last=Next;
        }
    }
    Impulses()
    {
        Ring(Sheet,286,.019,.27);
        Ring(Sheet,733,.010,.42);
        Ring(Sheet,1567,.006,.36);
        Ring(Sheet,3164,.003,.16);
        Ring(Latch,173,.007,.51);
        Ring(Latch,923,.004,.35);
        Ring(Latch,2548,.002,.24);
        // Тонкое разрезное кольцо на стальном ушке, гасится пальцами.
        Ring(Steel,2347,.015,.38);
        Ring(Steel,3581,.009,.29);
        Ring(Steel,5197,.004,.21);
        Ring(Steel,6774,.006,.15);
        for (int I=0;I<Size;++I)
        {
            const double EndFade=Soft(Size-1-I,580);
            Sheet[I]=float(EndFade*(Sheet[I]+.47*Noise(I)*Soft(176-I,176)));
            Latch[I]=float(EndFade*(Latch[I]+.52*Noise(I+Size)*Soft(257-I,257)));
            Steel[I]=float(EndFade*Soft(I,9)*(Steel[I]+.24*Noise(I+2*Size)*Soft(106-I,106)));
        }
    }
    static double At(const Tail& T,int Age)
    {
        return Age>=0 && Age<Size ? T[Age]:0.;
    }
};

inline double Button(const Impulses::Tail& Latch,int N)
{
    const int Key=N-Transport;
    if (N<Contact || Key>20000) return 0.;
    // Палец, пружина на ходе вниз, упор, отскок защёлки, уход пальца.
    const auto Tap=[&](int Age){return Impulses::At(Latch,Age);};
    const double Rub=Soft(N-Contact,440)*Soft(-Key,2200);
    return 1460*Tap((N-Contact)*3/4)+Rub*111*Noise(N)+2480*Tap(Key+958)+
           8870*Tap(Key)+2850*Tap((Key-345)*6/5)+650*Tap((Key-14400)*4/5);
}

inline int16_t Add(int16_t In,double Effect)
{
    return int16_t(std::clamp(int(In)+int(std::lround(Effect)),-32768,32767));
}
}

// Time — время первого сэмпла с учётом паузы и очереди UE. Wait —
// накопленная пауза. Дождь и протяжка продолжаются даже в момент выбора.
inline void Foley(int16_t* Stereo,int Frames,double Time,double Delay,double Wait=0.)
{
    using namespace FoleyDetail;
    if (!Stereo || Frames<=0 || !std::isfinite(Time) || !std::isfinite(Delay) || !std::isfinite(Wait)) return;
    const int Held=int(std::lround(std::clamp(Wait,0.,1.2)*Rate));
    const int Finish=End+Held;
    if (Time>=double(Finish)/Rate || Time<=-double(Frames)/Rate) return;
    const int64_t Zero=std::llround(Time*Rate);
    const int Begin=int(std::max<int64_t>(0,Zero)),Stop=int(std::min<int64_t>(Finish,Zero+Frames));
    const int Circuit=Transport+int(std::lround(std::clamp(Delay,0.,12.)*Rate));
    static const Impulses Bank;
    for (int N=Begin;N<Stop;++N)
    {
        // Негромкая водяная взвесь и отдельные удары капель. К строчке
        // про ворота ветер задувает сильнее, затем открывает конец куплета.
        const double Blow=Soft(N-6*Rate,Rate)*(1.-Soft(N-8*Rate,2*Rate));
        const double Hush=Soft(N-4*Rate,Rate)*(1.-Soft(N-Transport,Rate/2));
        const double Rain=.75+.69*Blow-.38*Hush;
        const double Bed=123*(Noise(N)+.71*Noise(N-1)+.38*Noise(N-2));
        const double Spread=82*(Noise(N+End)+.61*Noise(N+End-1));
        double Left=Bed+Spread,Right=.81*Bed-Spread;
        // Один случайный кандидат на 32 мс. Проверяем также хвосты
        // прошлых интервалов. Панорама и задержка зависят от места удара.
        for (int K=0;K<4;++K)
        {
            constexpr int Span=1536;
            const int Cell=N/Span-K;
            const uint32_t Bits=Scatter(uint32_t(Cell));
            if ((Bits&7)<2) continue;
            const int Age=N-Cell*Span-int((Bits>>8)%Span);
            const int Pan=int((Bits>>3)&31)-16;
            const double Size=double(Bits>>24);
            const double Force=390.+.018*Size*Size;
            Left+=Force*(1.-Pan*.024)*Impulses::At(Bank.Sheet,Age-16-Pan);
            Right+=Force*(1.+Pan*.024)*Impulses::At(Bank.Sheet,Age-16+Pan);
        }
        // Щелчок по центру, короткие отражения от разных стен.
        const double Snap=Button(Bank.Latch,N);
        Left=Rain*Left+.88*Snap+.17*Button(Bank.Latch,N-683);
        Right=Rain*Right+Snap+.13*Button(Bank.Latch,N-913);
        if (N>=Transport)
        {
            // Протяжка начинается по механике даже при поздней записи.
            const double Tape=Soft(N-Transport,1300)*65*(Noise(N-7)+Noise(N-8)+.51*Noise(N-9));
            Left+=.71*Tape;
            Right+=Tape;
        }
        if (N>=Circuit)
        {
            const double Bias=1200*Impulses::At(Bank.Latch,N-Circuit);
            const double Hiss=Soft(N-Circuit,630)*65;
            Left+=Bias+Hiss*(Noise(N-71)-.52*Noise(N-72));
            Right+=Bias+Hiss*(Noise(N-83)-.52*Noise(N-84));
        }
        // Первое касание до паузы. Второй звон после смены хвата
        // отстоит от встречи на 140 мс, дальше горизонта очереди 50 мс.
        if (N>=Touch && N<Pass+Held+Impulses::Size+5)
        {
            const int Take=N-Pass-Held;
            Left+=1260*Impulses::At(Bank.Steel,N-Touch)+1330*Impulses::At(Bank.Steel,Take-5);
            Right+=1010*Impulses::At(Bank.Steel,N-Touch-4)+1510*Impulses::At(Bank.Steel,Take);
        }
        const double Fade=Soft(N,Rate/5)*Soft(Finish-1-N,Rate/2);
        int16_t* Out=Stereo+2*(N-Zero);
        Out[0]=Add(Out[0],Fade*Left);
        Out[1]=Add(Out[1],Fade*Right);
    }
}
}
