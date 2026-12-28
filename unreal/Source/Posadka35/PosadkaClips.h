// Обломки ушек фар, пружинные фиксаторы и сколы решётки.
// Координаты мира в метрах, ось Y вверх. Реакцию на кузов уже
// передали крепления. Мелочь не меняет импульс и траекторию автомобиля.
#pragma once
#include "PosadkaDebris.h"

namespace PosadkaPanels
{
inline Vec Cross(Vec A,Vec B) { return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; }
inline double Norm(Vec A) { return std::sqrt(A.Squared()); }
inline Vec Rotate(Vec V,Vec Axis,double A)
{
    const double C=std::cos(A);
    return V*C+Cross(Axis,V)*std::sin(A)+Axis*(Axis.Dot(V)*(1.-C));
}
struct Clip
{
    Vec Position{},Velocity{},Along{},Across{},Spin{};
    double Length=0.,Width=0.,Thickness=0.,Floor=0.,Age=0.,Forecast=0.;
    Plane Contact{},Ground{},Wall{};
    int Source=0,Pin=0,Hits=0;
    bool Steel=false,Rest=false;
};

class ClipFlight
{
    std::vector<Clip> Pool;
    unsigned Seed=0x35071,Version=0;
    bool Moving=false;
    double Unit()
    {
        Seed=1664525u*Seed+1013904223u;
        return (Seed>>8)*(1./16777216.);
    }
    static void Advance(Clip& P,double Dt,const Scene* World)
    {
        const auto V=P.Velocity;
        // У тонкой пластинки сопротивление зависит от угла к потоку.
        const auto Normal=Cross(P.Along,P.Across);
        const double Drag=(P.Steel ? .019 : .063)*(.26*Norm(V)+std::abs(V.Dot(Normal)));
        P.Velocity=(V-Vec{0,9.81*Dt,0})*(1./(1.+Drag*Dt));
        P.Position=P.Position+(V+P.Velocity)*(.5*Dt);
        P.Age+=Dt;
        const double Rate=Norm(P.Spin);
        if (Rate>.001)
        {
            const auto Axis=P.Spin*(1./Rate);
            P.Along=Rotate(P.Along,Axis,Dt*Rate);
            P.Across=Rotate(P.Across,Axis,Dt*Rate);
            P.Spin=P.Spin*(1.-.65*Dt);
        }
        const bool Flat=!World || World->Flat();
        P.Forecast-=Dt;
        if (Flat)
        {
            P.Contact={{0,P.Floor,0},{0,1,0}};
            P.Ground=P.Wall={};
            P.Forecast=0.;
        }
        else if (P.Forecast<=0.)
        {
            // Вылет за бордюр должен отменять предыдущую опорную плоскость.
            P.Ground={};
            // Один короткий отрезок вперёд, на отскоке обновим сразу.
            constexpr double Horizon=.05;
            Plane Hit;
            const double Radius=.72*P.Length;
            const Vec Sweep=P.Velocity*Horizon-Vec{0,4.905*Horizon*Horizon,0};
            const Vec End=P.Position+Sweep*(1.+Radius/std::max(.001,Norm(Sweep)));
            P.Contact=World->Trace(P.Position-V*Dt,End,Hit) ? Hit : Plane{};
            if (P.Contact.Normal.Y>.62)
            {
                P.Ground=P.Contact;
                P.Contact={};
            }
            if (P.Contact.Normal.Squared()>.5) P.Wall=P.Contact;
            if (P.Ground.Normal.Squared()<.5 && (P.Position.Y-P.Floor<.35 || P.Contact.Normal.Squared()>.5))
            {
                // Касание земли краем осколка может предшествовать
                // касанию центром. В углу нужна и стена, и дорога.
                const Vec Start=P.Position+Vec{0,Radius,0};
                P.Ground=World->Trace(Start,P.Position-Vec{0,.36,0},Hit) && Hit.Normal.Y>.62 ? Hit : Plane{};
            }
            // Луч вдоль скорости может перелететь край тротуара до
            // того, как его покинет задний край вращающегося обломка.
            const Vec Tangent{P.Velocity.X,0,P.Velocity.Z};
            const double Speed=Norm(Tangent);
            if (Speed>.6 && P.Ground.Normal.Y>.62 &&
                (P.Position-P.Ground.At).Dot(P.Ground.Normal)>Radius)
            {
                const Vec Tail=P.Position-Tangent*(Radius/Speed);
                if (World->Trace(Tail+Vec{0,Radius,0},Tail-Vec{0,.36,0},Hit) &&
                    Hit.Normal.Y>.62 && (Hit.At-P.Ground.At).Dot(P.Ground.Normal)>.015)
                {
                    P.Ground=Hit;
                    P.Forecast=0.;
                }
                else P.Forecast=Horizon-Dt;
            }
            else P.Forecast=Horizon-Dt;
        }
        for (const auto& Surface:{P.Contact,P.Ground})
        {
            const Vec N=Surface.Normal;
            if (N.Squared()<.5) continue;
            const double Dot=N.Dot(P.Velocity);
            const double Bottom=.5*(std::abs(P.Along.Dot(N))*P.Length+std::abs(P.Across.Dot(N))*P.Width+
                std::abs(Cross(P.Along,P.Across).Dot(N))*P.Thickness)+
                std::max(0.,-Cross(P.Along,P.Across).Dot(N))*P.Length*(P.Steel ? .11 : .018);
            const double Gap=(P.Position-Surface.At).Dot(N)-Bottom;
            if (Gap<=0.)
            {
                P.Position=P.Position-N*Gap;
                if (Dot>=0.) continue;
                const auto Slip=P.Velocity-N*Dot;
                const double Speed=Norm(Slip);
                const double Bounce=P.Steel ? .39 : .24;
                const double Keep=std::max(0.,1.+.57*(1.+Bounce)*Dot/std::max(.0001,Speed));
                P.Velocity=Slip*Keep-N*(Dot*Bounce);
                P.Spin=P.Spin*.44+Cross(N,Slip)*(1.7*Keep);
                ++P.Hits;
                if (N.Y<.62 || Dot<-.6) P.Forecast=0.;
                if (P.Velocity.Squared()<.16 && N.Y>.62)
                {
                    Vec Tangent=P.Along-N*P.Along.Dot(N);
                    if (Tangent.Squared()<.01) Tangent=Cross(P.Across,N);
                    P.Along=Tangent*(1./Norm(Tangent));
                    P.Across=Cross(N,P.Along);
                    P.Position=P.Position+N*(.5*P.Thickness-Bottom+.0005);
                    // Укладка меняет вылет свободного края. Учитываем
                    // последнюю вертикальную стенку в углу с дорогой.
                    if (!Flat)
                    {
                        const auto Reach=P.Along*(.64*P.Length);
                        Plane Hit;
                        for (const double Sign:{-1.,1.})
                            if (World->Trace(P.Position,P.Position+Reach*Sign,Hit) &&
                                std::abs(Hit.Normal.Dot(N))<.4)
                            {
                                P.Wall=Hit;
                                break;
                            }
                    }
                    const Vec Wall=P.Wall.Normal;
                    const Vec Push=Wall-N*Wall.Dot(N);
                    if (Push.Squared()>.8 && (P.Position-P.Wall.At).Squared()<.25)
                    {
                        const double Extent=.5*(std::abs(P.Along.Dot(Wall))*P.Length+
                            std::abs(P.Across.Dot(Wall))*P.Width+std::abs(N.Dot(Wall))*P.Thickness)
                            +std::max(0.,-N.Dot(Wall))*P.Length*(P.Steel ? .11 : .018);
                        const double Penetration=Extent-(P.Position-P.Wall.At).Dot(Wall);
                        if (Penetration>0.) P.Position=P.Position+Push*(Penetration/Push.Squared());
                    }
                    P.Rest=true;
                    P.Velocity=P.Spin={};
                }
            }
        }
        // Потерянный за краем карты фрагмент не держит физику активной.
        if (P.Age>4. || P.Position.Y<P.Floor-12.) { P.Rest=true; P.Length=0.; }
    }
public:
    static constexpr unsigned Capacity=24;
    const std::vector<Clip>& Parts() const { return Pool; }
    unsigned Revision() const { return Version; }
    bool Active() const { return Moving; }
    void Reset() { Pool.clear(); ++Version; Moving=false; Seed=0x35071; }
    void Break(int Part,int Bolt,Vec Position,Vec Forward,Vec Up,Vec Inherited,double Speed,double Floor)
    {
        // 3 и 4 — жёсткие блоки фар, 5 — решётка. Слабый излом
        // оставляет крепление в гнезде. Каждый болт рвётся один раз.
        if (Speed<1.35) return;
        const int Pieces=Speed>5.5 ? 2 : 1;
        const Vec Side=Cross(Up,Forward)*(Bolt&1 ? 1. : -1.);
        for (int K=0;K<Pieces && Pool.size()<Capacity;++K)
        {
            if (Pool.empty()) Pool.reserve(Capacity);
            auto& P=Pool.emplace_back();
            P.Source=Part; P.Pin=Bolt; P.Floor=Floor;
            P.Steel=Part!=5 && K==0 && (Bolt&2);
            P.Length=P.Steel ? .021+.016*Unit() : .031+.044*Unit();
            P.Width=P.Length*(.22+.40*Unit());
            P.Thickness=.0012+(P.Steel ? .0009 : .0027)*Unit();
            P.Position=Position;
            const auto Energy=std::min(9.,.67*Speed);
            P.Velocity=Inherited+(Forward*(.24+.47*Unit())+Side*(.12+.55*Unit())+
                Up*(.64*Unit()-.14))*Energy;
            P.Along=Rotate(Forward,Up,Unit()*6.283185);
            P.Across=Cross(P.Along,Up);
            P.Spin=(Forward*(Unit()-.5)+Up*(Unit()-.5)+Side*(Unit()-.5))*(14.+7.*Energy);
            Moving=true;
        }
    }
    void Step(double Dt,const Scene* World)
    {
        if (!Moving) return;
        ++Version;
        Moving=false;
        for (auto& P:Pool) if (!P.Rest)
        {
            Advance(P,Dt,World);
            Moving|=!P.Rest;
        }
    }
};
}
