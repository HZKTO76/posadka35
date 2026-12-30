// Вид из правого переднего кресла. Геометрия в сантиметрах кузова.
// Отдельно от камеры игрока — фотографирует второй герой.
#pragma once
#include <cmath>
#include <initializer_list>

namespace PosadkaStory
{
enum class NumberView { Hidden,Front,Rear };

struct StationLens
{
    static constexpr double EyeX=-24.,EyeY=36.,EyeZ=115.;
    // Центры MI_18 на текущих панелях 2 и 14 Торпеды.
    static double X(NumberView V) { return V==NumberView::Front ? 215.:-193.99; }
    static double Z(NumberView V) { return V==NumberView::Front ? 41.9:69.98; }

    // Горизонтальный охват 4,4 м. В кадре остаются колёса и фонарь.
    static constexpr int Width=640,Height=360;
    static constexpr double CentreZ=78.;
    static double Field(double DistanceCm)
    {
        return 2.*std::atan2(220.,DistanceCm)*57.29577951308232;
    }

    // Стабилизация вырезает участок 4,4 м из широкого поля камеры.
    // Требуем вписать в круг изображения (96°) даже дальний угол кропа.
    static bool Fits(double Facing,double DistanceCm)
    {
        const double Radius=std::hypot(220.,220.*Height/Width);
        const double Margin=48.*.0174532925199433-std::atan2(Radius,DistanceCm);
        return Margin>=0. && Facing>=std::cos(Margin);
    }

    // Eye — положение объектива в системе такси. Aim — направление от
    // объектива к центру номера в системе нашей машины, нормированное.
    template<class Direction,class Blocked>
    static NumberView Inspect(double Ex,double Ey,double Ez,Direction Aim,Blocked Occluded)
    {
        const auto V=Ex>0. ? NumberView::Front:NumberView::Rear;
        const double DX=Ex-X(V),DZ=Ez-Z(V);
        const double D=std::sqrt(DX*DX+Ey*Ey+DZ*DZ);
        const double Face=V==NumberView::Front ? DX:-DX;
        // Не снимаем сквозь спинку сиденья, боковину такси или свой капот.
        if (!(D>=450. && D<=3400. && Face>=.78*D && Aim(X(V),Z(V))>=.75)) return NumberView::Hidden;
        if (Occluded(X(V),0.,Z(V))) return NumberView::Hidden;
        for (double Side:{-23.,23.}) for (double CornerZ:{-4.,4.})
            if (Occluded(X(V),Side,Z(V)+CornerZ)) return NumberView::Hidden;
        return V;
    }
};
}
