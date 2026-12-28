// ВАЗ-2103, поздний выпуск. После общей формовки «Классики».
// Левые и правые блоки с подфарниками, щиток радиатора и оба бампера
// образуют разные узлы отрыва. Все размеры в сантиметрах.
#pragma once
#include "P35FactoryDetails.h"
#include "P35HeatedGlass.h"
#include <numbers>

namespace PosadkaBake::Troyka
{
using Coachwork::V3;
using namespace Coachwork::FrontTrim;
using Vintage::Grid;
using Vintage::Glint;
using Vintage::Black;
using Vintage::Nickel;
using Vintage::Optics;
using Vintage::Point;
using Vintage::Remove;

inline FVertex Metal(V3 P,Finish F)
{
    FVertex V{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
    Vintage::FinishVertex(V,F);
    return V;
}

// Штампованная коробка со скруглениями в плане и радиусом перехода
// между стенкой и лицом. Глубину измеряем от кривой поверхности панели.
template<class Surface>
inline void Case(FRefinedSection& M,Surface At,double Y,double Z,double W,double H,
                 double R,double Back,double Top,Finish Wall,Finish Face,int Side)
{
    const double Inset=std::min({.32,R*.45,(Top-Back)*.45});
    // По восемь сегментов на четверть окружности плюс прямые участки.
    const int Across=std::max(1,int(std::ceil((W-R)*.67)));
    const int Along=std::max(1,int(std::ceil((H-R)*.67)));
    const int Half=16+Across+Along,Count=2*Half;
    auto Curve=[&](double U,double D,double X,Finish F)
    {
        int I=int(std::lround(U*Count))%Count;
        const double S=I<Half ? 1. : -1.;
        I%=Half;
        const double A=std::numbers::pi*.5*std::clamp((I-16.-Along)/8.,-1.,0.);
        double P,Q;
        if (I<8)
        {
            const double B=std::numbers::pi*.5*(I/8.-1.);
            P=W-R+(R-D)*std::cos(B); Q=R-H+(R-D)*std::sin(B);
        }
        else if (I<8+Along)
        {
            P=W-D; Q=(H-R)*(2.*(I-8)/Along-1.);
        }
        else if (I<16+Along)
        {
            P=W-R-(R-D)*std::sin(A); Q=H-R+(R-D)*std::cos(A);
        }
        else
        {
            P=(W-R)*(1.-2.*(I-16-Along)/Across); Q=H-D;
        }
        return At(Y+S*P,Z+S*Q,X,F);
    };
    Grid(M,Count,1,[&](double U,double V)
        {return Curve(U,0.,std::lerp(Back,Top-Inset,V),Wall);},Side<0);
    Grid(M,Count,4,[&](double U,double V)
    {
        const double A=std::numbers::pi*.5*V;
        return Curve(U,Inset*(1.-std::cos(A)),Top-Inset*(1.-std::sin(A)),Face);
    },Side<0);
    // Покрываем лицо горизонтальными полосами, чтобы оно удерживало
    // первоначальную кривизну и локально проминалось от узкого препятствия.
    Grid(M,2*Across+4,16+Along,[&](double U,double V)
    {
        const double J=V*(16+Along);
        const double A=std::numbers::pi*.5*std::clamp((J-std::clamp(J,8.,8.+Along))/8.,-1.,1.);
        const double T=std::clamp((J-8.)/Along,0.,1.);
        const double P=W-R+(R-Inset)*std::cos(A);
        const double Q=(2.*T-1.)*(H-R)+(R-Inset)*std::sin(A);
        return At(Y+P*(2.*U-1.),Z+Q,Top,Face);
    },Side<0);
}

inline void Louvres(Optics& O,double From,double To)
{
    auto& B=O.B;
    O.Sheet(B.Mesh,From,To,58.10,75.86,-1.51,Black);
    const int S=From<0 ? -1 : 1;
    const bool Centre=From<0 && To>0;
    // Ряды проходят под одной линией блика по всем трём панелям.
    // У фар оставляем круглые вырезы под отдельные хромированные ободья.
    for (int I=0;I<10;++I)
    {
        const double Z=59.12+1.75*I;
        const auto Rib=[&](double L,double R)
        {
            if (R-L<.2) return;
            Grid(B.Mesh,int(std::ceil((R-L)/3.)),2,[&](double U,double V)
                {return B.Point(std::lerp(L,R,U),Z-.29+.25*V,-1.52+2.24*V,Smoked);});
            B.Rail(L,Z,R,Z,.48,.74,Glint);
        };
        if (Centre) Rib(From,To);
        else
        {
            const double T=std::max(0.,std::abs(Z-67.)-.24);
            const double D=std::sqrt(7.76*7.76-T*T);
            const auto Clip=[&](double A,double C)
            {
                if (S>0) Rib(A,C);
                else Rib(-C,-A);
            };
            Clip(36.94,45.06-D);
            Clip(45.06+D,61.84-D);
            Clip(61.84+D,70.21);
        }
    }
    for (double Z:{58.29,75.68}) B.Rail(From,Z,To,Z,1.08,1.12,Chrome);
    for (double Y:{From,To}) B.Rail(Y,58.16,Y,75.82,.57,.88,Nickel);
    for (double Y:{From,To})
        Grid(B.Mesh,3,8,[&](double U,double V)
            {return B.Point(Y,58.16+17.66*V,std::lerp(-1.53,.87,U),Nickel);},Y==To);
    // Отбортовка панели до опорной плоскости проёма.
    for (double T:{.19,.81})
    {
        const auto Y=std::lerp(From,To,T);
        Grid(B.Mesh,4,5,[&](double U,double V)
            {return B.Point(Y,58.45+17.*V,std::lerp(-11.,-1.44,U),Blade);},T>.5);
    }
    for (double Z:{58.16,75.82})
        Grid(B.Mesh,int(std::ceil(std::abs(From-To)/3.)),2,[&](double U,double V)
            {return B.Point(std::lerp(From,To,U),Z,std::lerp(-1.53,.87,V),Nickel);},Z>67.);
}

inline void Grille(Optics& O)
{
    auto& B=O.B;
    Louvres(O,-36.72,36.72);
    for (int I=-15;I<=15;++I)
        B.Rail(I*2.36,58.38,I*2.36,75.62,.31,.65,Nickel);
    // Узкий красный щит с ладьёй и хромированным буртом.
    auto At=[&](double Y,double Z,double X,Finish F){return B.Point(Y,Z,X,F);};
    Case(B.Mesh,At,0,67,2.85,4.21,.72,-1.59,1.17,Aluminium,Glint,1);
    Case(B.Mesh,At,0,67,2.37,3.75,.44,1.15,1.33,Nickel,Vintage::Ruby,1);
    struct Line {double Y,Z;};
    constexpr Line Keel[]={{-1.92,66.1},{-1.51,64.96},{-.78,64.48},{.68,64.48},
        {1.41,64.99},{1.78,65.91},{-1.92,65.91}};
    for (unsigned I=1;I<std::size(Keel);++I)
        B.Rail(Keel[I-1].Y,Keel[I-1].Z,Keel[I].Y,Keel[I].Z,.35,1.56,Glint);
    B.Rail(-.61,65.3,-.61,69.9,.32,1.57,Glint);
    Grid(B.Mesh,9,8,[&](double U,double V)
    {
        const double R=std::lerp(.11,2.15,V);
        return B.Point(-.49+R*U,69.82-3.41*V,1.44+.15*std::sin(U*std::numbers::pi),Glint);
    },true);
}

inline void Block(Optics& O,int S)
{
    auto& B=O.B;
    Louvres(O,S<0 ? -70.21 : 36.94,S<0 ? -36.94 : 70.21);
    for (double Y:{45.06,61.84})
    {
        // Глубокий стакан с завальцованной кромкой выступает перед сеткой.
        // Внутренняя оптика и стекло выдвигаются с ним как единое целое.
        const auto A=B.Mesh.Vertices.size(),C=O.Lamp->Vertices.size(),D=O.Lens->Vertices.size();
        O.Round(S*Y,67.,7.40);
        const auto Advance=[](FRefinedSection& M,std::size_t Start)
        {
            for (auto I=Start;I<M.Vertices.size();++I) M.Vertices[I].Position[0]+=1.89f;
        };
        Advance(B.Mesh,A); Advance(*O.Lamp,C); Advance(*O.Lens,D);
        struct Rim {double R,X; Finish F;};
        constexpr Rim Rows[]={{7.88,-1.48,Blade},{7.89,.77,Aluminium},{7.86,2.52,Nickel},
            {7.78,2.93,Chrome},{7.58,3.06,Glint},{7.29,3.06,Chrome},{7.14,2.92,Nickel},
            {7.13,2.64,Rubber}};
        Grid(B.Mesh,64,7,[&](double U,double V)
        {
            const auto P=Rows[int(std::lround(V*7.))];
            return B.Point(S*Y+P.R*std::cos(2.*std::numbers::pi*U),
                67.+P.R*std::sin(2.*std::numbers::pi*U),P.X,P.F);
        });
    }
    // Белый габарит и янтарный указатель в общем корпусе под фарами.
    auto At=[&](double Y,double Z,double X,Finish F){return B.Point(Y,Z,X,F);};
    Case(B.Mesh,At,54.*S,55.,12.44,2.46,1.1,-.52,.57,Rubber,Glint,1);
    Case(B.Mesh,At,54.*S,55.,11.97,2.05,.78,.53,.84,Aluminium,Blade,1);
    for (int I=0;I<2;++I)
    {
        const double W=I ? 6.82 : 4.68,Y=(I ? 58.78 : 47.11)*S;
        Case(B.Mesh,At,Y,55.,W,1.82,.53,.81,1.11,Nickel,I ? Amber : Glass,1);
        O.Sheet(B.Mesh,Y-W+.29,Y+W-.29,53.49,56.51,1.12,I ? Amber : Glass,I ? 22 : 15);
        for (double T:{-1.,1.})
            Case(B.Mesh,At,Y+T*(W-.54),55.,.24,.24,.22,1.02,1.29,Blade,Nickel,1);
    }
}

// Боковой изгиб фонаря и наклон задней стенки сняты с кромки проёма.
// Корпус и резиновый уплотнитель остаются на каркасе после потери крышки.
inline void Tail(FRefinedSection& M,FRefinedSection& Stop,FRefinedSection& Lens,int S)
{
    const auto At=[](double Y,double Z,double D,Finish F)
    {
        const double T=std::abs(Y)-55.;
        return Metal({-199.68+.111*T+.00154*T*T+.0725*(Z-72.)-D,Y,Z},F);
    };
    const double C=55.19*S;
    Case(M,At,C,72.13,15.5,6.83,1.62,-2.4,.68,Rubber,Nickel,-1);
    Case(M,At,C,72.13,15.25,6.55,1.50,.62,1.16,Chrome,Glint,-1);
    Case(M,At,C,72.13,14.63,5.95,1.01,1.10,1.32,Smoked,Blade,-1);
    // Два длинных плафона. Верхний красный стоп-сигнал, снизу
    // янтарный указатель. Внутренняя призма под выпуклой внешней линзой.
    for (int I:{-1,1})
    {
        const bool Turn=I<0;
        const auto F=Turn ? Finish{0xcf2001,.22f,.09f} : Finish{0x680104,.23f,.13f};
        const double H=72.13+I*2.99;
        Case(M,At,C,H,14.42,2.78,.72,1.28,2.04,Turn ? Amber : Vintage::Ruby,F,-1);
        Grid(Turn ? M : Stop,80,10,[&](double U,double V)
        {
            const double T=2.*U-1.,A=2.*V-1.;
            const bool Prism=(std::lround(U*80.)+std::lround(V*10.))%2;
            auto P=At(C+14.1*T,H+2.51*A,2.045+.23*(1.-T*T)*(1.-A*A)+(Prism ? .056 : 0.),F);
            if (!Turn) { P.UV[0]=float(U); P.UV[1]=float(1.-V); }
            return P;
        },true);
        Grid(Lens,40,12,[&](double U,double V)
        {
            const double T=2.*U-1.,A=2.*V-1.;
            const double Edge=Coachwork::Step(.0,.05,1.-std::max(std::abs(T),std::abs(A)));
            auto P=At(C+14.25*T,H+2.64*A,2.02+.18*Edge+.32*(1.-T*T)*(1.-A*A),Vintage::Clear);
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },true);
    }
    Case(M,At,C,72.13,14.62,.18,.16,1.28,2.27,Aluminium,Chrome,-1);
    for (double T:{-1.,1.})
    {
        Case(M,At,C+13.53*T,72.13,.37,.37,.35,1.55,2.48,Rubber,Nickel,-1);
        Case(M,At,C+13.53*T,72.13,.19,.062,.045,2.46,2.52,Smoked,Black,-1);
    }
}

// Одно полированное полотно загибается с торца на крылья.
// У пары клыков есть силовая опора, хромированные боковины и резиновый нос.
inline void Bumper(FRefinedSection& M,int S,FRefinedSection& Lenses)
{
    const double Base=S>0 ? 212.60 : 209.40;
    auto At=[&](double Y,double Z,double X,Finish F){return Metal({S*(Base+X),Y,Z},F);};
    constexpr double Corner=10.8,Outer=84.75;
    constexpr int Across=23,Bend=14,Flank=5,Steps=Across+Bend+Flank;
    const auto Form=[&](double U,double V,double Offset,Finish F)
    {
        const double I=std::abs(2.*U-1.)*Steps;
        const double T=std::min(I/Across,1.);
        const double Angle=std::numbers::pi*.5*std::clamp((I-Across)/Bend,0.,1.);
        const double End=std::max((I-Across-Bend)/Flank,0.);
        const double Y=(Outer-Corner)*T+(Corner+Offset)*std::sin(Angle);
        const double X=-3.05*T*T+(Corner+Offset)*std::cos(Angle)-Corner-13.6*End;
        return At(std::copysign(Y,U-.5),45.6+V*(1.-.17*End*End),X,F);
    };
    struct Section {double H,D; Finish Coat;};
    constexpr Section Profile[]={{-4.37,-3.57,Nickel},{-4.42,-1.81,Nickel},
        {-4.30,-1.15,Chrome},{-4.02,-.68,Chrome},{-3.56,-.35,Glint},
        {-2.63,-.14,Chrome},{-.54,0.,Chrome},{2.92,-.14,Glint},
        {3.7,-.42,Chrome},{4.12,-.85,Chrome},{4.31,-1.58,Nickel},
        {4.37,-4.55,Nickel},{3.78,-4.55,Smoked},{3.46,-2.07,Smoked},
        {2.76,-.92,Smoked},{-.52,-.72,Smoked},{-3.34,-1.12,Smoked},
        {-3.88,-1.81,Smoked},{-3.79,-3.57,Nickel},{-4.37,-3.57,Nickel}};
    constexpr int Last=int(std::size(Profile))-1;
    Grid(M,2*Steps,Last,[&](double U,double V)
    {
        const auto P=Profile[int(std::lround(V*Last))];
        return Form(U,P.H,P.D,P.Coat);
    },S<0);
    for (double Sign:{-1.,1.})
    {
        const double Y=Sign*40.6;
        Case(M,At,Y,45.6,2.94,2.69,.88,-10.,-.68,Blade,Smoked,S);
        Case(M,At,Y,45.6,3.07,8.74,2.65,-3.42,1.71,Nickel,Glint,S);
        Case(M,At,Y,45.6,2.52,8.44,2.23,1.52,2.70,Rubber,Black,S);
        for (const double A:{21.,63.})
        {
            const double D=-3.05*std::pow(A/(Outer-Corner),2);
            Case(M,At,A*Sign,45.6,.77,.77,.76,D-.18,D+.32,Aluminium,Glint,S);
        }
        // Заворот уха внутрь к крылу, без обрыва на внешней кромке.
        Case(M,At,Sign*(Outer-3.1),45.6,3.06,3.65,1.3,-27.72,-27.1,Chrome,Nickel,S);
    }
    if (S>0)
    {
        // Пара прямоугольных фар на скобах верхней полки бампера.
        for (double Sign:{-1.,1.})
        {
            const double Y=Sign*25.;
            Case(M,At,Y,51.2,1.2,2.75,.75,-3.8,-.76,Blade,Nickel,1);
            Case(M,At,Y,57.,6.74,4.71,1.13,-6.53,1.62,Blade,Chrome,1);
            Case(M,At,Y,57.,6.17,4.23,.83,1.5,1.85,Rubber,Blade,1);
            Case(M,At,Y,57.,5.88,3.93,.68,1.76,2.02,Nickel,Glass,1);
            Grid(Lenses,42,18,[&](double U,double V)
            {
                const double T=2.*U-1.,A=2.*V-1.;
                const bool Line=std::lround(U*42.)%2;
                const double D=2.02+.31*(1.-T*T)*(1.-A*A);
                auto P=At(Y+T*5.65,57.+3.63*A,D+(Line ? .07 : 0.),Line ? Glint : Glass);
                P.UV[0]=float(U);
                P.UV[1]=float(1.-V);
                return P;
            });
        }
    }
    else
    {
        Case(M,At,-30.5,39.65,1.73,4.28,.67,-6.,-2.,Smoked,Blade,-1);
        Case(M,At,-30.5,33.32,6.72,3.58,1.43,-7.5,-.82,Black,Chrome,-1);
        Case(M,At,-30.5,33.32,6.1,3.05,1.07,-1.,-.27,Nickel,Glass,-1);
        for (int I=-9;I<=9;++I)
            Grid(M,2,3,[&](double U,double V)
            {
                return At(-30.5+.598*I+.27*(U-.5),30.79+V*5.06,-.26+.12*std::sin(U*std::numbers::pi),Glint);
            },true);
    }
}

// Штатный знак спереди закреплён на панели 0, сзади на крышке.
// В обоих случаях за ним остаётся площадка, даже при потере бампера.
// Вытянутые воздухозаборники между подфарниками. Кант следует
// штамповке фартука за сменным бампером, внутри по две тонкие ламели.
inline bool Intakes(FRefinedSection& M)
{
    Builder B{1,M};
    const auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
    for (double S:{-1.,1.})
    {
        Case(M,At,S*17.6,54.77,15.63,1.53,.84,-.76,.28,Blade,Smoked,1);
        Case(M,At,S*17.6,54.77,15.30,1.30,.61,.23,.39,Smoked,Black,1);
        for (int K=1;K<=6;++K)
            B.Rail(S*4.42*K,53.54,S*4.42*K,56.,.18,.46,Blade);
        for (double Z:{54.28,55.26}) B.Rail(S*2.59,Z,S*32.6,Z,.18,.55,Smoked);
    }
    return B.Valid;
}

inline void Carrier(FRefinedSection& M,int S)
{
    const double H=S>0 ? 44.5 : 74.05;
    const auto At=[&](double Y,double Z,double D,Finish F)
        {return Metal({S*((S>0 ? 213.32 : 202.70)+D),Y,Z},F);};
    Case(M,At,0,H,26.68,6.12,.74,-.92,-.12,Blade,Black,S);
    for (double Y:{-15.,15.})
        Case(M,At,Y,H,1.47,3.31,.72,S>0 ? -9.5 : -3.7,-.88,Smoked,Aluminium,S);
}

inline void Insignia(FRefinedSection& M)
{
    // Наклон торца меняется поперёк крышки. Координаты до укорочения
    // свеса. Шильдик установлен над поясом, справа от личинки замка.
    const auto At=[](double Y,double Z,double D,Finish F)
    {
        const double T=Y-36.;
        return Metal({-198.88+.077*T+.000915*T*T+.095*(Z-87.5)-D,Y,Z},F);
    };
    constexpr double Mid=44.2,Height=87.6;
    Case(M,At,Mid,Height,10.36,1.87,.56,-.64,.37,Nickel,Glint,-1);
    Case(M,At,Mid,Height,10.04,1.59,.39,.34,.51,Blade,Black,-1);
    // Рельефные буквы ТАЗ и цифры 1500. Следуют радиусу шильдика.
    const auto Stroke=[&](double X1,double Z1,double X2,double Z2,double Width)
    {
        const double DX=X2-X1,DZ=Z2-Z1,L=std::hypot(DX,DZ);
        Grid(M,5,6,[&](double U,double V)
        {
            const double Angle=std::numbers::pi*V;
            const double T=Width*std::cos(Angle),H=std::lerp(Z1,Z2,U)+DX*T/L;
            return At(Mid+std::lerp(X1,X2,U)-DZ*T/L+H*.16,Height+H,
                      .48+.21*std::sin(Angle),V<.5 ? Glint : Chrome);
        });
    };
    Stroke(-9.1,1.,-6.8,1.,.165);
    Stroke(-7.95,-1.12,-7.95,1.,.16);
    Stroke(-6.46,-1.07,-5.55,1.09,.16);
    Stroke(-5.55,1.09,-4.6,-1.07,.16);
    Stroke(-6.07,-.27,-5.,-.27,.14);
    constexpr double Zed[][2]={{-4.09,.84},{-3.71,1.03},{-2.66,1.03},{-2.42,.69},
        {-2.42,.3},{-2.83,.02},{-3.57,.02},{-2.83,.02},{-2.39,-.24},{-2.39,-.79},
        {-2.76,-1.02},{-3.71,-1.02},{-4.07,-.83}};
    for (std::size_t I=1;I<std::size(Zed);++I) if (I!=7)
        Stroke(Zed[I-1][0],Zed[I-1][1],Zed[I][0],Zed[I][1],.135);
    Stroke(-1.53,-1.25,-1.53,1.25,.061);
    Stroke(-.72,.56,.06,1.02,.14);
    Stroke(.06,1.02,.06,-1.1,.16);
    for (int K=0;K<3;++K)
    {
        const double L=1.41+2.73*K,R=L+1.77;
        Stroke(L,1.,R,1.,.145);
        Stroke(L,-1.,R,-1.,.145);
        Stroke(L,1.06,L,K ? -1.06 : -.08,.14);
        Stroke(R,K ? 1.06 : .08,R,-1.06,.14);
        if (!K) Stroke(L,0.,R,0.,.14);
    }
    const auto Lock=[](double Y,double Z,double D,Finish F)
        {return Metal({-199.6+.106*(Z-87.57)-D,Y,Z},F);};
    for (int I=0;I<3;++I)
    {
        const double R=1.56-.35*I,H=.51+.42*I;
        Case(M,Lock,0.,87.57,R,R,R-.073,I ? H-.51 : -.61,H,
             I ? Chrome : Rubber,I==0 ? Black : I==1 ? Glint : Nickel,-1);
    }
    Case(M,Lock,0.,87.57,.125,.62,.088,1.34,1.45,Blade,Black,-1);
}

inline bool OldBar(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X< -152. && Z<26. && Match(V,.59,.03) && V.Color[0]==4) return true;
    if (Z<37.5 || Z>53.8) return false;
    if (X>163. && Z<52.65)
        return Match(V,.19,.92) || Match(V,.46,.02) ||
               Match(V,.43,0.) || (Match(V,.46,0.) && V.Color[0]==6);
    return X< -152. && (Match(V,.20,.91) || Match(V,.41,.06) ||
                        Match(V,.41,0.) || Match(V,.49,0.));
}

inline bool OldTail(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X> -194. || Z<64. || Z>80. || std::abs(Y)<38.) return false;
    return Match(V,.21,.23) || Match(V,.20,.34) || Match(V,.27,.22) ||
           Match(V,.23,.83) || Match(V,.59,.04);
}

// В самом низу исходного крыла радиус угла сжимался до ребра длиной
// почти 6 см. Восстанавливаем четверть эллипса от борта до панели фартука
// по двум реальным точкам каждого ряда. Общие вершины шва неподвижны.
inline void Corners(FRefinedSection& Paint)
{
    struct Row {V3 Side{},End{};};
    Row Rows[2][56]{};
    const auto Trace=[&](FVertex& V,bool Collect)
    {
        auto [X,Y,Z]=Point(V);
        const bool Front=X>0.;
        if (std::abs(X)<182. || std::abs(Y)<67. || Z>39. || V.Color[0]!=255) return;
        const double J=V.UV[1]*54.,U=147.*V.UV[0];
        const int K=int(std::lround(J));
        if (K<41 || K>54 || std::abs(J-K)>.001) return;
        const double T=(Front ? 19.-U : U-127.)/(Front ? 9. : 10.);
        auto& R=Rows[Front][K];
        if (Collect)
        {
            if (std::abs(T)<.001) R.Side={X,std::abs(Y),Z};
            if (std::abs(T-1.)<.001) R.End={X,std::abs(Y),Z};
            return;
        }
        if (T<.001 || T>.999 || R.Side.Y<69. || R.End.Y<67.) return;
        const double A=std::numbers::pi*.5*T,C=std::cos(A),S=std::sin(A);
        const double W=1.-Coachwork::Step(29.,38.,Z);
        const double DX=R.End.X-R.Side.X,DY=R.Side.Y-R.End.Y;
        V.Position[0]=float(std::lerp(X,R.Side.X+DX*S,W));
        V.Position[1]=float(std::copysign(std::lerp(std::abs(Y),R.End.Y+DY*C,W),Y));
        const double NX=std::copysign(DY*S,DX),NY=std::copysign(DX*C,Y);
        const double L=std::sqrt(1.-V.Normal[2]*V.Normal[2])/std::hypot(NX,NY);
        V.Normal[0]=float(std::lerp(double(V.Normal[0]),NX*L,W));
        V.Normal[1]=float(std::lerp(double(V.Normal[1]),NY*L,W));
    };
    for (auto& V:Paint.Vertices) Trace(V,true);
    // Середина длинного ребра иногда добавляется только в одном пролёте.
    for (auto& Side:Rows) for (int K=43;K<54;K+=2)
    {
        const auto Mid=[](V3& Q,V3 A,V3 B)
        {
            if (Q.Y==0. && A.Y && B.Y) Q={.5*(A.X+B.X),.5*(A.Y+B.Y),.5*(A.Z+B.Z)};
        };
        Mid(Side[K].Side,Side[K-1].Side,Side[K+1].Side);
        Mid(Side[K].End,Side[K-1].End,Side[K+1].End);
    }
    for (auto& V:Paint.Vertices) Trace(V,false);
}

inline V3 Apron(V3 P)
{
    const bool Front=P.X>0.;
    const double End=Front ? Coachwork::Step(163.,193.,P.X) : Coachwork::Step(151.,187.,-P.X);
    const double T=End*(1.-Coachwork::Step(17.,41.,P.Z));
    P.X+=(Front ? -5.2 : 4.1)*T;
    P.Z+=(Front ? 10.4 : 8.35)*T;
    return P;
}

// Каждая ручка, отблеск порога и кромка арки опираются на фактический
// наружный лист соответствующей двери или крыла.
inline void Flank(int Panel,const FRefinedSection& Paint,FRefinedSection& M,int S)
{
    const bool Whole=Panel<0;
    const int Right=S>0;
    for (bool Front:{true,false})
    {
        if (Whole || Panel==(Front ? 10 : 12)+Right)
        {
            const double X=Front ? -11. : -64.8,Z=Front ? 82.43 : 82.74;
            FactoryDetails::Patch Skin(Paint,S,X,Z);
            FactoryDetails::Detail D{M,Skin,S,X,Z};
            // Тёмная выемка под пальцы, выступающий полированный рычаг.
            D.Stamp(0.,-1.39,2.3,36,{{4.35,1.94,-.14,Rubber},{4.29,1.82,.19,Blade},
                {3.88,1.52,.25,Black}});
            D.Stamp(0.,.44,5.,44,{{7.42,1.30,1.55,Smoked},{7.25,1.25,2.08,Chrome},
                {7.02,1.12,2.19,Glint},{6.85,.88,2.28,Nickel}});
            D.Stamp(0.,.03,5.,28,{{6.39,.18,2.21,Smoked},{6.18,.125,2.32,Blade}});
            for (int K:{-1,1}) D.Stamp(6.52*K,.53,2.,12,
                {{.23,.23,2.19,Smoked},{.21,.21,2.36,Glint}});
        }
        if (Whole || Panel==(Front ? 8+Right : 0))
        {
            const double X=Front ? 127. : -115.;
            for (int K=0;K<16;++K)
            {
                const auto Sample=[&](double U,double V)
                {
                    // Начало задней арки упирается в нижний угол двери.
                    // Оставляем место для зазора, включая цельный кузов.
                    const double Begin=Front ? 0. : .198;
                    const double A=Begin+(std::numbers::pi-Begin)*(K+U)/16.;
                    const double R=36.59+.92*V;
                    return V3{X+R*std::cos(A),0.,28.5+R*std::sin(A)};
                };
                const auto C=Sample(.5,.5);
                FactoryDetails::Patch Skin(Paint,S,C.X,C.Z);
                std::array<FVertex,20> Strip{};
                bool Supported=true;
                for (int I=0;I<4;++I) for (int J=0;J<5;++J)
                {
                    auto Q=Sample(I/3.,J/4.);
                    const double Y=Skin.Skin(Q.X,Q.Z);
                    if (Y<69.) Supported=false;
                    Q.Y=S*(Y-.05+.39*std::sin(J*std::numbers::pi/4.));
                    Strip[5*I+J]=Metal(Q,J==2 ? Glint : Chrome);
                }
                if (Supported) Grid(M,3,4,[&](double U,double V)
                    {return Strip[5*int(std::lround(3*U))+int(std::lround(4*V))];},S<0);
            }
        }
    }
}

inline void Moulding(FRefinedSection& M,int Panel,double Reach=69.)
{
    const auto Edge=[&](double Y,double Z,double D)
    {
        return Metal({-202.48+.063*(Z-59.)+.00095*Y*Y-D,Y,Z},Chrome);
    };
    const auto Horizontal=[&](double L,double R,double Z)
    {
        Grid(M,int(std::ceil((R-L)*.5)),6,[&](double U,double V)
        {
            const auto A=std::numbers::pi*V;
            return Edge(std::lerp(L,R,U),Z-.71*std::cos(A),-.84+1.77*std::sin(A));
        },true);
    };
    if (Panel<0 || Panel==14)
    {
        Horizontal(-Reach,Reach,84.44);
        Horizontal(-38.,38.,59.5);
    }
    if (Panel>0) return;
    for (int S:{-1,1})
    {
        Horizontal(S>0 ? 38.1 : -70.,S>0 ? 70. : -38.1,59.5);
        Grid(M,24,6,[&](double U,double V)
        {
            const double T=std::numbers::pi*V;
            const double A=(U-.5)*std::numbers::pi;
            const double Y=71.92-2.5*std::pow(std::sin(A),12)-.71*std::cos(T);
            return Edge(S*Y,59.5+24.94*U,-1.22+2.49*std::sin(T));
        },S<0);
    }
}

// Используем реальную кромку листа капота. Шов и канты уходят
// с крышкой при отрыве, щётки и резинка стекла остаются на кузове.
inline void Bonnet(FRefinedSection& M,const FRefinedSection& Paint)
{
    for (int S:{-1,1})
    {
        std::vector<V3> Edge;
        for (const auto& V:Paint.Vertices)
        {
            const auto P=Point(V);
            if (P.X<81. || P.Z<78. || P.Y*S<66. || P.Y*S>70.) continue;
            if (std::abs(14.*V.UV[0]-(S>0 ? 1. : 13.))<.001) Edge.push_back(P);
        }
        std::sort(Edge.begin(),Edge.end(),[](V3 A,V3 B){return A.X<B.X;});
        Edge.erase(std::unique(Edge.begin(),Edge.end(),[](V3 A,V3 B)
            {return std::abs(A.X-B.X)<.01;}),Edge.end());
        if (Edge.size()<2) continue;
        const int N=int(Edge.size())-1;
        Grid(M,N,4,[&](double U,double V)
        {
            auto Q=Edge[std::size_t(std::lround(U*N))];
            Q.Y+=S*(V-.5)*.46;
            Q.Z+=.115-.21*std::pow(2.*V-1.,2);
            return Metal(Q,Black);
        },S<0);
    }
}

inline void Cabin(FRefinedSection& M)
{
    constexpr Finish Wood{0x50200b,.35f,.04f},Walnut{0x331508,.38f,.03f},
        Ivory{0xe1d9b7,.45f,.06f},Needle{0xe23e0b,.35f,.03f};
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (X< -1. && X> -96. && Z>43. && Z<135. && std::abs(Y)<64.)
        {
            if ((Match(V,.90,0.) || Match(V,.92,0.)) && V.Color[0]==19)
                Vintage::FinishVertex(V,{0x5e341d,.68f,.02f});
            else if (Match(V,.95,0.) && V.Color[0]==33)
                Vintage::FinishVertex(V,{0x925832,.79f,.01f});
        }
        if (X>78. && X<87. && Z>=96. && Z<103. && Match(V,.40,.30))
            Vintage::FinishVertex(V,Nickel);
    }
    auto Dash=[](double Y,double Z,double D,Finish F)
        {return Metal({50.55-D+.075*(Z-88.),Y,Z},F);};
    // Шпон на пассажирской панели и узкая полированная ручка ящика.
    Case(M,Dash,36.,85.,21.9,5.23,.69,-2.07,-.58,Black,Walnut,-1);
    Grid(M,28,24,[&](double U,double V)
    {
        const double Grain=std::sin(56.*V+.82*std::cos(5.*U)+.62*std::sin(V*31.+U));
        return Dash(15.+U*42.,80.31+V*9.38,-.54,Grain>.2 ? Wood : Walnut);
    },true);
    Case(M,Dash,36.,88.7,5.04,.52,.43,-.59,.23,Nickel,Chrome,-1);
    // Два больших циферблата, три малых и часы по центру торпедо.
    struct Gauge {double Y,Z,R,Angle;};
    constexpr Gauge Dials[]={{-41.8,89.55,4.67,.42},{-30.7,89.55,4.67,1.04},
        {-51.,90.1,2.55,2.3},{-21.7,90.1,2.55,1.78},{-21.7,83.95,2.45,1.05},{0.,88.,3.01,1.2}};
    for (const auto& G:Dials)
    {
        const double R=G.R;
        Case(M,Dash,G.Y,G.Z,R,R,R-.04,-2.4,2.14,Blade,Chrome,-1);
        Case(M,Dash,G.Y,G.Z,R-.34,R-.34,R-.38,2.12,2.27,Smoked,Black,-1);
        const int Count=R>4. ? 40 : 12;
        const auto Hand=[&](double A,double R1,double R2,double Width,double H,Finish F)
        {
            Grid(M,1,1,[&](double U,double V)
            {
                const double T=std::lerp(R1,R2,U),W=(V-.5)*Width;
                return Dash(G.Y+T*std::cos(A)-W*std::sin(A),
                    G.Z+T*std::sin(A)+W*std::cos(A),H,F);
            },true);
        };
        for (int J=0;J<=Count;++J)
        {
            const double A=std::numbers::pi*(1.24-1.48*J/Count);
            Hand(A,R-(J%4 ? .87 : 1.34),R-.48,J%4 ? .07 : .15,2.31,
                J>Count-4 && G.Y== -30.7 ? Needle : Ivory);
        }
        Hand(G.Angle,-.46,R-.71,.18,2.39,Needle);
        Case(M,Dash,G.Y,G.Z,.46,.46,.42,2.23,2.51,Black,Aluminium,-1);
    }
}

inline V3 DeckFold(V3 P)
{
    using Coachwork::Step;
    const double X=P.X,A=std::abs(P.Y),Z=P.Z;
    // Кромку крышки и проём сужаем одинаково книзу. При подъёме
    // нижний угол проходит внутри верхнего края крыла, а в закрытом
    // положении обе стороны шва сохраняют общие координаты.
    if (X< -176. && A>58. && Z<95. && Z>59.)
    {
        const double H=95.-Z;
        const double Inset=.22*H*H/(H+1.5)*Step(58.,68.,A)*Step(59.,81.,Z)*Step(-176.,-194.,X);
        P.Y-=std::copysign(Inset,P.Y);
    }
    return P;
}

inline V3 Shape(V3 P)
{
    // Колёсная база 2420 мм. Укорачиваем свесы за границами арок,
    // оставляя неизменными сечения оптики, площадки и боковые швы.
    P.X-=8.10*Coachwork::Step(165.,198.,P.X);
    P.X+=7.70*Coachwork::Step(154.,191.,-P.X);
    return P;
}

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    const bool Whole=Panel<0;
    const auto Get=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    if (!Get(1) || ((Whole || Panel==5 || Panel==6) && (!Get(3) || !Get(5))) ||
        ((Whole || Panel==0) && (!Get(2) || !Get(4) || !Get(5) || !Get(18)))) return false;
    // Арматура дверей и хромированные клавиши семейства 2103/2106.
    if (!FactoryDetails::Build(1,Panel,Parts,Storage)) return false;
    // Обе линзы ПТФ на панели 2 делят один источник эмиссии. На
    // цельной машине сначала снимаем старые отражатели вместе с фарами.
    if (Whole) Remove(*Get(3),[](const FVertex& V){return V.Position[0]>190.;});
    if (Panel==2 && !Get(3))
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(3));
    }
    auto& M=*Get(1);
    if (auto* Paint=Get(17))
    {
        Corners(*Paint);
        for (auto& V:Paint->Vertices)
            if (V.Position[2]<41. && std::abs(V.Position[0])>151. &&
                !Vintage::Transform(V,Apron)) return false;
        for (int S:{-1,1}) Flank(Panel,*Paint,M,S);
    }
    if (Whole || Panel==0 || Panel==14)
    {
        // Сужаем только отбортовки исходного металла. Корпус, отражатель
        // и линза каждого фонаря ниже собираются на общей оси.
        for (auto* Sheet:{Get(17),&M}) if (Sheet)
            for (auto& V:Sheet->Vertices)
                if (V.Position[0]< -176. && std::abs(V.Position[1])>58. &&
                    V.Position[2]>59. && V.Position[2]<95. && !Vintage::Transform(V,DeckFold)) return false;
    }
    if (Whole || Panel==14)
    {
        // Резина по бокам подвижной крышки шире выштамповки. Убираем
        // оба участка внутрь паза, в том числе у закругления задней кромки.
        for (auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (X< -129. && Z>78. && std::abs(Y)>58. && V.Color[0]==2 &&
                (Match(V,.60,0.) || Match(V,.63,0.)))
                V.Position[1]-=std::copysign(.77f,V.Position[1]);
        }
    }
    if ((Whole || Panel==1) && Get(17)) Bonnet(M,*Get(17));
    // На укороченной крышке край планки проходит между крыльями.
    if (Whole || Panel==0 || Panel==14) Moulding(M,Panel,67.);
    if (Whole || !Panel)
    {
        for (auto& V:Get(18)->Vertices)
            if (V.Position[0]>0.f) V.Position[2]+=10.f;
        for (auto& V:M.Vertices)
            if (V.Position[2]<21. && std::abs(V.Position[0])>151. && Match(V,1.,0.) &&
                !Vintage::Transform(V,Apron)) return false;
    }
    if (Whole && !Remove(M,Vintage::Front)) return false;
    if (Whole || Panel==2 || Panel==3)
    {
        if (!Remove(M,OldBar)) return false;
        if (Whole || Panel==2) Bumper(M,1,*Get(3));
        if (Whole || Panel==3) Bumper(M,-1,M);
    }
    if (Whole || (Panel>=5 && Panel<=7))
    {
        if (Whole)
        {
            Remove(*Get(5),[](const FVertex& V){return V.Position[0]>190.;});
        }
        else for (auto& Mesh:Storage) Mesh={};
        Optics O{1,{1,M},Get(3),Get(5)};
        if (Whole || Panel==5) Block(O,-1);
        if (Whole || Panel==6) Block(O,1);
        if (Whole || Panel==7) Grille(O);
        if (!O.B.Valid) return false;
    }
    if (Whole || Panel==0)
    {
        if (!Remove(M,OldTail)) return false;
        auto& Lens=*Get(5);
        auto& Stop=*Get(4);
        Stop={};
        Remove(Lens,[](const FVertex& V){return V.Position[0]<-180.;});
        for (int S:{-1,1}) Tail(M,Stop,Lens,S);
        if (!Intakes(M)) return false;
        Carrier(M,1);
        Cabin(M);
    }
    if (Whole || Panel==14) { Carrier(M,-1); Insignia(M); }
    for (std::size_t I=0;I<Storage.size();++I)
    {
        auto& Mesh=Storage[I];
        const auto Material=Parts[I].Material;
        if (Mesh.Indices.empty()) return false;
        for (auto& V:Mesh.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (Material==1 && std::abs(Y)>73. && Match(V,.27,.9) && Z>71. && Z<75.)
            {
                // Узкая линия полированного пояса следует по каждой двери отдельно.
                Vintage::FinishVertex(V,V.Normal[2]>.12 ? Glint : Chrome);
            }
            if (Material==17 && std::abs(Y)>73. && Z>36. && Z<62. &&
                !Vintage::Transform(V,[](V3 P)
                {
                    const double T=Coachwork::Ridge(P.Z-49.3,5.35);
                    P.Y+=std::copysign(.54*T*Coachwork::Step(73.,79.,std::abs(P.Y)),P.Y);
                    return P;
                })) return false;
            if ((X>165. || X< -154.) && !Vintage::Transform(V,Shape)) return false;
        }
        if (Material==1 && Panel<=0)
        {
            // В полюсах подголовников есть исходные треугольники
            // с совпавшими вершинами. Исключаем их из сетки деформации.
            std::size_t Write=0;
            for (std::size_t K=0;K<Mesh.Indices.size();K+=3)
            {
                const auto A=Mesh.Indices[K],B=Mesh.Indices[K+1],C=Mesh.Indices[K+2];
                const auto Origin=Point(Mesh.Vertices[A]);
                const auto N=(Point(Mesh.Vertices[B])-Origin).Cross(Point(Mesh.Vertices[C])-Origin);
                if (N.Dot(N)<=1.e-16) continue;
                Mesh.Indices[Write++]=A; Mesh.Indices[Write++]=B; Mesh.Indices[Write++]=C;
            }
            Mesh.Indices.resize(Write);
        }
        Parts[I]=Mesh.View(Material);
    }
    return true;
}
}
