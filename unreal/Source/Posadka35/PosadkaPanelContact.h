// Контакт выпуклых оболочек оторванных деталей. Оси Three, метры,
// килограммы и секунды. Форма в мировых осях относительно центра массы.
#pragma once
#include "PosadkaSoft.h"
#include <array>

namespace PosadkaContact
{
using PosadkaSoft::Vec;
inline Vec Cross(Vec A,Vec B) { return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; }
constexpr double Skin=.014; // суммарная погрешность двух прореженных оболочек

struct Hull
{
    Vec Position{},Velocity{},Omega{},Low{},High{},Interior{};
    std::array<Vec,120> Points;
    int Count=0;
    double InverseMass=0.,InverseInertia=0.;
    unsigned Supports=0;
    void Add(Vec V)
    {
        if (Count>=int(Points.size())) return;
        if (!Count) Low=High=V;
        Low={std::min(Low.X,V.X),std::min(Low.Y,V.Y),std::min(Low.Z,V.Z)};
        High={std::max(High.X,V.X),std::max(High.Y,V.Y),std::max(High.Z,V.Z)};
        Points[Count++]=V;
        Interior=Interior+V;
    }
    Vec Centre() const { return Position+Interior*(1./Count); }
    Vec Support(Vec Axis) const
    {
        Vec Sum=Points[0];
        double S=Axis.Dot(Sum);
        int Ties=1;
        for (int I=1;I<Count;++I)
        {
            const double D=Axis.Dot(Points[I]);
            if (D>S+1.e-13) { S=D; Sum=Points[I]; Ties=1; }
            else if (std::abs(D-S)<=1.e-13) { Sum=Sum+Points[I]; ++Ties; }
        }
        // При лобовом ударе через центр симметричной грани не
        // прикладываем весь импульс к первой попавшейся вершине.
        return Position+Sum*(1./Ties);
    }
    Vec Speed(Vec Arm) const { return Velocity+Cross(Omega,Arm); }
    double Effective(Vec Arm,Vec Direction) const
    {
        return InverseMass+InverseInertia*Cross(Arm,Direction).Squared();
    }
    void Apply(Vec Arm,Vec Force)
    {
        Velocity=Velocity+Force*InverseMass;
        Omega=Omega+Cross(Arm,Force)*InverseInertia;
    }
};
struct Touch
{
    Vec Normal{},At{}; // от A к B, общая точка приложения двух импульсов
    double Depth=0.;
};

namespace Detail
{
struct Vertex { Vec Delta,Mid; };

// Пересечение луча из внутренней точки разности Минковского с её
// границей (MPR). У вершин сохраняются координаты исходных опор.
inline bool Portal(const Hull& A,const Hull& B,Touch& Hit)
{
    const Vec Base=A.Centre()-B.Centre();
    const Vec Ray=Base.Squared()>1.e-18 ? Base*(-1.):Vec{0.,1.e-8,0.};
    const auto Extreme=[&](Vec N)
    {
        const Vec P=A.Support(N),Q=B.Support(N*(-1.));
        // Скругление входит в опорную функцию. Добавление допуска
        // только вдоль нормали найденной грани даёт ложные касания рёбер.
        return Vertex{P-Q-Base+N*(Skin/std::sqrt(N.Squared())),(P+Q)*.5};
    };
    const auto Area=[&](Vertex P,Vertex Q){return Cross(P.Delta,Q.Delta).Dot(Ray);};
    const auto Behind=[&](Vertex P,Vec N)
    {
        return (Base+P.Delta).Dot(N)<0.;
    };
    auto U=Extreme(Ray);
    if (Behind(U,Ray)) return false;
    Vec Axis=Cross(U.Delta,Ray);
    if (Axis.Squared()<1.e-22)
        Axis=Cross(Ray,std::abs(Ray.X)>std::abs(Ray.Y)?Vec{0,1,0}:Vec{1,0,0});
    auto V=Extreme(Axis);
    if (Behind(V,Axis)) return false;
    if (Area(U,V)<0.) std::swap(U,V);
    for (int I=0;I<16;++I)
    {
        Axis=Cross(U.Delta,V.Delta);
        if (Axis.Squared()<1.e-24) return false;
        auto W=Extreme(Axis);
        if (Behind(W,Axis)) return false;
        if (Area(V,W)<-1.e-15) { U=W; continue; }
        if (Area(W,U)<-1.e-15) { V=W; continue; }
        // Три грани конуса охватывают луч. Сохраняем это свойство,
        // заменяя по одной вершине, пока не выйдем на опорную грань.
        for (int J=0;J<20;++J)
        {
            Vec N=Cross(V.Delta-U.Delta,W.Delta-U.Delta);
            const double Size=N.Squared();
            if (Size<1.e-24) return false;
            N=N*(1./std::sqrt(Size));
            const auto Next=Extreme(N);
            const double Depth=N.Dot(Next.Delta+Base);
            if (Depth<=0.) return false;
            if ((Next.Delta-U.Delta).Dot(N)<.00001 || J==19)
            {
                const double X=std::max(0.,Area(V,W)),Y=std::max(0.,Area(W,U)),Z=std::max(0.,Area(U,V));
                if (X+Y+Z<=1.e-24) return false;
                Hit={N,(U.Mid*X+V.Mid*Y+W.Mid*Z)*(1./(X+Y+Z)),Depth};
                return true;
            }
            const double X=Area(U,Next),Y=Area(V,Next),Z=Area(W,Next);
            if (X<=0. && Y>=0.) W=Next;
            else if (Y<=0. && Z>=0.) U=Next;
            else V=Next;
        }
    }
    return false;
}
}

inline bool Contact(const Hull& A,const Hull& B,Touch& Hit)
{
    if (!A.Count || !B.Count) return false;
    const Vec Lo=A.Position+A.Low-B.Position-B.High;
    const Vec Hi=B.Position+B.Low-A.Position-A.High;
    if (Lo.X>Skin || Lo.Y>Skin || Lo.Z>Skin || Hi.X>Skin || Hi.Y>Skin || Hi.Z>Skin) return false;
    return Detail::Portal(A,B,Hit);
}

// Нулевая обратная масса у кузова с заданной траекторией. На свободной
// паре импульсы равны и противоположны, коррекция глубины не добавляет скорость.
inline void Resolve(Hull& A,Hull& B,const Touch& Hit,double Dt)
{
    const double Total=A.InverseMass+B.InverseMass;
    if (Total<=0.) return;
    const Vec N=Hit.Normal,RA=Hit.At-A.Position,RB=Hit.At-B.Position;
    const auto Relative=[&](){return A.Speed(RA)-B.Speed(RB);};
    const auto Effective=[&](Vec D){return A.Effective(RA,D)+B.Effective(RB,D);};
    const auto Impulse=[&](Vec J){ A.Apply(RA,J*(-1.)); B.Apply(RB,J); };
    const double Closing=Relative().Dot(N);
    if (Closing>0.)
    {
        const double Push=Closing*(Closing>.9 ? 1.16:1.)/Effective(N);
        Impulse(N*Push);
        const Vec V=Relative(),Slip=V-N*N.Dot(V);
        const double Speed=std::sqrt(Slip.Squared());
        if (Speed>1.e-9)
        {
            const Vec T=Slip*(1./Speed);
            Impulse(T*std::min(.48*Push,Speed/Effective(T)));
        }
    }
    const Vec Shift=N*(std::min(4.*Dt,.76*Hit.Depth)/Total);
    A.Position=A.Position-Shift*A.InverseMass;
    B.Position=B.Position+Shift*B.InverseMass;
}
}
