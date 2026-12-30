// Мировые координаты Three в метрах. В кэше нет указателей на акторов:
// после выгрузки квартала или ремонта деталь не держит объекты сцены.
#pragma once
#include "PosadkaSoft.h"
#include <array>

namespace PosadkaPanels
{
using PosadkaSoft::Vec;
struct Plane
{
    Vec At{},Normal{};
};
struct Scene
{
    virtual ~Scene()=default;
    // Первое пересечение отрезка. Единичная нормаль обращена к From.
    virtual bool Trace(Vec From,Vec To,Plane& Hit) const=0;
    virtual std::vector<Vec> Skin(int) const { return {}; }
    // После второго удара отслеживаем только задетую статическую опору.
    virtual bool TraceHood(Vec,Vec,unsigned,Plane&) const {return false;}
    virtual bool Flat() const { return false; }
};

struct Patch
{
    std::array<Plane,4> Faces{};
    int Count=0;
    double Remaining=0.;
    Vec Origin{},Motion{};
    bool First=true;

    void Add(Plane P)
    {
        for (int I=0;I<Count;++I)
            if (Faces[I].Normal.Dot(P.Normal)>.995) return;
        if (Count<int(Faces.size())) Faces[Count++]=P;
    }
    // На 480 Гц пересчитываем только контакты. Запросы к миру делаем
    // на 30 Гц и раньше, если отскок увёл деталь с ожидаемой траектории.
    template<class Orientation>
    void Sample(const Scene& World,Vec Launch,Vec Position,Vec Velocity,Vec Omega,
                const Orientation& Axis,Vec Low,Vec High)
    {
        const double Interval=1./30.;
        const Vec Offset=Axis.Apply((Low+High)*.5);
        const Vec Hub=Position+Offset;
        Remaining=Interval;
        Origin=Hub;
        Motion=Velocity;
        Count=0;
        Plane Hit;
        // Берём верх дороги, а не лежащий под ней грунт. За краем
        // насыпи при отсутствии опоры сохраняется свободное падение.
        if (World.Trace(Hub+Vec{0,.24,0},Hub-Vec{0,3.,0},Hit) && Hit.Normal.Y>.60)
            Add(Hit);
        const bool Floor=Count>0;
        const auto Side=[&](Vec From,Vec To)
        {
            if (Floor)
            {
                // У самой земли край уже катится вдоль настила. Не даём
                // асфальту перекрыть луч до стены при следующем кувырке.
                const Plane& Road=Faces[0];
                To=To+Road.Normal*std::max(0.,.012-(To-Road.At).Dot(Road.Normal));
            }
            if ((To-From).Squared()<=1e-8 || !World.Trace(From,To,Hit) || Hit.Normal.Y>.60) return false;
            Add(Hit);
            return true;
        };
        // Утрата последней опоры уже у стены. Начало первого луча
        // находится на стороне кузова, пока центр детали может быть за ней.
        if (First)
        {
            First=false;
            // Не добавляем обратную сторону одной и той же перегородки.
            if (Side(Launch,Hub)) { Remaining=0.; return; }
        }
        const Vec Travel=Velocity*Interval+Vec{0,-4.905*Interval*Interval,0};
        if (Travel.Squared()>.0025) Side(Hub,Hub+Travel);
        const double Padding=.035+std::min(.30,std::sqrt(Omega.Squared())*Interval*
            (std::sqrt(Offset.Squared())+.5*std::sqrt((High-Low).Squared())));
        for (int I=0;I<8;++I)
        {
            // У тонкого листа радиальное удлинение диагонали почти
            // не добавляет запаса по толщине. Расширяем по каждой оси.
            const Vec Tip=Axis.Apply({I&1?High.X+Padding:Low.X-Padding,
                I&2?High.Y+Padding:Low.Y-Padding,I&4?High.Z+Padding:Low.Z-Padding});
            Side(Hub,Position+Tip+Travel);
        }
    }
};
}
