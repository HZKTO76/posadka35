// Первые подработки Царёва. В журнал попадает только подтверждённая развязка.
#pragma once
#include "PosadkaChapters.h"
#include <cstdint>
#include <vector>

namespace PosadkaDebt
{
enum class Phase { Off,Offer,Listen,Check,Miss,Ready };

struct Session
{
    Phase Now=Phase::Off;
    bool Kiosk=false,Knocks=false,Original=false;
    double T=0.;
    int Marks=0,Answer=0,Offset=0;
    static constexpr double Length=6.;
    static constexpr int Bars=144;
    std::array<float,Bars> Peaks{};

    bool Active() const { return Now!=Phase::Off; }
    bool At(int Page) const { return Page==(Kiosk ? 2:1); }
    void Begin(const PosadkaChapters::Reading& Book)
    {
        *this={};
        Now=Phase::Offer;
        Kiosk=Book.Page==2;
        Knocks=Book.Extra(0);
        // После работы в боксе Миха прислал фотографию позднего чека.
        // Касперу теперь нужен первый, чтобы предъявить оба.
        Original=Kiosk && Book.Extra(1);
        // При повторе и загрузке у ларька сохраняются те же часы и чеки.
        Offset=Book.First(0) ? -1:Knocks ? 2:1;
    }
    void Replay()
    {
        T=0.;
        Marks=Answer=0;
        Now=Phase::Listen;
    }
    void Waveform(const std::vector<int16_t>& Pcm)
    {
        Peaks.fill(0.f);
        if (Pcm.empty()) return;
        int Highest=1;
        for (auto V:Pcm) Highest=std::max(Highest,std::abs(int(V)));
        for (size_t I=0;I<Pcm.size();++I)
        {
            auto& Amp=Peaks[I*Bars/Pcm.size()];
            Amp=std::max(Amp,float(std::abs(int(Pcm[I])))/float(Highest));
        }
    }

    int Events() const { return Kiosk ? 1:3; }
    double Start(int I) const { return Kiosk ? 2.70:1.20+1.65*I; }
    double Span() const { return Kiosk ? .74:.58; }
    bool Has(int I) const { return (Marks&(1<<I))!=0; }
    int Count() const { return int(Has(0))+int(Has(1))+int(Has(2)); }
    int Window() const
    {
        if (Now==Phase::Listen)
            for (int I=0;I<Events();++I)
                if (!Has(I) && T+1.e-6>=Start(I) && T+1.e-6<Start(I)+Span()) return I;
        return -1;
    }
    bool UsedKnocks() const { return !Kiosk && Knocks && Count()==2; }

    // На записи платёж прошёл через две секунды после гудка в 22:14:30.
    // Часы кассы и телефона расходятся. Соседний чек пробит раньше гудка.
    int Receipt(int Pick) const
    {
        const bool Later=(Pick==1)==(Offset==1);
        return (Later ? 32:29)+Offset;
    }
    bool Match(int Pick) const { return (Pick==1 || Pick==2) && Receipt(Pick)-Offset==(Original ? 29:32); }

    void Listen(double Dt,bool Tap)
    {
        if (Now!=Phase::Listen || !std::isfinite(Dt) || Dt<=0.) return;
        const int Before=Window();
        T=std::min(Length,T+std::min(.1,Dt));
        const int Point=Before>=0 ? Before:Window();
        if (Tap && Point>=0) Marks|=1<<Point;
        if (T+1.e-6<Length) return;
        T=Length;
        if (Kiosk) Now=Has(0) ? Phase::Check:Phase::Miss;
        else Now=Count()==3 || UsedKnocks() ? Phase::Ready:Phase::Miss;
    }
    void Check(int Pick)
    {
        if (Now!=Phase::Check || (Pick!=1 && Pick!=2)) return;
        Answer=Pick;
        Now=Match(Pick) ? Phase::Ready:Phase::Miss;
    }
};
}
