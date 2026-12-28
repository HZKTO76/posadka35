// Пятидверный Tico SX, 1998. Координаты штамповок в см UE.
#pragma once
#include "P35MatizCabin.h"
#include "P35Vintage.h"
#include "P35MatizMotor.h"
#include "../../Posadka35/PosadkaTicoProfile.h"

namespace PosadkaBake::Tico
{
using namespace Niva;
using PosadkaTicoProfile::FH;
using PosadkaTicoProfile::RH;
using PosadkaTicoProfile::AZ;
using PosadkaTicoProfile::Opening;
using PosadkaTicoProfile::APost;
using PosadkaTicoProfile::BPost;
using PosadkaTicoProfile::Last;
using PosadkaTicoProfile::Tip;
using PosadkaTicoProfile::Waist;
using PosadkaTicoProfile::Rail;
using PosadkaTicoProfile::HatchX;
using PosadkaTicoProfile::HeaderX;
inline constexpr Surface Resin{1,0x181a1c,.53f,.19f},Graphite{1,0x0c0d10,.59f,.13f},
    Apricot{1,0xb73801,.23f,.22f},Ruby{1,0x770102,.18f,.25f};

inline double Post(double Z) {return -101.5-13.1*Smooth(56.,78.,Z);}
using PosadkaTicoProfile::Half;
using PosadkaTicoProfile::Lid;
using PosadkaTicoProfile::RoofZ;
using PosadkaTicoProfile::EndX;
using PosadkaTicoProfile::Shoulder;
inline Vec SealLine(bool Back,double Q,double Z,double D=0.)
{
    const double K=Back ? Last : Tip;
    return {PosadkaTicoProfile::End(Back,Q,Z)+(Back ? -D : D),Q*Half(K,Z),Z};
}
inline double Eave(bool Back,double V)
{
    return Back ? std::lerp(Last,HatchX,V)-2.65*std::sin(Pi*V) :
                  std::lerp(APost,HeaderX,V)+1.48*std::sin(Pi*V);
}
inline double RearPost(double T) {return Post(Waist)+12.2*T;}
inline double PaneWidth(double X,double T)
{
    // На участке заворота задней стойки ширина меняется в системе
    // координат стойки. Сечение не переламывается на X = −154 см.
    const double Run=X-Eave(true,T);
    return std::lerp(66.4,56.75,T)+.76*std::sin(T*Pi)-
        2.35*(1.-T)*Smooth(10.75,0.,Run);
}
inline Vec Screen(bool Back,double Q,double T,double D=0.)
{
    const double X=Eave(Back,T),Crown=1.-Q*Q;
    const double Offset=Back ? 1.72*(1.-T)-1.35*std::sin(Pi*T) :
                                4.45*(1.-T)+2.27*std::sin(Pi*T);
    return {X+Crown*Offset+(Back ? Shoulder(Q)*(1.-T)-D : D),Q*PaneWidth(X,T),
            std::lerp(Waist,136.-4.*Q*Q,T)+D*(Back ? .38 : .65)};
}
inline double GateWidth(double T)
{
    return std::lerp(54.92,52.7,T)+.48*std::sin(Pi*T);
}

struct Body : Car
{
    explicit Body(int K) : Car{false,K} {}
    static Vec FlankPoint(int S,double X,double Z,double D=0.)
    {
        const double Turn=2.15*Smooth(79.,Waist,Z)*Smooth(Last+6.,Last,X);
        return {X+Turn,S*(Half(X,Z)+D),Z};
    }
    static double Bound(int K,double U,double Z)
    {
        if (K==0) return std::lerp(APost+.18,Tip,U);
        if (K==1) return std::lerp(BPost+.18,APost-.18,U);
        if (K==2) return std::lerp(Post(Z)+.18,BPost-.18,U);
        return std::lerp(Last,Post(Z)-.18,U);
    }

    void Skin(int S,int K)
    {
        const auto N=Right*S;
        const auto Patch=[&](int W,double L,double R,bool Wheel=false)
        {
            const auto At=[&](double U,double T)
            {
                // У границы арки сохраняем круглое отверстие. Выше неё
                // постепенно выравниваем сетку по X, иначе первая узкая
                // ячейка заворачивается на продольном ребре крыла.
                const double X=Wheel ? L+Opening*std::lerp(-std::cos(Pi*U),2.*U-1.,Smooth(0.,.81,T)) : std::lerp(L,R,U);
                const double Curve=Wheel ? AZ+Opening*std::sin(Pi*U) : AZ;
                const double Bot=K==3 && X<RH ? std::max(Curve,54.4) :
                    K==0 && X>FH ? std::max(Curve,55.66) : Curve;
                const double TopZ=K ? Waist : Lid((X-APost)/(Tip-APost));
                const double Z=K!=3 ? std::lerp(Bot,TopZ,T) :
                    T<.5 ? std::lerp(Bot,56.,2.*T) : std::lerp(56.,TopZ,2.*T-1.);
                double Along=X;
                if (K==2) Along=Bound(K,U,Z);
                if (K==3) Along+=(Post(Z)+101.5)*Smooth(RH,-101.68,X);
                return FlankPoint(S,Along,Z);
            };
            Grid(Paint,W,38,N,At);
            if (K==0)
                Grid(Paint,W,8,Up,[&](double U,double V)
                {
                    const auto P=At(U,1.);
                    const double T=(P.X-APost)/(Tip-APost);
                    const auto Edge=HoodPoint(T,S);
                    return P*(1.-V)+Edge*V+Up*(.47*std::sin(Pi*V));
                });
        };
        if (K==1 || K==2)
        {
            Patch(32,Bound(K,0.,AZ),Bound(K,1.,AZ));
            for (int J:{0,1}) Grid(Resin,2,38,Forward*(2.*J-1.),[&](double U,double V)
            {
                const double Z=std::lerp(AZ,Waist,V);
                return FlankPoint(S,Bound(K,J,Z),Z,-4.1*U);
            });
        }
        else
        {
            const double Hub=K ? RH : FH;
            Patch(4,Bound(K,0.,AZ),Hub-Opening);
            Patch(36,Hub,Hub,true);
            Patch(K ? 4 : 14,Hub+Opening,Bound(K,1.,AZ));
            const auto Arc=[&](double U,double R,double D)
            {
                const double X=Hub-R*std::cos(Pi*U);
                return FlankPoint(S,X,AZ+R*std::sin(Pi*U),D);
            };
            Grid(Paint,24,3,N,[&](double U,double V)
            {
                const double R=Opening+1.58*V;
                const double A=std::asin(((K ? 54.4 : 55.66)-AZ)/R)/Pi;
                return Arc(K ? std::lerp(A,1.,U) : std::lerp(0.,1.-A,U),R,.11+.34*std::sin(Pi*V));
            });
            Grid(Graphite,36,3,Forward,[&](double U,double V){return Arc(U,Opening,.11-1.77*V);});
            Grid(Dark,36,6,Forward,[&](double U,double V){return Arc(U,Opening,-1.66-23.4*V);});
            Grid(Dark,36,8,N,[&](double U,double V)
            {
                const auto P=Arc(U,Opening,-25.06);
                return Vec{P.X,P.Y,std::lerp(P.Z,AZ-3.,V)};
            });
        }
        if (K==1 || K==2)
            Grid(Paint,32,9,N,[&](double U,double V)
                {return FlankPoint(S,Bound(K,U,AZ),std::lerp(18.5,AZ,V),-.55*(1.-V));});
        if (K==0 || K==3)
        {
            const double From=K ? RH+Opening : APost+.18,To=K ? -101.68 : FH-Opening;
            Grid(Paint,4,5,N,[&](double U,double V)
                {return FlankPoint(S,std::lerp(From,To,U),std::lerp(18.5,AZ,V),-.55*(1.-V));});
        }
        // Накладки, дверные личинки и повторители разделены по швам кузова.
        const double L=K==3 ? -101.99 : K ? Bound(K,0.,46.)+.31 : APost+.49;
        const double R=K==0 ? 68.74 : K==3 ? -101.77 : Bound(K,1.,46.)-.31;
        if (R-L>1.)
        {
            Grid(Resin,K ? 28 : 3,8,N,[&](double U,double V)
            {
                const double Lift=.64*std::pow(std::sin(Pi*V),.31)*Smooth(0.,1.2,std::min(U,1.-U)*(R-L));
                return FlankPoint(S,std::lerp(L,R,U),44.8+4.86*V,Lift-.08);
            });
            Grid(Seal,K ? 28 : 3,1,N,[&](double U,double V)
                {return FlankPoint(S,std::lerp(L+.52,R-.52,U),46.1+.42*V,.62);});
        }
        if (K==0)
        {
            Box({75.,S*69.65,62.41},{6.37,1.69,3.43},Seal,.78);
            Box({75.,S*70.38,62.41},{5.77,1.31,2.89},Apricot,.61);
            for (int I=-4;I<=4;++I)
                Rod({75.+.54*I,71.*S,61.47},{75.+.54*I,71.*S,63.37},.081,Amber,6);
        }
        if (K==3 && S<0)
        {
            for (int I=0;I<2;++I)
                Grid(I ? Paint : Seal,36,6,N,[&](double U,double V)
                {
                    const double Flap=I ? .01+7.28*V : 7.26+.36*V;
                    return FlankPoint(S,-139.+Flap*std::cos(U*2.*Pi),73.9+Flap*std::sin(U*2.*Pi),I ? .11 : .09);
                });
        }
        if (K==1 || K==2)
        {
            const auto P=FlankPoint(S,Bound(K,0.,77.)+13.8,76.94,.17);
            Box(P,{13.28,1.87,4.87},Seal,.79);
            Box(P+N*.85+Up*.89,{12.,1.25,1.76},Resin,.56);
            Box(P+N*1.39+Up*.66,{10.48,.32,.36},ZincTrim,.12);
            if (K==1) Socket(P-Forward*8.,N,1.24);
        }
    }
    static constexpr Surface ZincTrim{1,0x55585c,.35f,.72f};
    void Socket(Vec P,Vec N,double R)
    {
        const auto Axis=N.Cross(Up);
        Grid(Steel,16,2,N,[&](double U,double V)
            {return P+(Up*std::sin(U*Pi*2.)+Axis*std::cos(U*Pi*2.))*(R*(.01+.99*V))+N*(.44-.18*V);});
        Box(P+N*.43,{.36,.36,1.32},Black,.09);
    }

    static Vec HoodPoint(double T,double Q)
    {
        const double Y=Q*(54.7-1.88*T),Crown=1.-Q*Q;
        const double Front=EndX(false,Y/Half(Tip,69.4));
        const double Ridge=.29*Smooth(4.,.11,std::abs(std::abs(Y)-43.2))*Smooth(.05,.20,T)*Smooth(1.,.78,T);
        return {std::lerp(APost,Front,T),Y,Lid(T)+Crown*(1.43-.53*T)+Ridge};
    }

    void HoodSkin()
    {
        Grid(Paint,56,38,Up,[&](double U,double V){return HoodPoint(.105+.895*V,(U*2.-1.)*.996);});
        Grid(Graphite,28,17,Up*-1.,[&](double U,double V)
            {return HoodPoint(.105+.895*V,(U*2.-1.)*.996)-Up*1.54;});
        for (int S:{-1,1})
        {
            Grid(Paint,38,3,Right*S,[&](double U,double V)
                {return HoodPoint(.105+.895*U,.996*S)-Up*(1.54*V);});
            Grid(Paint,56,5,Forward*S,[&](double U,double V)
                {return HoodPoint(S>0 ? 1. : .105,(U*2.-1.)*.996)-Up*(1.54*V)+Forward*(.19*S*std::sin(Pi*V));});
            Box(HoodPoint(.268,.54*S)+Up*.18,{1.94,1.43,.81},Seal,.31);
            Rod(HoodPoint(.16,S*.81)-Up*1.51,HoodPoint(.89,S*.55)-Up*1.54,1.23,Graphite,10);
        }
    }
    static Vec SideGlass(int S,int K,double U,double V,double D,double Lift)
    {
        // Кромки двух стёкол и шов двери следуют одной наклонной стойке.
        const bool Outer=D<0.;
        const double I=Outer ? 0. : .65*D;
        const double Round=1.19*std::pow(2.*U-1.,10.);
        const double T=Outer ? V : std::lerp(1.12+I+Round,41.73-I-Round,V)/44.;
        const double L=K==3 ? Eave(true,T) : (K==1 ? BPost : RearPost(T))+.18;
        const double R=K==1 ? Eave(false,T) : (K==3 ? RearPost(T) : BPost)-.18;
        const double Edge=I+1.15*std::pow(2.*V-1.,10.);
        const double X=Outer ? std::lerp(L,R,U) :
            std::lerp(L+(K==3 ? 8.62 : 2.67)+Edge,R-(K==1 ? 5.22 : 2.65)-Edge,U);
        const double Turn=K==3 ? 2.15*(1.-T)*Smooth(L+6.,L,X) : 0.;
        return {X+Turn,S*(PaneWidth(X,T)+.71*Lift),std::lerp(Waist,Rail,T)};
    }
    void SideFrame(int S,int K)
    {
        Window(Right*S,K==3 ? 40 : 64,[&](double U,double V,double D,double Lift)
            {return SideGlass(S,K,U,V,D,Lift);},Black,40);
        if (K!=1) return;
        Grid(Graphite,12,16,Right*S,[&](double U,double V)
        {
            const double T=(1.55+13.7*V)/44.;
            const double X=Eave(false,T)-3.85-(1.-V*.92)*15.2*U;
            return Vec{X,S*(PaneWidth(X,T)+.68),Waist+T*44.};
        });
        Rod({48.,S*64.2,93.55},{42.,S*72.,94.22},1.67,Black,14);
        // Закруглённый колпак с отдельными бортиком и утопленным зеркалом.
        const auto Housing=[&](double U,double X,double R)
        {
            const double A=U*2.*Pi;
            const auto Edge=[](double Q){return std::copysign(std::pow(std::abs(Q),.58),Q);};
            const double Y=Edge(std::cos(A)),Z=Edge(std::sin(A));
            return Vec{41.6+X+.85*Y,S*(73.7+6.98*R*Y),96.55+R*(4.58*Z+.42*Y)};
        };
        Grid(Resin,48,16,Forward,[&](double U,double V)
        {
            const double A=1.56*V;
            return Housing(U,-1.15+5.1*std::sin(A),std::cos(A));
        });
        Grid(Seal,48,6,Forward*-1.,[&](double U,double V)
            {return Housing(U,-1.15-2.23*V,1.-.034*V);});
        Grid(Black,48,5,Forward*-1.,[&](double U,double V)
            {return Housing(U,-3.38-.26*std::sin(Pi*V),.966-.126*V);});
        Grid(Chrome,48,10,Forward*-1.,[&](double U,double V)
            {return Housing(U,-3.38-.16*V,.84-.83*V);});
    }
    static Vec GlassPoint(bool Back,double U,double V,double D,double Lift)
    {
        const double Q=2.*U-1.;
        const double Round=1.55*std::pow(Q,12.);
        const double I=.78*D;
        const double T=D<0. ? V*(Back ? .992 : 1.) :
            std::lerp((Back ? 1.32 : 1.52)+I+Round,41.42-I-Round,V)/44.;
        const double W=PaneWidth(Eave(Back,T),T);
        const double Edge=Back ? GateWidth(T) : W;
        const double Inset=D<0. ? 0. : (Back ? 1.38 : 3.26)+I+1.28*std::pow(V*2.-1.,12.);
        return Tico::Screen(Back,Q*(Edge-Inset)/W,T,Lift);
    }
    void GlassFrame(bool Back)
    {
        const auto N=Back ? Forward*-1.+Up*.46 : Forward+Up*.94;
        Window(N,96,[&](double U,double V,double D,double Lift)
            {return GlassPoint(Back,U,V,D,Lift);},Black,52);
        if (Back)
        {
            constexpr Surface Wire{1,0x38241c,.52f,.42f};
            for (int I=0;I<10;++I)
                Grid(Wire,52,1,N,[&](double U,double V)
                    {return GlassPoint(true,.022+.956*U,.1+.087*I+.0026*V,2.68,-.052);});
            for (int S:{-1,1})
                Grid(Wire,2,20,N,[&](double U,double V)
                    {return GlassPoint(true,.5+S*(.478+.003*U),.09+.81*V,2.68,-.052);});
            Box({-143.4,0.,127.5},{4.52,24.,3.2},Graphite,.78);
            Grid(Red,40,6,N,[&](double U,double V)
                {return GlassPoint(true,.398+.204*U,.859+.055*V,2.68,-.67);});
        }
        for (int J=0;J<(Back ? 1 : 2);++J)
        {
            const auto Blade=[&](double U,double D)
            {
                const double Y=Back ? .098+.613*U : .06+.43*J+.395*U;
                return GlassPoint(Back,Y,Back ? .062+.005*U : .058+.027*U,2.68,D);
            };
            const auto P=Back ? EndPoint(true,0.,83.34,.56) : Tico::Screen(false,-.82+.84*J,.035,1.04);
            Rod(P-N*1.14,P+N*.74,1.23,Graphite,18);
            Rod(P+N*.65,P+N*1.46,.69,ZincTrim,16);
            const auto Knuckle=P+N*1.27;
            Rod(Knuckle,Blade(.5,1.46),.54,Black,12);
            Rod(Knuckle,Knuckle+(Blade(.5,1.46)-Knuckle)*.32,.81,Seal,12);
            for (int I=0;I<18;++I)
            {
                Rod(Blade(I/18.,.39),Blade((I+1)/18.,.39),.34,Seal,8);
                Rod(Blade(I/18.,.53+.93*std::sin(Pi*I/18.)),Blade((I+1)/18.,.53+.93*std::sin(Pi*(I+1)/18.)),.194,Barrel,6);
            }
        }
    }

    void Top()
    {
        Grid(Paint,48,40,Up,[&](double U,double V)
            {return Vec{std::lerp(HatchX,HeaderX,U),56.75*(V*2.-1.),RoofZ(U,V*2.-1.)};});
        for (int S:{-1,1})
        {
            Grid(Paint,48,5,Right*S,[&](double U,double V)
            {
                const double TopZ=RoofZ(U,1.);
                return Vec{std::lerp(HatchX,HeaderX,U),S*(56.75+.56*std::sin(Pi*V)),
                           std::lerp(TopZ,131.83,V)};
            });
            Rod({HatchX,56.98*S,Rail},{HeaderX,56.98*S,Rail},.42,ZincTrim,12);
            // Неподвижные водостоки и узкая канавка под кромкой двери.
            const auto Return=[&](double U,double T,double D)
            {
                const double W=PaneWidth(Eave(true,T),T);
                return Tico::Screen(true,S*std::lerp((GateWidth(T)+.34)/W,1.,U),T,D);
            };
            Grid(Paint,14,52,Forward*-1.,[&](double U,double T){return Return(U,T,0.);});
            Grid(Seal,3,52,Forward*-1.,[&](double U,double T)
            {
                const auto P=Return(0.,.008+.992*T,-.22);
                return P-Right*(S*(1.13*U-.24));
            });
            for (bool Rear:{false,true})
                Grid(Seal,4,16,Right*S,[&](double U,double V)
                    {
                        const double X=Rear ? RearPost(V) : BPost;
                        return Vec{X+2.*U-1.,S*(PaneWidth(X,V)-.29),Waist+44.*V};
                    });
            for (double X:{APost,BPost})
                Rod(FlankPoint(S,X,20.,-1.),FlankPoint(S,X,Waist,-1.),1.26,Barrel,8);
            for (int J=0;J<19;++J)
            {
                const double Z=19.6+3.6*J;
                Rod(FlankPoint(S,Post(Z),Z,-1.4),FlankPoint(S,Post(Z+3.6),Z+3.6,-1.4),1.26,Barrel,8);
            }
        }
        Grid(Graphite,56,9,Up,[&](double U,double V)
        {
            const auto Q=2.*U-1.;
            const auto P=Tico::Screen(false,Q,0.);
            auto EndPoint=HoodPoint(.103,Q);
            EndPoint.Y+=Q*std::pow(Q,10.)*8.55;
            return P*(1.-V)+EndPoint*V-Up*(.3*std::sin(Pi*V));
        });
        for (int J=-24;J<=24;++J)
            Grid(Seal,1,4,Up,[&](double U,double V)
                {return Vec{69.+3.31*V,2.11*J+U*.54,88.47-.56*V};});
    }

    static Vec EndPoint(bool Back,double Y,double Z,double D=0.)
    {
        return SealLine(Back,Y/Half(Back ? Last : Tip,Z),Z,D);
    }
    void EndSkin(bool Back,double L,double R,double Low,double High,double Inset,Surface Mat,int W)
    {
        Grid(Mat,W,10,Forward*(Back ? -1. : 1.),[&](double U,double V)
            {return EndPoint(Back,std::lerp(L,R,U),std::lerp(Low,High,V),Inset);});
    }
    void Optics(int S)
    {
        // Цельная тыльная стенка перекрывает стык между фарой и узким
        // указателем поворота. Обе секции наклоняются вместе с капотом.
        const auto Seat=[&](double Y,double Z,double D)
        {
            // Под отогнутой кромкой капота глубина корпуса плавно
            // уменьшается. Плоскость прозрачного колпака не меняется.
            const double Relief=Smooth(65.1,67.62,Z)*Smooth(55.7,52.8,Y);
            return EndPoint(false,S*Y,Z,D+.824*std::max(0.,.71-D)*Relief);
        };
        Grid(Seal,32,20,Forward,[&](double U,double V)
            {return Seat(32.22+31.18*U,55.66+13.65*V,-1.2);});
        constexpr Surface Prism{1,0xd7dcd9,.22f,.36f},Mirror{1,0xe2e4df,.21f,.73f};
        for (bool Turn:{false,true})
        {
            const double Centre=Turn ? 60. : 44.5;
            const double Width=Turn ? 3.24 : 12.12;
            // На верхней кромке внешние углы огибают вырезы в крыле
            // и в капоте, на вертикальном стыке радиус гораздо меньше.
            const auto At=[&](double Q,double T,double Inset,double D)
            {
                const double W=Width-Inset,H=6.47-Inset;
                const double TopRadius=Turn ? (Q>0. ? 2.23 : .92) : (Q<0. ? 3.08 : .92);
                const double R=std::max(.26,std::lerp(.78,TopRadius,Smooth(-.38,.38,T))-.64*Inset);
                const double A=std::max(0.,1.-W*(1.-std::abs(Q))/R);
                const double B=std::max(0.,1.-H*(1.-std::abs(T))/R);
                const double L=W*Q-std::copysign(R*A*(1.-std::sqrt(1.-.5*B*B)),Q);
                const double Z=H*T-std::copysign(R*B*(1.-std::sqrt(1.-.5*A*A)),T);
                return Seat(Centre+L,62.52+Z,D);
            };
            const auto Ease=[](double U){return U*(1.39-.39*U*U);};
            const int W=Turn ? 16 : 28;
            // Уплотнитель, завальцовка и кромка колпака. Профиль
            // замкнут на каждом углу, точки последнего ряда совпадают
            // с краем стекла, шаг вдоль прямых больше, чем на дугах.
            for (int Side:{-1,1}) for (bool Lateral:{false,true})
            {
                const auto SideAt=[&](double U,double I,double D)
                {
                    const double T=Ease(2.*U-1.);
                    return At(Lateral ? Side : T,Lateral ? T : Side,I,D);
                };
                const auto Rim=[&](Surface Mat,double A,double B,double X,double Y,double Bulge)
                {
                    const Vec N=(Lateral ? Right*(Side*S) : Up*Side)*(Y>X ? 1. : -1.)+Forward;
                    Grid(Mat,Lateral ? 16 : W,4,N,[&](double U,double V)
                        {return SideAt(U,std::lerp(A,B,V),std::lerp(X,Y,V)+Bulge*std::sin(Pi*V));});
                };
                Rim(Seal,0.,.18,-1.22,.78,.21);
                Rim(Steel,.18,.32,.78,1.05,.045);
                Rim(Chrome,.32,.5,1.05,1.14,.018);
                Rim(Mirror,.5,.98,1.14,-.73,-.14);
            }

            // Одна непрерывная UV-сетка для свечения штатной лампы.
            // Грани чаши видны сквозь вертикальные призмы колпака.
            Grid(Turn ? Mirror : Lamp,Turn ? 18 : 48,14,Forward,[&](double U,double V)
            {
                const double Q=2.*U-1.,T=2.*V-1.;
                const double Flute=.074*std::cos((Turn ? 18. : 48.)*Pi*U);
                return At(Q,T,.78,-.54+.65*Q*Q+.39*T*T+Flute);
            });
            if (Turn)
            {
                // Янтарная лампа за прозрачным стеклом, видимая вблизи.
                Grid(Amber,12,12,Forward,[&](double U,double V)
                {
                    const double Q=2.*U-1.,T=2.*V-1.;
                    const double L=Q*std::sqrt(1.-.5*T*T),H=T*std::sqrt(1.-.5*Q*Q);
                    return At(.38*L,.19*H,0.,.59-.71*(L*L+H*H));
                });
            }
            else
            {
                Grid(Chrome,36,6,Forward,[&](double U,double V)
                {
                    const double R=std::lerp(1.,.39,V);
                    return At(.294*R*std::cos(Pi*2.*U),.54*R*std::sin(Pi*2.*U),0.,-.36+.94*V);
                });
                Grid(White,12,10,Forward,[&](double U,double V)
                {
                    const double Q=2.*U-1.,T=2.*V-1.;
                    return At(.12*Q*std::sqrt(1.-.5*T*T),.22*T*std::sqrt(1.-.5*Q*Q),0.,
                              .565+.17*(1.-Q*Q)*(1.-T*T));
                });
            }
            const int Count=Turn ? 9 : 27;
            for (int J=0;J<Count;++J)
                Grid(Prism,3,12,Forward,[&](double U,double V)
                {
                    const double Q=2.*(J+.5+(Turn ? .51 : .32)*(U-.5))/Count-1.,T=2.*V-1.;
                    const double Crown=(Turn ? .26 : .44)*(1.-Q*Q)*(1.-T*T);
                    return At(Q,T,.65,.852+Crown+.074*std::sin(Pi*U));
                });
            Grid(Lens,W,16,Forward,[&](double U,double V)
            {
                const double Q=Ease(2.*U-1.),T=Ease(2.*V-1.);
                return At(Q,T,.5,1.14+(Turn ? .28 : .49)*(1.-Q*Q)*(1.-T*T));
            });
        }
    }

    void Intake()
    {
        EndSkin(false,-32.22,32.22,54.,69.54,-1.2,Dark,24);
        Grid(Paint,32,10,Forward,[&](double U,double V)
            {return EndPoint(false,64.46*U-32.23,61.9+7.47*V,.53+.17*std::sin(Pi*V));});
        for (int I=0;I<2;++I)
            Grid(Resin,32,4,Forward,[&](double U,double V)
            {
                const double Z=56.2+2.3*I+V*1.28;
                return EndPoint(false,63.*U-31.5,Z,.21+.71*std::sin(Pi*V));
            });
        for (int J=-3;J<=3;++J)
            Grid(Barrel,2,5,Forward,[&](double U,double V)
                {return EndPoint(false,J*8.79+.73*U,55.+V*13.,-.75);});
        Grid(ZincTrim,18,2,Forward,[&](double U,double V)
            {return EndPoint(false,63.72*U-31.86,60.77+.67*V,.86);});
        // Овальное основание и две дуги эмблемы.
        Grid(Black,32,4,Forward,[&](double U,double V)
            {
                const double R=.01+.99*V;
                return Vec{161.02,5.05*R*std::cos(2.*Pi*U),63.6+2.21*R*std::sin(2.*Pi*U)};
            });
        for (int S:{-1,1})
            Grid(Chrome,14,3,Forward,[&](double U,double V)
            {
                const double Q=Pi*U;
                return Vec{161.16+.16*std::sin(Pi*V),S*(.26+(4.-.61*V)*std::sin(Q)),63.54+(1.9-.48*V)*std::cos(Q)};
            });
    }

    static Vec BumperPoint(bool Back,double Q,double Z)
    {
        const double W=Back ? 59. : 62.1;
        return {PosadkaTicoProfile::BumperX(Back,Q,Z),Q*W,Z};
    }
    static constexpr double FrontPlateZ=35.25,RearPlateZ=35.56;
    void Insert(bool Back,int S)
    {
        // Вставки расположены на оси номера. Тонкий наружный кант
        // заходит в панель, стекло следует выпуклости бампера.
        const auto N=Forward*(Back ? -1. : 1.);
        const auto At=[&](double U,double V,double D)
        {
            const double A=std::max(0.,(std::abs(U)-.89)/.11);
            const double B=std::max(0.,(std::abs(V)-.76)/.24);
            U-=std::copysign(.11*A*(1.-std::sqrt(1.-.5*B*B)),U);
            V-=std::copysign(.24*B*(1.-std::sqrt(1.-.5*A*A)),V);
            const double Y=Back ? 38.1+7.64*U-1.06*V : 47.31+8.41*U+.84*V;
            const double Z=Back ? RearPlateZ+3.64*V : FrontPlateZ+3.83*V;
            return BumperPoint(Back,S*Y/(Back ? 59. : 62.1),Z)+N*D;
        };
        Grid(Seal,16,10,N,[&](double U,double V)
            {return At(2.*U-1.,2.*V-1.,.22);});
        for (bool Vertical:{false,true}) for (int Edge:{-1,1})
            Grid(Graphite,16,4,N,[&](double U,double V)
            {
                const double R=1.-.098*V,Q=(2.*U-1.)*R;
                return At(Vertical ? R*Edge : Q,Vertical ? Q : R*Edge,-.12+.51*V+.12*std::sin(Pi*V));
            });
        const auto Core=Back ? (S>0 ? White : Ruby) : Apricot;
        const int Count=Back ? 17 : 19;
        for (int J=0;J<Count;++J)
            Grid(Core,3,10,N,[&](double U,double V)
                {return At(.923*(2.*(J+U)/Count-1.),.915*(2.*V-1.),.345+.146*std::sin(Pi*U));});
        // У штатной передней вставки собственный цветной поликарбонат.
        // Прозрачное стекло MI5 используется только на задней панели.
        if (Back)
            Grid(Lens,18,12,N,[&](double U,double V)
                {return At(.923*(2.*U-1.),.915*(2.*V-1.),.56+.076*std::sin(Pi*V));});
        else
            for (int J:{-1,1})
                Grid(Amber,16,2,N,[&](double U,double V)
                    {return At((2.*U-1.)*.89,J*(.738+.062*V),.51+.041*std::sin(Pi*V));});
    }

    void BumperSkin(bool Back)
    {
        const auto N=Forward*(Back ? -1. : 1.);
        const double Height=Back ? 54.4 : 55.66;
        const int Width=Back ? 96 : 72;
        const auto Corn=[&](int S,double U,double Z)
        {
            const auto P=BumperPoint(Back,S,Z);
            const double T=std::max(0.,Z-AZ);
            const double D=std::sqrt(Opening*Opening-T*T);
            const double X=Back ? RH-D : FH+D;
            const auto Tail=FlankPoint(S,X,Z,Back ? .36 : .19);
            const auto Tangent=(P-BumperPoint(Back,S*.999,Z)).Unit();
            const double V=1.-U;
            const double Flare=.82*Smooth(41.,44.,Z)*Smooth(52.,49.8,Z);
            const double Reach=Back ? .76*(Tail.X-P.X) : 9.83;
            return P*(V*V*V)+(P+Tangent*(Back ? 5.89 : 7.08))*(3.*V*V*U)
                +(Tail+N*Reach+Right*(S*Flare))*(3.*U*U*V)+Tail*(U*U*U);
        };
        const auto Face=[&](double Q,double Z)
        {
            if (Back)
                Z+=1.48*Smooth(8.8,3.2,std::abs(Q*59.+28.))*Smooth(24.54,20.7,Z);
            return BumperPoint(Back,Q,Z);
        };
        const auto Band=[&](double L,double H,int Rows,Surface Mat)
        {
            const auto Z=[&](double V)
            {
                if (L<AZ) return std::lerp(L,H,V);
                return AZ+Opening*std::sin(std::lerp(std::asin((L-AZ)/Opening),std::asin((H-AZ)/Opening),V));
            };
            Grid(Mat,Width,Rows,N,[&](double U,double V){return Face(2.*U-1.,Z(V));});
            for (int S:{-1,1})
                Grid(Mat,18,Rows,Right*S,[&](double U,double V){return Corn(S,U,Z(V));});
        };
        Band(20.7,23.35,5,Resin);
        Band(23.35,25.,4,Graphite);
        Band(25.,AZ,3,Resin);
        Band(AZ,29.6,7,Resin);
        Band(29.6,41.47,19,Resin);
        Band(41.47,43.,5,Graphite);
        Band(43.,50.,8,Resin);
        Band(50.,52.1,4,Graphite);
        Band(52.1,Height,10,Resin);
        Grid(Graphite,Width,4,Up,[&](double U,double V)
            {return BumperPoint(Back,U*2.-1.,Height)-N*(V*(Back ? 6. : 9.));});
        const double Return=Back ? 2.27 : 4.18;
        Grid(Graphite,Width,4,Up*-1.,[&](double U,double V)
            {return Face(2.*U-1.,20.7)-N*(V*Return)-Up*(.18*std::sin(Pi*V));});
        for (int S:{-1,1})
        {
            Grid(Graphite,18,4,Up,[&](double U,double V)
            {
                const auto Rim=Corn(S,U,Height);
                if (!Back) return Rim-Right*(V*S*3.4);
                const auto Shelf=Vec{std::lerp(BumperPoint(true,S,Height).X+6.,Rim.X+1.,U),S*(59.+7.95*U),Height};
                return Rim*(1.-V)+Shelf*V;
            });
            // Полка под бампером заворачивает к подкрылку. Кромки арки
            // и пятой двери остаются на штатных координатах.
            Grid(Graphite,18,4,Up*-1.,[&](double U,double V)
            {
                const auto In=N*(Return*(1.-U))+Right*(S*3.81*U);
                return Corn(S,U,20.7)-In*V-Up*(.18*std::sin(Pi*V));
            });
            Grid(Seal,3,8,N*-1.,[&](double U,double V)
                {return Corn(S,1.,std::lerp(20.7,AZ,V))-Right*(3.81*S*U);});
            Insert(Back,S);
        }
        if (Back)
        {
            // Тыльная площадка замыкает штамповку за рамкой номера.
            Box({-164.48,0.,RearPlateZ},{2.82,54.22,12.91},Graphite,.42);
            Number(true,-166.96,RearPlateZ);
            for (int S:{-1,1})
            {
                // Отдельный брызговик примыкает к внутреннему подвороту арки.
                Box({RH-Opening-1.4,60.*S,20.8},{1.37,12.82,13.66},Graphite,.61);
                for (double Offset:{-4.65,4.65})
                    Rod({RH-Opening-2.1,60.*S+Offset,19.2},{RH-Opening-2.28,60.*S+Offset,19.2},.33,ZincTrim,8);
            }
            return;
        }
        // Боковые каналы уходят за номер. Сами ламели следуют изгибу
        // кожуха, на торцах входят под рамку и под шов горловины.
        for (int S:{-1,1})
        {
            const auto Air=[&](double U,double V,double D)
            {
                const double Y=std::lerp(25.3,37.37-2.87*V,U);
                return BumperPoint(false,S*Y/62.1,28.25+14.*V)+Forward*D;
            };
            Grid(Dark,10,18,N,[&](double U,double V){return Air(U,V,.26);});
            Grid(Graphite,4,14,N,[&](double U,double V)
                {return Air(.986+.096*U,V,-.05+.54*std::sin(Pi*U));});
            for (int K=0;K<3;++K)
                Grid(Graphite,10,6,N,[&](double U,double V)
                    {return Air(U,.21+.268*K+.089*(V-.5),.17+.61*std::sin(Pi*V));});
        }
        Box({164.06,0.,FrontPlateZ},{4.56,53.76,12.66},Graphite,.78);
        Number(false,167.,FrontPlateZ);
    }

    void Backlight(int S)
    {
        const auto N=Forward*-1.+Right*(S*.61);
        // Торец, радиус угла и боковой возврат имеют общие касательные.
        // Все слои идут по одной дуге. Ребро крыла на высоте 72 см
        // остаётся под корпусом и не проступает сквозь рассеиватель.
        constexpr int RearSteps=9,ArcSteps=6,SideSteps=4;
        constexpr int Steps=RearSteps+ArcSteps+SideSteps;
        const auto At=[&](double U,double Z,double D)
        {
            constexpr double CX=Last+1.20,CornerR=2.12;
            const double FlankWidth=std::lerp(Half(Last,68.),Half(Last,Waist),Smooth(73.,Waist,Z));
            const double CY=FlankWidth-1.19;
            const double T=U*Steps;
            if (T<=RearSteps)
            {
                const double Inner=54.+1.24*(Z-54.4)/27.8;
                return Vec{CX-CornerR-D,S*std::lerp(Inner,CY,T/RearSteps),Z};
            }
            if (T<RearSteps+ArcSteps)
            {
                const double A=(T-RearSteps)*Pi/(2.*ArcSteps);
                return Vec{CX-(CornerR+D)*std::cos(A),S*(CY+(CornerR+D)*std::sin(A)),Z};
            }
            const double Along=(T-RearSteps-ArcSteps)/SideSteps;
            const double X=std::lerp(CX,Last+5.16,Along);
            const double Taper=(Half(X,68.)-Half(CX,68.))*Smooth(0.,.36,Along);
            return Vec{X,S*(CY+CornerR+D+Taper),Z};
        };
        Grid(Paint,10,16,Forward*-1.,[&](double U,double V)
            {return EndPoint(true,S*std::lerp(54.+1.24*V,Half(Last,54.4+33.6*V),U),54.4+33.6*V);});
        Grid(Seal,Steps,10,N,[&](double U,double V){return At(U,54.42+28.05*V,.06);});
        for (int E:{0,1})
        {
            Grid(Seal,Steps,2,Up*(2.*E-1.),[&](double U,double V)
                {return At(U,54.42+28.05*E,.06-1.53*V);});
            Grid(Seal,2,10,E ? Forward : Right*(-S),[&](double U,double V)
                {return At(E,54.42+28.05*V,.06-1.53*U);});
        }
        constexpr double Levels[]={54.72,61.32,69.18,82.13};
        constexpr int Ribs[]={7,8,13};
        constexpr Surface Colors[]={Amber,Ruby,Stop};
        for (int K=0;K<3;++K)
        {
            // Над янтарной секцией широкая перегородка, между двумя
            // красными — тонкий шов. Поперечные призмы за гладкой линзой.
            const auto PointAt=[&](double U,double V,double D)
            {
                const double Z=std::lerp(Levels[K]+(K==2 ? .05 : .18),
                    Levels[K+1]-(K==1 ? .05 : .18),V);
                return At(.018+.964*U,Z,D+.13*std::sin(Pi*U));
            };
            Grid(Colors[K],Steps,3*Ribs[K],N,[&](double U,double V)
                {return PointAt(U,V,.225+.055*std::sin(2.*Pi*Ribs[K]*V));});
            Grid(Lens,Steps,7,N,[&](double U,double V)
                {return PointAt(U,V,.36+.13*std::sin(V*Pi));});
        }
    }

    void Script(int S)
    {
        // Шильдики на пятой двери, в локальной плоскости металла.
        constexpr const char* Left[]={"0848 2820","2028","48080040","0040480800","","480804444000","0048 0840"};
        constexpr const char* RightLabel[]={"00082846422000","002840 1434","48080040 0444",
                                            "0810243048","0040480800","0040480800"};
        const auto Name=S<0 ? Left : RightLabel;
        constexpr Surface Gold{1,0xa87835,.33f,.62f};
        for (int K=0;K<(S<0 ? 7 : 6);++K)
        {
            const char* Line=Name[K];
            Vec Previous{};
            bool Start=true;
            while (*Line)
            {
                if (*Line==' '){ ++Line; Start=true; continue; }
                const double Y=(S<0 ? -50.91 : 32.33)+3.22*K+.59*(Line[0]-'0');
                const double Z=73.39+.36*(Line[1]-'0');
                const auto P=EndPoint(true,Y,Z,.96);
                if (!Start) Rod(Previous,P,.217,K>=5 && S<0 ? Gold : Ink,6);
                Previous=P;
                Start=false;
                Line+=2;
            }
        }
    }

    void Tailgate()
    {
        GlassFrame(true);
        Grid(Paint,44,24,Forward*-1.,[&](double U,double V)
        {
            const double Z=54.54+33.46*V;
            const double Y=(2.*U-1.)*(53.68+1.24*V);
            return EndPoint(true,Y,Z,PosadkaTicoProfile::Relief(Z,V));
        });
        // Проём продолжается от стенки фонаря к водостоку без просвета.
        for (int S:{-1,1})
        {
            Script(S);
            Grid(Graphite,3,24,Right*S,[&](double U,double V)
            {
                const double Z=54.54+33.46*V;
                return EndPoint(true,S*(53.68+1.24*V),Z,PosadkaTicoProfile::Relief(Z,V)-1.18*U);
            });
        }
        Socket(EndPoint(true,4.6,82.67,.47),Forward*-1.,1.04);
    }

    void ChassisSkin()
    {
        Top();
        Box({-142.6,0.,86.45},{35.4,105.,1.46},Graphite,.44);
        GlassFrame(false);
        for (int S:{-1,1})
        {
            Backlight(S);
            Box({-16.,S*63.27,20.4},{170.,9.7,4.54},Barrel,.78);
            Box({-16.39,S*66.9,19.79},{169.58,1.16,2.73},Paint,.42);
            const auto RailStart=Out[1].Vertices.size();
            Box({124.,S*45.2,45.83},{59.,4.4,15.4},Barrel,1.2);
            for (auto J=RailStart;J<Out[1].Vertices.size();++J)
                Valid&=Vintage::Transform(Out[1].Vertices[J],[&](Vintage::V3 P)
                {
                    // Хвост лонжерона опирается на подушку и держит скобу.
                    // Плоская полка проходит под бачком и блоком реле.
                    P.Y-=S*9.5*(1.-Smooth(106.,113.,P.X));
                    P.Z=std::lerp(39.+(P.Z-38.13)/7.,P.Z,Smooth(112.,134.,P.X));
                    return P;
                });
            Box({78.,S*46.8,61.2},{8.,15.,22.},Paint,1.48);
            const auto Bracket=FlankPoint(S,APost-.6,86.7,-3.1);
            Rod(Bracket,Bracket-Forward*9.,.83,Steel,10);
        }
        Box({-17.,0.,20.82},{172.,122.,2.91},Graphite,.91);
        Box({-126.8,0.,37.1},{69.8,93.,2.36},Graphite,.73);
        Box({-149.2,0.,69.08},{23.,103.,2.13},Felt,.82);
        Box({-110.8,0.,23.6},{21.2,88.,6.26},Resin,2.12);
        Box({67.25,0.,53.4},{4.47,119.,63.1},Felt,1.37);
        Box({145.1,0.,37.55},{14.,94.,6.6},Steel,1.);
        EndSkin(false,-57.6,57.6,52.,69.65,-2.34,Dark,24);
        Rod({67.,-13.,18.91},{-123.,-19.,18.55},1.8,ZincTrim,16);
        Box({-126.,-22.54,19.4},{32.,14.,9.96},ZincTrim,3.44);
        Rod({-139.,-22.54,17.48},{-164.,-28.,17.21},2.17,Barrel,18);
        Grid(Chrome,24,3,Forward*-1.,[&](double U,double V)
        {
            const double R=2.2-.31*V;
            return Vec{-164.12,-28.+R*std::sin(U*2.*Pi),17.21+R*std::cos(U*2.*Pi)};
        });
    }

    // Общие агрегаты семейства F8 и элементы сидений имеют собственные
    // узлы крепления, не масштабируем их вместе с наружными панелями.
    void Join(const Car& Source,Vec Scale,Vec Offset)
    {
        const auto& Part=Source.Out[1];
        auto& Target=Out[1];
        const auto Start=std::uint32_t(Target.Vertices.size());
        for (auto V:Part.Vertices)
        {
            const auto N=Vec{V.Normal[0]/Scale.X,V.Normal[1]/Scale.Y,V.Normal[2]/Scale.Z}.Unit();
            const auto P=Point(V);
            V.Position[0]=float(P.X*Scale.X+Offset.X);
            V.Position[1]=float(P.Y*Scale.Y+Offset.Y);
            V.Position[2]=float(P.Z*Scale.Z+Offset.Z);
            V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
            Target.Vertices.push_back(V);
        }
        for (auto I:Part.Indices) Target.Indices.push_back(Start+I);
        Valid&=Source.Valid;
    }
    void MotorBay()
    {
        MatizMotor::Assembly Motor;
        Motor.Block();
        Motor.Manifolds();
        Motor.Ancillary();
        Motor.Servo();
        Motor.Cooling();
        Join(Motor.G,{.935,.921,.886},{1.1,0.,1.04});
        // Круглый воздушный фильтр карбюраторного F8C.
        Motor.G.Out[1]={};
        Motor.Drum({104.,9.,61.48},{104.,9.,69.48},13.01,Graphite,36);
        Motor.Drum({104.,9.,69.35},{104.,9.,70.5},13.31,Barrel,36);
        Motor.Bolt({104.,9.,70.49},Up,.85);
        Motor.Line(3.44,Black,{{116.,9.,65.},{125.,14.,63.},{136.,31.,61.}});
        Join(Motor.G,{1.,1.,1.},{});
    }
    void Interior()
    {
        MatizCabin::Cabin Cabin;
        for (int S:{-1,1}) Cabin.Seat({-1.,S*30.,43.});
        Cabin.Bench({-78.,0.,44.});
        Cabin.Pedals({60.,-30.,33.});
        Cabin.Tunnel({9.,0.,24.});
        // Приборная панель SX с прямоугольными соплами и щитком водителя.
        Cabin.Pad({57.94,0.,66.},{11.65,0.,0.},{0.,62.1,0.},{-1.78,0.,17.43},Resin,7,8);
        Box({51.65,-30.,78.45},{12.,36.3,16.02},Graphite,2.43);
        Box({45.81,-30.,78.5},{2.1,34.49,14.41},Seal,.92);
        Cabin.Dial({44.41,-33.1,78.56},5.71,30,-1.98);
        Cabin.Dial({44.41,-22.8,79.14},3.29,9,.54);
        Cabin.Dial({44.41,-17.,79.14},2.05,7,-.6);
        Cabin.Centre({45.2,0.,61.3});
        Box({46.14,32.,61.23},{4.13,35.,16.81},Graphite,1.43);
        Box({43.99,32.,66.5},{1.2,9.64,2.1},Seal,.38);
        for (double Y:{-54.,-6.,6.,54.})
        {
            Box({45.94,Y,76.91},{5.32,10.11,6.4},Black,.53);
            for (int K=-2;K<=2;++K)
                Box({43.29,Y,76.91+K*1.01},{.77,9.31,.39},Resin,.11);
        }
        for (double S:{-1.,1.})
        {
            Box({37.,38.*S,22.69},{53.,40.,.91},Felt,.26);
            Rod({-33.,60.1*S,116.},{-28.,55.48*S,32.},1.,Seal,8);
        }
        Box({14.6,0.,133.99},{4.57,5.3,1.51},Graphite,.46);
        Rod({14.6,0.,133.83},{17.8,0.,127.51},.6,Graphite,12);
        Box({17.96,0.,126.23},{3.06,17.13,6.35},Black,.98);
        Box({16.53,0.,126.23},{.62,15.82,5.59},Chrome,.27);
        Join(Cabin.G,{1.,1.,1.},{});
    }
    void Card(int S,bool Back)
    {
        const double Width=Back ? 64.1 : 92.3;
        const Vec C{Back ? -67.45 : 14.5,61.94*S,60.6};
        Box(C,{Width,4.88,48.7},Graphite,2.3);
        Box(C+Vec{0.,-2.15*S,5.24},{Width-4.,1.25,22.4},Felt,.55);
        Box(C+Vec{0.,-4.26*S,-.93},{Width*.68,5.22,3.92},Resin,1.24);
        Box(C+Vec{Width*.35,-3.45*S,11.04},{9.1,2.,4.07},Black,.68);
        Rod(C+Vec{Width*.29,-4.44*S,10.85},C+Vec{Width*.388,-4.52*S,11.56},.73,Steel);
        const auto Handle=C+Vec{Width*.27,-3.11*S,1.79};
        Rod(Handle,Handle+Vec{-6.,-2.05*S,4.01},.75,Barrel,8);
        Rod(Handle+Vec{-6.,-2.05*S,4.01},Handle+Vec{-6.,-4.17*S,4.01},1.42,Seal,12);
    }

    void Generate()
    {
        if (Has(0)) { ChassisSkin(); Interior(); }
        if (Has(1)) HoodSkin();
        if (Has(2)) BumperSkin(false);
        if (Has(3)) BumperSkin(true);
        if (Has(4)) MotorBay();
        if (Has(7)) Intake();
        if (Has(14)) Tailgate();
        for (int I=0;I<2;++I)
        {
            const int S=I*2-1;
            if (Has(5+I)) Optics(S);
            if (Has(12+I)) {Skin(S,2); SideFrame(S,2); Card(S,true);}
            if (Has(10+I)) {Skin(S,1); SideFrame(S,1); Card(S,false);}
            if (Has(8+I)) Skin(S,0);
            if (Has(0)) {Skin(S,3); SideFrame(S,3);}
        }
    }
};

inline Coachwork::V3 Slope(Coachwork::V3 P)
{
    const double H=std::clamp((P.Z-54.)/16.,0.,1.);
    P.X-=6.42*Smooth(110.,154.,P.X)*H*H*(2.-H);
    return P;
}

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    Body Vehicle(Panel);
    Vehicle.Generate();
    if (!Vehicle.Valid) return false;
    Storage.clear();
    Parts.clear();
    for (unsigned M:{17,1,2,3,4,5,18})
    {
        auto& Section=Vehicle.Out[M];
        if (Section.Indices.empty()) continue;
        // У SX отражатели и указатель поворота отклонены назад вместе с
        // решёткой. Одно непрерывное преобразование для кромок капота,
        // крыльев и оптики, включая внутреннюю поверхность и уплотнители.
        for (auto& V:Section.Vertices)
            if (V.Position[0]>110.f && V.Position[2]>54.f &&
                !Vintage::Transform(V,Slope)) return false;
        Storage.push_back(std::move(Section));
        Parts.push_back(Storage.back().View(M));
    }
    return !Parts.empty();
}
}
