// Работа трения выступающего металла при скольжении на боку или крыше.
// Вход в метрах и секундах. Только отбор и интенсивность частиц.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaDamage
{
struct SlideTrace
{
    enum class Surface { None, Side, Roof, Rack };
    Surface Previous=Surface::None;
    double Work=0.;
    void Clear() { Previous=Surface::None; Work=0.; }

    // Не переносим тепло через отрыв и с борта на багажник.
    double Sample(Surface Part,double Gap,double Speed,double Mass,double Nz,
                  double Wetness,double Impact,double Dt)
    {
        if (Part==Surface::None || !(Nz>.60 && Nz<=1.001 && Gap>=-.15 && Gap<=.012 &&
            Speed>3. && Mass>0. && Dt>0. && Wetness>=0. && Wetness<1.))
        {
            Clear();
            return 0.;
        }
        if (Part!=Previous) { Clear(); Previous=Part; }
        const double Dry=1.-Wetness;
        // Вклад пятна по оценке касательной силы трения. Остальную
        // нагрузку принимают другие части кузова. Масштаб искр условный.
        const double Load=Mass*9.81*Nz*.065;
        const double Rub=std::min(32.,Speed-3.)*Dt;
        const double Strike=std::clamp(Impact,0.,8.)*.06;
        Work+=Load*.35*(Rub+Strike)*Dry*Dry;
        if (Work<54.) return 0.;
        const double Level=std::clamp(Work/34.,1.,5.);
        Work=0.;
        return Level;
    }
};
}
