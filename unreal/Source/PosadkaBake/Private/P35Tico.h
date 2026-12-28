// Пятидверный Tico SX, 1998. Координаты штамповок в см UE.
#pragma once
#include "P35MatizCabin.h"
#include "P35Vintage.h"
#include "P35MatizMotor.h"

namespace PosadkaBake::Tico
{
using namespace Niva;
inline constexpr double FH=101.5,RH=-132.,AZ=26.04,Opening=29.8;
inline constexpr double APost=64.,BPost=-34.,Last=-164.75,Tip=156.6,Waist=88.,Rail=132.;
inline constexpr Surface Resin{1,0x181a1c,.53f,.19f},Graphite{1,0x0c0d10,.59f,.13f},
    Apricot{1,0xb73801,.23f,.22f},Ruby{1,0x770102,.18f,.25f};

inline double Post(double Z) {return -101.5-13.1*Smooth(56.,78.,Z);}
inline double Half(double X,double Z)
{
    const double D=std::hypot(X-(X<0 ? RH : FH),Z-AZ);
    const double Lip=1.-Smooth(Opening+.7,Opening+4.8,D);
    const double Turn=5.6*Smooth(135.,Tip,X)+2.35*Smooth(-154.,Last,X);
    return 69.+Lip-Turn-3.15*Smooth(43.,20.,Z)-2.6*Smooth(73.,Waist,Z)
        +.33*Smooth(1.7,.32,std::abs(Z-72.));
}
inline double Lid(double U)
{
    return Waist-8.4*U-8.75*U*U-1.46*std::pow(U,12.);
}
inline double RoofZ(double U,double Q)
{
    return 139.5-3.5*std::pow(2.*U-1.,4.)-4.*Q*Q;
}
inline double EndX(bool Back,double Q)
{
    return Back ? Last+1.72*(1.-Q*Q) : Tip+2.68*(1.-Q*Q)+.51*(1.-std::pow(Q,8.));
}
inline Vec SealLine(bool Back,double Q,double Z,double D=0.)
{
    const double K=Back ? Last : Tip;
    return {EndX(Back,Q)+(Back ? -D : D),Q*Half(K,Z),Z};
}
inline double Eave(bool Back,double V)
{
    return Back ? std::lerp(Last,-148.,V) : std::lerp(APost,20.,V);
}
inline double PaneWidth(double X,double T)
{
    return std::lerp(Half(X,Waist),56.75,T)+.64*std::sin(T*Pi);
}
inline Vec Screen(bool Back,double Q,double T,double D=0.)
{
    const double X=Eave(Back,T),Crown=1.-Q*Q;
    const double Offset=Back ? 1.72*(1.-T)-1.52*std::sin(Pi*T) :
                                4.45*(1.-T)+2.27*std::sin(Pi*T);
    return {X+Crown*Offset+(Back ? -D : D),Q*PaneWidth(X,T),
            std::lerp(Waist,136.-4.*Q*Q,T)+D*(Back ? .21 : .65)};
}

struct Body : Car
{
    explicit Body(int K) : Car{false,K} {}
    static Vec FlankPoint(int S,double X,double Z,double D=0.) {return {X,S*(Half(X,Z)+D),Z};}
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
        const bool Outer=D<0.;
        const double A=4.1+(K==3 ? 1.45 : 0.),B=4.8;
        const double Round=Outer ? 0. : std::pow(std::abs(2.*U-1.),10.)*(K==1 ? 1.39 : .83);
        const double T=Outer ? V : std::lerp(A+D+Round,44.-B-D-Round,V)/44.;
        const double L=K==3 ? Eave(true,T) : (K==1 ? BPost : Post(Waist))+.18;
        const double R=K==1 ? Eave(false,T) : (K==3 ? Post(Waist) : BPost)-.18;
        const double I=Outer ? 0. : D+.86*std::pow(2.*V-1.,10.);
        const double X=Outer ? std::lerp(L,R,U) :
            std::lerp(L+(K==3 ? 7.52 : 3.45)+I,R-(K==1 ? 5.49 : 3.78)-I,U);
        return {X,S*(PaneWidth(X,T)+Lift),std::lerp(Waist,Rail,T)};
    }
    void SideFrame(int S,int K)
    {
        Window(Right*S,24,[&](double U,double V,double D,double Lift)
            {return SideGlass(S,K,U,V,D,Lift);},Black,16);
        if (K==1)
        {
            // Чёрное основание треугольной формы на передней кромке двери.
            Grid(Graphite,7,10,Right*S,[&](double U,double V)
            {
                const double T=(5.1+11.1*V)/44.;
                const double X=Eave(false,T)-2.95-(1.-V*.91)*12.15*U;
                return Vec{X,S*(PaneWidth(X,T)+1.05),Waist+T*44.};
            });
            Rod({48.,S*64.2,96.55},{42.,S*72.,95.22},1.67,Black,14);
            Box({41.6,S*73.7,97.96},{7.24,13.82,9.42},Resin,2.64);
            Box({38.36,S*73.7,97.96},{1.23,12.,7.68},Seal,.58);
            Box({37.84,S*73.7,97.96},{.55,11.41,7.05},Chrome,.24);
        }
        if (K==3)
        {
            for (int J=0;J<3;++J)
            {
                const double T=.29+.063*J;
                Grid(Barrel,4,2,Right*S,[&](double U,double V)
                {
                    const double H=T+.027*V,X=Eave(true,H)+1.09+4.65*U;
                    return Vec{X,S*(PaneWidth(X,H)+.32),Waist+H*44.};
                });
            }
        }
    }
    static Vec GlassPoint(bool Back,double U,double V,double D,double Lift)
    {
        const double Q=2.*U-1.;
        if (D<0.) return Tico::Screen(Back,Q,V,Lift);
        const double Round=1.62*std::pow(Q,10.);
        const double T=std::lerp((Back ? 5.3 : 1.8)+D+Round,40.85-D-Round,V)/44.;
        const double W=PaneWidth(Eave(Back,T),T);
        const double Inset=Back ? std::lerp(11.,7.77,T) : 4.69;
        return Tico::Screen(Back,Q*(W-Inset-D-1.34*std::pow(V*2.-1.,10.))/W,T,Lift);
    }
    void GlassFrame(bool Back)
    {
        const auto N=Back ? Forward*-1.+Up*.34 : Forward+Up*.91;
        Window(N,40,[&](double U,double V,double D,double Lift)
            {return GlassPoint(Back,U,V,D,Lift);},Black,16);
        if (Back)
        {
            constexpr Surface Wire{1,0x38241c,.52f,.42f};
            for (int I=0;I<9;++I)
                Grid(Wire,32,1,N,[&](double U,double V)
                    {return GlassPoint(true,.044+.912*U,.11+.094*I+.003*V,2.68,.034);});
            Box({-150.71,0.,127.64},{3.4,25.,3.15},Red,.81);
        }
        for (int J=0;J<(Back ? 1 : 2);++J)
        {
            const auto Blade=[&](double U,double D)
            {
                const double Y=Back ? .078+.463*U : .06+.43*J+.395*U;
                return GlassPoint(Back,Y,(Back ? .098 : .069)+.027*U,2.68,D);
            };
            const auto P=Back ? Vec{-164.19,0.,84.2} : Tico::Screen(false,-.82+.84*J,.041,1.04);
            Rod(P-N*1.14,P+N*.55,.85,Graphite,10);
            Rod(P+N*.41,Blade(.47,1.42),.46,Black,10);
            for (int I=0;I<18;++I)
            {
                Rod(Blade(I/18.,.46),Blade((I+1)/18.,.46),.34,Seal,8);
                Rod(Blade(I/18.,.57+.87*std::sin(Pi*I/18.)),Blade((I+1)/18.,.57+.87*std::sin(Pi*(I+1)/18.)),.194,Barrel,6);
            }
        }
    }

    void Top()
    {
        Grid(Paint,48,40,Up,[&](double U,double V)
            {return Vec{std::lerp(-148.,20.,U),56.75*(V*2.-1.),RoofZ(U,V*2.-1.)};});
        for (int S:{-1,1})
        {
            Grid(Paint,48,5,Right*S,[&](double U,double V)
            {
                const double TopZ=RoofZ(U,1.);
                return Vec{std::lerp(-148.,20.,U),S*(56.75+.56*std::sin(Pi*V)),
                           std::lerp(TopZ,131.83,V)};
            });
            Rod({-148.,56.98*S,Rail},{20.,56.98*S,Rail},.61,ZincTrim,10);
            for (double X:{BPost,Post(Waist)})
                Grid(Seal,4,16,Right*S,[&](double U,double V)
                    {return Vec{X+2.*U-1.,S*(PaneWidth(X,V)-.29),Waist+44.*V};});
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
        // Отдельный отражатель и прозрачный рассеиватель перед гнездом.
        const auto N=Forward+Right*(S*.14);
        const auto At=[&](double U,double V,double D)
        {
            const double Y=S*(44.5+12.08*U*(1.-.083*std::pow(V,8.))+.45*V);
            return EndPoint(false,Y,62.52+6.32*V,D);
        };
        Grid(Seal,14,10,N,[&](double U,double V){return At(2.11*U-1.055,2.12*V-1.06,-1.26);});
        for (double K:{-1.,1.}) for (int AxisId:{0,1})
            Grid(Chrome,20,4,N,[&](double U,double T)
            {
                const double Q=K*(.83+.18*T),B=(2.*U-1.)*std::abs(Q);
                return At(AxisId ? Q : B,AxisId ? B : Q,-.46+1.27*T);
            });
        for (int J=0;J<20;++J)
            Grid(Lamp,2,12,N,[&](double U,double V)
            {
                const double Q=(U+J)/10.-1.,B=V*2.-1.;
                return At(Q*.91,B*.94,-1.04+1.5*(.35*Q*Q+.63*B*B)+.29*std::sin(Pi*U));
            });
        Grid(Chrome,24,5,N,[&](double U,double V)
        {
            const double R=.04+.84*V;
            return At(R*.34*std::cos(Pi*2.*U),R*.66*std::sin(Pi*2.*U),.53-.95*V);
        });
        for (int J=-10;J<=10;++J)
            Grid(White,2,8,N,[&](double U,double V)
            {
                const double Q=.09*(J+.154*U),B=.92*(2.*V-1.);
                return At(Q,B,.78+.29*(1.-Q*Q)*(1.-B*B));
            });
        Grid(Lens,28,12,N,[&](double U,double V)
            {return At(U*2.-1.,V*2.-1.,.84+7.6*U*(1.-U)*V*(1.-V));});
        Grid(Steel,9,12,N,[&](double U,double V)
            {return EndPoint(false,S*(56.66+5.98*U),56.3+12.54*V,.22);});
        for (int J=0;J<7;++J)
            Grid(J==3 || J==4 ? Amber : White,2,8,N,[&](double U,double V)
                {return EndPoint(false,S*(56.96+.76*J+.52*U),56.7+11.61*V,.46+.21*std::sin(Pi*U));});
        Grid(Lens,6,8,N,[&](double U,double V)
            {return EndPoint(false,S*(56.76+5.72*U),56.42+12.16*V,.79);});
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
        const double Bend=Back ? .42*Q*Q : 3.19*Q*Q+2.32*std::pow(Q,10.);
        const double Return=(Smooth(27.,20.,Z)*1.72+Smooth(50.,55.,Z)*1.4)*(Back ? 1.-.90*Q*Q : 1.);
        const double Rub=Smooth(41.,44.,Z)*Smooth(52.,49.8,Z);
        const double Chin=Smooth(24.5,26.,Z)*Smooth(30.,28.5,Z);
        return Vec{(Back ? -1. : 1.)*((Back ? 166.91 : 165.27)-Bend-Return
            -(1.-.94*Q*Q)*(.88*(1.-Rub)+.38*(1.-Chin)+.73*Smooth(41.,36.,Z))+.38*(1.-Q*Q)),Q*W,Z};
    }
    void BumperSkin(bool Back)
    {
        const auto N=Forward*(Back ? -1. : 1.);
        const double Height=Back ? 54.4 : 55.66;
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
        constexpr double Levels[]={20.7,23.35,25.,41.47,43.,50.,52.1};
        for (int Row=0;Row<7;++Row)
        {
            const auto Mat=Row==6 || Row==3 || Row==1 ? Graphite : Resin;
            const auto Z=[&](double V){return std::lerp(Levels[Row],Row<6 ? Levels[Row+1] : Height,V);};
            Grid(Mat,48,5,N,[&](double U,double V){return BumperPoint(Back,U*2.-1.,Z(V));});
            for (int S:{-1,1})
                Grid(Mat,18,5,Right*S,[&](double U,double V){return Corn(S,U,Z(V));});
        }
        Grid(Graphite,48,4,Up,[&](double U,double V)
            {return BumperPoint(Back,U*2.-1.,Height)-N*(V*(Back ? 6. : 9.));});
        for (int S:{-1,1})
        {
            Grid(Graphite,18,4,Up,[&](double U,double V)
            {
                const auto Rim=Corn(S,U,Height);
                if (!Back) return Rim-Right*(V*S*3.4);
                const auto Shelf=Vec{std::lerp(BumperPoint(true,S,Height).X+6.,Rim.X+1.,U),S*(59.+7.95*U),Height};
                return Rim*(1.-V)+Shelf*V;
            });
            if (!Back)
            {
                Grid(Black,8,6,N,[&](double U,double V)
                    {return BumperPoint(false,S*(.599+.31*U),29.32+7.56*V)+Forward*.24;});
                for (int I=0;I<19;++I)
                    Grid(Apricot,3,3,N,[&](double U,double V)
                    {
                        const double Q=S*(.616+.0144*(I+U));
                        return BumperPoint(false,Q,30.16+5.8*V)+Forward*(.57+.204*std::sin(Pi*U));
                    });
            }
        }
        if (Back)
        {
            Number(true,-166.96,35.56);
            for (int S:{-1,1})
            {
                const auto Insert=[&](double U,double V,double D)
                {
                    const double Q=S*(.491+.259*U-.047*V);
                    return BumperPoint(true,Q,31.6+7.64*V)+N*D;
                };
                Grid(Seal,12,4,N,[&](double U,double V){return Insert(U,V,.31);});
                for (int J=0;J<17;++J)
                    Grid(S>0 ? White : Ruby,2,5,N,[&](double U,double V)
                    {
                        return Insert(.059+.879*(J+U)/17.,.091+.82*V,.47+.11*std::sin(Pi*U));
                    });
                Grid(Lens,12,4,N,[&](double U,double V)
                    {return Insert(.046+.905*U,.07+.86*V,.62+.12*std::sin(Pi*V));});
                // Отдельный брызговик примыкает к внутреннему подвороту арки.
                Box({RH-Opening-1.4,60.*S,20.8},{1.37,12.82,13.66},Graphite,.61);
                for (double Offset:{-4.65,4.65})
                    Rod({RH-Opening-2.1,60.*S+Offset,19.2},{RH-Opening-2.28,60.*S+Offset,19.2},.33,ZincTrim,8);
            }
            return;
        }
        Grid(Dark,26,8,N,[&](double U,double V)
            {return BumperPoint(false,(2.*U-1.)*(.541+.045*V),25.5+10.83*V)+Forward*.19;});
        for (int K=0;K<3;++K)
            Grid(Black,26,3,N,[&](double U,double V)
                {return BumperPoint(false,(2.*U-1.)*(.54+.014*K),27.36+3.*K+.85*V)+Forward*(.29+.28*std::sin(Pi*V));});
        Number(false,167.,43.2);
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
            const double Fold=.33*Smooth(58.,60.2,Z)*Smooth(66.,60.5,Z);
            return EndPoint(true,Y,Z,.49*std::sin(V*Pi)+Fold);
        });
        for (int S:{-1,1}) Script(S);
        Box({-143.88,0.,89.03},{35.4,109.,1.46},Graphite,.44);
    }

    void ChassisSkin()
    {
        Top();
        GlassFrame(false);
        for (int S:{-1,1})
        {
            Backlight(S);
            Box({-16.,S*63.27,20.4},{170.,9.7,4.54},Barrel,.78);
            Box({-16.39,S*66.9,19.79},{169.58,1.16,2.73},Paint,.42);
            Box({124.,S*45.2,45.83},{59.,4.4,15.4},Barrel,1.2);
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
        Rod({39.91,0.,118.93},{36.,0.,113.53},.56,Graphite);
        Box({35.54,0.,112.49},{3.06,17.13,6.35},Black,.98);
        Box({34.11,0.,112.49},{.62,15.82,5.59},Chrome,.27);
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
        if (Has(2))
        {
            BumperSkin(false);
            Box({165.26,0.,43.2},{2.16,53.76,12.66},Graphite,.78);
        }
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
                !Vintage::Transform(V,[](Coachwork::V3 P)
                {
                    const double H=std::clamp((P.Z-54.)/16.,0.,1.);
                    P.X-=6.42*Smooth(110.,154.,P.X)*H*H*(2.-H);
                    return P;
                })) return false;
        Storage.push_back(std::move(Section));
        Parts.push_back(Storage.back().View(M));
    }
    return !Parts.empty();
}
}
