// Привязка трёх кузовов Самары к одним осям. Смещение по X и Z
// вычисляется в той же точке для стекла, арматуры и кромки панели.
#pragma once
#include "P35Vintage.h"
#include "P35SamaraCabin.h"
#include "P35Sputniki.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::SamaraShell
{
using Coachwork::Step;
using Coachwork::V3;

// По 17 горизонтальным рядам рассеивателя восстанавливаем наклон
// передней плоскости по высоте. Прямая интерполяция угла поворачивала
// верхнюю и нижнюю кромки в разные стороны на уже выгнутом отражателе.
inline double Setback(bool Sedan,double Z)
{
    constexpr double HatchZ[]={60.6,60.96,61.92,63.86,65.82,67.79,69.77,71.77,72.76,73.76,74.76,75.76,76.72,78.1,80.};
    constexpr double HatchX[]={0.,0.,.27,.81,1.25,1.51,1.68,1.86,1.98,2.27,2.75,3.35,4.01,4.61,4.7};
    constexpr double SedanZ[]={61.,61.32,62.30,64.29,66.27,68.27,70.27,71.27,72.27,73.27,74.26,75.19,76.06,76.88,78.2,80.};
    constexpr double SedanX[]={0.,0.,.31,.83,1.16,1.42,1.68,1.88,2.29,2.88,3.56,4.28,4.99,5.65,6.42,6.6};
    static_assert(std::size(HatchX)==std::size(HatchZ) && std::size(SedanX)==std::size(SedanZ));
    if (Sedan) return Sputniki::Spline(Z,SedanZ,[&](std::size_t I){return SedanX[I];});
    return Sputniki::Spline(Z,HatchZ,[&](std::size_t I){return HatchX[I];});
}

// У лобового одна плоскость посадки от жабо до крыши. Прежние
// независимые сдвиги петель и передней кромки крыши давали S-образное
// сечение посередине. Переносим заводскую кривизну целиком вместе с
// резиной, стойками и очистителями, в том числе на отделяемых панелях.
inline V3 WindshieldForm(bool Sedan,V3 Source,V3 Body)
{
    const auto [X,Y,Z]=Source;
    if (Z<81. || X< -9. || X>125. || Z>140.) return Body;
    // В координатах до формовки все сечения лежат в полосе
    // X + 2Z = 275..290 для 2108/09 и 282..300 для 21099.
    const double D=X+2.*Z-(Sedan ? 8. : 0.);
    const double Sheet=Step(250.,273.,D)*(1.-Step(301.,322.,D));
    const double Mask=Sheet*Step(81.,91.,Z)*(1.-Step(134.,140.,Z))*
        Step(-9.,17.,X)*(1.-Step(106.,125.,X));
    if (!Mask) return Body;
    const double T=Sedan ? (Z-96.07)/36.4 : (Z-93.09)/39.71;
    // Нижняя кромка проходит через крепление капота у |Y|≈55 см.
    // Посадку задаём по петлям, а не по выступающему центру жабо.
    const double Shift=Sedan ? std::lerp(-10.55,3.7,T) : std::lerp(-10.72,8.24,T);
    // Небольшой радиус перехода к верхней отбортовке.
    const double H=(Z-(Sedan ? 129.5 : 130.))/3.25;
    const double Crown=(Sedan ? .95 : .35)*std::exp(-H*H);
    Body.X=std::lerp(Body.X,X+Shift+Crown,Mask);
    Body.Z=std::lerp(Body.Z,Sedan ? std::lerp(96.48,132.04,T) : std::lerp(96.4,132.56,T),Mask);
    return Body;
}

inline V3 Station(int Id,V3 P)
{
    const auto [X,Y,Z]=P;
    const bool Sedan=Id==13,Three=Id==12;
    const double A=std::abs(Y);
    const double Edge=Step(47.,70.,A);
    const double Skin=std::max(Edge,Step(79.,97.,Z));
    const double Glass=Step(89.,134.,Z);
    const double Front=Step(142.,Sedan ? 209. : 199.,X);
    const double Axis=X>0. ? (Sedan ? 130.5 : 129.) : (Sedan ? -118.5 : -117.);
    const double Radius=std::hypot(X-Axis,Z-28.08);
    const double Rear=Step(147.,Sedan ? 208. : 192.,-X);
    const double Axle=Sedan ? 1.5*(1.-2.*Step(-87.,95.,X)) : 0.;
    // По чертежу расстояние между осями 2460 мм. У 21099 укорачиваем
    // передний свес отдельно от площадки багажника. Продольный уход
    // в арках равен сдвигу ступиц, а не масштабу всей машины.
    P.X+=Axle+Front*(Sedan ? -7.54 : 2.37)+Rear*(Sedan ? 1.87 : 9.10);
    // Низ окон и стойки. На хетчбэке задняя дверь огибает арку
    // по дуге. У трёхдверки за длинной дверью находится цельное крыло.
    const double Middle=Three ? -48.5 : Sedan ? -20. : -34.;
    const double Post=Step(Middle-23.,Middle-6.,X)*(1.-Step(Middle+23.,Middle+61.,X));
    const double Frame=std::max(Step(42.,55.,A),Step(119.,133.,Z));
    const double BackDoor=Step(52.,77.,Z)*(1.-.70*Step(93.,132.,Z))*
                          Step(39.,57.,-X)*(1.-Step(82.,123.,-X));
    P.X+=Frame*(Post*(Three ? 4.4 : Sedan ? 2. : 12.8)-BackDoor*(Three ? 0. : Sedan ? 21. : 22.));
    const double Hinge=Step(23.,83.,X)*(1.-Step(94.,127.,X));
    const double Top=Step(-14.,16.,X)*(1.-Step(38.,98.,X));
    const double Fifth=Step(53.,115.,-X)*(1.-Step(129.,188.,-X));
    P.X+=Skin*(-Hinge*(Sedan ? 11.6 : 11.9)*(1.-Glass)
        +Top*Glass*(Sedan ? 4. : 8.)
        +Fifth*Glass*(Sedan ? -5. : 10.4));

    // Рельеф передней панели. Кромка капота выше фар, а плоскость
    // бампера вертикальная у номера и уходит внутрь под ним.
    const double Bonnet=std::clamp((X-76.)/(Sedan ? 131. : 121.),0.,1.);
    const double Cowl=Step(52.,99.,X)*(1.-Step(97.,134.,Z));
    const double Rise=std::lerp(Sedan ? .72 : 3.75,Sedan ? 10.15 : 12.4,Bonnet);
    const double Apron=Step(133.,177.,X);
    const double Tail=Step(128.,166.,-X);
    const double Rail=Step(58.,73.,A)*(1.-Step(20.,44.,Z));
    const double Side=1.-Step(84.,110.,std::abs(X));
    P.Z+=Cowl*Rise*Step(47.,83.,Z)
         +Apron*(Sedan ? 9.4 : 11.)*(1.-Step(47.,83.,Z))
         +Rail*Side*7.65;
    P.Z+=Tail*(12.6-15.9*Step(21.,61.,Z)+3.3*Step(75.,102.,Z))*
         Step(10.,22.,Z);
    P.Z-=(Sedan ? .56 : .30)*Step(118.,139.,Z);
    // У капота почти прямой спуск от жабо. Сглаживание по X общее
    // для боковых фланцев капота, кромок крыльев и самой панели.
    if (P.X>40. && P.X<202. && P.Z>71.)
    {
        constexpr double Xs[]={40,65,82,91,101,112,124,135,147,160,171,184,196,202};
        constexpr double HatchCuts[]={0,.3,1.4,2.6,4.7,6.35,7.45,7.62,6.26,4.3,3.,1.95,.7,0};
        constexpr double SedanCuts[]={0,.3,1.,2.2,4.3,6.13,7.54,8.32,7.75,6.05,4.52,2.6,.75,0};
        const auto* Cuts=Sedan ? SedanCuts : HatchCuts;
        P.Z-=Sputniki::Spline(P.X,Xs,[&](std::size_t I){return Cuts[I];})*
            Step(71.,94.,P.Z)*(1.-Step(101.,125.,P.Z));
    }
    P.X-=8.5*Step(174.,204.,X)*(1.-Step(24.,37.,Z));
    P.X+=Rear*4.45*(1.-Step(29.,46.,Z));
    // Внутренние кромки арок и локеры сохраняют расстояние до своей
    // ступицы. У арки сводим к нулю смещения двери, свеса и юбки.
    if (Radius<57. && A>41.)
    {
        const double Free=Step(41.,57.,A)*(1.-Step(36.2,57.,Radius));
        // На переднем торце двери оставляем прямой шов. Узкая полка
        // между ним и началом арки компенсирует разницу в вылете крыла.
        const double Joint=X>0. ? 1.-Step(92.,94.,X-(Sedan ? 1.5 : 0.)) : 0.;
        P.X=std::lerp(P.X,X+(Sedan ? (X>0. ? -1.5 : 1.5) : 0.),Free*(1.-.81*Joint));
        P.Z=std::lerp(P.Z,Z+Rail*Side*7.65,Free);
    }
    // Узкая полка порога, прямая штамповка под ручками и закругление
    // арок. Верхние кромки остекления не сужаются вместе с крыльями.
    const double Offset=Sedan ? 4.32 : 2.32;
    const double Shoulder=Step(45.,84.,A);
    const double Sill=Step(17.,23.,Z)*(1.-Step(23.,30.,Z))*Side;
    const double Mirror=Step(86.,93.,A);
    const double Lip=Step(135.,153.,-X)*Step(75.,86.,A)*(Sedan ? .12 : 2.15);
    const double Cover=Step(119.,162.,X)*Step(75.,84.,A)*(Sedan ? .19 : .13);
    P.Y-=std::copysign(std::lerp(Offset,Sedan ? 4.1 : 2.2,Mirror)*Shoulder+
        .68*Sill*Edge+Lip+Cover,Y);
    // Плоскость передка одинаково наклонена у стекла фары, решётки
    // и верхней отбортовки крыла. Номер и полка бампера ниже сгиба.
    if (P.X>151. && P.Z>60.6) P.X-=Setback(Sedan,P.Z)*Step(151.,196.,P.X);
    return WindshieldForm(Sedan,{X,Y,Z},P);
}

template<class Shape>
inline bool FitLiner(FVertex& V,bool Trim,bool Hatch,double Width,Shape Form)
{
    using Coachwork::FrontTrim::Match;
    const auto& C=V.Color;
    const bool Inner=Trim && V.Position[0]>75.f && (Match(V,.91,0.) || Match(V,.52,.18));
    const bool Carpet=Trim && C[0]==7 && C[1]==6 && C[2]==6;
    const bool Floor=Carpet && V.Position[0]<-61.f && Match(V,.93,0.);
    const bool Cover=Trim && Hatch && V.Position[0]<-88.f && ((Carpet && Match(V,.94,.01)) ||
        (C[0]==9 && C[1]==10 && C[2]==11 && Match(V,.87,0.)));
    return Vintage::Transform(V,[=](V3 P)
    {
        // Ковролин багажника и внутренняя грань переднего брызговика.
        if (Floor || Cover) P.Y*=Width+(Floor ? 0. : (1.-Width)*Step(58.,69.,P.Z));
        P=Form(P);
        if (Inner)
        {
            const double R=std::hypot(P.X-129.,P.Z-28.08);
            const double H=Step(31.,56.,P.Z);
            const double Depth=std::max(0.,std::abs(P.Y)-(31.+15.*H))*(.64-.12*H);
            P.Y-=std::copysign(Depth*(1.-Step(32.,44.,R)),P.Y);
        }
        return P;
    });
}

inline bool Apply(int Id,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!PosadkaLineup::Samara(Id) || Parts.empty() || Parts.size()!=Storage.size()) return false;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& G=Storage[K];
        for (auto& V:G.Vertices)
        {
            const bool Trim=Parts[K].Material==1;
            if (Trim && SamaraCabin::Preserve(V)) continue;
            if (!FitLiner(V,Trim,Id!=13,.90,[Id](V3 P){return Station(Id,P);})) return false;
            // Вершины рабочей кромки щёток. Оси у Y=0 и 58 остаются
            // в посадочных гнёздах. Только у длинного плеча со стороны
            // водителя на седане был натяг 0,26 мм у конца резины.
            if (Trim && V.Color[0]==2 && V.Color[1]==3 && V.Color[2]==3 &&
                Coachwork::FrontTrim::Match(V,.62,.01))
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                const double A=std::abs(Y);
                if (A>2.5 && A<55. && X>82. && X<91. && Z>97. && Z<103.)
                    V.Position[2]+=float(Id==13 ? .045*Step(34.,54.,-Y) : -.055);
            }
        }
        Parts[K]=G.View(Parts[K].Material);
    }
    return true;
}
}
