// Продольные дуги ВАЗ-2111 (каталог М413, 2111-5707112 и 2111-5707113).
// У передней опоры длинное скошенное плечо,
// у задней короткое колено. Обе стойки наклонены к оси крыши.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::ElevenRails
{
using Coachwork::FrontTrim::Finish;
inline constexpr Finish Alloy{0x101316,.31f,.57f},Cap{0x0d0f11,.39f,.07f},
    Reveal{0x030405,.48f,.02f},Seal{0x050607,.64f,.01f};

template<class Surface>
inline void Build(FRefinedSection& Trim,Surface Roof)
{
    constexpr int N=24;
    constexpr double Rear=-137.7,Front=-34.,Half=47.2;
    auto Vertex=[](double X,double Y,double Z,Finish F)
    {
        FVertex P{{float(X),float(Y),float(Z)},{},{},{}};
        Vintage::FinishVertex(P,F);
        return P;
    };
    // Скруглённое прямоугольное сечение. У шва снизу выравниваем
    // нормали двух кромок, чтобы блик не рвался при обходе машины.
    auto Tube=[&](int Steps,bool Flip,auto At)
    {
        const auto First=Trim.Vertices.size();
        Vintage::Grid(Trim,N,Steps,[&](double U,double V)
        {
            const double Angle=(2.*U-.5)*std::numbers::pi;
            auto Round=[](double Q)
            {
                return std::abs(Q)<1.e-9 ? 0. : std::copysign(std::pow(std::abs(Q),.68),Q);
            };
            return At(Round(std::cos(Angle)),Round(std::sin(Angle)),V);
        },Flip);
        for (int I=0;I<=Steps;++I)
        {
            auto& A=Trim.Vertices[First+I*(N+1)].Normal;
            auto& B=Trim.Vertices[First+I*(N+1)+N].Normal;
            const auto D=std::hypot(A[0]+B[0],A[1]+B[1],A[2]+B[2]);
            for (int K=0;K<3;++K) A[K]=B[K]=float((A[K]+B[K])/D);
        }
    };
    auto Beam=[&](int S,double X,double C,double H,double R,Finish F)
    {
        const double Q=(2.*X-Front-Rear)/(Front-Rear);
        return Vertex(X,S*(Half+1.68*R*C),144.61-.69*Q*Q+1.39*R*H,F);
    };
    for (int S:{-1,1})
    {
        Tube(32,S<0,[&](double C,double H,double T)
        {
            return Beam(S,std::lerp(Rear,Front,T),C,H,1.,Alloy);
        });
        for (int End:{-1,1})
        {
            const bool Ahead=End>0;
            const double Start=Ahead ? Front : Rear;
            const double Foot=Ahead ? -23.5 : -144.2;
            // Стык экструдированного профиля с пластиковой муфтой.
            struct Joint {double D,R; Finish F;};
            constexpr Joint Lip[]={{0.,1.,Alloy},{.06,.978,Reveal},{.15,.978,Reveal},
                {.22,1.034,Cap},{.35,1.066,Cap},{.89,1.066,Cap}};
            Tube(int(std::size(Lip))-1,S*End<0,[&](double C,double H,double T)
            {
                const auto P=Lip[std::lround(T*(std::size(Lip)-1))];
                return Beam(S,Start+End*P.D,C,H,P.R,P.F);
            });
            // Внутренний и наружный контуры огибают колено с разными
            // радиусами. Нижнее сечение переходит в горизонтальную подошву.
            struct Bend {double In,Out,DropIn,DropOut;};
            constexpr Bend Long[]={{.89,.89,0.,0.},{1.57,2.47,.018,.014},
                {2.2,3.81,.063,.059},{2.83,5.02,.163,.144},{3.65,6.44,.32,.275},
                {4.83,8.78,.547,.514},{6.26,11.17,.817,.781},{7.14,12.74,.95,.943},
                {7.5,13.5,1.,1.}};
            constexpr Bend Short[]={{.89,.89,0.,0.},{1.68,2.83,.014,.008},
                {2.22,4.4,.048,.045},{2.63,5.67,.123,.128},{2.98,6.62,.264,.259},
                {3.25,7.48,.526,.505},{3.54,8.24,.792,.775},{3.69,8.89,.93,.928},
                {3.87,9.13,1.,1.}};
            static_assert(std::size(Long)==std::size(Short));
            Tube(int(std::size(Long))-1,S*End<0,[&](double C,double H,double T)
            {
                const auto P=(Ahead ? Long : Short)[std::lround(T*(std::size(Long)-1))];
                const double F=.5+.5*H,D=std::lerp(P.DropIn,P.DropOut,F);
                const double X=Start+End*std::lerp(P.In,P.Out,F);
                const double Y=S*(Half+3.2*D+C*std::lerp(1.68*1.066,2.08,D));
                const double Top=Beam(S,Start+End*.89,C,H,1.066,Cap).Position[2];
                return Vertex(X,Y,std::lerp(Top,Roof(X,Y)+.42,D),Cap);
            });
            // Каждая точка резиновой прокладки повторяет поверхность
            // крыши. Край утоплен в эмаль на 1,2 мм.
            struct Base {double Flare,Z; Finish F;};
            constexpr Base Pad[]={{0.,.42,Cap},{.13,.36,Cap},{.16,.31,Reveal},
                {.42,.29,Seal},{.53,.22,Seal},{.58,.1,Seal},{.58,-.12,Seal}};
            Tube(int(std::size(Pad))-1,S*End<0,[&](double C,double H,double T)
            {
                const auto P=Pad[std::lround(T*(std::size(Pad)-1))];
                const double X=Foot+End*((Ahead ? 3. : 2.63)+P.Flare)*H;
                const double Y=S*(50.4+(2.08+.78*P.Flare)*C);
                return Vertex(X,Y,Roof(X,Y)+P.Z,P.F);
            });
        }
    }
}
}
