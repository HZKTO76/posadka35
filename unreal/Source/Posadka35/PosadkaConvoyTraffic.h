// №47. Габарит движущегося фургона для дорожного потока и запас пути
// до следующего занятого участка. Проверяем обе оси каждого кузова.
#pragma once
#include "PosadkaConvoy.h"
#include "PosadkaTraffic.h"

namespace PosadkaConvoy
{
inline PosadkaTraffic::Occupant Cab(double At,double Speed)
{
    const auto P=Place(At);
    return {P.X,P.Y,P.Yaw,Speed*std::cos(P.Yaw),Speed*std::sin(P.Yaw),false,2.26,1.11};
}
// До выезда из кармана оставляем проход уже идущей по левой стороне
// попутной машине. Если ждать фактического пересечения траекторий,
// Follow остановит её рядом с дверью и оба водителя будут ждать друг друга.
inline double MergeLimit(double At,const PosadkaTraffic::Pose& Obstacle,double Look)
{
    // От начала обоих карманов на 26-м метре между осями ещё больше
    // четырёх метров, на 35-м траектории кузовов впервые пересекаются.
    const double Start=At>=Road::Swap ? Road::Swap:0.;
    const double Hold=Start+26.-At;
    if (Hold<0. || Hold>Look || Obstacle.SignedSpeed()<=.1 || Obstacle.Wreck) return Look;
    const auto Lane=Place(Start+57.);
    if (std::cos(Lane.Yaw-Obstacle.Heading)<.95) return Look;
    const double X=Lane.X-Obstacle.X,Y=Lane.Y-Obstacle.Y;
    const double C=std::cos(Lane.Yaw),S=std::sin(Lane.Yaw);
    if (std::abs(X*S-Y*C)>2.6) return Look;
    const double UntilMerge=X*C+Y*S-22.;
    // Отсюда с места до слияния 9 м и ещё 13 м до выхода Читырки.
    // Время даём обеим машинам, включая полсекунды на запас.
    const double Time=std::sqrt(2.*22./2.2)+.5;
    return UntilMerge>0. && UntilMerge<Obstacle.SignedSpeed()*Time+6. ? Hold:Look;
}
inline double Free(double At,const PosadkaTraffic::Pose& Obstacle)
{
    const auto P=Spot(At);
    constexpr double Look=30.,Stride=.5;
    const double Limit=MergeLimit(At,Obstacle,Look);
    if (PosadkaTraffic::Sq(P.X-Obstacle.X,P.Y-Obstacle.Y)>36.*36.) return Limit;
    const double Depth=PosadkaTraffic::Overlap(Obstacle,Cab(At,0.));
    const auto Hits=[&](double D)
    {
        auto Q=Cab(At+D,0.);
        Q.HalfLength+=.26;
        Q.HalfWidth+=.05;
        const double Next=PosadkaTraffic::Overlap(Obstacle,Q);
        return Next>0. && Next>=Depth;
    };
    for (double D=Stride;D<=Limit;D+=Stride)
    {
        if (Hits(D))
        {
            // Уточняем только последний полуметр. При подъезде к очереди
            // точка торможения больше не скачет на целый шаг поиска.
            double Low=D-Stride,High=D;
            for (int I=0;I<(D<2. ? 15:7);++I)
            {
                const double Mid=.5*(Low+High);
                if (Hits(Mid)) High=Mid;
                else Low=Mid;
            }
            return std::max(0.,Low-.65);
        }
        if (At+D>=End()) break;
    }
    return Limit;
}
}
