// Пневмоподвеска мастерской и на дороге. Те же позы используются в контрольных кадрах.
#pragma once

#include "PosadkaStyle.h"
#include "PosadkaDynamics.h"
#include "PosadkaLineup.h"

namespace PosadkaStance
{
struct Editor
{
    Setup Draft;
    int Focus=0, Steer=0, Drag=-1, Model=0;
    static constexpr double PanelShift=.159;
    bool Active=false, Comparing=false, Follow=false;

    void Open(const PosadkaStyle::Catalog& C,int Version=0)
    {
        *this={};
        Model=Version>0 && Version<PosadkaLineup::Count ? Version : 0;
        Draft=C.Ride;
        Active=true;
    }

    const Setup& Visible(const PosadkaStyle::Catalog& C) const
    {
        return Active && !Comparing ? Draft : C.Ride;
    }

    bool Close(PosadkaStyle::Catalog& C,bool Apply)
    {
        const bool Save=Active && Apply && !Comparing && Draft.Valid() && Draft!=C.Ride;
        if (Save) C.Ride=Draft;
        *this={};
        return Save;
    }

    // При вывороте держим в кадре переднюю арку. При переходе между
    // осями камера идёт вдоль того же борта и не пересекает машину.
    // По умолчанию сохраняем общий план, чтобы видеть изменение обеих осей.
    int Plan() const { return !Follow ? 0 : Steer ? 3 : Focus<2 ? 4 : 1+Focus%2; }
    PosadkaOrbit::View View(const PosadkaStyle::Catalog& C) const
    {
        const int Shot=Plan();
        const auto& Parts=C.Visible();
        const bool Long=(Parts.contains("splitter") && Parts.at("splitter")) ||
                        (Parts.contains("fbumper") && Parts.at("fbumper"));
        const auto Box=PosadkaLineup::Layout(Model).Parked;
        if (!Shot)
        {
            // Длинный кузов ограничивает ширину кадра, высокий — место над кнопками.
            const double Distance=std::max(.48*Box.X+.88*Box.Y,2.09*Box.Z)*.0344;
            return {-.473,.181,Long ? std::max(6.26,Distance) : Distance,{0,Box.Z*.0083,.12},.72};
        }
        if (Shot==4)
            return {-PosadkaOrbit::Pi/2,.039,Box.X*.038,{0,Box.Z*.009,0},.86};
        const bool Rear=Shot==2;
        const int Corner=Rear ? 3 : 1;
        const double Side=(std::abs(C.WheelCenters[Rear].Y)+C.Lateral(Corner,false)+Visible(C).Track(Rear))*.01;
        const double Z=C.WheelCenters[Rear].X*.01;
        const double K=PosadkaLineup::WheelScale(Model);
        if (Shot==3) return {-1.065,.09,1.95*K,{Side,.35*K,Z},.68};
        return {Rear ? -2.25 : -.91,.125,2.48*K,{Side,.42*K,Z},.72};
    }
};

// Критически затухающий переход с сохранением скорости при перехвате ползунка.
// Аналитический шаг не зависит от того, как разбит интервал между кадрами.
struct Spring
{
    double X=0, V=0;
    double Go(double Goal,double Rate,double Dt,bool Snap)
    {
        if (Snap) { X=Goal; V=0; return X; }
        const double D=X-Goal, K=V+D*Rate, E=std::exp(-Rate*Dt);
        X=Goal+(D+K*Dt)*E;
        V=(V-Rate*K*Dt)*E;
        if (std::abs(X-Goal)<1.e-5 && std::abs(V)<1.e-4) { X=Goal; V=0; }
        return X;
    }
};

struct Motion
{
    double Drop=0, Limit=0, Pivot=28.08;
    std::array<double,4> Lift{};
    // У «Сарая» комплект меняет саму точку крепления в SyncStyle.
    // У M150 опора в Rest всегда заводская, вылет живёт только в позе.
    std::array<double,2> Spacer{};
    double Left=0, Right=0;
    Setup Applied;

    double Clearance() const { return 170-10*Drop; }
    double Side(int I) const { return (I%2 ? 1 : -1)*(Spacer[I/2]+Applied.Track(I>=2)); }
    double Camber(int I) const { return (I%2 ? 1 : -1)*Applied.Camber(I>=2); }
    double Angle(int I) const { return I==0 ? Left : I==1 ? Right : 0.; }

    // Положение шин на остальных машинах влияет на сцепление и крен
    // через те же параметры Tuning, что применяет стенд для «Сарая».
    void ConfigureFleet(PosadkaDrive::State& State) const
    {
        State.TrackFront=Side(1);
        State.TrackRear=Side(3);
        State.CamberFront=Camber(1);
        State.CamberRear=Camber(3);
    }

    // Локальные координаты UE в см. И метки, и инструмент наклеек должны
    // отслеживать движение кузова относительно неподвижной камеры.
    PosadkaOrbit::Vec Body(PosadkaOrbit::Vec V,bool Inverse=false) const
    {
        const double P=Applied.Pitch()*(Inverse?-1.:1.);
        const double C=std::cos(P), S=std::sin(P), Z=V.Z-Pivot+(Inverse?Drop:0.);
        return {V.X*C-Z*S,V.Y,Pivot+V.X*S+Z*C-(Inverse?0.:Drop)};
    }

    template<class Resolver>
    void Step(const Resolver& Fit, const PosadkaStyle::Catalog& C, const Setup& Wanted,
              double Dt, int Turn=0, bool Snap=false, const PosadkaDrive::State* Drive=nullptr)
    {
        Dt=std::clamp(Dt,0.,.25);
        const bool Jump=Snap || !Initialized;
        Initialized=true;
        // Перестроение происходит по целым шагам каталога, каждый проверяем на касание.
        // Высота пневмы и угол выворота при этом непрерывны.
        Applied=Wanted;
        for (int A=0;A<2;++A) Spacer[A]=C.CompactBody ? C.Lateral(1+2*A,false) : 0.;
        for (int I=1;I<=5;++I)
            Applied.Value[I]=int(std::lround(Adjust[I-1].Go(Wanted.Value[I],19.,Dt,Jump)));
        PosadkaDrive::State Stationary;
        // Для примерки используем ту же базу, что и при выезде на дорогу.
        const double Base=(C.WheelCenters[0].X-C.WheelCenters[1].X)*.01;
        if (Base>1.) Stationary.Spec.Base=Base;
        if (C.WheelCenters[0].Z>0.) Pivot=C.WheelCenters[0].Z;
        Stationary.Steer=Wheel.Go(.60*Turn,11.,Dt,Jump || Drive);
        const auto& Steering=Drive ? *Drive : Stationary;
        const double Track=(std::abs(C.WheelCenters[0].Y)+C.Lateral(1,false)+Applied.Track(false))*.01;
        Left=Steering.WheelAngle(-Track);
        Right=Steering.WheelAngle(Track);
        const auto Room=Fit.Solve(Applied,C,Left,Right);
        Limit=Room.MaxDrop;
        Lift=Room.Lift;
        // При движении руля арка может потребовать немедленного подъёма.
        // Обратный ход ограничиваем пневмой, чтобы кузов не падал на колесо.
        Drop=Height.Go(Room.Drop,Room.Drop<Drop ? 9. : 7.,Dt,Jump);
        if (Drop>Limit)
        {
            Drop=Height.X=Limit;
            Height.V=std::min(0.,Height.V);
        }
    }

private:
    bool Initialized=false;
    Spring Height, Wheel;
    std::array<Spring,5> Adjust{};
};
}
