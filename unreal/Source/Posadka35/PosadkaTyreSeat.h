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

// Проекция круга, отсечённого хордой, на нормаль дороги в плоскости XZ.
// Расстояние от ступицы в см сетки. Учитываем оба конца пятна контакта.
inline double ChordExtent(double Drop,double X,double Z,double UpX,double UpZ,double Radial,double Vertical)
{
    constexpr double Radius=28.48;
    const double Floor=Radius-Drop;
    const double Cos=std::clamp((X*UpX+Z*UpZ)/(Radial*Vertical),-1.,1.);
    const double Sin=std::abs(X*UpZ-Z*UpX)/(Radial*Vertical);
    return Radius*Cos<=Floor ? Radius :
        Floor*Cos+Sin*std::sqrt(Drop*(Radius+Floor));
}

// Возвращаем форму каркаса за время отбоя. Разрыв и сход борта остаются
// на своих местах. Как в RadialResponse, приведённая масса колеса 32 кг.
// Критически затухающий отклик от последнего нагруженного состояния.
inline float ReboundFraction(float Drop,double Seconds,double Pressure,double Clearance)
{
    if (!(Drop>0.f && Seconds>0. && Clearance>0. && Pressure>=0. && Pressure<=1.)) return 0.f;
    const double T=Seconds*std::sqrt(Casing::RadialStiffness(Pressure)/32.);
    const double Gain=1.-(1.+T)*std::exp(-T);
    return float(std::max(0.,std::min(Gain,Clearance/Drop)));
}

// До следующей опоры зазор измеряем от прежней хорды. При увеличении
// радиуса на h проекция вырастает максимум на h. Оставляем запас 1 мм
// для перехода к прежней осадке до первого касания.
inline double FreeClearance(double Drop,double X,double Y,double Z,double UpX,double UpZ,double Height)
{
    const double Radial=std::hypot(X,Z),Vertical=std::hypot(UpX,UpZ);
    if (!(Radial>.5 && Vertical>.5 && Drop>0. && Drop<28.48)) return 0.;
    const double Extent=ChordExtent(Drop,X,Z,UpX,UpZ,Radial,Vertical);
    return std::max(0.,(Height-10.23*std::abs(Y)-.1)/Radial-Extent);
}

// На уклоне сначала дороги касается конец хорды, затем вся плоскость.
// В этом промежутке CPD24 плавно поворачивает ось. Подъём шины в Seat
// остаётся выключенным, пока не достигнута плоскость рабочей опоры.
inline double LandingWeight(double Weight,double Drop,double X,double Y,double Z,
                            double UpX,double UpZ,double Height)
{
    const double Floor=28.48-Drop;
    const double Radial=std::hypot(X,Z);
    if (!(Radial>.5 && Weight>0.)) return 0.;
    const double Gap=Height-(Floor*Radial+10.23*std::abs(Y));
    if (Gap<0.) return Weight;
    const double Vertical=std::hypot(UpX,UpZ);
    if (!(Vertical>.5 && Drop>0. && Floor>0. && Gap<Radial*Drop)) return 0.;
    const double Span=Radial*(ChordExtent(Drop,X,Z,UpX,UpZ,Radial,Vertical)-Floor);
    // RoadContact.Axis достигает нормали при весе 0,25 на усиленной пятке.
    return Span>Gap ? std::min(Weight,.25*(1.-Gap/Span)) : 0.;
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
    // Даже под остатками каркаса обод не может пройти сквозь опору.
    // Обе координаты задаются вдоль одной оси, вверх от одного начала.
    // Разгружаем резину той же долей, что у сцепления и радиуса качения.
    static bool Active(const Damage& T,int I)
    {
        return (T.Yielding(I) || T.Belt[I].Gone()) && T.Flange(I)>0.;
    }
    static double Support(const Damage& T,int I,double Rubber,double Metal)
    {
        if (Metal>=Rubber) return Metal;
        return std::lerp(Rubber,Metal,T.RimShare(I));
    }

    enum class Profile { Custom,Whole,Factory,Pressed,Niva };

    static Profile ShapeFor(const Damage& T,int Id,int I)
    {
        if (!Id || T.RimDesign[I/2]) return Profile::Custom;
        if (T.StockFlange[I/2]>0. && !T.RimRadius[I/2]) return Profile::Whole;
        if (PosadkaLineup::Offroad(Id)) return Profile::Niva;
        return PosadkaLineup::SplitRims(Id) ? Profile::Pressed : Profile::Factory;
    }

    // Радиус внутренней полки, её вылет и два внешних ребра.
    struct Section { double Inset,Inner,Outer,Lip; };
    static Section Edges(Profile Shape)
    {
        if (Shape==Profile::Custom) return {.20,9.,8.60,9.30};
        if (Shape==Profile::Whole) return {.20,7.70,7.525,8.05};
        return {0.,7.68,7.525,Shape==Profile::Niva ? 7.94 : Shape==Profile::Pressed ? 7.96 : 8.05};
    }
    static double Span(Profile Shape,double R,double C,double L)
    {
        const auto E=Edges(Shape);
        return std::max({R*C-E.Outer*L,(R-E.Inset)*C+E.Inner*L,(R-.10)*C-E.Lip*L});
    }

    static double Reach(const Damage& T,int Id,int I,double Axis)
    {
        const double C=PosadkaLineup::WheelScale(Id)*std::sqrt(std::max(0.,1.-Axis*Axis));
        const double L=PosadkaLineup::WheelWidthScale(Id)*(I%2 ? Axis : -Axis);
        return Span(ShapeFor(T,Id,I),T.Flange(I),C,L);
    }

    // Максимум проекции смятой закраины. Непрерывная дуга исключает
    // вертикальную дрожь от шага треугольников при вращении колеса.
    static double Bent(const RimDamage& Rim,double Down,double Scale,double Radius)
    {
        // Для Fold глубина до 1,8 см и полуугол до 0,8 рад. Максимум
        // производной smoothstep равен 1,5. У любого из четырёх профилей
        // наклон <= 3,375 см/рад, радиус >= 17,2 см. Вне ±0,20 рад
        // проекция убывает. Огибающая заломов выбирает меньший радиус.
        const auto Height=[&](double A)
        {
            return (Radius-Rim.At(Down+A)*100./Scale)*std::cos(A);
        };
        constexpr double Ratio=.6180339887498948;
        double Left=-.20,Right=.20;
        double A=Right-Ratio*(Right-Left),B=Left+Ratio*(Right-Left);
        double HA=Height(A),HB=Height(B);
        for (int K=0;K<20;++K)
            if (HA<HB)
            {
                Left=A; A=B; HA=HB;
                B=Left+Ratio*(Right-Left); HB=Height(B);
            }
            else
            {
                Right=B; B=A; HB=HA;
                A=Right-Ratio*(Right-Left); HA=Height(A);
            }
        // Учитываем оставшуюся ширину интервала, в том числе на стыке
        // двух заломов, где производная профиля имеет разрыв.
        return std::min(Radius,std::max(HA,HB)+3.375*(Right-Left));
    }

    // Down — направление к плоскости в осях материала с учётом вращения.
    // Как в RIM_SHEET, прогибается только наружная сторона. Внутренняя
    // полка и стенка барабана при наружном Y=5,4 см сохраняют опору.
    static double Rolling(const Damage& T,int Id,int I,double Axis,double Down)
    {
        const double R=T.Flange(I);
        const auto& Rim=T.Rims[I];
        const double Round=Reach(T,Id,I,Axis);
        if (!Rim.Matches(R,T.RimDesign[I/2]) || Rim.At(Down)<=0.) return Round;
        const auto E=Edges(ShapeFor(T,Id,I));
        const double C=PosadkaLineup::WheelScale(Id)*std::sqrt(std::max(0.,1.-Axis*Axis));
        const double L=PosadkaLineup::WheelWidthScale(Id)*(I%2 ? Axis : -Axis);
        double Best=std::max((R-E.Inset)*C+E.Inner*L,(R-.20)*C-5.4*L);
        if (Best<R*C-E.Outer*L)
            Best=std::max(Best,Bent(Rim,Down,T.RimScale,R)*C-E.Outer*L);
        if (Best<(R-.10)*C-E.Lip*L)
            Best=std::max(Best,Bent(Rim,Down,T.RimScale,R-.10)*C-E.Lip*L);
        return Best;
    }

    // N выражена в осях повёрнутой ступицы до вращения диска.
    template<class Vector>
    static double AlongNormal(const Damage& T,int Id,int I,const Vector& N,double Spin)
    {
        if (!T.Rims[I].Matches(T.Flange(I),T.RimDesign[I/2])) return Reach(T,Id,I,N.Y);
        return Rolling(T,Id,I,N.Y,Spin+std::atan2(-N.Z,-N.X));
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
    double Shoulder=0.,TearSlope=0.;

    Seat(const Damage& Tyre,int Variant,int I,bool Separate,double Camber,bool Stamped=false,bool Trail=false)
        :Scale(PosadkaLineup::WheelScale(Variant)),Width(PosadkaLineup::WheelWidthScale(Variant)),
         Cos(std::cos(Camber)),Sin(std::abs(std::sin(Camber))),Collapse(Tyre.Collapse(I)),
         Drop(MaterialDrop(Tyre,I)),Split(Separate),
         Metal(Tyre.Bare(I) ? MetalHeight(Tyre,Variant,I,Camber) : 0.)
    {
        // В сечении под ступицей TYRE_CONTACT гнёт плечо штатной шины R13.
        // При раскрытии любой прорези или срыве борта добавочная дуга уходит.
        if (Split && Stamped && Tyre.Flange(I)>18. && Tyre.Flange(I)<20. && Drop>0.)
        {
            const double Widest=Tyre.Carcass[I].Widest();
            const double Release=std::max(Widest,std::abs(Tyre.Bead[I].Shift));
            if (Drop>.75 && Release<.25)
                Shoulder=PosadkaDrive::Smooth(.75,4.,Drop)*(1.-PosadkaDrive::Smooth(0.,.25,Release));
            if (!Trail && Widest>.65)
                TearSlope=.006*PosadkaDrive::Smooth(.65,1.,Widest);
        }
    }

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
            const double Wall=PosadkaDrive::Smooth(7.,8.3,Out);
            double Relief=.0005*Wall*std::max(0.,27.25-R);
            if (TearSlope>0. && Wall>0.)
            {
                // Скос под надписью при нулевом весе дорожной плоскости.
                // Как в TYRE_CONTACT, плавно сопрягаем оба конца за 3,5 мм.
                const double Ramp=25.55-R;
                const double Edge=std::max(0.,1.-std::abs(std::abs(Ramp-2.)-2.)/.35);
                const double Bevel=std::clamp(Ramp,0.,4.)+std::copysign(.0875*Edge*Edge,2.-Ramp);
                Relief+=TearSlope*Wall*Bevel;
            }
            double Radius=Split ? std::min(R,Floor-Relief) : R*(1.-Collapse);
            if (Shoulder>0. && Out>7.25)
            {
                const double Chord=std::clamp(27.25-R,0.,7.);
                const double Gap=R-Floor+Relief+.015*Chord*Chord;
                const double K=std::max(0.,1.-std::abs(Gap)/.78);
                const double Bent=R-std::max(0.,Gap)-.195*K*K;
                Radius=std::lerp(Radius,std::min(Radius,Bent),Shoulder*PosadkaDrive::Smooth(7.25,8.3,Out));
            }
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
                             double Stroke,bool Parked,bool Grounded,double Up,double MeasuredCM=-1.)
{
    // В мастерской и после возвращения с крыши старый ход не соответствует опоре.
    // На дороге сохраняем действующий перекос стоек и возвращаем высоту шины.
    if (Parked || Before.Overturned) return 0.;
    if (!Grounded || !(Before.Mask&(1u<<I))) return Stroke;
    // Замер уже вдоль стойки. Второй раз делить его на вертикальную
    // проекцию нельзя. Для прокола без опоры на диск остаётся старый расчёт.
    const double Drop=MeasuredCM>=0. ? MeasuredCM :
        Before.Collapse(I)*100.*Drive.Spec.WheelRadius/std::max(.1,Up);
    return std::clamp(Stroke+Drop,-100.*Drive.Rebound(),100.*Drive.Compression());
}
}
