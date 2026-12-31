// Стереодорожка уже передана драйверу. Резерв до StopDelayed нужен
// также при автоматической смене фазы, которая сама вызовет Stop или FadeOut.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaPlayout
{
inline constexpr double Margin=.08;

struct Tail
{
    double End=0.;
    double Held=0.;
    void Arm(double Length) {End=Length;Held=0.;}

    // T отсчитывается от того же нуля, что и исходная очередь. До последнего
    // кадра, включая внутренние границы реплик, часы сцены не меняются.
    // При переходе на следующий план сначала исчерпываем резерв этого звука.
    float Step(double T,float Dt)
    {
        if (!(End>0.) || !std::isfinite(Dt) || Dt<=0.f || T+Dt+1.e-6<End) return Dt;
        // Не даём игре перескочить через границу из-за допуска 1 мкс в Take.
        const double Lead=std::max(0.,End-T-.0001);
        const double Use=std::min(Margin-Held,double(Dt)-Lead);
        Held+=Use;
        if (Held+1.e-9>=Margin) *this={};
        return float(double(Dt)-Use);
    }
};
}
