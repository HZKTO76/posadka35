// №89. Шкипер в промокшем бушлате. Отдельные голова, рука со свежей
// перевязкой, вытянутая рука и нижняя часть тела для подъёма на настил.
#pragma once
#include "PosadkaLandingProps.h"
#include "PosadkaWharfCraft.h"
#include "PosadkaRoccoDog.h"

namespace PosadkaLanding::Harbour
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;
using PosadkaWharf::Decor::Form;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaContract::Set::Detail::Type;
constexpr Finish Coat{0x061723,.53f,.022f},Hem{0x122634,.43f,.028f},
    Canvas{0x091319,.81f,0.f},TapeWhite{0xc7c7b6,.54f,.08f},
    Bandage{0x88785b,.81f,0.f},Oilskin{0xbb4910,.52f,.02f},
    Beard{0x170e0a,.91f,.005f},Grey{0x31221a,.89f,0.f},
    Skin{0x8e432c,.49f,0.f},Sallow{0x66321e,.52f,0.f},LipRed{0x612a22,.4f,0.f};
namespace Fur=PosadkaRocco::Dog::Coat;

inline Mesh CaptainHead()
{
    Mesh M;
    Form(M,{0.,0.,-2.},6.4,6.2,9.3,Sallow,1.41);
    // Широкие скулы, выступ нижней челюсти и впадины глазниц.
    const std::initializer_list<Fur::Station> Face={
        {4.,3.4,2.4,3.3,90.},{3.7,4.1,4.9,5.91,90.},{2.41,6.2,6.72,7.32,90.},
        {1.1,10.,7.23,8.38,90.},{.36,14.,7.98,9.33,90.},{.14,17.56,7.68,9.65,90.},
        {0.,21.,7.47,9.31,90.},{-.2,24.12,6.44,8.83,90.},{-.6,26.87,3.1,3.8,90.}};
    Fur::Skin(M,64,54,[&](double T,double C,double S)
    {
        auto P=Fur::Contour(Fur::Sample(Face,T),0.,C,S);
        const double D=std::abs(P.Y);
        const double Socket=std::exp(-Fur::Sq((D-3.24)/1.9)-Fur::Sq((P.Z-15.13)/1.14));
        const double Cheek=std::exp(-Fur::Sq((D-4.44)/2.)-Fur::Sq((P.Z-12.73)/2.11));
        P.X+=std::max(-S,0.)*(.76*Cheek-1.15*Socket);
        return P;
    },[](Point P)
    {
        const double Y=std::abs(P.Y),H=P.Z-.69*Y;
        return Fur::Mix(Shade(Skin,.92+.06*std::cos(P.Y*2.4)),Beard,Fur::Blend(9.,6.,H)*.96);
    });
    for (double S:{-1.,1.})
    {
        Form(M,{-.36,7.92*S,12.71},1.8,1.29,3.03,Skin,.55,.03);
        Form(M,{1.02,8.17*S,12.97},.71,.73,1.72,Sallow,.16);
        Form(M,{7.91,3.45*S,15.05},1.08,1.71,.71,Fur::Tone(TapeWhite,.52));
        Form(M,{8.84,3.26*S,15.01},.24,.61,.62,{0x24170c,.2f,.001f});
        Form(M,{9.044,3.21*S,15.05},.108,.3,.32,Glass);
        Form(M,{9.14,3.1*S,15.17},.048,.084,.073,TapeWhite,0.,0.,0.,12);
        Form(M,{8.24,3.38*S,15.86},1.02,1.94,.64,Skin,-.16);
        Form(M,{8.12,3.36*S,14.24},1.03,1.87,.54,Sallow);
        Tube(M,Beard,.18,9,1.13,{{8.77,1.61*S,15.44},{9.15,3.4*S,15.51},{8.36,5.15*S,15.11}});
        Tube(M,Beard,.41,10,1.44,{{9.82,1.08*S,16.61},{9.44,2.48*S,16.99},
                                  {8.84,4.14*S,17.41},{7.01,6.36*S,16.97}});
        Form(M,{10.1,1.25*S,11.99},1.45,.95,.74,Skin,.46);
        Form(M,{11.31,1.16*S,11.67},.29,.43,.22,Beard);
        Form(M,{10.,1.51*S,10.15},.79,1.92,.97,Beard,.22,-.83*S,.021);
        Form(M,{8.92,4.09*S,7.51},.79,1.86,3.13,Fur::Tone(Grey,.73),-.64,.56*S,.036);
        Tube(M,Sallow,.15,8,.71,{{9.71,2.29*S,11.6},{9.46,3.57*S,10.24},{9.19,3.96*S,8.67}});
    }
    Form(M,{9.8,0.,13.92},1.26,1.02,3.52,Skin,-.91);
    Form(M,{11.16,0.,12.36},1.46,1.59,1.38,Skin,-.32);
    Form(M,{9.7,0.,8.85},.68,2.49,.92,Fur::Tone(LipRed,.22));
    Form(M,{9.84,0.,8.18},.72,2.39,.54,LipRed);
    Form(M,{8.24,0.,5.21},2.35,5.42,2.86,Grey,.81,0.,.042,37);
    // Шапка с двойным отворотом и вязаными рёбрами.
    Form(M,{-.54,0.,22.35},10.84,9.4,8.57,Canvas,-1.71,0.,.016,46);
    Drapery(M,116,22,[](double U,double V)
    {
        const double A=-2.*Pi*U;
        const double R=.112*std::sin(54.*A)+.32*std::sin(Pi*V);
        return Point{-.36+(10.9+R)*std::cos(A),(9.42+R)*std::sin(A),18.31+5.37*V+1.08*std::cos(A)};
    },[](double U,double V){return Shade(Hem,.91+.18*std::sin(U*108.*Pi)-.13*V);});
    Shell(M,{10.7,0.,22.12},Axis::Back,5.24,3.31,.52,.54,Oilskin,5,.23);
    return M;
}

inline Mesh Jacket()
{
    Mesh M;
    Drapery(M,64,57,[](double U,double V)
    {
        const double A=-2.*Pi*U;
        const double T=1.+.052*std::sin(34.*V+3.*std::sin(A*3.))+.031*std::cos(11.*A+V*3.);
        return Point{12.3*T*std::cos(A),(16.87+5.51*V)*T*std::sin(A),-68.+69.*V};
    },[](double U,double V){return Shade(V<.087 ? Canvas:Coat,.92+.08*std::cos(21.*U+45.*V));});
    Form(M,{0.,0.,-1.92},12.56,22.31,8.62,Coat,0.,0.,.021,41);
    Form(M,{0.,0.,2.13},8.44,8.19,6.17,Hem);
    for (double S:{-1.,1.})
    {
        Form(M,{9.,S*10.,-4.71},5.12,5.71,13.24,Oilskin,-1.,-3.24*S,.019,32);
        Form(M,{10.9,S*10.,-4.24},3.52,5.74,2.18,TapeWhite,-.44,-.25*S);
        Form(M,{7.8,S*10.54,-22.},4.27,5.91,7.49,Canvas,.26,.48*S,.02);
        Tube(M,FramePaint,.29,8,0.,{{11.71,S*9.87,-25.},{11.73,S*9.87,-18.}});
    }
    Tube(M,Steel,.44,8,0.,{{12.9,0.,-55.},{12.9,0.,-.93}});
    return M;
}
inline Mesh Sleeve(bool Hurt)
{
    Mesh M;
    const double S=Hurt ? -1.:1.;
    Fur::Loft(M,0.,40,5,{
        {-5.,0.,2.8,2.1},{-1.,0.,7.4,7.9},{6.,0.,7.14,7.52},
        {16.,-.51,6.02,6.47},{23.,-1.72,5.43,5.97},
        {28.,-1.9,5.23,5.37},{34.,-.1,5.05,5.4},
        {41.,2.39,4.21,4.33},{44.,3.19,4.02,4.12}},
        [](Point P)
        {
            return Shade(P.X<37. ? Coat:Canvas,.91+.11*std::sin(2.1*P.X+.46*P.Y));
        });
    if (Hurt)
    {
        for (int K=0;K<7;++K)
            Tube(M,K%2 ? TapeWhite:Bandage,6.86-.082*K,26,0.,
                 {{12.+1.24*K,0.,-.76-.15*K},{13.53+1.24*K,0.,-.79-.15*K}});
        Form(M,{17.,-6.46,-.67},3.43,1.01,2.12,Bandage,-.43,.56,.034);
    }
    Form(M,{44.68,0.,4.7},6.07,4.66,2.83,Skin,.45);
    for (int J=0;J<4;++J)
    {
        const double Y=(J-1.5)*2.03,X=48.61+std::cos(J-1.42);
        Tube(M,Skin,.99,11,2.46,{{46.4,Y,5.31},{X+1.8,Y,5.57},{X+3.,Y,3.33},{X+2.89,Y,1.72}});
        Form(M,{X+2.92,Y,1.78},1.03,1.01,1.42,Skin,0.,0.,0.,14);
    }
    Tube(M,Sallow,1.36,12,2.85,{{42.83,2.39*S,3.51},{45.,5.16*S,2.91},{48.12,5.67*S,1.29}});
    return M;
}
inline Mesh Trousers()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        Form(M,{0.,S*8.,-21.},9.67,8.57,29.2,Canvas,.34,.52*S,.027,28);
        Form(M,{2.,S*9.,-59.},7.93,6.82,27.51,Canvas,-2.41,1.94*S,.029,28);
        Form(M,{7.,S*9.,-84.},14.79,6.16,6.8,Ebony);
    }
    return M;
}
}
