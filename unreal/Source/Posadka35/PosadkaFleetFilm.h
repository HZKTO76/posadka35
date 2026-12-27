// Координаты панелей после Lineup::Build в сантиметрах UE.
// Меняем только точку пересечения луча. Развёртка VINYL общая для всех машин.
#pragma once
#include "PosadkaFleetOrbit.h"

namespace PosadkaFleetFilm
{
using PosadkaOrbit::Vec;

inline PosadkaOrbit::View View(int Face,int Variant)
{
    auto Plan=PosadkaOrbit::StickerView(Face);
    if (Variant<=0 || Variant>=PosadkaLineup::Count) return Plan;
    const auto Half=PosadkaLineup::Layout(Variant).Parked;
    if (Face==5)
    {
        // Ход вверх ограничен потолком. При Dist=9 Rig сам расширяет угол
        // объектива. Смещаем цель к корме, чтобы она не попала под ленту.
        Plan.T.Y=(1.13*Half.X-61.+std::max(0.,Half.Z-77.))*.01;
        Plan.T.Z=-.0062*Half.X;
        // Взгляд со стороны передка открывает крутой скат капота 2114 и 2115.
        // С кормы луч мог дважды проходить через лист над фарами.
        if (PosadkaLineup::Samara2(Variant))
        {
            Plan.Yaw=0.;
            Plan.T.Z=-Plan.T.Z;
        }
        return Plan;
    }
    // Свободная полоса макета 1280×720 от 106 до 492. Rig сохраняет
    // вертикальное поле на широком экране и сам масштабирует планы колёс.
    const bool End=Face==2 || Face==4;
    const double Focal=360./std::tan(17.*PosadkaOrbit::Pi/180.);
    const double Reach=End ? 75. : Half.Y;
    const double Depth=Focal*std::max(Half.Z/180.,(End ? Half.Y : Half.X)/545.);
    Plan.Pitch=End ? .06 : .036;
    Plan.Dist=(Reach+Depth)*.01;
    Plan.T.Y=(Half.Z-61.*Depth/Focal-Reach*std::sin(Plan.Pitch))*.01;
    Plan.T.Z=End ? (Face==4 ? 1. : -1.)*(Half.X-Reach)*.01 : 0.;
    return Plan;
}

namespace Detail
{
// Наружный лист двери и торцы, границы крыши без рейлингов и мигалки,
// начало багажника, затем капот от основания стекла до замка. Последние
// 8% длины капота выделены отдельно из-за заворота передней кромки.
struct Skin
{
    double Side,Front,Rear,RoofFrom,RoofTo,Height,DeckFrom,Deck,Cowl,Lock;
    std::array<double,6> Hood;
};
inline constexpr Skin Bodies[]={
    {}, // «Сарай» использует свои исходные плоскости в Project.
    {81.5,206,202,-97,42,145.5,-129,97,82,205,{97,97,96,93,86,78}},
    {81.3,206.37,193.06,-112,34,140.2,-177,97.5,87,197.09,{97.12,93.86,89.81,86.49,84.,80.77}},
    {79.55,214.42,197.2,-110,26,140.2,-170,97.7,100,208.1,{94.93,94.5,90.18,84.66,76.25,64.5}},
    {85.2,220,215,-93,33,143.5,-143,101,100,213,{97,97,93,86,76,68}},
    {84.8,200,193,-99,39,151.5,-146,103,104,193,{102,103,103,99,87,76}},
    {86.2,220,215,-93,33,146.8,-143,103,100,213,{98,98,94,87,76,68}},
    {85,214,210,-181,29,150.4,-190,101,100,207,{95,95,91,88,80,72}},
    {83.2,204,199,15,26,137,-125,95,98,199,{94,94,88,79,74,65}}, // 2108 кабриолет
    {81.2,204,204,-175,50,164,-202,104,102,203,{110,110,108,106,104,101}},
    {81.5,206,202,-97,42,145.5,-129,97,82,205,{97,98,96,94,87,79}},
    {81.5,207,202,-97,42,145.5,-129,97,82,207,{97,98,98,96,90,82}},
    {81.3,206.37,193.06,-112,43,140.2,-177,97.5,87,196.56,{97.12,93.88,89.41,85.66,83.12,79.55}},
    {80.9,206.37,212.98,-104,35,140.2,-142,100,89,197.13,{97.47,94.14,89.88,85.9,82.06,77.87}},
    {85.2,220,215,-93,33,145,-143,102,100,213,{97,97,93,86,76,68}},
    {80.6,214.42,218,-82,30,142,-143,101,100,208.5,{97.05,96.58,92.24,83.42,74.03,64.1}},
    {84,211,206,-112,29,143,-175,99,100,205,{95,95,91,85,75,67}},
    {81.2,179,179,-150,25,164,-177,104,77,178,{110,110,108,106,104,101}},
    {81.2,179,179,-150,25,164,-177,104,77,178,{110,110,108,106,104,101}},
    {86.2,220,215,-93,33,144,-143,100,100,213,{95,95,91,84,73,65}},
    {73.6,173.4,174.7,-128,13.3,148.5,-167,96,87.2,166.8,{96.8,94.3,89.7,79.4,69.5,63.4}},
    {81.5,205,202,-97,42,145.5,-129,97,82,197,{97,97,96,94,89,83}},
    {69.,166.5,167.,-148.,20.,139.5,-164.4,88.,72.,153.2,{89.4,87.2,84.1,79.9,75.3,70.8}},
    {82.55,202.4,202.4,-134,10,143.2,-197,100,75.5,197,{94,91.4,86.33,79.96,74.74,72}}
};
static_assert(std::size(Bodies)==PosadkaLineup::Count);

inline double Fraction(double A,double B,double X) { return std::clamp((X-A)/(B-A),0.,1.); }
inline double Smooth(double A,double B,double X)
{
    const double T=Fraction(A,B,X);
    return T*T*(3.-2.*T);
}

// У M150 возле фар капот закругляется и по высоте, и в плане.
// Восстанавливаем станцию штамповки по видимой координате X.
// Размеры соответствуют Bonnet и Wrap из P35MatizFront и P35Matiz.
inline double Bonnet(Vec P)
{
    const double Y=std::min(47.,std::abs(P.Y));
    double X=P.X;
    if (X>138.)
    {
        const double Bend=17.*std::pow(Y/72.,3.3);
        double Low=138.,High=166.;
        for (int I=0;I<14;++I)
        {
            X=.5*(Low+High);
            const double Curl=Fraction(160.,166.,X);
            const double Round=1.85*Smooth(141.,160.,X)*(1.-Curl*Curl*Curl);
            const double At=X-Bend*Smooth(138.,166.,X)+.81*Smooth(139.,166.,X)*Smooth(47.,43.,Y)
                           +Round*Smooth(47.,40.,Y);
            if (At<P.X) Low=X;
            else High=X;
        }
    }
    const double T=(X-73.)/93.,Q=Y/(58.-11.*Smooth(125.,166.,X));
    const double Rib=.26*Smooth(9.,1.,std::abs(Y-32.))*Smooth(91.,115.,X)*Smooth(158.,132.,X);
    const double Seam=63.44+1.12*std::pow(std::min(1.,Y/35.),2.)
                     +4.11*Smooth(24.5,39.7,Y)-2.4*Smooth(40.6,47.,Y);
    return 96.-29.85*T*T*(.84+.16*T)+std::lerp(1.43,3.1,Smooth(86.84,137.,X))*(1.-Q*Q)+Rib
         + (Seam-69.25+3.1*Y*Y/(47.*47.))*Smooth(139.,166.,X);
}

inline double Top(const Skin& B,Vec P,int Id)
{
    const bool Compact=Id==PosadkaLineup::Matiz;
    const double W=std::min(1.,std::abs(P.Y)/54.),Q=W*W;
    const double Rear=B.RoofFrom+(Compact ? 3.*Q : 0.);
    const double Front=B.RoofTo-(Compact ? 3.3*Q : 0.);
    const double Along=2.*Fraction(Rear,Front,P.X)-1.;
    const double Bend=Along*Along*Along*Along;
    double Roof=B.Height-4.5*Bend-4.*Q;
    if (Compact)
    {
        // Поперечная дуга и спад вдоль водостоков M150.
        Roof=145.9-3.9*Q+2.6*(1.-Bend)*(1.-Q*Q)
             -2.15*Smooth(-75.,-126.,P.X)-3.05*Smooth(-36.,14.,P.X)-2.8*Q*Q-
             .86*Smooth(-115.,-130.,P.X);
    }
    if (Id==PosadkaLineup::Torp)
    {
        const double D=(P.X+47.)/(P.X< -47. ? 62. : 73.);
        Roof=B.Height-4.83*std::min(1.,D*D)-2.42*Q;
    }
    if (Id==PosadkaLineup::Fifteen)
    {
        const double D=(P.X+23.)/(P.X< -23. ? 62. : 51.);
        Roof=B.Height-5.53*std::min(1.10,D*D)-2.65*Q+
             1.5*Smooth(-32.,-69.,P.X)*(1.-Smooth(-72.,-90.,P.X));
    }
    if (P.X<Rear) return std::lerp(B.Deck,Roof,Fraction(B.DeckFrom,Rear,P.X));
    if (P.X<=Front) return Roof;
    // Переход по стеклу нужен для непрерывного перетаскивания между
    // панелями. Сам материал оставляет окна прозрачными.
    if (P.X<B.Cowl) return std::lerp(Roof,B.Hood.front(),Fraction(Front,B.Cowl,P.X));
    if (Compact) return Bonnet(P);
    if (Id==PosadkaLineup::Fifteen)
    {
        // Верхние сечения нового листа по оси и подъём над фарами.
        const double Stations[]={B.Cowl,110.,127.,154.,165.,175.,180.,190.,195.,200.,203.,205.,207.,B.Lock};
        const double Levels[]={B.Hood[0],97.91,B.Hood[1],B.Hood[2],89.57,85.77,B.Hood[3],78.6,
                               76.39,B.Hood[4],72.08,70.21,67.46,B.Hood[5]};
        static_assert(std::size(Stations)==std::size(Levels));
        const double Shoulder=Smooth(26.,47.,std::abs(P.Y))*Smooth(145.,205.,P.X);
        for (std::size_t I=1;I<std::size(Stations);++I)
            if (P.X<=Stations[I])
                return std::lerp(Levels[I-1],Levels[I],Fraction(Stations[I-1],Stations[I],P.X))
                    -1.36*Q+2.32*Shoulder*Shoulder;
        return B.Hood.back();
    }
    if (PosadkaLineup::Offroad(Id))
    {
        const double X=P.X-(Id==9 ? 25. : 0.),T=Fraction(77.,178.,X);
        const double Rib=Smooth(7.,1.,std::abs(std::abs(P.Y)-(.176*X+18.)));
        return 110.35-7.6*T*T-1.4*std::pow(T,12.)-1.13*std::min(1.,P.Y*P.Y/(69.*69.))
             + .91*Rib*Smooth(77.,94.,X)*Smooth(178.,164.,X);
    }
    constexpr double Row[]={0.,.25,.5,.75,.92,1.};
    const double U=Fraction(B.Cowl,B.Lock,P.X);
    if (Id==PosadkaLineup::Torp)
    {
        // Промежуточные сечения резкого спуска над решёткой.
        const double Y=std::abs(P.Y);
        const double Shift=Smooth(27.,39.,Y)*Smooth(182.,202.,P.X)*(1.-Smooth(203.,207.,P.X));
        const double Curve=-Q*.7+3.58*Shift;
        const double X[]={B.Cowl,110.,127.,154.,181.,190.,195.,199.5,205.,207.,B.Lock};
        const double Z[]={B.Hood[0],95.86,B.Hood[1],B.Hood[2],B.Hood[3],82.66,79.99,B.Hood[4],70.86,67.85,B.Hood[5]};
        for (std::size_t I=1;I<std::size(X);++I)
            if (P.X<=X[I]) return Curve+std::lerp(Z[I-1],Z[I],Fraction(X[I-1],X[I],P.X));
        return Curve+B.Hood.back();
    }
    if (PosadkaLineup::Samara(Id) && U>Row[4])
    {
        // Последний загиб к фарам начинается за 2 см до замка.
        const double Rim=Id==13 ? 80.04 : Id==12 ? 81.19 : 82.35;
        const double From=std::lerp(B.Cowl,B.Lock,Row[4]);
        return (P.X<195. ? std::lerp(B.Hood[4],Rim,Fraction(From,195.,P.X)) :
                             std::lerp(Rim,B.Hood[5],Fraction(195.,B.Lock,P.X)))-Q;
    }
    int I=1;
    while (U>Row[I]) ++I;
    return std::lerp(B.Hood[I-1],B.Hood[I],Fraction(Row[I-1],Row[I],U))-Q;
}

inline double Side(const Skin& B,Vec P,int Id)
{
    if (Id==PosadkaLineup::Lanos)
        return B.Side+1.35*Smooth(41.,34.,std::hypot(P.X-(P.X>0 ? 119. : -133.),P.Z-28.08))
            -4.5*Smooth(46.,22.,P.Z)-3.*Smooth(73.,93.,P.Z);
    if (Id==PosadkaLineup::Fifteen)
        return B.Side-4.91*Smooth(50.,26.,P.Z)-3.47*Smooth(74.,92.,P.Z)
            +1.48*Smooth(42.,35.,std::hypot(P.X-(P.X>0 ? 129. : -117.),P.Z-28.08));
    if (Id==PosadkaLineup::Torp)
        return B.Side-4.26*Smooth(45.,25.,P.Z)-3.45*Smooth(73.,93.,P.Z)
            +1.36*Smooth(41.,35.,std::hypot(P.X-(P.X>0 ? 129. : -117.),P.Z-28.08));
    if (Id!=PosadkaLineup::Matiz)
        return B.Side-3.*Smooth(44.,20.,P.Z)-3.*Smooth(76.,97.,P.Z);
    const double Arch=std::hypot(P.X-(P.X>0 ? 105.75 : -128.75),P.Z-26.6);
    return B.Side+1.15*Smooth(38.,33.,Arch)-5.8*Smooth(44.,20.,P.Z)
        -3.45*Smooth(70.,96.,P.Z)-14.*Smooth(137.,166.,P.X)-7.*Smooth(-151.,-167.,P.X);
}

inline double End(const Skin& B,Vec P,bool Front,int Id)
{
    const double W=std::min(1.,std::abs(P.Y)/60.);
    const double T=Smooth(46.,Front ? 57. : 64.,P.Z);
    if (Id==PosadkaLineup::Matiz)
    {
        if (!Front) return B.Rear-6.6*T-2.7*W*W-5.*Smooth(40.,19.,P.Z);
        return B.Front-6.8*T-9.3*W*W*W-6.9*W*W*(1.-T)-5.*Smooth(40.,19.,P.Z);
    }
    if (Id==PosadkaLineup::Fifteen && !Front)
    {
        const double A=std::min(1.,std::abs(P.Y)/64.);
        const double H=P.Z+.37*A*A;
        const double Offset=1.16*Smooth(49.,41.,H)+3.35*Smooth(41.,32.,H)
            -2.85*Smooth(32.,28.,H)+1.3*Smooth(51.,54.,H);
        const double Aperture=29.05+4.75*Smooth(31.,47.5,H);
        const double Pocket=Smooth(29.3,31.6,H)*Smooth(48.1,46.35,H)*
            Smooth(Aperture+1.43,Aperture-1.98,std::abs(P.Y));
        const double Lip=std::lerp(B.Rear-5.75*A*A-Offset,212.11,Pocket);
        return std::lerp(Lip,212.15-5.49*A*A,Smooth(54.,55.7,H));
    }
    if (PosadkaLineup::Samara2(Id))
    {
        // Профиль штатных бамперов общий. На заднем край поднят
        // на 5,7 см внизу и 10,55 см у стыка с кузовом.
        const double H=Front ? P.Z : 20.+(P.Z-25.7)*32./36.85;
        const double A=std::min(1.,std::abs(P.Y)/64.);
        const double Lip=(Front ? B.Front : B.Rear)-(Front ? 6.35 : 5.3)*A*A;
        const double D=.64*Smooth(40.,38.,H)+2.56*Smooth(38.,25.,H)
            -1.28*Smooth(24.,21.,H)+.97*Smooth(48.,51.,H);
        const double TopEdge=Front ? 209.1-.18*(std::clamp(P.Z,55.,72.)-55.)-7.7*A*A :
                                    194.-2.9*A*A;
        return std::lerp(Lip-D,TopEdge,Smooth(51.,55.,H));
    }
    if (PosadkaLineup::Samara(Id))
    {
        // SamaraBumpers::Shell. Переводим укороченную заднюю юбку в
        // высоты переднего профиля. По краям обеих деталей идёт дуга.
        const double A=std::min(1.,std::abs(P.Y)/70.);
        const double H=Front ? P.Z-(Id==13 ? .21 : 0.) : 60.48+(P.Z-53.34)/.668;
        const double Foot=.95*Smooth(49.,43.,H)+2.45*Smooth(43.,29.,H);
        const double Lip=Front ? B.Front-1.54*A*A : B.Rear-1.12*A*A;
        const double Above=Front ? 204.1-.35*(std::clamp(P.Z,61.,79.)-61.)-2.7*A*A :
                                  B.Rear-5.-5.1*W*W;
        return std::lerp(Lip-Foot,Above,Smooth(58.,63.,H));
    }
    if (Id==PosadkaLineup::Tico && Front)
        return B.Front-6.8*T-3.19*W*W-2.32*std::pow(W,10.)-6.42*Smooth(54.,70.,P.Z);
    if (Id==PosadkaLineup::Lanos) return (Front ? B.Front : B.Rear)-5.4*T-(Front ? 13.2 : 6.2)*W*W;
    return (Front ? B.Front : B.Rear)-4.*W*W*W-4.*T;
}
}

// Поверхность продолжаем за край детали, чтобы перетаскивание не
// обрывалось на швах. Координаты диапазона при этом ограничивает Editor.
inline bool Intersect(Vec Eye,Vec Ray,int Face,int Variant,Vec& P)
{
    if (Variant<=0 || Variant>=PosadkaLineup::Count || Face<1 || Face>5) return false;
    const auto& B=Detail::Bodies[Variant];
    const double Sign=Face==2 || Face==3 ? -1. : 1.;
    const bool Side=Face==1 || Face==3;
    const auto Coord=[&](Vec V){return Face==5 ? V.Z : Sign*(Side ? V.Y : V.X);};
    const double D=Coord(Ray),Start=Coord(Eye);
    const double Outside=Face==5 ? B.Height : Side ? B.Side+2. : Face==4 ? B.Front : B.Rear;
    if (!(D<-.12 && Start>=Outside)) return false;
    const auto Height=[&](Vec V)
    {
        if (Face==5) return Detail::Top(B,V,Variant);
        return Side ? Detail::Side(B,V,Variant) : Detail::End(B,V,Face==4,Variant);
    };
    // Поиск по глубине устойчив и на крутом спуске капота, где один
    // шаг от касательной плоскости давал большой сдвиг по длине кузова.
    double Far=Face==5 ? 45. : Outside-42.,Near=Outside;
    // У самой кромки капота луч, направленный с кормы, может повторно
    // пересечь подогнутый лист. В этом случае выбираем видимую точку.
    if (Face==5 && PosadkaLineup::Samara(Variant) && Ray.X>1.e-6)
    {
        const Vec Rim=Eye+Ray*((195.-Eye.X)/Ray.X);
        if (Rim.Z>Far && Rim.Z<Near && Rim.Z<=Height(Rim)+1.e-6) Far=Rim.Z;
    }
    for (int I=0;I<22;++I)
    {
        const double At=.5*(Far+Near);
        P=Eye+Ray*((At-Start)/D);
        if (At<Height(P)) Far=At;
        else Near=At;
    }
    return true;
}
}
