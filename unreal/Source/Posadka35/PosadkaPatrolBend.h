// Ограничения захода патруля в поворот. Метры, м/с, радианы.
#pragma once
#include "PosadkaDispatch.h"

namespace PosadkaPursuit::PatrolBend
{
struct Plan
{
    double Limit=std::numeric_limits<double>::infinity();
    bool Near=false;
};

inline Plan Approach(const Route& R,double S,double Current,double Decel,double Grip,bool InLane,double Crossing)
{
    Plan Result;
    const auto SlowFor=[&](double D,double Speed)
    {
        Result.Limit=std::min(Result.Limit,std::sqrt(Speed*Speed+1.55*Decel*std::max(0.,D)));
    };
    SlowFor(Crossing-6.,4.8);
    // Тормозим до поворота. Оценка кривизны в окнах по 10 м
    // не зависит от плотности точек ломаной в traffic.bin.
    // На резкой дуге прямая к цели проходит через внутреннюю
    // обочину. Не перехватываем управление у манёвра или заднего хода.
    constexpr double Tight=.18; // рад за 10 м
    double PreviousH=R.Bearing(S);
    Result.Near=InLane && std::abs(std::remainder(PreviousH-R.Bearing(S-8.),6.283185307179586))>Tight;
    for(double D=10.;D<30.+Current*Current/(1.5*Decel);D+=10.)
    {
        const double NextH=R.Bearing(S+D);
        const double Angle=std::abs(std::remainder(NextH-PreviousH,6.283185307179586));
        if(Angle>.018) SlowFor(D-12.,std::sqrt(Grip*8./Angle));
        if(InLane && D-10.<Crossing && Angle>Tight)
        {
            // Уточняем максимум кривизны только у резкого изгиба.
            // Запас поперечного сцепления 30% на коррекцию траектории.
            Result.Near=Result.Near || D<=std::max(40.,10.+2.5*Current);
            double LastH=PreviousH;
            for(double T=D-8.;T<=D && T<Crossing;T+=2.)
            {
                const double H2=T==D ? NextH : R.Bearing(S+T);
                const double Delta=std::abs(std::remainder(H2-LastH,6.283185307179586));
                if(Delta>.025) SlowFor(T-4.,std::sqrt(Grip*1.4/Delta));
                LastH=H2;
            }
        }
        PreviousH=NextH;
    }
    // Узкая улица с физическими неровностями. Меньшая дистанция
    // наведения и торможение перед препятствием, без переноса машины.
    const auto& Zone=R.Narrow;
    const double Scan=15.+Current*Current/(1.5*Decel);
    if(InLane && Zone.End>Zone.Begin && S<Zone.End && S+Scan>=Zone.Begin)
    {
        Result.Near=Result.Near || Zone.Contains(S);
        const double End=std::min({Scan,Zone.End-S,Crossing});
        for(double D=std::max(0.,Zone.Begin-S);D<=End;D+=2.)
        {
            const double V=R.At(S+D).Limit;
            if(V<=Zone.HazardLimit) SlowFor(D-4.,V);
        }
    }
    return Result;
}

// Два встречных направления в traffic.bin идут парами. Смещение
// включаем лишь при наличии встречного отрезка слева, почти параллельного.
// Оставляем место левым углам кузова на узкой дуге.
inline double SideRoom(const Flow& Traffic,int Path,const Pose& Aim)
{
    const auto Pair=static_cast<std::size_t>(Path^1);
    if(Pair>=Traffic.Roads.size()) return 0.;
    const auto& Lane=Traffic.Roads[Pair].Path;
    const double C=std::cos(Aim.Heading),S=std::sin(Aim.Heading);
    double Gap=2.65;
    for(std::size_t K=1;K<Lane.size();++K)
    {
        const auto& A=Lane[K-1];
        const auto& B=Lane[K];
        const double X=Aim.X-A.X,Y=Aim.Y-A.Y,L=B.S-A.S;
        if(Sq(X,Y)>(L+Gap)*(L+Gap) || L<=0.) continue;
        const double U=(B.X-A.X)/L,V=(B.Y-A.Y)/L;
        if(U*C+V*S>-.92) continue;
        const double T=std::clamp(X*U+Y*V,0.,L);
        const double Left=(Y-V*T)*C-(X-U*T)*S;
        const double D=Sq(X-U*T,Y-V*T);
        if(Left>1.80 && D<Gap*Gap) Gap=std::sqrt(D);
    }
    return std::min(.42,(2.65-Gap)*1.2);
}

}
