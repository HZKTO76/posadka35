// №29. Первые шаги Царёва на балконе. Тот же такт для контроллера, поз и звуков.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaStepsTiming.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSteps
{
enum class Phase { Closed,Start,Rise,Wait,Stride,Slip,Support,Rail,Listen,Ready,Verse,Choose,Play,Review };
struct Input
{
    bool Left=false,Right=false,Act=false;
    int Pick=0;
};
struct Take
{
    Phase Now=Phase::Closed;
    int Done=0,Hits=0,Help=0,Misses=0,Mix=0;
    unsigned Late=0;
    bool Echo=false,Hurt=false,Braced=false,Lost=false;
    double T=0.,Clock=0.,Spare=0.;
    bool Active() const {return Now!=Phase::Closed;}
    bool Left() const {return !(Done%2);}
    bool Saved() const {return Now==Phase::Review && Mix!=0;}
    bool Together() const {return (Hits>=4 || Help>=3) && (Mix==1 || Mix==3);}
    double Open() const {return Hurt ? .60:.50;}
    bool Beat() const {return Now==Phase::Wait && T>=Open()-1.e-7 && T<Open()+.5-1.e-7;}
    void Cut(Phase P) {Now=P;T=0.;}
    void Begin(const PosadkaChapters::Reading& B)
    {
        *this={};
        if (B.Page!=29) return;
        Echo=B.DawnEcho;
        Hurt=!B.First(21);
        Cut(Phase::Start);
    }
    double Duration() const
    {
        switch (Now)
        {
        case Phase::Start:case Phase::Rise:case Phase::Rail:return 2.5;
        case Phase::Stride:return Braced ? 1.:.75;
        case Phase::Slip:return 1.5;
        case Phase::Support:return 1.25;
        case Phase::Listen:return 3.;
        case Phase::Verse:return 4.;
        case Phase::Play:return 6.;
        default:return 0.;
        }
    }
    double Fraction() const {return Duration() ? std::min(1.,T/Duration()):0.;}
    static double Ease(double A){return A*A*(3.-2.*A);}
    double Progress() const {return Done+(Now==Phase::Stride ? Ease(Fraction()):0.);}
    double Rising() const {return Now<Phase::Rise ? 0.:Now==Phase::Rise ? Ease(Fraction()):1.;}
    double Sway() const
    {
        if (Now==Phase::Slip)
            return T<.38 ? Ease(T/.38):1.-.62*Ease((T-.38)/1.12);
        if (Now==Phase::Support && Lost) return .38*(1.-Ease(Fraction()));
        return 0.;
    }
    double Lean() const {return Now<Phase::Rail ? 0.:Now==Phase::Rail ? Ease(Fraction()):1.;}

    void Press(Input K)
    {
        if (Now==Phase::Wait)
        {
            // Можно позвать Утюга даже до первого шага. После поддержки нет
            // срока на перенос веса. Повторное E не накручивает очки помощи.
            if (K.Act && !Braced) {Cut(Phase::Support);return;}
            if (!K.Left && !K.Right) return;
            if (K.Left==K.Right || K.Left!=Left() || (!Braced && T<Open()-1.e-7))
            {
                Misses=std::min(999,Misses+1);
                Braced=false;Lost=true;
                Cut(Phase::Slip);
                return;
            }
            if (Braced) ++Help;
            else if (Beat()) ++Hits;
            else Late|=1u<<Done;
            Cut(Phase::Stride);
        }
        else if (Now==Phase::Ready && K.Act) Cut(Phase::Verse);
        else if ((Now==Phase::Choose || Now==Phase::Review) &&
                 K.Pick>=1 && K.Pick<=(Echo ? 3:2))
        {
            Mix=K.Pick;
            Cut(Phase::Play);
        }
    }
    void Advance(double Dt,Input K={})
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        Press(K);
        constexpr double Step=1./120.;
        Spare+=std::min(.1,Dt);
        while (Spare>=Step-1.e-8)
        {
            Spare-=Step;
            Clock+=Step;T+=Step;
            if (!Duration() || T<Duration()-1.e-7) continue;
            switch (Now)
            {
            case Phase::Stride:
                Braced=false;
                if (++Done==6) Cut(Phase::Rail);
                else Cut(Phase::Wait);
                break;
            case Phase::Support:
                Braced=true;Lost=false;Cut(Phase::Wait);
                break;
            default:Cut(Phase(int(Now)+1));break;
            }
        }
    }
};
inline bool PartnerLine(const Take& V)
{
    return V.Now==Phase::Start || V.Now==Phase::Support || V.Now==Phase::Listen;
}
inline const char* Line(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Start:return V.Hurt ? "Тише. Шов ещё тянет. Давай плечо.":"До перил шесть шагов. Начни с левой.";
    case Phase::Rise:return V.Echo ? "Только не стучи. Вчера всю ночь писал.":"Только не тащи меня. Считай.";
    case Phase::Slip:return "Стой… Ногу повело.";
    case Phase::Support:return V.Lost ? "Держу. Не спеши.":"Навались. Я рядом.";
    case Phase::Rail:return V.Misses ? "Ни разу не отпустил. Даже когда я орал.":"Шесть. А ты говорил, до двери бы.";
    case Phase::Listen:return V.Echo ? "Слышишь? Это же вчерашний стук. Пиши!":
        V.Help ? "Мы с тобой и в школу так шли. Пиши.":"Вики ждёт припев. Давай с моего счёта.";
    case Phase::Verse:return V.T<2. ? "Я сел так низко, что искрил асфальт.":"Встал на ноги. Брат не дал упасть.";
    default:return "";
    }
}
}
