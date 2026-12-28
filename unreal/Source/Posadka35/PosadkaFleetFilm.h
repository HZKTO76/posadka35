// Координаты панелей после Lineup::Build в сантиметрах UE.
// Меняем только точку пересечения луча. Развёртка VINYL общая для всех машин.
#pragma once
#include "PosadkaFleetOrbit.h"
#include "PosadkaTicoProfile.h"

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
        // Взгляд со стороны передка открывает скат капотов 2110, 2114, 2115 и 1118.
        // С кормы луч мог дважды проходить через лист над фарами.
        if (PosadkaLineup::TenFamily(Variant) || PosadkaLineup::Samara2(Variant) || Variant==PosadkaLineup::Kalina)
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
    {82.35,216.6,218.4,-90.,31.,142.,-143.16,103.2,100.17,207.9,{96.94,93.16,88.32,82.33,77.51,67.15}},
    {83.8,202.,202.,-101.,33.2,150.02,-155.2,109.54,108.37,196.18,{99.1,94.9,89.55,80.07,71.79,66.09}},
    {86.2,220,215,-93,33,146.8,-143,103,100,213,{98,98,94,87,76,68}},
    {82.35,213.5,215.,-176.,31.,142.,-201.4,99.32,100.17,203.96,{97.22,91.94,86.62,81.42,77.34,71.8}},
    {83.2,204,199,15,26,137,-125,95,98,199,{94,94,88,79,74,65}}, // 2108 кабриолет
    {81.2,204,204,-175,50,164,-202,104,102,203,{110,110,108,106,104,101}},
    {81.5,206,202,-97,42,145.5,-129,97,82,205,{97,98,96,94,87,79}},
    {81.5,207,202,-97,42,145.5,-129,97,82,207,{97,98,98,96,90,82}},
    {81.3,206.37,193.06,-112,43,140.2,-177,97.5,87,196.56,{97.12,93.88,89.41,85.66,83.12,79.55}},
    {80.9,206.37,212.98,-104,35,140.2,-142,100,89,197.13,{97.47,94.14,89.88,85.9,82.06,77.87}},
    {82.35,213.5,213.,-90.,31.,142.,-143.,103.1,100.17,203.96,{97.22,91.94,86.62,81.42,77.34,71.8}},
    {80.6,214.42,218,-82,30,142,-143,101,100,208.5,{97.05,96.58,92.24,83.42,74.03,64.1}},
    {82.35,213.5,203.5,-126.,31.,143.5,-180.,103.06,100.17,203.96,{97.22,91.94,86.62,81.42,77.34,71.8}},
    {81.2,179,179,-150,25,164,-177,104,77,178,{110,110,108,106,104,101}},
    {81.2,179,179,-150,25,164,-177,104,77,178,{110,110,108,106,104,101}},
    {86.2,220,215,-93,33,144,-143,100,100,213,{95,95,91,84,73,65}},
    {73.6,173.4,174.7,-128,13.3,148.5,-167,96,87.2,166.8,{96.8,94.3,89.7,79.4,69.5,63.4}},
    {81.5,205,202,-97,42,145.5,-129,97,82,197,{97,97,96,94,89,83}},
    {69.,167.,167.,PosadkaTicoProfile::HatchX,PosadkaTicoProfile::HeaderX,139.5,-164.4,88.,72.,153.2,{89.4,87.2,84.1,79.9,75.3,70.8}},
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

// Седан 1118. Обе крышки имеют изогнутые края. При фиксированной
// поперечной координате восстанавливаем длину по квадратичному профилю
// штамповки, затем уточняем ширину по найденному продольному сечению.
inline double KalinaTop(const Skin& B,Vec P)
{
    const double A=std::abs(P.Y),W=std::min(A/54.5,1.),Q=W*W;
    const double Rear=B.RoofFrom+5.*Q,Front=B.RoofTo-6.*Q;
    const double H=Fraction(Front,Rear,P.X);
    const double Roof=std::lerp(146.55-2.8*Q,146.-2.84*Q,H)+(3.733-1.23*Q)*4.*H*(1.-H);
    const auto Station=[](double X,double Length,double Bend)
    {
        const double D=std::max(X,0.),L=Length-Bend;
        return std::min(1.,2.*D/(L+std::sqrt(L*L+4.*Bend*D)));
    };
    if (P.X<Rear)
    {
        double T=std::min(1.,A/67.74),V=1.;
        const double End=B.DeckFrom+9.4*T*T;
        if (P.X>End) return std::lerp(B.Deck-2.11*T*T,Roof,Fraction(End,Rear,P.X));
        for (int K=0;K<4;++K)
        {
            V=Station(P.X+197.48-4.96*T*T,42.28+4.44*T*T,2.41);
            T=std::min(1.,A/std::lerp(59.9,67.74,V));
        }
        return std::lerp(97.17-.57*T*T,B.Deck-2.11*T*T,V)+(8.65-1.83*T*T)*std::pow(V,.48)*(1.-V);
    }
    if (P.X<=Front) return Roof;
    double T=std::min(1.,A/70.7);
    const double Cowl=B.Cowl-15.1*T*T;
    if (P.X<Cowl) return std::lerp(Roof,B.Hood[0]-3.61*T*T,Fraction(Front,Cowl,P.X));
    double Z=0.;
    for (int K=0;K<5;++K)
    {
        const double G=std::min(1.,T/.56),U=std::max(0.,(T-.56)/.44);
        const double X=B.Lock-3.29*G*G-11.22*U-8.94*U*U;
        const double Y=T<=.56 ? 39.3*G : 36.85+36.79*U-6.46*std::pow(U,5.)+2.45*std::pow(1.-U,8.);
        const double V=Station(X-P.X,X-B.Cowl+15.1*T*T,4.8+2.65*T*T);
        const double Edge=B.Hood[5]-.49*G*G+11.45*U-1.75*U*U;
        Z=std::lerp(Edge,B.Hood[0]-3.61*T*T,V)+(18.1-7.56*T*T)*(1.-V)*std::pow(V,.63)
            +1.46*Smooth(.45,.74,T)*Smooth(.84,.74,T)*std::sin(PosadkaOrbit::Pi*V);
        T=std::clamp(T+(A-std::lerp(Y,70.7*T,V))/70.,0.,1.);
    }
    return Z;
}

// Капот 2170 шире у стекла и над боковыми кромками фар поднят почти
// на 11 см. По ширине пересчитываем обе границы ряда PrioraFront::Bonnet,
// затем обращаем квадратичную зависимость X от продольного параметра.
inline double PrioraBonnet(const Skin& B,Vec P,double Roof)
{
    const double A=std::abs(P.Y);
    double V=Fraction(B.Lock,B.Cowl,P.X),U=0.,H=0.;
    for (int K=0;K<4;++K)
    {
        U=std::min(1.,A/(70.64+2.03*V+.73*std::sin(PosadkaOrbit::Pi*V)));
        const double Y=70.64*U,Tip=Y/47.15;
        H=Y<47.15 ? 66.55+.36*(1.-Tip*Tip) :
                    66.55+10.75*std::sin(.5*PosadkaOrbit::Pi*(Y-47.15)/23.49);
        const double D=H-56.3,R=Fraction(57.,80.08,Y);
        const double Front=212.54-.00197*Y*Y-D*(.308+.0123*D)-.076*(H-65.85)*(H-65.85)
            -(9.987-D*(.0886+.0076*D))*R*R*R;
        const double W=71.386*U,Back=B.Cowl-6.50*Smooth(51.,68.,W)-6.41*Smooth(68.,76.5,W);
        if (P.X<Back && K==3)
            return std::lerp(Roof,B.Hood.front()-.61*U*U,Fraction(B.RoofTo,Back,P.X));
        V=(std::sqrt(.78*.78+.88*Fraction(Front,Back,P.X))-.78)/.44;
    }
    const double Arc=.229-.122*Smooth(.57,1.,U);
    const double T=std::lerp(V,1.-std::pow(1.-V,15.),Arc)+.22*V*(1.-V);
    const double Ridge=.39*Smooth(.68,.77,U)*Smooth(.91,.78,U)*Smooth(.02,.19,V)*Smooth(1.,.8,V);
    return std::lerp(H+.24,B.Hood.front()-.61*U*U,T)+Ridge;
}

inline double Top(const Skin& B,Vec P,int Id)
{
    if (Id==PosadkaLineup::Kalina) return KalinaTop(B,P);
    const bool Compact=Id==PosadkaLineup::Matiz;
    const double W=std::min(1.,std::abs(P.Y)/54.),Q=W*W;
    const double Rear=B.RoofFrom+(Compact ? 3.*Q : 0.);
    const double Front=B.RoofTo-(Compact ? 3.3*Q : 0.);
    const double Along=2.*Fraction(Rear,Front,P.X)-1.;
    const double Bend=Along*Along*Along*Along;
    double Roof=B.Height-4.5*Bend-4.*Q;
    if (Id==PosadkaLineup::Tico)
        Roof=PosadkaTicoProfile::RoofZ(Fraction(Rear,Front,P.X),std::clamp(P.Y/56.75,-1.,1.));
    if (Compact)
    {
        // Поперечная дуга и спад вдоль водостоков M150.
        Roof=145.9-3.9*Q+2.6*(1.-Bend)*(1.-Q*Q)
             -2.15*Smooth(-75.,-126.,P.X)-3.05*Smooth(-36.,14.,P.X)-2.8*Q*Q-
             .86*Smooth(-115.,-130.,P.X);
    }
    if (PosadkaLineup::TenFamily(Id))
    {
        // Панель 0. Концевые сечения крыши на оси и у водостока.
        // Высота у края в 57 см снова возрастает над резинкой двери.
        struct Section { double X,Centre,Side,Channel,Rim; };
        constexpr Section Sedan[]={{-90.,135.55,135.3,134.17,135.43},{-85.,136.96,135.79,134.54,135.76},
            {-70.,138.62,137.17,135.74,136.77},{-50.,140.79,138.99,137.19,138.02},
            {-40.,141.58,139.69,137.81,138.55},{-30.,142.,140.03,138.08,138.75},
            {-20.,141.76,139.74,137.67,138.36},{-10.,140.86,138.8,136.67,137.43},
            {0.,139.55,137.47,135.33,136.2},{15.,137.,134.99,132.98,134.06},
            {25.,135.58,133.86,132.23,132.5},{31.,133.95,132.74,131.,130.74}};
        constexpr Section Hatchback[]={{-126.,139.5,139.53,138.75,139.95},{-121.,141.14,139.99,138.79,140.05},
            {-105.,141.52,140.12,138.84,140.06},{-70.,141.8,140.26,138.83,139.86},
            {-50.,142.51,140.69,138.9,139.73},{-30.,143.47,141.53,139.58,140.25},
            {-20.,143.16,141.15,139.08,139.77},{-10.,141.93,139.86,137.74,138.49},
            {0.,140.16,138.08,135.94,136.81},{15.,137.07,135.05,133.04,134.13},
            {25.,135.58,133.86,132.23,132.5},{31.,133.95,132.74,131.,130.74}};
        static_assert(std::size(Sedan)==std::size(Hatchback));
        const bool Hatch=Id==PosadkaLineup::Twelve;
        const auto& Rows=Hatch ? Hatchback : Sedan;
        const double A=std::abs(P.Y);
        const auto Level=[&](const Section& R)
        {
            const double Mid=R.Centre-1.42*std::min(A*A/1600.,1.)*(1.-.17*Smooth(Rear+10.,Rear,R.X));
            const double Edge=std::lerp(Mid,R.Side,Smooth(39.,45.,A));
            const double Down=Fraction(45.,54.,A);
            const double Channel=std::lerp(Edge,R.Channel,Down*std::lerp(1.,Down,Smooth(Rear+5.,Rear,R.X)));
            return std::lerp(Channel,R.Rim,Smooth(54.,57.,A));
        };
        std::size_t I=1;
        while (I+1<std::size(Rows) && P.X>Rows[I].X) ++I;
        Roof=std::lerp(Level(Rows[I-1]),Level(Rows[I]),Fraction(Rows[I-1].X,Rows[I].X,P.X));
        if (Id==PosadkaLineup::Priora)
        {
            if (P.X>Front) return PrioraBonnet(B,P,Roof);
            if (P.X<Rear)
            {
                // За задним стеклом седана 2170 полка длиннее, а радиус
                // скругления у фонарей смещён к передку на 6 см.
                const double D=std::min(1.,A/61.),Edge=-204.9+7.2*D*D;
                const double Z=B.Deck-.79*D*D;
                if (P.X>B.DeckFrom) return std::lerp(Z,Roof,Fraction(B.DeckFrom,Rear,P.X));
                const double T=Fraction(Edge,B.DeckFrom,P.X);
                return std::lerp(97.8-1.31*D*D,Z,T)+1.10*T*(1.-T)
                    -1.05*Smooth(Edge,Edge-5.2,P.X)-1.73*Smooth(Edge-4.9,Edge-6.7,P.X);
            }
        }
        if (Id==PosadkaLineup::Eleven && P.X< -27.)
        {
            // Длинный лист крыши под рейлингами переходит в козырёк
            // пятой двери. Стекло оставляем непрерывным для перетаскивания.
            const double Lip=.62*Smooth(-170.,Rear,P.X);
            const double LongRoof=B.Height-1.7*Smooth(-35.,-169.,P.X)-.00098*std::min(A*A,3600.)-Lip;
            Roof=std::lerp(Roof,LongRoof,Smooth(-27.,-31.,P.X));
            return std::lerp(B.Deck,Roof,Fraction(B.DeckFrom,Rear,P.X));
        }
        if (Hatch && P.X<Rear)
        {
            // Короткая окрашенная полка пятой двери под спойлером.
            const double D=std::clamp(B.DeckFrom-P.X,0.,16.);
            const double Shelf=B.Deck-.34*D-.88*Smooth(4.,10.,D)-.31*Smooth(12.,15.,D)
                -Q*(.77+.06*D+.26*Smooth(10.,12.,D));
            return std::lerp(Shelf,Roof,Fraction(B.DeckFrom,Rear,P.X));
        }
        if (P.X<B.DeckFrom)
        {
            const double T=Fraction(B.DeckFrom,-200.,P.X);
            const double Corner=Smooth(-196.,-202.,P.X)*(.22+1.84*Smooth(34.,53.,A));
            return B.Deck-5.39*T*(.84+.16*T)-Q*(.7+1.06*T)-Corner-1.71*Smooth(-201.,-205.,P.X);
        }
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
    if (PosadkaLineup::TenFamily(Id))
    {
        // Сечения готовой панели 1 по оси и в 45 см от неё. У передка
        // продольный уклон и прогиб к боковинам возрастают одновременно.
        struct Row { double X,Z,Drop; };
        const Row Rows[]={{B.Cowl,B.Hood[0],.25},{127.,B.Hood[1],.31},{154.,B.Hood[2],.37},
            {180.,B.Hood[3],.47},{185.,80.31,.58},{190.,79.02,.79},{195.,B.Hood[4],1.24},
            {198.,75.99,1.72},{200.,74.83,2.22},{202.,73.43,2.53},{B.Lock,B.Hood[5],2.68}};
        const double A=std::min(1.34,std::abs(P.Y)/45.);
        for (std::size_t I=1;I<std::size(Rows);++I)
        {
            const auto L=Rows[I-1],R=Rows[I];
            if (P.X>R.X) continue;
            const double T=Fraction(L.X,R.X,P.X);
            return std::max(B.Hood.back(),std::lerp(L.Z,R.Z,T)-std::lerp(L.Drop,R.Drop,T)*A*A);
        }
        return B.Hood.back();
    }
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

// Сечение штатного заднего бампера 2170 вдоль оси. Одна и та же глубина
// задаёт и торец, и радиус сопряжения с крылом по обеим сторонам.
inline double PrioraSkirt(double H)
{
    struct Row { double Z,D; };
    constexpr Row Rows[]={{23.15,12.21},{23.72,10.61},{28.62,6.13},{29.65,4.6},
        {32.27,3.28},{39.,1.59},{40.12,1.59},{41.28,.43},{47.,0.},
        {51.,.16},{53.72,1.09},{55.05,2.61},{55.68,4.75},{55.94,9.8}};
    std::size_t I=1;
    while (I+1<std::size(Rows) && H>Rows[I].Z) ++I;
    const auto L=Rows[I-1],R=Rows[I];
    return std::lerp(L.D,R.D,Fraction(L.Z,R.Z,H));
}

inline double PrioraSide(double Door,Vec P)
{
    const double X=P.X,Z=P.Z;
    const double Sill=76.7+1.83*Smooth(57.,83.,X)+1.64*Smooth(60.,82.,-X);
    Door=std::lerp(Door,Sill,Smooth(26.,22.,Z));
    if (X>82.)
    {
        const double Radius=std::hypot(X-130.6,std::max(0.,Z-28.08));
        const double Roll=Smooth(155.,177.,X)*(1.22*Smooth(65.,73.,Z)+4.82*Smooth(70.,82.,Z));
        const double Wing=81.8+1.39*Smooth(41.,35.,Radius)*Smooth(66.,62.,Z)
            -1.72*Smooth(149.,183.,X)-2.35*Smooth(80.,92.,Z)-Roll;
        const double Turn=Fraction(177.,190.,X),Low=Smooth(40.,23.,Z);
        const double Lip=83.64-.70*Low-(2.76+1.75*Low)*Turn*Turn;
        const double Rim=std::lerp(Wing,Lip,Smooth(158.,167.,X)*Smooth(56.,51.,Z));
        return std::lerp(Door,Rim,Smooth(82.,96.,X));
    }
    if (X>=-78.) return Door;
    const double A=-X,Arch=std::hypot(X+118.6,std::max(0.,Z-28.08));
    const double Flare=Smooth(46.,36.,Arch)*Smooth(94.,108.,A);
    const double Belt=81.82-1.52*Smooth(122.,156.,A);
    const double Neck=4.44*Smooth(83.,99.,Z)+1.76*Smooth(125.,155.,A)*Smooth(77.,94.,Z);
    const double Roll=std::lerp(7.06*Smooth(66.,96.,Z),5.65*Smooth(69.,102.,Z),Smooth(181.,194.,A))
        -.78*Smooth(196.,201.,A)*Smooth(78.,86.,Z)*Smooth(96.,90.,Z);
    const double Shoulder=Belt-std::lerp(Neck,Roll,Smooth(157.,173.,A));
    const double Wing=std::lerp(Shoulder,83.35,Flare)-.06*std::pow(std::max(0.,A-178.7),1.66)
        -.61*Smooth(196.,201.,A)*Smooth(86.,74.,Z);
    const double U=Fraction(184.53,155.,A);
    const double Angle=Fraction(184.53,210.83-PrioraSkirt(Z+.94),A);
    const double D=PrioraSkirt(Z+.30+.64*std::sqrt(1.-Angle*Angle)+U);
    const double Depth=std::lerp(D*(1.-.64*U),1.,Smooth(.67,1.,U));
    const double Turn=Fraction(184.53,210.83-Depth,A);
    // Продолжаем по касательной за границей боковой развёртки.
    // Иначе у шва луч мог повторно попасть на задний торец бампера.
    const double Width=Turn<.8 ? std::sqrt(1.-Turn*Turn) : .6-4.*(Turn-.8)/3.;
    const double Lip=62.+(22.-Depth)*Width-.28*U;
    return std::lerp(Door,std::lerp(Wing,Lip,Smooth(150.,155.,A)*Smooth(56.,53.,Z)),Smooth(78.,88.,A));
}

inline double Side(const Skin& B,Vec P,int Id)
{
    if (Id==PosadkaLineup::Kalina)
    {
        const double R=std::hypot(P.X-(P.X>=0. ? 128. : -119.),std::max(0.,P.Z-28.08));
        const double Tail=Smooth(132.,184.,std::abs(P.X));
        const double Door=77.66+3.22*Smooth(0.,24.,94.1-.043*P.X-P.Z)
            -4.04*Smooth(58.,19.,P.Z)-1.86*Tail;
        return std::lerp(Door,B.Side-1.14*Tail-.34*Smooth(35.85,37.65,R),
                         Smooth(47.65,37.65,R)*Smooth(18.,27.,P.Z));
    }
    if (Id==PosadkaLineup::Tico)
        return PosadkaTicoProfile::Half(P.X,P.Z);
    if (Id==PosadkaLineup::Lanos)
        return B.Side+1.35*Smooth(41.,34.,std::hypot(P.X-(P.X>0 ? 119. : -133.),P.Z-28.08))
            -4.5*Smooth(46.,22.,P.Z)-3.*Smooth(73.,93.,P.Z);
    if (PosadkaLineup::TenFamily(Id))
    {
        const double Back=Smooth(0.,-63.,P.X);
        const double Door=B.Side-3.*Smooth(64.,33.,P.Z)-4.63*Smooth(35.,19.,P.Z)
            -.65*Smooth(64.,79.,P.Z)-3.78*Smooth(79.+3.2*Back,95.+3.2*Back,P.Z)
            -.37*Smooth(22.,69.,std::abs(P.X))*Smooth(52.,62.,P.Z)*(1.-Smooth(66.,81.,P.Z));
        if (Id==PosadkaLineup::Priora) return PrioraSide(Door,P);
        if (Id!=PosadkaLineup::Eleven || P.X>=-100.) return Door;
        // Над задней аркой борт универсала уходит внутрь под боковым
        // окном. Сечения сняты по наружной поверхности панелей 0 и 3.
        const double D=-P.X;
        const double Corner=std::pow(Fraction(175.,200.,D),2.55);
        const double Belt=82.8-3.1*Smooth(121.,165.,D)+.7*Smooth(164.,175.,D)-10.7*Corner;
        const double Neck=79.5-6.*Smooth(122.,175.,D)-10.7*Corner;
        const double T=Smooth(155.,174.,D)-.33*Smooth(175.,188.,D);
        const double Quarter=std::lerp(Belt,Neck,Smooth(80.-8.*T,98.-4.*T,P.Z));
        const double Top=77.-4.78*Smooth(108.,189.3,D)-.46*std::max(0.,P.Z-98.);
        const double Slope=std::lerp(Quarter,Top,Smooth(94.,100.,P.Z)*Smooth(195.,184.,D));
        const double Depth=1.54*Smooth(49.,41.,P.Z)+.96*Smooth(41.,30.,P.Z)+
            4.68*Smooth(30.,24.,P.Z)*Smooth(156.,181.,D);
        const double Turn=std::min(1.,std::max(0.,D-182.8)/(25.-Depth));
        const double Apron=61.+(23.-Depth)*std::sqrt(1.-Turn*Turn);
        const double Panel=std::lerp(Slope,Apron,Smooth(56.,54.,P.Z)*Smooth(150.,155.,D));
        return std::lerp(Door,Panel,Smooth(100.,120.,D));
    }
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

inline double WagonRear(const Skin& B,Vec P)
{
    const double A=std::abs(P.Y),Q=std::min(1.,A/61.);
    const double H=P.Z+.30*Q*Q+.64*Fraction(61.,84.,A);
    // У 2111 номер на двери. Высота верхней кромки бампера у центра
    // уменьшена на 10,25 см, к фонарям она возвращается на прежний уровень.
    const double Drop=10.25*Smooth(65.,55.,std::min(61.,A)+7.*Fraction(61.,84.,A));
    if (H<56.-Drop)
    {
        // Сечения Stern от подворота под выпуском до погрузочной кромки.
        struct Row { double Z,D; };
        constexpr Row Rows[]={{22.94,10.78},{24.46,7.84},{26.97,4.13},
            {29.22,4.15},{29.83,2.89},{32.13,2.36},{37.,1.85},{42.4,1.66},
            {45.4,.74},{47.5,.085},{48.46,0.},{53.,.29},{54.93,.86},{55.57,2.18},{56.,4.45}};
        const double Cut=3.47*Smooth(6.3,2.7,std::abs(P.Y-35.5));
        const auto Height=[&](double Z)
        {
            return Z-Drop*Smooth(33.,56.,Z)+Cut*Smooth(29.37,24.,Z);
        };
        std::size_t I=1;
        while (I+1<std::size(Rows) && H>Height(Rows[I].Z)) ++I;
        const auto L=Rows[I-1],U=Rows[I];
        const double D=std::lerp(L.D,U.D,Fraction(Height(L.Z),Height(U.Z),H));
        const double C=Fraction(61.,84.-D,A);
        return B.Rear-7.2*Q*Q-25.+(25.-D)*std::sqrt(1.-C*C);
    }
    // Наружный лист Eleven::Tail. Выше фонарей кромка уходит к стеклу,
    // при этом полуширина двери плавно растёт с 55,6 до 64,6 см.
    const double Z=H+1.01*Q*Q*Smooth(75.5,103.3,H);
    const double Waist=Smooth(84.,99.32,Z);
    const double U=std::min(1.,A/(55.6+9.*Waist));
    const double Y=std::min(61.,A-9.*Waist*U);
    const double Crown=std::max(0.,Z-80.5);
    const double Sheet=210.55-7.2*Y*Y/3721.-.047*(Z-61.5)-.0017*Crown*Crown;
    const double Pocket=Smooth(46.2,47.7,Z)*Smooth(62.,59.25,Z)*Smooth(33.8,27.5,A);
    const double Lid=std::lerp(Sheet,203.4,Pocket)-1.13*Smooth(47.,46.2,Z);
    return std::lerp(Lid,201.4-5.32*U*U,Waist);
}

inline double PrioraEnd(const Skin& B,Vec P,bool Front)
{
    const double A=std::abs(P.Y),Z=P.Z;
    if (Front)
    {
        // Выступ под номер, губа и загнутые концы переднего бампера.
        const double H=Z-42.65;
        const double Plate=Smooth(31.9,28.47,A+.012*H*H)*Smooth(8.32,6.74,std::abs(H));
        const double D=Z>56.15 ? -(Z-56.30)*(.308+.0123*(Z-56.30)) :
            2.17-1.11*Smooth(47.,56.15,Z)-1.21*Smooth(54.,56.15,Z)
            -.64*Smooth(47.,43.,Z)-1.48*Smooth(43.,34.71,Z)
            -2.81*Fraction(34.71,24.25,Z)-.95*Smooth(24.25,19.84,Z);
        // Снаружи 58 см профиль также смещает ординату боковины.
        const double Y=A-.47*D*Smooth(58.,80.08,A),R=Fraction(57.,80.08,Y);
        return std::lerp(212.54-.00197*Y*Y-9.987*R*R*R+D*(1.-.56*Smooth(58.,80.08,Y)),215.22,Plate);
    }
    const double Q=std::min(1.,A/62.),H=Z+.30*Q*Q+.64*Fraction(62.,84.,A);
    const double Step=1.85*Smooth(56.5,50.7,A);
    if (H<55.98-Step)
    {
        double Level=H;
        for (int I=0;I<5;++I)
            Level=H+Step*Smooth(50.,55.,Level)
                -4.31*Smooth(6.95,3.1,std::abs(P.Y-35.5))*Smooth(31.,23.,Level);
        const double D=PrioraSkirt(Level),R=Fraction(62.,84.-D,A);
        return B.Rear-7.57*Q*Q-26.3+(26.3-D)*std::sqrt(1.-R*R);
    }
    // Выштамповка под номер и скат торца крышки к задней полке.
    const double U=std::min(1.,A/61.);
    const double L=Z+(.30+1.01*Smooth(70.,97.8,Z))*U*U+1.15*Smooth(61.,56.,Z);
    const double Upper=std::max(0.,L-75.);
    const double W=29.98+.25*(L-61.);
    const double Pocket=Smooth(58.97,61.66,L)*Smooth(78.08,75.38,L)*Smooth(W+1.9,W-1.6,A);
    const double X=213.92-7.2*U*U-.047*(L-56.)-.0017*Upper*Upper+.77*Smooth(65.,88.,L)
        -.21*Smooth(85.,91.,L)-1.26*Smooth(94.,96.5,L)-5.47*Smooth(96.5,97.98,L);
    return std::lerp(X,207.53,Pocket);
}

inline double LanosRear(Vec P)
{
    const double A=std::abs(P.Y);
    if (P.Z<59.)
    {
        const double Fall=Smooth(33.,24.,P.Z),Q=std::min(1.,A/(70.-1.7*Fall));
        return 202.4-8.*Q*Q-3.17*Fall-4.32*Smooth(51.,59.,P.Z)-.34*Smooth(2.2,.14,std::abs(P.Z-37.));
    }
    // У TailPoint высота центра выше краёв. Возвращаемся к исходному
    // сечению крыла, чтобы найти поперечный радиус и загиб под стеклом.
    // Производные Shell::Upper у нижнего угла стойки. Тот же
    // заворот последних 70 мм нужен и при попадании курсора в дверь.
    constexpr double Rise=131.56-98.5+3.4*PosadkaOrbit::Pi;
    constexpr double Dx=(66.+5.*PosadkaOrbit::Pi-10.8)/Rise-5.6/9.;
    constexpr double Dy=(60.5-67.+2.46*PosadkaOrbit::Pi)/Rise;
    const auto Roll=[](double Z)
    {
        const double V=Fraction(85.,92.,Z);
        return (Z-92.)*V*V*V;
    };
    double Z=std::min(92.,P.Z),Q=0.;
    for (int I=0;I<6;++I)
    {
        Q=std::min(1.,A/(70.-3.*Smooth(73.,92.,Z)+Dy*Roll(Z)));
        const double Height=Z+6.5*Smooth(64.,92.,Z)+1.5*Fraction(59.,92.,Z)*(1.-Q*Q);
        Z=std::clamp(Z+.8*(P.Z-Height),59.,92.);
    }
    const double Curl=Fraction(83.,92.,Z),T=Fraction(59.,92.,Z);
    const double Sheet=197.-8.*Q*Q-2.8*Curl*Curl-Dx*Roll(Z);
    const double Pocket=Smooth(.481,.407,Q)*Smooth(.195,.328,T)*Smooth(.766,.656,T);
    // Снаружи ниши видны знак и выпуклая планка подсветки.
    const double Plate=Smooth(27.,26.,A)*Smooth(6.6,5.6,std::abs(P.Z-78.2));
    const double U=Q/.419,V=(T-.745)/.059;
    const double Handle=Smooth(1.,.62,U*U+V*V)*(3.08+.69*(1.-U*U));
    return std::lerp(Sheet,std::lerp(193.,195.25,Plate),Pocket)+Handle;
}

inline double End(const Skin& B,Vec P,bool Front,int Id)
{
    if (Id==PosadkaLineup::Priora) return PrioraEnd(B,P,Front);
    const double W=std::min(1.,std::abs(P.Y)/60.);
    const double T=Smooth(46.,Front ? 57. : 64.,P.Z);
    if (Id==PosadkaLineup::Kalina)
    {
        const double A=std::abs(P.Y);
        if (!Front && P.Z>60.4 && A<=56.84+3.33*Fraction(60.4,96.6,P.Z))
        {
            const double V=Fraction(60.4,96.6,P.Z),R=std::min(1.,A/(56.57+3.33*V));
            const double H=P.Z-.57*(1.-R*R);
            const double Well=Smooth(32.,26.,A)*Smooth(64.,68.,H)*Smooth(82.32,79.,H);
            return std::lerp(199.56-2.08*V-4.96*R*R,194.17-.37*R*R,Well);
        }
        // Возле оптики развернутый к крылу угол бампера смещается также
        // поперёк кузова. Учитываем этот сдвиг при определении сечения.
        double Y=A,X=0.;
        for (int K=0;K<(Front ? 4 : 6);++K)
        {
            const double R=std::min(1.,Y/(Front ? 36.85 : 56.57));
            const double D=Fraction(56.84,79.43,Y);
            const double U=Front ? Fraction(36.85,73.64,Y) : 2.*D/(1.82+std::sqrt(1.82*1.82-3.28*D));
            const double TopZ=Front ? 56.64-.49*R*R+3.37*U*U : 60.97-.57*R*R+3.94*U;
            const double V=Fraction(19.6+.00044*Y*Y,TopZ-.34,P.Z);
            const double Lip=Smooth(.49,0.,V),TopDrop=Smooth(.72,1.,V);
            const double L=Smooth(.4,.93,Front ? .4*(R+U) : .56*R+.24*U);
            const double EndX=Front ? B.Front-3.29*R*R-8.58*U-8.94*U*U :
                B.Rear-4.96*R*R-17.28*U*(.34+.66*U);
            X=EndX-(Front ? 4.13 : 2.44)*TopDrop-(6.12+2.*L)*Lip;
            Y=A-L*(1.-TopDrop)*((Front ? 2.25 : 1.16)-3.6*Lip);
            if (!Front)
            {
                // Нижний перегиб и валик под крышкой 1118 уводят
                // поверхность вдоль обеих осей, сильнее у углов бампера.
                const double Groove=(V-.23)/.027;
                const double Inset=1.84*Smooth(.306,.18,V)+.55*Smooth(.941,1.,V)+.49*std::exp(-Groove*Groove);
                X-=Inset;
                Y+=L*Inset;
            }
        }
        return X;
    }
    if (Id==PosadkaLineup::Matiz)
    {
        if (!Front) return B.Rear-6.6*T-2.7*W*W-5.*Smooth(40.,19.,P.Z);
        return B.Front-6.8*T-9.3*W*W*W-6.9*W*W*(1.-T)-5.*Smooth(40.,19.,P.Z);
    }
    if (Id==PosadkaLineup::Eleven && !Front) return WagonRear(B,P);
    if (PosadkaLineup::TenFamily(Id))
    {
        // Подиум номера спереди и скруглённая ниша сзади. За пределами
        // прямой части кант переходит в эллиптическую дугу до боковины.
        const double A=std::abs(P.Y),Q=std::min(1.,A/61.);
        const double H=P.Z+.30*Q*Q+.64*Fraction(61.,84.,A);
        const double D=Front ?
            .71*Smooth(48.,46.,H)+.40*Smooth(46.,37.,H)+1.94*Smooth(36.6,34.,H)+
                3.7*Smooth(34.,24.,H)+2.41*Smooth(51.,54.,H) :
            1.66*Smooth(48.,42.4,H)+1.13*Smooth(42.4,30.2,H)+1.61*Smooth(30.2,26.5,H)+
                5.46*Smooth(26.5,23.,H)+2.2*Smooth(53.,56.,H);
        const double X=(Front ? 211.3 : B.Rear)-(Front ? 5.8 : 7.2)*Q*Q;
        const double C=Fraction(61.,84.-D,A);
        const double SkinX=X-25.+(25.-D)*std::sqrt(1.-C*C);
        const double Dz=H-(Front ? 43.24 : 38.89);
        const double Width=Front ? 28.1-.018*Dz*Dz : 34.7-.091*Dz*Dz;
        const double Blend=Front ? Smooth(35.73,37.29,H)*Smooth(51.4,49.21,H)
                                 : Smooth(30.24,32.13,H)*Smooth(47.9,46.22,H);
        const double Amount=Blend*Smooth(Width+(Front ? 4.15 : 3.36),Width-.74,A);
        const double Above=std::clamp(H-(Front ? 54. : 56.),0.,18.);
        const double Lip=std::lerp(SkinX,Front ? 211.93 : B.Rear-6.66,Amount)-Above*(Front ? .25 : .115);
        if (Front || Id!=PosadkaLineup::Twelve) return Lip;
        // Выше зазора бампера пятая дверь сужается к нижнему краю стекла.
        struct Row { double Z,Centre,Corner; };
        constexpr Row Gate[]={{57.,198.95,192.66},{80.,197.88,191.59},{90.,197.28,192.27},
            {94.,196.78,192.44},{96.,195.85,191.67},{97.,194.85,189.74},{98.,192.24,187.97},
            {99.,189.47,185.55},{100.,187.19,185.12},{101.,185.46,183.65},{102.,183.78,180.86},
            {103.,180.36,175.80}};
        std::size_t I=1;
        while (I+1<std::size(Gate) && P.Z>Gate[I].Z) ++I;
        const double R=std::min(1.,A/57.);
        const auto At=[&](const Row& S) { return std::lerp(S.Centre,S.Corner,R*R); };
        const auto L=Gate[I-1],U=Gate[I];
        return std::lerp(Lip,std::lerp(At(L),At(U),Fraction(L.Z,U.Z,P.Z)),Smooth(55.,56.5,H));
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
    if (Id==PosadkaLineup::Tico)
    {
        if (Front && P.Z>55.66)
            return B.Front-6.8*T-3.19*W*W-2.32*std::pow(W,10.)-6.42*Smooth(54.,70.,P.Z);
        if (Front || P.Z<54.54)
        {
            const double Q=std::min(1.,std::abs(P.Y)/(Front ? 62.1 : 59.));
            return std::abs(PosadkaTicoProfile::BumperX(!Front,Q,P.Z));
        }
        // Пятая дверь от щели над номером до нижнего канта стекла.
        const double Z=std::min(P.Z,PosadkaTicoProfile::Waist);
        const double Y=PosadkaTicoProfile::Half(PosadkaTicoProfile::Last,Z);
        return -PosadkaTicoProfile::End(true,std::clamp(P.Y/Y,-1.,1.),Z)+
            PosadkaTicoProfile::Relief(Z,Fraction(54.54,88.,Z));
    }
    if (Id==PosadkaLineup::Lanos) return Front ? B.Front-5.4*T-13.2*W*W : LanosRear(P);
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
    // У носа «Самары» и у края длинной крыши 2111 луч может повторно
    // пересечь профиль. В этом случае выбираем видимую точку.
    const bool Wagon=Variant==PosadkaLineup::Eleven;
    if (Face==5 && ((PosadkaLineup::Samara(Variant) && Ray.X>1.e-6) || (Wagon && Ray.X< -1.e-6)))
    {
        const double X=Wagon ? B.RoofFrom : 195.;
        const Vec Rim=Eye+Ray*((X-Eye.X)/Ray.X);
        if (Rim.Z>Far && Rim.Z<Near && Rim.Z<=Height(Rim)+1.e-6) Far=Rim.Z;
    }
    // На скруглении заднего бампера 1118 боковая стенка может дать
    // второе пересечение. Отделяем ближнюю ветвь вплоть до касания.
    if (Face==2 && Variant==PosadkaLineup::Kalina)
    {
        const Vec Edge=Eye+Ray*((180.-Start)/D);
        if (std::abs(Edge.Y)>69. && Edge.Z<45. && Edge.Y*Ray.Y>0.)
            for (double At=194.;At>169.;At-=.75)
                if (At-Height(Eye+Ray*((At-Start)/D))<=.02)
                {
                    Far=At;
                    break;
                }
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
