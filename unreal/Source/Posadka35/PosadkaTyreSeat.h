// Посадка колеса над плоским полом мастерской. Величины в сантиметрах UE.
// Изменение давления и сцепление на дороге остаются в PosadkaTyreDamage.
#pragma once
#include "PosadkaDynamics.h"
#include "PosadkaLineup.h"

namespace PosadkaTyres
{
inline float MaterialDrop(const Damage& Tyre,int I)
{
    return Tyre.Overturned || std::abs(Tyre.Angle)>1.2 ? 0.f : float(28.08*Tyre.Collapse(I));
}

// Огибающая внешней и внутренней закраин из профиля диска, см.
// При развале более широкая внутренняя полка может коснуться дороги первой.
inline double FlangeHeight(double Radius,double Radial,double Lateral,bool Factory,bool Whole)
{
    if (Whole) return std::max(Radius*Radial-7.525*Lateral,(Radius-.20)*Radial+7.70*Lateral);
    if (Factory) return Radius*Radial+7.68*Lateral;
    return std::max(Radius*Radial-8.60*Lateral,(Radius-.20)*Radial+9.*Lateral);
}

inline double MetalHeight(const Damage& Tyre,int Variant,int I,double Camber)
{
    const int Axle=I/2;
    const bool Whole=Tyre.StockFlange[Axle]>0. && !Tyre.RimRadius[Axle];
    return FlangeHeight(Tyre.Flange(I),PosadkaLineup::WheelScale(Variant)*std::cos(Camber),
        PosadkaLineup::WheelWidthScale(Variant)*std::abs(std::sin(Camber)),
        Variant!=0 && !Tyre.RimDesign[Axle],Whole);
}

// Угол на дороге учитывает наклон кузова, поворот руля и нормаль
// опоры. Axis — проекция оси +Y ступицы на нормаль, с сохранением знака.
// Размеры обеих полок измерены по секциям металла до масштаба, см.
struct RimPlane
{
    enum class Profile { Custom,Whole,Factory,Pressed,Niva };

    static double Span(Profile Shape,double R,double C,double L)
    {
        if (Shape==Profile::Custom)
            return std::max({R*C-8.60*L,(R-.20)*C+9.*L,(R-.10)*C-9.30*L});
        if (Shape==Profile::Whole)
            return std::max({R*C-7.525*L,(R-.20)*C+7.70*L,(R-.10)*C-8.05*L});
        const double Lip=Shape==Profile::Niva ? 7.94 : Shape==Profile::Pressed ? 7.96 : 8.05;
        return std::max({R*C-7.525*L,R*C+7.68*L,(R-.10)*C-Lip*L});
    }

    static double Reach(const Damage& T,int Id,int I,double Axis)
    {
        const double C=PosadkaLineup::WheelScale(Id)*std::sqrt(std::max(0.,1.-Axis*Axis));
        const double L=PosadkaLineup::WheelWidthScale(Id)*(I%2 ? Axis : -Axis);
        Profile Shape=Profile::Factory;
        if (!Id || T.RimDesign[I/2]) Shape=Profile::Custom;
        else if (T.StockFlange[I/2]>0. && !T.RimRadius[I/2]) Shape=Profile::Whole;
        else if (PosadkaLineup::Offroad(Id)) Shape=Profile::Niva;
        else if (PosadkaLineup::SplitRims(Id)) Shape=Profile::Pressed;
        return Span(Shape,T.Flange(I),C,L);
    }

    // Проекция вдоль хода стойки. Distance — расстояние до плоскости
    // от точки крепления при местной высоте 0. Угол берётся от кузова.
    static double Stroke(double Radius,double Distance,double UpDotN,double MountZ)
    {
        return (Radius-Distance)/UpDotN-MountZ;
    }
};

struct Seat
{
    double Scale,Width,Cos,Sin,Collapse,Drop;
    bool Split;
    double Metal;

    Seat(const Damage& Tyre,int Variant,int I,bool Separate,double Camber)
        :Scale(PosadkaLineup::WheelScale(Variant)),Width(PosadkaLineup::WheelWidthScale(Variant)),
         Cos(std::cos(Camber)),Sin(std::abs(std::sin(Camber))),Collapse(Tyre.Collapse(I)),
         Drop(MaterialDrop(Tyre,I)),Split(Separate),
         Metal(Tyre.Bare(I) ? MetalHeight(Tyre,Variant,I,Camber) : 0.) {}

    // На цельном колесе меняется масштаб только по радиусу. Разборное
    // колесо прижимает протектор как в TYRE_CONTACT из make_materials.py.
    // С развалом опора может перейти от центра протектора к боковине.
    template<class Profile>
    double Lower(const Profile& Rows) const
    {
        const double Flat=(Split ? Drop : 28.08*Collapse)*Scale;
        // В мастерской опрокинутый кузов стоит ровно. Отсутствие
        // нагрузки на резину не отменяет опору на голый обод.
        if (Rows.empty() || (Flat<=0. && Metal<=0.)) return Flat;
        const double Floor=28.48-Drop;
        double Before=0.,After=0.;
        for (const auto& [Y,R]:Rows)
        {
            const double Out=std::abs(Y);
            Before=std::max(Before,R*Scale*Cos-Y*Width*Sin);
            if (Metal>0.) continue;
            const double Bulge=Split ? std::min(1.28,.31*Drop)*
                PosadkaDrive::Smooth(Floor-3.5,Floor,R)*PosadkaDrive::Smooth(4.,8.3,Out) : 0.;
            // Повторяем небольшой уклон сжатого плеча в TYRE_CONTACT.
            const double Relief=.0005*PosadkaDrive::Smooth(7.,8.3,Out)*std::max(0.,27.25-R);
            const double Radius=Split ? std::min(R,Floor-Relief) : R*(1.-Collapse);
            After=std::max(After,Radius*Scale*Cos-(Y+std::copysign(Bulge,Y))*Width*Sin);
        }
        if (Metal>0.) return std::max(0.,Before-.4*Scale-Metal);
        // У цельной шины вместе с мешем масштабируются 4 мм штатного обжатия.
        return std::max(0.,Before-After-(Split ? 0. : .4*Scale*Collapse));
    }
};

inline double StandTravel(const PosadkaDrive::State& Drive,double Lower,double ShiftZ)
{
    return std::clamp(Drive.RestStroke(-Lower,ShiftZ,true),-100.*Drive.Rebound(),100.*Drive.Compression());
}

inline double RepairedTravel(const PosadkaDrive::State& Drive,const Damage& Before,int I,
                             double Stroke,bool Parked,bool Grounded,double Up,double BareDropCM=-1.)
{
    // В мастерской и после возвращения с крыши старый ход не соответствует опоре.
    // На дороге сохраняем действующий перекос стоек и возвращаем высоту шины.
    if (Parked || Before.Overturned) return 0.;
    if (!Grounded || !(Before.Mask&(1u<<I))) return Stroke;
    const double Drop=(Before.Bare(I) && BareDropCM>=0. ? BareDropCM :
        Before.Collapse(I)*100.*Drive.Spec.WheelRadius)/std::max(.1,Up);
    return std::clamp(Stroke+Drop,-100.*Drive.Rebound(),100.*Drive.Compression());
}
}
