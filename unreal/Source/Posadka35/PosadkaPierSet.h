// №75. Низкий понтон, клёпаная лодка и спасательный круг в см.
// Створ, остатки старого причала и крыло берём с площадки №74.
#pragma once
#include "PosadkaPierProps.h"
#include "PosadkaBackwaterSet.h"

namespace PosadkaPier::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
constexpr Finish Wet{0x523428,.29f,.03f},Keel{0x263e44,.41f,.41f},
    EnamelBlue{0x215561,.31f,.17f},OrangeBand{0xf53803,.39f,.013f},
    Webbing{0xb81408,.78f,.01f},CordDye{0xe4af47,.71f,.003f};

// Вблизи руки и борта шаг сетки 5–7 см. К противоположному
// берегу укрупняем ячейки, сохраняя сплошное поле без швов.
inline void Inlet(Mesh& M,const Take& V)
{
    const auto Grid=[](double T,double Near,double Far)
    {
        const double D=2.*T-1.,Q=D*D;
        return D*(Near+Far*Q*Q*Q*Q);
    };
    const auto Surface=[&](double U,double W)
    {
        const double X=345.+Grid(W,752.,4890.),Y=Grid(U,386.,2860.);
        const double A=.026*X+.043*Y+.72*std::sin(.053*Y);
        const double B=.021*X-.062*Y+.83*std::sin(.036*X);
        const double D=std::hypot(X-Span(V),1.16*(Y+52.));
        const double Ripple=std::sin(.29*D+.23*std::sin(B))*std::exp(-.009*D);
        const double Fine=.39*std::sin(.143*Y-.119*X+1.13*std::sin(B))+.18*std::cos(.26*Y+.085*X+A);
        const double Edge=std::clamp(1.-std::abs(2.*U-1.)*std::abs(2.*W-1.),0.,1.);
        return Point{X,Y,1.36*std::sin(A)+.65*std::cos(B)+Edge*(Fine+1.41*Ripple)};
    };
    constexpr Finish Channel{0x082538,.152f,.012f};
    Drapery(M,156,228,Surface,[&](double U,double W)
    {
        const auto Q=Surface(U,W);
        return Shade(Channel,.92+.117*Q.Z+.13*std::sin(.22*Q.Y-.07*Q.X));
    });
    Stroke(M,{0.,0.,-26.},39900.,14600.,9.,Channel);
}

inline void Pontoon(Mesh& M)
{
    Noise G{7555};
    for (int J=0;J<28;++J)
    {
        const double X=-37.-17.*J;
        const auto Wood=Shade(Wet,.7+.63*G.Next());
        Shell(M,{X,-71.,10.},Axis::Top,196.,16.8,6.,.74,Wood,3,.51);
        for (double Y:{-154.,11.}) for (double S:{1.,-1.})
        {
            const Point P{X+S*4.,Y,16.};
            Tube(M,Steel,.65,8,0.,{P,Plus(P,{0.,0.,.3})});
            Stroke(M,Plus(P,{0.,0.,.31}),.96,.11,.052,Panel);
        }
        for (int I=0;I<7;++I)
        {
            const double Y=G.Next()*148.-155.;
            Stroke(M,{X+14.*G.Next()-7.,Y,16.01},.14+.11*G.Next(),3.+22.*G.Next(),.03,
                Shade(Wood,I%2 ? .62:1.42));
        }
    }
    for (double Y:{-157.,15.})
    {
        Tube(M,Keel,14.,18,0.,{{-489.,Y,-5.},{-41.,Y,-5.}});
        for (double X:{-129.,-301.,-454.}) Tube(M,Steel,14.4,18,0.,{{X-3.,Y,-5.},{X,Y,-5.}});
    }
    for (double X:{-63.,-239.,-411.})
    {
        Tube(M,Steel,3.3,14,0.,{{X,-135.,15.},{X,-135.,81.}});
        Tube(M,Amber,3.41,14,0.,{{X,-135.,63.},{X,-135.,72.}});
    }
    Tube(M,Trim,3.3,14,0.,{{-411.,-135.,81.},{-63.,-135.,81.}});
    Tube(M,Trim,3.3,14,0.,{{-411.,-135.,51.},{-63.,-135.,51.}});
    for (double Y:{-108.,-93.})
        Tube(M,Steel,2.,12,0.,{{-61.,Y,16.},{-61.,Y,26.}});
    Tube(M,Steel,2.17,12,0.,{{-61.,-114.,26.},{-61.,-87.,26.}});
    for (int J=0;J<8;++J)
    {
        const double R=12.+1.43*J;
        Drapery(M,49,7,[&](double U,double V)
        {
            const double A=V*Pi*2.,B=-U*Pi*2.,D=R+.69*std::cos(A);
            return Point{-104.+D*std::cos(B),-88.+D*std::sin(B),16.8+.69*std::sin(A)};
        },[&](double U,double){return Shade(CordDye,.83+.17*std::sin(U*49.*Pi));});
    }
}

inline void Dinghy(Mesh& M)
{
    // Bыпуклые борта изгибаются к форштевню. Внешний и внутренний
    // лист раздельные. На привальном брусе — резина и полоса габарита.
    const auto Rail=[](double A,double D,double H)
    {
        const double C=std::cos(A),S=std::sin(A);
        return Point{(138.+D)*C,(67.+D)*(1.-.23*C)*S,H+7.*std::pow(.5+.5*C,8.)};
    };
    for (bool Outside:{true,false})
        Drapery(M,100,12,[&](double U,double V)
        {
            const double A=(Outside ? -1.:1.)*2.*Pi*U;
            return Rail(A,(Outside ? 0.:-1.8)-27.*std::pow(1.-V,2.),-25.+65.*V);
        },[&](double U,double V)
        {
            const auto Paint=Outside ? V<.22 ? Keel:V>.83 ? Cream:EnamelBlue:Foil;
            return Shade(Paint,.93+.05*std::sin(197.*U)+.013*std::cos(90.*V));
        });
    for (int K=0;K<104;++K)
    {
        const double A=K*2.*Pi/104.,B=(K+1)*2.*Pi/104.;
        Tube(M,Rubber,2.18,10,0.,{Rail(A,-.86,40.),Rail(B,-.86,40.)});
        Tube(M,OrangeBand,.76,6,0.,{Rail(A,1.,34.6),Rail(B,1.,34.6)});
        if (!(K%2))
            Tube(M,Nickel,.64,8,0.,{Rail(A,-.4,31.33),Rail(A,.7,31.33)});
    }
    for (double X:{-77.,69.})
    {
        Shell(M,{X,0.,44.},Axis::Top,86.,33.,6.,3.2,Wet,6,.95);
        for (double S:{1.,-1.})
        {
            Tube(M,Steel,1.9,10,3.,{{X-10.,S*26.,8.},{X-10.,S*26.,45.},{X+10.,S*26.,45.},{X+10.,S*26.,8.}});
            for (double Y:{-29.,29.}) Crosshead(M,{X+S*12.,Y,50.});
        }
    }
    for (int J=-8;J<=8;++J)
    {
        const double X=13.*J,R=60.*std::sqrt(1.-X*X/(131.*131.))*(1.-X*.0017);
        Stroke(M,{X,0.,6.},12.91,R*2.,2.,J%3 ? Wet:Grain);
    }
    for (double S:{-1.,1.})
    {
        Tube(M,Trim,1.52,12,3.,{{-13.,S*65.,49.},{-12.,S*65.,41.},{-2.,S*65.,41.},{-1.,S*65.,49.}});
        Tube(M,Steel,1.2,10,0.,{{-7.,S*65.,30.},{-7.,S*65.,42.}});
    }
    Tube(M,Wet,1.84,13,0.,{{-110.,35.,58.},{84.,35.,56.}});
    Shell(M,{64.,35.,54.3},Axis::Top,11.,43.,3.,4.,Wet,6,1.);
    Tube(M,Steel,2.1,10,0.,{{-12.,35.,57.},{-5.,35.,57.}});
}

inline void Lifering(Mesh& M)
{
    // Красная полиэтиленовая оболочка, четыре светоотражающих пояса
    // и проходящий через скобы плавающий леер.
    Drapery(M,128,26,[](double U,double V)
    {
        const double A=V*2.*Pi,B=-U*2.*Pi,R=29.+6.8*std::cos(A);
        return Point{R*std::cos(B),R*std::sin(B),6.68*std::sin(A)};
    },[](double U,double V)
    {
        return std::abs(std::cos(4.*U*Pi))<.29 ? Frost:Shade(OrangeBand,.95+.04*std::cos(44.*Pi*V));
    });
    Drapery(M,124,8,[](double U,double V)
    {
        const double A=V*2.*Pi,B=-U*2.*Pi,R=36.61+1.28*std::cos(4.*B)+.48*std::cos(A);
        return Point{R*std::cos(B),R*std::sin(B),.48*std::sin(A)};
    },[](double U,double V){return Shade(Cream,.9+.1*std::sin(2.*Pi*(U*53.+V)));});
    for (int I=0;I<4;++I)
    {
        const auto A=M.Vertices.size();
        Tube(M,Webbing,.89,9,1.8,{{32.,0.,3.},{37.,0.,2.},{37.,0.,-2.},{32.,0.,-3.}});
        Yaw(M,A,{},45.+90.*I);
    }
}
inline void Tow(Mesh& M)
{
    for (double S:{-1.,1.}) Tube(M,Webbing,1.51,10,5.,{{-13.,1.8*S,1.},{-13.,1.8*S,36.},
        {-8.,1.8*S,43.},{9.,1.8*S,43.},{16.,1.8*S,37.},{16.,1.8*S,-3.}});
    Shell(M,{2.,0.,41.},Axis::Top,8.,19.,4.,2.,Webbing,5,.72);
    Type(M,{2.,0.,45.04},U"БПАН",1.96,Cream);
    Tube(M,Steel,1.59,11,3.,{{-16.,3.,3.},{-17.,-6.,3.},{15.,-6.,3.},{16.,4.,3.}});
}
}

inline Mesh Piece(const Take& V,int I)
{
    using namespace Detail;
    namespace B=PosadkaBackwater::Set::Detail;
    Mesh M;
    switch (I)
    {
    case Landing:Pontoon(M);break;
    case BankSide:B::Shore(M,V.Mechanic);break;
    case Skyline:B::SkyWall(M);break;
    case PlaneWing:B::FoilWing(M);break;
    case OldDock:B::Landing(M,PosadkaBackwater::Pier);break;
    case BoatHull:Dinghy(M);break;
    case Water:Inlet(M,V);break;
    case Buoy:Lifering(M);break;
    case TowLoop:Tow(M);break;
    case Phone:M=PosadkaStory::Handset::Build();break;
    case PosadkaPier::Foam:
    {
        Noise G{575};
        for (int J=0;J<85;++J)
        {
            const double A=2.*Pi*G.Next(),R=32.+10.*G.Next(),D=.25+.72*G.Next();
            M.Part({R*std::cos(A),R*std::sin(A),17.*G.Next()},Axis::Top,0.,0.,3,
                {{-2.*D,.25*D,-65.,Frost},{0.,D,0.,Frost},{1.7*D,.19*D,72.,Ice}});
        }
        break;
    }
    default:if (I>=Cord0 && I<Total) Tube(M,CordDye,I==CordEnd ? .46:.42,8,0.,{{0.,0.,0.},{Section(I),0.,0.}});
    }
    return M;
}
}
