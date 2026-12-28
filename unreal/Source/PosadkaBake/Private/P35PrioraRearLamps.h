// Фонарь 2170 образца 2007 г. Два красных яруса, между ними
// вытянутый прозрачный блок с раздельными секциями в хромированной маске.
#pragma once
#include "P35PrioraBoot.h"

namespace PosadkaBake::PrioraTail
{
using namespace PrioraBoot;
constexpr Finish Seal{0x040405,.59f,.06f},Wine{0x4a0203,.185f,.13f},
    Ruby{0xbe0304,.15f,.07f},Lens{0xd7dce1,.045f,.12f},
    Amber{0xf85c04,.15f,.31f},Silver{0xacb6be,.17f,.74f};

struct Lamp
{
    int S;
    FRefinedSection& Trim;
    FRefinedSection& Light;
    FRefinedSection& Glass;

    static double Height(double V) {return 1.-std::pow(1.-V,1.55);}
    V3 At(double U,double V,double D,double Margin=0.) const
    {
        const double T=(Margin+(Upper-Lower-2.*Margin)*V)/(Upper-Lower);
        const double H=std::lerp(Lower,Upper,T);
        const double W=Width(T);
        const double R=Margin+(W-2.*Margin)*U;
        const double A=Joint(H)+Gap+R;
        auto P=Face(S*A,H,Depth(H));
        const double Turn=Step(60.,86.,A);
        const double Curve=Step(.0,.25,U)*(1.-Step(.69,1.,U));
        const double Out=D+.25+.65*Curve*std::sin(std::numbers::pi*V);
        P.X-=(1.-.69*Turn)*Out;
        P.Y+=S*Turn*Out;
        return P;
    }

    FVertex Piece(double U,double V,double D,double Margin,Finish F,double Gain=1.) const
    {
        auto P=Metal(At(U,V,D,Margin),F);
        for (int I=0;I<3;++I) P.Color[I]=std::uint8_t(std::clamp(Gain*P.Color[I]+.5,0.,255.));
        return P;
    }

    void Surround() const
    {
        struct Lip {double W,D;Finish F;};
        constexpr Lip Sections[]={{0.,-2.3,Seal},{0.,-.13,Seal},{.09,.03,Band},{.22,.1,Band},
            {.38,.11,Wine},{.5,.03,Wine},{.56,-.17,Wine},{.64,-.69,Seal}};
        for (int K=0;K<4;++K)
        {
            Grid(Trim,K%2 ? 40 : 38,7,[&](double U,double V)
            {
                const auto R=Sections[std::lround(V*7.)];
                const double X[]={U,1.,1.-U,0.},Z[]={0.,U,1.,1.-U};
                return Piece(X[K],Height(Z[K]),R.D,R.W,R.F);
            },S>0);
        }
        Grid(Trim,38,40,[&](double U,double V){return Piece(U,Height(V),-.75,.51,Wine);},S>0);
        Grid(Glass,38,40,[&](double U,double V)
        {
            auto P=Piece(U,Height(V),.055,.46,Lens);
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },S>0);
    }

    void Stop(bool High) const
    {
        constexpr int W=50,N=18;
        Grid(Light,W,N,[&](double U,double V)
        {
            const double T=High ? std::lerp(.673,.997,Height(V)) : std::lerp(.003,.292,V);
            const double A=2.*V-1.,B=(U-.335)*(High ? 3.35 : 3.05);
            const double R=A*A+B*B;
            const double Bowl=std::max(0.,1.-R),Well=std::exp(-22.*R);
            const double Ring=std::exp(-42.*(R-.61)*(R-.61));
            const double EdgeWeight=Step(0.,.08,std::min({U,V,1.-U,1.-V}));
            const int I=int(std::lround(W*U)),J=int(std::lround(N*V));
            const double Rib=.064*(J%2)+.046*(I%2);
            const double G=(.91+.27*Bowl+.44*Ring-.62*Well+.29*((I/3+J/2)%2)-3.35*Rib)*(.52+.48*EdgeWeight);
            auto P=Piece(U,T,-.156-.28*Bowl-.056*Well-Rib+.04*Ring,.64,Ruby,G);
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },S>0);
    }

    void Middle() const
    {
        constexpr int W=68,H=28;
        constexpr auto Range=[](double V)
        {
            const double Q=2.*V-1.;
            const double C=std::sqrt(std::max(0.,1.-Q*Q));
            return std::pair{.226-.196*C,.811+.08*C-.013*Q};
        };
        for (int K=0;K<2;++K)
            Grid(Trim,K ? 9 : 12,H,[&](double U,double V)
            {
                const auto [A,B]=Range(V);
                const double X=K ? std::lerp(B,1.,U) : U*A;
                const double R=.044*(std::lround(V*H)%2)+.018*(std::lround(U*12)%2);
                return Piece(X,std::lerp(.292,.673,V),-.24-R,.64,Ruby,.75-3.*R);
            },S>0);
        Grid(Trim,W,H,[&](double U,double V)
        {
            const auto [A,B]=Range(V);
            const double X=std::lerp(A,B,U),T=std::lerp(.292,.673,V);
            const double Q=2.*V-1.;
            const double R1=std::hypot(5.32*(X-.23),1.16*Q);
            const double R2=std::hypot(4.47*(X-.625),1.09*Q);
            const bool Outer=R2<R1;
            const double R=Outer ? R2 : R1;
            const double D=std::min({U,1.-U,V,1.-V});
            const double Mask=Step(.012,.065,D);
            const double Bulb=1.-Step(.27,.38,R);
            const double Rim=std::exp(-164.*(R-.95)*(R-.95));
            const double Bowl=1.-Step(.15,1.,R);
            const int I=int(std::lround(U*W)),J=int(std::lround(V*H));
            const double Rib=.058*(I%2)+.057*(J%2);
            const double Glint=.22*std::cos(22.*R)+.29*std::sin(11.*Q+U*23.)+.4*((I/3+J/2)%2);
            const double Shade=(1.05+Glint-2.6*Rib+.41*Rim-.47*Bowl+.32*Bulb)*(.44+.56*Mask);
            const auto FinishType=D<.001 ? Wine : Bulb>.23 ? (Outer ? Amber : White) :
                std::abs(R-.76)<.057 && !Outer ? Band : R>1. ? Chrome : Silver;
            return Piece(X,T,-.128-.374*Bowl-.07*Rim+.28*Bulb-Rib,.64,FinishType,Shade);
        },S>0);
        for (const double T:{.292,.673})
            Grid(Trim,W,2,[&](double U,double V)
            {
                return Piece(U,T+.013*(V-.5),-.059-.078*std::abs(2.*V-1.),.64,Wine);
            },S>0);
    }
    void Build() const
    {
        Surround();
        Stop(false);
        Stop(true);
        Middle();
    }
};
}
