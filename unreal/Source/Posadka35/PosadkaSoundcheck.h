// №11 «Один удлинитель». Проверка двух микрофонов на сходке БПАН.
// Единственная музыка — отрезок переданного r02 из окна «На спор».
// Стук у ворот, кнопка кассеты и щелчок реле — шумы самой игры.
#pragma once
#include "PosadkaGateSound.h"
#include "PosadkaMaster.h"

namespace PosadkaSoundcheck
{
struct Set
{
    static constexpr double Width=.70,Duration=10.;
    bool Tape=false,Active=false;
    double T=0.;
    int Hits=0;

    void Start(bool HaveTape)
    {
        Tape=HaveTape;
        Active=true;
        T=0.;
        Hits=0;
    }
    // Пики по мастер-записи. Заход с билета на одну долю раньше.
    int MarkMs(int I) const {return (Tape ? 1720:1355)+2910*I;}
    double At(int I) const {return MarkMs(I)*.001;}
    int Resolved() const
    {
        int N=0;
        while (N<3 && T+1.e-6>=At(N)+Width) ++N;
        return N;
    }
    int Window() const
    {
        const int I=Resolved();
        if (!Active || I>=3 || T+1.e-6<At(I) || (Hits&(1<<I))) return 0;
        return 1<<I;
    }
    // Press — фронт E, включая последний реально показанный кадр.
    // Пропущенный микрофон не блокирует друга или третий общий вход.
    bool Advance(double Dt,bool Press)
    {
        if (!Active || !(Dt>0.) || !std::isfinite(Dt)) return false;
        const int Before=Window();
        T+=std::min(.1,Dt);
        if (Press) Hits|=Before ? Before:Window();
        if (T+1.e-6<Duration) return false;
        T=Duration;
        Active=false;
        return true;
    }
    bool Success() const {return T>=Duration && Hits==7;}
};

namespace Booth
{
using PosadkaFirst::FoleyDetail::Add;
using PosadkaFirst::FoleyDetail::Soft;
using PosadkaFirst::FoleyDetail::Impulses;
using PosadkaCafe::WindowSound::Pcm;
using PosadkaCafe::WindowSound::Place;
using PosadkaGate::Outdoor::Tap;
constexpr int Ms=48,Frames=10000*Ms,ReplyMs=1090,LengthMs=1290;
inline double Pan(int I) {return I==0 ? -.88:I==1 ? .88:0.;}

// Два плеча поворотника различаются по силе и длительности замыкания.
inline void Contact(Pcm& Out,int AtMs,double Side,double Level)
{
    static const Impulses Relay;
    Place(Out,AtMs,104,Side,[Level](int N)
    {
        return Level*(Impulses::At(Relay.Latch,N)+
            .39*Impulses::At(Relay.Sheet,N-328)+.27*Impulses::At(Relay.Latch,N-690));
    });
}
inline double Envelope(int N)
{
    return Soft(N,39*Ms)*Soft(LengthMs*Ms-1-N,236*Ms);
}

inline void Announce(Pcm& Out,const Set& S,int I)
{
    const int At=S.MarkMs(I);
    const double Side=Pan(I);
    if (S.Tape || I==2)
    {
        Tap(Out,At-364,I==2 ? -.86:Side,false);
        Tap(Out,At,I==2 ? .86:Side,true);
    }
    else
    {
        // Четыре пометки на обороте билета. Последняя открывает вход.
        Contact(Out,At-1091,Side,6700.);
        Contact(Out,At-727,Side,3800.);
        Contact(Out,At-364,Side,7750.);
        Contact(Out,At,Side,13500.);
    }
}
}

// 48 кГц, PCM16 LR. Фон запускается один раз, сохраняет фазу и при
// пропуске. В ответах используется та же абсолютная позиция в мастере.
inline std::vector<int16_t> Bed(const PosadkaSound::Master* Song,bool Tape)
{
    using namespace Booth;
    Set S;
    S.Start(Tape);
    Pcm Out(2*Frames);
    if (Song && Song->Ready())
    {
        Song->OnTheBet(Out.data(),Frames,0.);
        double Slow[2]{};
        for (int N=0;N<Frames;++N)
        {
            double Gain=.93*Soft(Frames-1-N,285*Ms);
            for (int I=0;I<3;++I)
            {
                const int Age=N-S.MarkMs(I)*Ms;
                Gain*=1.-.62*Soft(Age+115*Ms,96*Ms)*Soft(187*Ms-Age,131*Ms);
                Gain*=1.-.43*Envelope(Age-ReplyMs*Ms);
            }
            for (int C=0;C<2;++C)
            {
                auto& V=Out[2*N+C];
                // Ветка кассеты смягчает верх, прямой канал не трогаем.
                if (Tape) Slow[C]+=.54*(V-Slow[C]);
                V=Add(0,Gain*(Tape ? .72*Slow[C]+.28*V:double(V)));
            }
        }
    }
    if (Tape) Contact(Out,108,-.55,8400.);
    for (int I=0;I<3;++I) Announce(Out,S,I);
    return Out;
}

// После закрытия каждого окна запускается только этот слой с позиции S.T.
// Между закрытием окна и входом 390 мс. Оба канала затихнут до следующего
// запуска, поэтому для всех трёх ответов хватает одного аудиокомпонента.
inline std::vector<int16_t> Answer(const PosadkaSound::Master* Song,const Set& S,int I)
{
    using namespace Booth;
    if (I<0 || I>=3 || I>=S.Resolved()) return {};
    const int Begin=S.MarkMs(I)+ReplyMs;
    const double Side=Pan(I);
    Pcm Out(2*(Begin+LengthMs)*Ms);
    if (!(S.Hits&(1<<I)))
    {
        // Разъём дребезжит и закрывается. Фон продолжает идти под паузой.
        Contact(Out,Begin,Side,9950.);
        Contact(Out,Begin+53,Side,5950.);
        Contact(Out,Begin+142,Side,3140.);
        return Out;
    }
    if (Song && Song->Ready())
    {
        // Два разнесённых кабинета. У ближнего слышен прямой сигнал,
        // у дальнего остаётся короткое отражение от стены гаражного ряда.
        auto* Dry=Out.data()+2*Begin*Ms;
        Song->OnTheBet(Dry,LengthMs*Ms,Begin*.001);
        for (int N=LengthMs*Ms-1;N>=0;--N)
        {
            const double Gain=Envelope(N);
            for (int C=0;C<2;++C)
            {
                const double Direct=I==2 ? .84:(C==I ? 1.08:.07);
                const int K=2*N+C,J=K-2*(C ? 31:19)*Ms;
                const double Bounce=J>=0 ? Dry[J]*.16:0.;
                Dry[K]=Add(0,Gain*(Direct*Dry[K]+Bounce));
            }
        }
    }
    Tap(Out,Begin,Side,true);
    if (I==2) Tap(Out,Begin+364,.73,false);
    return Out;
}
}
