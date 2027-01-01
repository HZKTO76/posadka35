// №88. Обтекатель турбины, хвостовая балка, оперение и раздельные винты.
// Статическая геометрия винта задаётся в системе его втулки.
#pragma once
#include "PosadkaRotorCraftShell.h"

namespace PosadkaRotor::Craft::Detail
{
// В сечении балки ось высоты профиля идёт по X. Остальные координаты
// задают ширину, осевую линию и вертикальный радиус.
inline void Fairing(Mesh& M,double Y,std::initializer_list<Ring> Sections,Finish Paint,int Sides=52,double Lower=1.)
{
    Skin(M,int(Sections.size()-1)*5,Sides,[=](double U,double V)
    {
        const auto R=Profile(Sections,U);
        const double A=2.*Pi*V;
        return Point{R.Height,Y+R.Width*std::cos(A),R.Front+R.Rear*std::sin(A)*(V>.5 ? Lower:1.)};
    },[=](double U,double V){return Shade(Paint,.97+.027*std::cos(U*24.+V*4.*Pi));});
}

inline void TailCone(Mesh& M)
{
    // Хвостовая балка с люками контроля вала и поперечными стыками шпангоутов.
    const std::initializer_list<Ring> Beam={
        {-754.,2.9,142.,4.,0.,0.},{-749.,8.,143.,8.,0.,0.},{-733.,10.,145.,12.,0.,0.},
        {-674.,11.3,143.,13.8,0.,0.},{-567.,14.4,137.7,17.6,0.,0.},
        {-448.,19.5,129.,23.2,0.,0.},{-352.,26.,118.,32.6,0.,0.},
        {-276.,39.6,106.,49.,0.,0.},{-222.,57.,91.,63.,0.,0.},
        {-185.,69.,81.,82.,0.,0.},{-157.,60.,83.,73.,0.,0.}};
    const auto BeamAt=[&](double U,double V,double Lift)
    {
        const auto Q=Profile(Beam,U);
        const double A=2.*Pi*V;
        return Point{Q.Height,31.+(Q.Width+Lift)*std::cos(A),Q.Front+(Q.Rear+Lift)*std::sin(A)};
    };
    Skin(M,110,64,[&](double U,double V){return BeamAt(U,V,0.);},
         [](double U,double V)
    {
        const double S=std::sin(2.*Pi*V);
        if (U<.27) return U>.195 && U<.22 ? Pearl:Orange;
        if (U>.59 && U<.623) return Orange;
        if (S>-.34 && S<-.15) return Orange;
        return S<-.31 ? Ocean:Pearl;
    });
    for (int J=1;J<=8;++J)
    {
        const double Centre=.148+.091*J;
        Drapery(M,3,40,[&](double U,double V)
        {
            return BeamAt(Centre+(U-.5)*.0021,V,.28*std::sin(Pi*U));
        },Solid(Titanium));
        for (int K=0;K<10;++K)
            Tube(M,Foil,.32,6,0.,{BeamAt(Centre,.1*K,0.),BeamAt(Centre,.1*K,.41)});
    }
    Tube(M,Frame,2.7,14,19.,{{-736.,31.,156.},{-631.,31.,159.},{-412.,31.,152.},
                             {-306.,31.,154.},{-208.,31.,159.}});
    // Удлинённый киль и предохранительная пята под рулевым винтом.
    Skin(M,36,40,[](double U,double V)
    {
        const double A=2.*Pi*V,H=27.-15.*U;
        return Point{-683.-54.*U+H*std::cos(A),31.+(5.7-2.7*U)*std::sin(A),74.+154.*U};
    },[](double U,double){return U<.12 ? Carbon:U>.73 ? Orange:Pearl;});
    Tube(M,Inox,1.82,12,6.,{{-679.,31.,98.},{-703.,31.,51.},{-744.,31.,50.}});
    Tube(M,Frame,4.23,16,0.,{{-738.,31.,227.},{-738.,31.,230.}});
    Tube(M,Port,3.15,18,0.,{{-738.,31.,230.},{-738.,31.,234.}});
    Tube(M,Carbon,8.9,24,0.,{{-728.,31.,146.},{-728.,17.,146.}});
    Tube(M,Inox,5.,20,0.,{{-728.,17.,146.},{-728.,9.,146.}});
    for (double S:{-1.,1.})
    {
        Skin(M,22,42,[=](double U,double V)
        {
            const double A=2.*Pi*V;
            return Point{-544.-23.*U+(38.-18.*U)*std::cos(A),31.+S*128.*U,
                         137.+11.*U-S*(4.5-2.*U)*std::sin(A)*(1.+.29*std::cos(A))};
        },[](double U,double){return U>.86 ? Orange:Ocean;});
        Skin(M,12,30,[=](double U,double V)
        {
            const double A=2.*Pi*V;
            return Point{-566.-13.*U+(25.-12.*U)*std::cos(A),31.+S*126.+1.86*std::sin(A),
                         142.+38.*U};
        },[](double U,double){return U>.75 ? Pearl:Orange;});
        Disk(M,{-552.,31.+S*126.,153.},2.57,4.,S<0. ? Port:Starboard,6);
    }
}

inline void Turbine(Mesh& M)
{
    Fairing(M,31.,{
        {-291.,12.,155.,14.,0.,0.},{-253.,31.,158.,24.,0.,0.},{-209.,48.,162.,32.,0.,0.},
        {-167.,57.,166.,39.,0.,0.},{-110.,54.,171.,38.,0.,0.},{-43.,47.,171.,34.,0.,0.},
        {-2.,39.,168.,27.,0.,0.},{28.,31.,164.,14.,0.,0.},{44.,17.,161.,6.,0.,0.}},Ocean,52,.23);
    for (double S:{-1.,1.})
    {
        // Термозащита за соплами. Внутренний диффузор утоплен в выпуск.
        const double Y=31.+S*37.;
        M.Part({-242.,Y,187.},Axis::Face,0.,0.,12,{
            {-52.,17.1,-71.,Frame},{-43.,16.2,4.,Titanium},{-6.2,14.,4.,Foil},
            {-.7,14.1,0.,Titanium},{.26,13.74,56.,Inox},{.32,13.,89.,Inox},
            {-.4,12.72,154.,Foil},{-14.,12.4,182.,Carbon},{-16.,11.9,125.,Seal},
            {-16.2,.61,90.,Seal}});
        for (int K=0;K<10;++K)
        {
            const double A=Pi*K*.2;
            Tube(M,Foil,.67,7,0.,{{-228.,Y+12.15*std::cos(A),187.+12.15*std::sin(A)},
                {-228.,Y+3.2*std::cos(A+.36),187.+3.2*std::sin(A+.36)}});
        }
        Disk(M,{-226.,Y,187.},3.51,6.,Frame,6);
        // Рамка и наклонные жалюзи на боковой панели двигателя.
        const auto Begin=M.Vertices.size();
        Shell(M,{-6.,0.,0.},Axis::Back,83.,22.,6.76,5.4,Ocean,6,1.7);
        Shell(M,{.75,0.,0.},Axis::Back,76.,17.8,.81,3.41,Seal,5,.34);
        for (int I=-8;I<=8;++I)
            Tube(M,Titanium,.94,10,0.,{{1.54,I*4.12-2.3,-7.4},{1.68,I*4.12+2.3,7.4}});
        for (double D:{-1.,1.}) for (int I=-4;I<=4;++I)
            Disk(M,{1.16,I*9.,D*9.76},.45,.61,Inox,3);
        Yaw(M,Begin,{-148.,31.+S*55.,182.},S*90.);
        Fairing(M,Y,{
            {-96.,13.4,183.,11.,0.,0.},{-57.,15.4,183.,16.,0.,0.},
            {-45.,15.,184.,15.,0.,0.},{-39.,13.,184.,13.,0.,0.}},Pearl,36);
        M.Part({-39.,Y,184.},Axis::Back,0.,0.,10,{
            {0.,12.,-55.,Inox},{.9,12.7,0.,Inox},{1.7,12.16,60.,Frame},
            {1.9,10.7,85.,Frame},{2.,10.,90.,Seal}});
        for (int J=-4;J<=4;++J)
        {
            const double D=std::sqrt(106.-4.84*J*J);
            Tube(M,Foil,.41,7,0.,{{-36.8,Y+J*2.2,184.-D},{-36.8,Y+J*2.2,184.+D}});
        }
    }
    // Подшипниковая опора, масляный картер и неподвижная часть автомата перекоса.
    M.Part({-68.,31.,201.},Axis::Top,0.,0.,16,{
        {-13.,29.,-43.,Frame},{1.,28.,14.,Frame},{5.,24.,56.,Inox},{6.,17.,70.,Carbon},
        {15.,14.,24.,Titanium},{16.,14.,34.,Inox},{17.,12.,72.,Frame},{18.,7.,83.,Steel},
        {23.,6.81,3.,Inox},{24.,18.,-55.,Frame},{27.,18.,7.,Frame},{27.98,16.,72.,Titanium},
        {28.2,8.,86.,Frame},{45.,6.3,8.,Inox},{46.,6.,66.,Inox}});
    for (int J=0;J<12;++J)
    {
        const double A=Pi*J/6.;
        const auto Hub=[&](double D,double Z){return Point{-68.+D*std::cos(A),31.+D*std::sin(A),Z};};
        Tube(M,Inox,1.21,7,0.,{Hub(23.,204.),Hub(23.,206.3)});
        if (J%4==0)
        {
            Tube(M,Frame,2.18,12,0.,{Hub(26.,194.),Hub(21.,216.)});
            Tube(M,Inox,1.34,10,0.,{Hub(21.,215.8),Hub(15.,226.)});
        }
    }
    TailCone(M);
}

// Сечение лопасти с округлой передней кромкой и тонкой задней.
// Хорда у втулки нарастает плавно, к законцовке уменьшаются угол и толщина.
inline void Airfoil(Mesh& M,bool Small)
{
    const double Span=Small ? TailRadius:Radius,Start=Small ? 13.:55.;
    Skin(M,Small ? 39:83,40,[=](double U,double V)
    {
        const double A=2.*Pi*V;
        const double End=std::clamp((U-.93)/.07,0.,1.);
        const double Root=std::clamp(U/.052,0.,1.);
        const double Chord=(Small ? 6.3:15.2)*(1.-.098*U)*(.59+.41*Root)*(1.-.19*End);
        const double W=Chord*std::cos(A),Thick=.144*Chord*std::sin(A)*(1.+.43*std::cos(A));
        const double B=Pi/180.*((Small ? 14.:11.)-7.*U);
        return Point{Start+(Span-Start)*U,
            W*std::cos(B)-Thick*std::sin(B)-.27*Chord*End,
            W*std::sin(B)+Thick*std::cos(B)+(Small ? .45:6.4)*U*U};
    },[=](double U,double V)
    {
        if (U>.938 || (U>.825 && U<.864)) return Small ? Pearl:Signal;
        if (Small && U>.681) return Orange;
        if (U<.042) return Frame;
        return std::cos(V*2.*Pi)>.92 ? Titanium:Carbon;
    });
}

inline void Propeller(Mesh& M,bool Small)
{
    const double D=Small ? .33:1.;
    M.Part({},Axis::Top,0.,0.,12,{
        {-7.*D,11.4*D,-64.,Foil},{-6.*D,13.*D,0.,Frame},{4.*D,13.*D,0.,Frame},
        {7.*D,11.*D,57.,Titanium},{8.*D,8.4*D,79.,Inox},{9.3*D,8.24*D,0.,Frame},
        {12.8*D,6.5*D,49.,Pearl},{14.*D,1.42*D,85.,Pearl}});
    const int Number=Small ? 2:3;
    for (int J=0;J<Number;++J)
    {
        const auto Begin=M.Vertices.size();
        const double Reach=Small ? 13.:55.;
        Tube(M,Frame,6.9*D,18,0.,{{7.*D,0.,0.},{Reach+D,0.,0.}});
        for (double S:{-1.,1.})
        {
            Shell(M,{Reach*.81,0.,S*2.73*D},Axis::Top,17.*D,Reach*.67,1.61*D,
                  3.5*D,Titanium,5,.46*D);
            for (int K=0;K<2;++K)
                Tube(M,Inox,1.43*D,8,0.,{{Reach*(.75+.18*K),S*4.41*D,-5.02*D},
                                         {Reach*(.75+.18*K),S*4.41*D,5.02*D}});
        }
        Tube(M,Carbon,7.48*D,18,0.,{{Reach*.35,0.,0.},{Reach*.52,0.,0.}});
        Tube(M,Inox,3.36*D,16,0.,{{Reach*.41,0.,-8.*D},{Reach*.41,0.,8.*D}});
        if (!Small)
        {
            Tube(M,Frame,2.36,12,0.,{{26.,0.,-1.},{24.,-14.,-1.7}});
            Tube(M,Inox,1.08,10,0.,{{24.,-14.,-1.71},{9.5,-11.3,-21.4}});
        }
        Airfoil(M,Small);
        Yaw(M,Begin,{},360.*J/Number);
    }
    if (Small)
    {
        // Рулевой диск лежит в XZ. Вращение компонента вокруг Y идёт
        // с передаточным отношением редуктора, противоположно несущему.
        for (auto& V:M.Vertices) for (auto* P:{V.Position,V.Normal})
        {
            const float Old=P[1];P[1]=-P[2];P[2]=Old;
        }
    }
}
}
