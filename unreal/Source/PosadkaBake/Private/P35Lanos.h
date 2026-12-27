// Daewoo Lanos T100, пятидверный хетчбэк. Размеры в сантиметрах UE.
// База 252, кузов 407,4 × 167,8 × 143,2. Двери, проёмы и стекло
// вычисляются на одном каркасе как для панелей, так и для цельной машины.
#pragma once
#include "P35Niva.h"

namespace PosadkaBake::Lanos
{
using namespace Niva;
inline constexpr double FrontHub=119.,BackHub=-133.,HubZ=28.08,Opening=33.5;
inline constexpr double A=66.,B=-39.,C=-129.,End=197.,Waist=92.,Eave=137.6;
inline constexpr double Gap=.18;
struct Shell : Niva::Car
{
    explicit Shell(int Part) : Niva::Car{false,Part} {}
    // Радиусы перехода к торцам заданы от ближней границы арки.
    static double Turn(double X)
    {
        const double T=std::clamp((X>0 ? X-FrontHub-Opening : BackHub-Opening-X)/
                                  (X>0 ? End-FrontHub-Opening : End+BackHub-Opening),0.,1.);
        return T*T;
    }
    static double Half(double X,double Z)
    {
        const double D=std::hypot(X-(X>0. ? FrontHub : BackHub),std::max(0.,Z-HubZ));
        return 82.55+1.35*Smooth(41.,34.,D)-4.5*Smooth(46.,22.,Z)-3.*Smooth(73.,Waist,Z)
             - (X>0. ? 14.55 : 12.55)*Turn(X);
    }
    static double Rise(double X) {return 6.5*Smooth(50.,-End,X);}
    static double Bend(double X) {return (X>0 ? -17. : 8.)*Turn(X);}
    static double Curl(double X,double Z)
    {
        const double T=std::clamp((Z-83.)/9.,0.,1.);
        return 2.8*T*T*Smooth(-171.,-End,X);
    }
    static Vec Skin(int S,double X,double Z,double Lift=0.)
    {
        return {X+Bend(X)+Curl(X,Z),S*(Half(X,Z)+Lift),Z+Rise(X)*Smooth(64.,Waist,Z)};
    }
    static double DoorCut(double Z) {return -95.+(C+95.)*Smooth(40.,78.,Z);}
    static double DoorX(bool Back,int Edge,double Z)
    {
        return Back ? (Edge ? B-Gap : DoorCut(Z)+Gap) : (Edge ? A-Gap : B+Gap);
    }
    static double Deck(double X)
    {
        const double T=(X-A)/(End-A);
        return Waist-22.*T*(.73*T+.27);
    }
    static double Roll(double X) {return 5.6*Smooth(A,107.,X)*Smooth(End,159.,X);}
    static double BonnetEdge(double X)
    {
        return 68.-13.6*Smooth(94.,End,X);
    }
    static Vec Bonnet(double X,double Y,double Depth=0.)
    {
        const double W=Half(X,Deck(X)),Q=Y/W,T=Smooth(A,150.,X);
        const double Rib=.42*Smooth(8.,.5,std::abs(std::abs(Y)-(.78*BonnetEdge(X)-5.)))*
            Smooth(A,107.,X)*Smooth(End,172.,X);
        return {X+Bend(X)*Q*Q+9.5*(1.-Q*Q)*(1.-T),Y,Deck(X)+2.*(1.-Q*Q)+Rib+Depth};
    }
    template<class Sample>
    void Ring(Surface Mat,Vec N,double R0,double R1,double D0,double D1,Sample At,double Arc=0.)
    {
        Grid(Mat,40,4,N,[&](double U,double V)
        {
            const double R=std::lerp(R0,R1,V),Angle=2.*Pi*U;
            return At(R*std::cos(Angle),R*std::sin(Angle),std::lerp(D0,D1,V)+Arc*4.*V*(1.-V));
        });
    }
    static double Round(double T) {return T*(1.4-.4*T*T);}
    // Обе половины проёма имеют одинаковые ряды, подворот листа и
    // локер сходятся на радиусе 335 мм, не заходя в объём колеса.
    void ArchSheet(int S,bool Back)
    {
        const double Hub=Back ? BackHub : FrontHub;
        constexpr int Rows=26;
        const auto Arc=[&](double T)
        {
            const double Angle=T*Pi;
            return Skin(S,Hub-Opening*std::cos(Angle),HubZ+Opening*std::sin(Angle));
        };
        for (int D:{-1,1})
        {
            Grid(Paint,22,Rows+20,Right*S,[&](double U,double T)
            {
                const int K=int(std::lround(T*(Rows+20)));
                const double Phi=.5*Pi*std::min(K,Rows)/Rows;
                const double V=std::max(K-Rows,0)/20.;
                const double Start=Hub+D*Opening*std::cos(Phi);
                const double Base=HubZ+Opening*std::sin(Phi);
                const double Z=std::lerp(Base,Waist,V);
                const double Limit=Back ? (D<0 ? -End : DoorCut(Z)-Gap) : (D<0 ? A+Gap : End);
                const double X=std::lerp(Start,Limit,U);
                return Skin(S,X,Back ? Z : std::lerp(Base,Deck(X)-Roll(X),V));
            });
        }
        for (int K=0;K<2;++K)
            Grid(K ? Felt : Paint,2*Rows,K ? 6 : 2,Forward,[&](double U,double T)
            {
                auto P=Arc(U);
                P.Y=S*(K ? std::lerp(S*P.Y-1.9,51.,T) : S*P.Y-1.9*T);
                return P;
            });
        Grid(Dark,2*Rows,9,Right*S,[&](double U,double T)
        {
            const auto P=Arc(U);
            return Vec{P.X,S*51.,std::lerp(P.Z,21.,T)};
        });
        if (Back) return;
        for (int D:{-1,1})
        {
            Grid(Paint,22,12,Up,[&](double U,double T)
            {
                const double X=std::lerp(Hub,D<0 ? A+Gap : End,U);
                const double Z=Deck(X),Y=BonnetEdge(X)+Gap;
                const auto Inner=Bonnet(X,S*Y);
                const auto Outer=Skin(S,X,Z-Roll(X));
                const double Mix=Smooth(0.,4.,Roll(X));
                const double W=std::lerp(T,std::sin(.5*Pi*T),Mix);
                const double F=std::lerp(T,1.-std::cos(.5*Pi*T),Mix);
                auto P=Bonnet(X,std::lerp(Inner.Y,Outer.Y,W));
                P.Z=std::lerp(Inner.Z,Outer.Z,F);
                return P;
            });
        }
        const auto Repeater=[&](double U,double V,double D)
            {return Skin(S,94.+4.5*Round(U),74.+2.03*Round(V),D);};
        Ring(Black,Right*S,.84,1.12,.55,.04,Repeater);
        Ring(Amber,Right*S,.004,.94,1.01,.56,Repeater,.12);
    }

    // Границы бокового остекления. Скат крыши и углы пятой двери
    // заданы на тех же образующих, что и боковые стойки.
    static double Post(bool Back,double T)
    {
        return Back ? std::lerp(-End,-131.,T)-2.15*std::sin(Pi*T) :
                      std::lerp(A,6.,T)+1.93*std::sin(Pi*T);
    }
    static double Divider(double T) {return B-5.1*T;}
    static double BackCut(double T) {return C+6.74*T+19.2*std::pow(T,3.55);}
    static double Crown(double X)
    {
        const double T=(X+62.5)/68.5;
        return Eave-3.92*T*T-2.12*std::pow(T,4.);
    }
    static Vec Upper(int S,double X,double T,double Lift=0.)
    {
        // От заднего проёма к водостоку уводим целое сечение, избегая
        // вспучивания стойки там, где торец пятой двери заворачивает на борт.
        const double F=Smooth(0.,1.,T);
        const double Q=std::max(0.,(BackCut(T)-X)/(BackCut(T)-Post(true,T)));
        const double Base=std::lerp(C,-End,Q);
        const double Y=std::lerp(Half(Base,Waist),60.5,T)+2.55*std::sin(Pi*T);
        const double Z=std::lerp(Waist+Rise(X),Eave,T)
            +F*(Crown(std::clamp(X,-131.,6.))-Eave);
        const double Fall=std::max(0.,1.-T/.16);
        return {X+Bend(Base)*(1.-T)+Curl(Base,Waist)*Fall*Fall,S*(Y+Lift),Z};
    }
    static Vec Screen(bool Back,double U,double T,double Lift=0.)
    {
        const double Q=2.*U-1.,Bow=1.-Q*Q,X=Post(Back,T);
        const auto E=Upper(1,X,T);
        const double Radius=Back ? std::lerp(8.,3.,T) : std::lerp(9.5,4.,T);
        return {E.X+(Back ? -1. : 1.)*(Bow*Radius+.6*Lift),Q*E.Y,
            E.Z+Bow*std::lerp(Back ? 1.5 : 2.,5.6,T)+.8*Lift};
    }
    static Vec Roof(double U,double T)
    {
        auto P=Screen(true,T,1.)*(1.-U)+Screen(false,T,1.)*U;
        P.Z+=Crown(std::lerp(-131.,6.,U))-Crown(6.);
        return P;
    }
    void GlassArea(bool Back)
    {
        const auto N=Forward*(Back ? -1. : 1.)+Up;
        Window(N,52,[&](double U,double V,double Inset,double Lift)
        {
            if (Inset<0.) return Screen(Back,U,V);
            const double R=3.25*std::pow(1.-V,9.)+4.6*std::pow(V,9.);
            const double T=std::lerp(.023+.012*Inset,.972-.012*Inset,V)
                +.004*(1.-2.*V)*R*std::pow(2.*U-1.,10.);
            const double Margin=(2.65+Inset+R)/(2.*Upper(1,Post(Back,T),T).Y);
            return Screen(Back,std::lerp(Margin,1.-Margin,U),T,.68*Lift);
        },Seal,32);
        if (Back)
        {
            // Нити обогрева и две токопроводящие шины по краям стекла.
            for (int K=0;K<14;++K)
                Grid({1,0x5c3222,.34f,.41f},32,1,N,[&](double U,double T)
                    {return Screen(true,.084+.832*U,.135+.055*K+.0015*T,.018);});
            for (double D:{-1.,1.})
                Grid(Barrel,1,24,N,[&](double U,double T)
                    {return Screen(true,.5+D*(.415+.006*U),.125+.74*T,.022);});
        }
        for (int K=0;K<(Back ? 1 : 2);++K)
        {
            const double Start=Back ? .117 : .076+.431*K;
            const auto At=[&](double T,double Lift)
                {return Screen(Back,Start+.404*T,.092+.064*T,Lift);};
            const auto Foot=Screen(Back,Start+.351,.024,1.);
            Rod(Foot-Up,Foot+Up*.8,1.04,Black,12);
            Rod(Foot+Up*.6,At(.51,1.22),.49,Black);
            for (int I=0;I<14;++I) Rod(At(I/14.,.48),At((I+1)/14.,.48),.43,Dark);
            for (int J:{-1,1}) Rod(At(.51,1.22),At(.51+J*.28,.52),.32,Seal);
        }
    }
    void SidePane(int S,bool Back)
    {
        Window(Right*S,34,[&](double U,double V,double Inset,double Lift)
        {
            const bool Outer=Inset<0.;
            const double Top=std::pow(V,4.);
            const double T=Outer ? V : std::lerp(.034+.019*Inset,.947-.019*Inset,V)
                -.017*Top*std::pow(2.*U-1.,8.);
            const double Space=Outer ? Gap : 1.62+.82*Inset;
            double L=(Back ? BackCut(T) : Divider(T))+Space;
            double R=Back ? Divider(T)-Space : Post(false,T)-(Outer ? 0. : 2.5+Inset);
            if (!Outer)
            {
                L+=(Back ? 6.8 : 1.8)*Top+1.7*std::pow(1.-V,10.);
                R-=(Back ? 2.5 : 8.4)*Top+1.05*std::pow(1.-V,10.);
            }
            return Upper(S,std::lerp(L,R,U),T,Lift);
        },Black,32);
        Grid(Black,3,32,Right*S,[&](double U,double T)
            {return Upper(S,Divider(T)+(Back ? -1 : 1)*(Gap+3.22*U),T,.13+.16*U);});
        if (Back)
        {
            Grid(Seal,3,24,Right*S,[&](double U,double T)
                {return Upper(S,-119.6+1.78*U+18.53*T,.081+.697*T,.41);});
        }
    }

    void Leaf(int S,bool Back)
    {
        const auto N=Right*S;
        const auto Sheet=[&](double U,double Z,double D)
            {return Skin(S,std::lerp(DoorX(Back,0,Z),DoorX(Back,1,Z),U),Z,D);};
        Grid(Paint,36,38,N,[&](double U,double T)
            {return Sheet(U,std::lerp(HubZ,Waist,T),0.);});
        Grid(Felt,30,20,N*-1.,[&](double U,double T)
            {return Sheet(U,std::lerp(HubZ,Waist,T),-6.);});
        for (int K=0;K<2;++K)
        {
            Grid(Barrel,3,38,Forward*(K ? 1. : -1.),[&](double U,double T)
                {return Sheet(K,std::lerp(HubZ,Waist,T),-6.*U);});
            Grid(Seal,36,3,Up*(K ? 1. : -1.),[&](double U,double T)
                {return Sheet(U,K ? Waist : HubZ,-6.*T);});
        }
        // Защитная накладка по низу дверей, утопленная ручка и цилиндр замка.
        Grid(Black,36,8,N,[&](double U,double T)
        {
            const double Z=47.2+3.5*T+2.7*(Back ? 2.-U : 1.-U);
            const double D=Smooth(.0,.13,Back ? U : 1.-U);
            return Sheet(U,Z,.05+D*(.37+.62*std::sin(Pi*T)));
        });
        const double X=Back ? -108. : -20.,Z=Back ? 84.4 : 81.2;
        const auto Pocket=[&](double U,double V,double D)
            {return Skin(S,X+8.05*Round(U),Z+3.86*V,D);};
        Ring(Seal,N,.005,1.05,.21,.08,Pocket,.2);
        Ring(Black,N,.84,1.,.54,.32,Pocket,.21);
        Grid(Black,20,8,N,[&](double U,double T)
        {
            const double F=(2.*U-1.)*.88,H=std::sqrt(1.-F*F);
            return Pocket(F,(-.067+.82*T)*H,.63+.82*H*std::sin(Pi*T));
        });
        if (!Back)
        {
            const auto Base=Skin(S,X-11.,Z,-.25);
            Rod(Base,Base+N*1.08,1.16,Chrome,16);
            Box(Base+N*1.09,{1.3,.14,.37},Dark);
            // Наружное зеркало с чернёным кантом и изогнутым стеклом.
            const auto Seat=Upper(S,43.,.112,.11);
            Rod(Seat-N*2.,Seat+N*7.5+Up*2.22,2.22,Seal,14);
            Grid(Black,10,15,N,[&](double U,double T)
            {
                const double H=.012+.327*T;
                return Upper(S,std::lerp(41.-3.*T,Post(false,H)-2.,U),H,.88);
            });
            const auto Mirror=[&](double U,double V,double D)
                {return Vec{42.6-4.*Round(U)+D,S*(88.8+9.05*Round(U)),101.6+6.1*Round(V)-.74*U};};
            Ring(Black,Forward,.005,1.,7.62,.55,Mirror,1.51);
            Ring(Black,Forward,.91,1.,-.85,.55,Mirror,.24);
            Ring(Seal,Forward*-1.,.836,.91,-.33,-.85,Mirror);
            Ring(Chrome,Forward*-1.,.005,.84,-.64,-.33,Mirror);
        }
        SidePane(S,Back);
    }
    void Hood()
    {
        const auto Sheet=[](double U,double T,double D)
        {
            const double X=std::lerp(A,End,U);
            return Bonnet(X,(2.*T-1.)*(BonnetEdge(X)-Gap),D);
        };
        for (int K=0;K<2;++K)
        {
            Grid(K ? Barrel : Paint,50,54,Up*(K ? -1 : 1),[&](double U,double T)
                {return Sheet(U,T,-.94*K);});
            Grid(Paint,3,54,Forward*(K ? 1 : -1),[&](double U,double T)
                {return Sheet(K,T,-.94*U);});
            Grid(Paint,50,3,Right*(K ? 1 : -1),[&](double U,double T)
                {return Sheet(U,K,-.94*T);});
            for (int I=0;I<3;++I)
            {
                const double Offset=.19+.063*I;
                const double T=K ? .5+Offset : .5-Offset;
                for (int J=0;J<12;++J) Rod(Sheet(.05+.073*J,T,-1.6),Sheet(.123+.073*J,T,-1.6),
                    .96,Barrel);
            }
        }
    }

    // Общая линия торца над бампером. Передняя кромка капота,
    // решётка и наклонные стёкла оптики делят один поперечный радиус.
    static Vec Mask(bool Back,double Y,double Z,double D=0.)
    {
        const double Q=Y/(Back ? 67. : 68.);
        return {Back ? -End+8.*Q*Q-D : End-17.*Q*Q+D,Y,Z};
    }
    void Light(int S)
    {
        const auto N=Forward+Right*(.4*S);
        const auto At=[&](double U,double V,double D)
        {
            const double X=U*(1.11-.11*U*U),Y=51.31+17.39*X+2.98*V+15.1*X*X*Smooth(0.,1.,X);
            const double Z=61.4+1.83*X+(7.76+.19*X)*V*(1.27-.27*V*V);
            // Оранжевый отсек заворачивает на бок крыла. Разворачиваем
            // выпуклость рассеивателя к борту вместе с касательной листа.
            if (Y<=68.) return Mask(false,S*(Y+.28*D*Smooth(54.,68.,Y)),Z,D);
            const double Station=End-1.53*(Y-68.),W=Smooth(68.,79.,Y);
            return Skin(S,Station,Z,D*(.28+.72*W))+Forward*(D*(1.-W));
        };
        Ring(Dark,N,.004,1.026,.27,.09,At,.14);
        Ring(Barrel,N,.91,1.002,1.22,.16,At,.41);
        Ring(Steel,N,.004,.933,.52,1.25,At,-.15);
        for (int K=0;K<2;++K)
        {
            const auto Cell=[&](double U,double V,double D)
                {return At((K ? .216 : -.363)+U*(K ? .151 : .352),V*(K ? .59 : .75),D);};
            Ring(Chrome,N,.004,1.,.96,1.85,Cell,-.24);
            Ring(Lamp,N,.004,.91,1.51,1.88,Cell,-.21);
            Ring(White,N,.004,.302,2.02,1.62,Cell,.09);
        }
        const auto Flash=[&](double U,double V,double D)
            {return At(.645+.278*U,.671*V,D);};
        Ring(Amber,N,.003,1.,2.23,1.92,Flash);
        for (int K=0;K<14;++K)
        {
            const double U=K*.091-.82,T=std::sqrt(.817-U*U);
            Rod(At(U,-T,1.98),At(U,T,1.98),.069,White,6);
        }
        Ring(Lens,N,.004,.947,2.56,1.51,At,.26);
    }
    void Intake()
    {
        // Три самостоятельных колодца с загнутой хромированной кромкой.
        // Наружные секции расходятся кверху, средняя сужается книзу.
        for (int S:{-1,0,1})
        {
            const auto Seat=[&](double U,double V,double D)
            {
                const double X=Round(U),H=Round(V);
                const double Y=S ? S*(22.1+2.36*H+X*(8.95-.53*H)) : (10.48+2.68*H)*X;
                return Mask(false,Y,62.04+7.13*H+(S ? .48*X : -.33*(1.-X*X)),D);
            };
            Ring(Seal,Forward,.005,1.106,.23,.11,Seat);
            Ring(Chrome,Forward,.909,1.047,1.38,.17,Seat,.42);
            Ring(Barrel,Forward,.832,.909,.53,1.38,Seat);
            for (int K=-4;K<=4;++K)
            {
                const double V=.17*K,R=std::sqrt(.72-V*V);
                for (int J=0;J<8;++J)
                    Rod(Seat(R*(J*.25-1.),V,.62),Seat(R*(J*.25-.75),V,.62),.15,Black,6);
            }
            for (int K=-6;K<=6;++K)
            {
                const double U=.125*K,R=std::sqrt(.72-U*U);
                Rod(Seat(U,-R,.71),Seat(U,R,.71),.095,Steel,6);
            }
        }
        const auto Badge=[](double U,double V,double D){return Mask(false,5.58*U,64.2+2.74*V,D);};
        Ring(Barrel,Forward,.004,1.,1.74,1.61,Badge);
        Ring(Chrome,Forward,.812,1.,2.02,1.72,Badge,.18);
        for (int S:{-1,1})
            Grid(Chrome,6,10,Forward,[&](double U,double T)
                {return Badge(S*(.038+.47*T*T+.13*U),-.83+1.59*T,2.06+.14*std::sin(Pi*U));});
    }
    static Vec TailPoint(double Q,double T,double D=0.)
    {
        // Берём пояс с того же сечения, что и несъёмное заднее крыло.
        // Интерполяция только по торцам оставила бы щель у нижнего фонаря.
        const auto Side=Skin(1,-End,std::lerp(59.,Waist,T));
        const double Bow=1.-Q*Q;
        return {Side.X-8.*Bow-D,Q*Side.Y,Side.Z+1.5*T*Bow};
    }
    void Rear(int S)
    {
        const auto N=Forward*-1.+Right*(.35*S);
        Grid(Paint,12,22,N,[&](double U,double T)
            {return TailPoint(S*std::lerp(.735,1.,U),T);});
        TailLight(S,false);
    }

    // Два блока на сторону. Поворотники и габариты огибают угол крыла,
    // внутренняя часть со светом заднего хода поднимается с пятой дверью.
    void TailLight(int S,bool Inner)
    {
        const auto N=Forward*-1.+Right*(S*.63);
        const int Steps=Inner ? 18 : 42;
        const auto LampFace=[&](double U,double V,double D)
        {
            const double A0=U*1.551;
            const double F=std::sin(A0),H=std::cos(A0);
            const double Q=Inner ? .725-.241*F : .742+.573*F;
            const double Z=80.2+(Inner ? -.97 : -.51)*F+V*8.17*H*(1.+.34*F);
            // Обе секции пересекают пояс на одной высоте. За поворотом
            // продолжаем ту же ленту поверх штамповки задней боковины.
            if (Q<=1.)
            {
                const double T=std::clamp((Z-59.)/40.,0.,1.);
                const auto P=TailPoint(S*Q,T);
                return Vec{P.X-D,P.Y+S*D*.21,Z};
            }
            const double X=-End+(Q-1.)*108.;
            const double V0=Z-Rise(X)*Smooth(64.,Waist,Z);
            const double Shift=Smooth(1.,1.123,Q);
            const double H0=std::lerp(59.,Waist,std::clamp((Z-59.)/40.,0.,1.));
            return Vec{X+Bend(X)+Curl(X,H0)-D*(1.-Shift),S*(Half(X,std::lerp(H0,V0,Shift))+
                       D*(.21+.59*Shift)),Z};
        };
        const auto Band=[&](Surface Mat,double Low,double High,double Depth,double Margin)
        {
            Grid(Mat,Steps,5,N,[&](double U,double T)
            {
                const double Angle=std::lerp(.01*Margin,1.-.113*Margin,U);
                const double Z=std::lerp(Low,High,T);
                return LampFace(Angle,Z,Depth+.45*(1.-Z*Z)*(1.-Angle*Angle));
            });
        };
        // Чёрная отбортовка остаётся видимой по контуру обеих половин.
        // Рифление разбивает отражение на отдельные ячейки. Во внутреннем
        // блоке прозрачная секция короче, снаружи за ней жёлтая лампа.
        constexpr Surface Garnet{1,0x450306,.18f,.2f},Prism{1,0x761113,.21f,.39f};
        Band(Seal,-1.,1.,.68,0.);
        Band(Garnet,-.933,.937,.86,.33);
        Band(Inner ? Red : Stop,-.822,.018,1.,.68);
        Band(White,.113,.827,1.,.69);
        const int Cells=Inner ? 17 : 35;
        for (int I=0;I<Cells;++I)
        {
            const double StartCell=.011+.897*I/Cells;
            const double EndCell=.011+.897*(I+1)/Cells;
            Grid(Prism,3,6,N,[&](double U,double T)
            {
                const double H=std::lerp(-.824,.017,T),Q=std::lerp(StartCell,EndCell,U);
                return LampFace(Q,H,1.025+.46*(1.-H*H)*(1.-Q*Q)+.079*std::sin(2.*Pi*U));
            });
            Grid(!Inner && I>Cells*2/3 ? Amber : Steel,3,6,N,[&](double U,double T)
            {
                const double H=std::lerp(.124,.81,T),Q=std::lerp(StartCell,EndCell,.16*U);
                return LampFace(Q,H,1.09+.45*(1.-H*H)*(1.-Q*Q)+.08*std::sin(Pi*U));
            });
        }
        Band(Inner ? Red : Stop,-.527,-.335,1.19,.78);
        Band(Barrel,.033,.084,1.25,.75);
        Band(Lens,-.89,.89,1.42,.62);
    }
    void Tailgate()
    {
        GlassArea(true);
        const auto N=Forward*-1.;
        Grid(Paint,44,22,N,[](double U,double T)
            {return TailPoint(.732*(2.*U-1.),T);});
        for (int S:{-1,1})
        {
            Grid(Seal,2,22,N,[&](double U,double T)
                {return TailPoint(S*(.732+.003*U),T,-.54*U);});
            TailLight(S,true);
        }
        Box({-197.47,0.,78.2},{5.08,57.,14.3},Barrel,1.93);
        Number(true,-201.,78.2);
        Box({-198.2,0.,87.5},{3.68,54.6,3.2},Black,1.31);
        Box({-199.25,0.,86.03},{1.13,12.6,.67},White,.18);
        const auto Badge=[&](double U,double V,double D)
            {return TailPoint(U*.078,.831+.054*V,D);};
        Ring(Seal,N,.006,1.,.57,.04,Badge);
        Ring(Chrome,N,.777,.994,.73,.18,Badge,.17);
        // Загнутая верхняя кромка, третий стоп-сигнал за нижней
        // частью стекла. Обе детали следуют за дверью при отрыве.
        Grid(Paint,38,16,Up,[&](double U,double T)
        {
            const double Q=2.*U-1.,Angle=2.*Pi*T;
            return Screen(true,.5+.443*Q,1.)+
                Vec{-3.75+5.5*std::cos(Angle),0.,-.68+1.09*std::sin(Angle)+1.21*std::cos(Angle)};
        });
        const auto P=Screen(true,.5,.109,-2.);
        Box(P,{3.3,27.7,2.91},Seal,1.2);
        Box(P-Forward*1.37,{.88,25.6,2.21},Stop,.38);
    }

    static double UpperLip(bool Back) {return Back ? 59. : 52.;}
    static double LowLip(bool Back) {return Back ? 24. : 20.;}
    static Vec Skirt(bool Back,double Q,double Z,double D=0.)
    {
        const double Fall=1.-Smooth(LowLip(Back),33.,Z);
        const double Reach=5.4-3.17*Fall-4.32*Smooth(UpperLip(Back)-8.,UpperLip(Back),Z)
             -.34*Smooth(2.2,.14,std::abs(Z-(Back ? 37. : 35.)));
        const double Width=Back ? 70. : 68.;
        return {(Back ? -1. : 1.)*(End+Reach-(Back ? 8. : 17.)*Q*Q+D),Q*(Width-Fall*1.7),Z};
    }
    static Vec Corner(bool Back,int S,double U,double Z)
    {
        const double Sign=Back ? -1. : 1.;
        const auto P=Skirt(Back,S,Z);
        const double X=Back ? BackHub-Opening-.35 : FrontHub+Opening+.35;
        const auto Edge=Skin(S,X,Z,.85);
        const auto Q=Vec{Edge.X,S*std::min(std::abs(Edge.Y),83.9),Z};
        const auto T=(P-Skirt(Back,.999*S,Z)).Unit();
        const double V=1.-U;
        return P*(V*V*V)+(P+T*(Back ? 6. : 13.))*(3.*U*V*V)
             +(Q+Forward*(Sign*(Back ? 12. : 10.)))*(3.*V*U*U)+Q*(U*U*U);
    }
    void Bumper(bool Back)
    {
        const double Top=UpperLip(Back),Base=LowLip(Back);
        const auto N=Forward*(Back ? -1. : 1.);
        Grid(Dark,64,28,N,[&](double U,double T)
            {return Skirt(Back,2.*U-1.,std::lerp(Base,Top,T));});
        for (int K:{0,1})
        {
            Grid(K ? Paint : Dark,64,4,Up*(K ? 1 : -1),[&](double U,double T)
            {
                const auto P=Skirt(Back,2.*U-1.,K ? Top : Base);
                return P-N*((K ? 1.66 : 5.6)*T)+Up*((K ? .24 : -.34)*std::sin(Pi*T));
            });
            const int S=K ? 1 : -1;
            Grid(Dark,22,28,Right*S,[&](double U,double T)
                {return Corner(Back,S,U,std::lerp(Base,Top,T));});
            Grid(Barrel,3,28,N*-1.,[&](double U,double T)
                {return Corner(Back,S,1.,std::lerp(Base,Top,T))-Right*(S*11.*U);});
            for (int L:{0,1})
                Grid(L ? Paint : Dark,22,4,Up*(L ? 1 : -1),[&](double U,double T)
                {
                    const auto P=Corner(Back,S,U,L ? Top : Base);
                    const auto Inside=N*(1.-U)+Right*(U*S);
                    const double Lip=L ? 1.66+(Back ? 1.52 : 0.)*std::sin(Pi*U) : 5.6;
                    return P-Inside*(Lip*T)+Up*((L ? .24 : -.34)*std::sin(Pi*T));
                });
        }
        if (Back)
        {
            for (int S:{-1,1})
            {
                const auto Reflector=[&](double U,double V,double D)
                    {return Skirt(true,S*(.803+.099*Round(U)),34.2+1.52*V,D);};
                Ring(Seal,N,.88,1.11,.43,.02,Reflector);
                Ring(Red,N,.004,.969,.65,.51,Reflector);
            }
            return;
        }
        // Основание пластины остаётся параллельно самой пластине.
        Box({199.6,0.,42.6},{5.53,53.3,12.2},Black,.37);
        Number(false,203.7,42.6);
        const auto Mouth=[](double U,double V,double D)
            {return Skirt(false,(.507+.041*V)*Round(U),28.67+6.47*Round(V),D);};
        Ring(Black,N,.963,1.14,1.26,.018,Mouth,.32);
        Ring(Dark,N,.002,.87,.11,.27,Mouth);
        Ring(Black,N,.87,.967,.27,1.26,Mouth);
        for (int I=-2;I<=2;++I)
            Grid(Barrel,30,4,N,[&](double U,double T)
            {
                const double V=.286*I+.13*(T-.5);
                return Mouth((2.*U-1.)*std::sqrt(.775-V*V),V,.73+.26*std::sin(Pi*T));
            });
        for (int S:{-1,1})
        {
            const auto Fog=[&](double U,double V,double D)
                {return Skirt(false,S*(.784+.133*Round(U)),28.73+5.54*Round(V)+.63*U,D);};
            Ring(Black,N,.913,1.17,1.44,.036,Fog,.42);
            Ring(Seal,N,.004,.916,.29,1.44,Fog,-.32);
            Ring(Chrome,N,.006,.728,.99,1.4,Fog,-.17);
            Ring(White,N,.004,.331,1.56,1.33,Fog);
            Ring(Lens,N,.004,.718,1.83,1.45,Fog);
        }
    }
    void Fixed()
    {
        GlassArea(false);
        Grid(Paint,44,52,Up,Roof);
        // Панель радиатора видна только после отделения бампера и фар.
        Grid(Barrel,40,12,Forward,[](double U,double T)
            {return Mask(false,125.*(U-.5),std::lerp(26.,65.,T),-7.);});
        Box({164.,0.,48.},{5.,89.,35.},Dark,1.03);
        for (int I=0;I<17;++I)
            Box({166.68,0.,33.+I*1.9},{.59,84.,.38},Barrel);
        Box({-5.,0.,22.8},{316.,99.,3.6},Barrel);
        Box({-9.,0.,24.7},{168.,142.,2.65},Felt);
        Box({74.,0.,55.4},{2.4,101.,63.},Felt);
        Box({-136.,0.,37.2},{82.,100.,2.4},Felt);
        Box({-103.,0.,61.7},{3.,105.,48.},Felt,1.12);
        Box({-150.,0.,83.},{78.,117.,2.11},Felt,.81);
        Box({-182.,0.,43.},{6.,114.,36.},Barrel,1.1);
        Box({-144.,-36.,19.2},{39.,15.,10.4},Steel,3.94);
        Rod({-94.,-29.,17.4},{-132.,-36.,18.9},2.11,Barrel,14);
        Rod({-159.,-36.,19.3},{-203.7,-36.,19.3},2.27,Steel,24);
        const auto Pipe=[](double U,double V,double D)
            {return Vec{-203.7+D,-36.+2.27*U,19.3+2.27*V};};
        Ring(Black,Forward*-1.,.007,.913,2.35,.12,Pipe);
        Ring(Steel,Forward*-1.,.913,1.,.12,0.,Pipe);
        for (int S:{-1,1})
        {
            ArchSheet(S,true);
            Rear(S);
            Grid(Paint,24,32,Right*S,[&](double U,double T)
                {return Upper(S,std::lerp(Post(true,T),BackCut(T)-Gap,U),T);});
            Grid(Seal,2,32,Right*S,[&](double U,double T)
                {return Upper(S,BackCut(T)+U-.5,T,-.44);});
            Grid(Seal,42,4,Up,[&](double U,double T)
                {return Roof(.026+.948*U,.5+S*(.453+.009*T))+Up*(.115+.175*std::sin(Pi*T));});
            Grid(Paint,48,9,Right*S,[&](double U,double T)
            {
                const double X=std::lerp(BackHub+Opening,FrontHub-Opening,U);
                return Skin(S,X,std::lerp(18.5,HubZ,T),.92*std::sin(Pi*T));
            });
            Grid(Seal,48,4,Up*-1.,[&](double U,double T)
            {
                const double X=std::lerp(BackHub+Opening,FrontHub-Opening,U);
                return Skin(S,X,18.5,-13.*T);
            });
            Box({-5.,S*48.,21.6},{276.,5.7,8.1},Barrel);
            Box({-142.,S*61.,77.3},{62.,19.,14.},Felt,3.1);
            for (int K:{0,1,2})
                Grid(Seal,2,34,Right*S,[&](double U,double T)
                {
                    const double Z=std::lerp(HubZ,Waist,T);
                    const double X=K==0 ? DoorCut(Z) : K==1 ? B : A;
                    return Skin(S,X+U-.5,Z,-.72);
                });
            if (S>0)
            {
                const auto Filler=[&](double U,double V,double D)
                    {return Skin(S,-150.4+8.28*Round(U),75.2+7.01*Round(V),D);};
                Ring(Seal,Right*S,.81,1.,.11,.06,Filler);
                Ring(Paint,Right*S,.004,.935,.17,.124,Filler);
            }
        }
    }
    void Bodywork()
    {
        if (Has(0)) Fixed();
        if (Has(1)) Hood();
        if (Has(2)) Bumper(false);
        if (Has(3)) Bumper(true);
        if (Has(4))
        {
            Box({120.,0.,32.},{54.,57.,9.},Barrel,2.1);
            for (int S:{-1,1})
                Box({122.,41.*S,44.},{28.,7.,12.},Barrel,1.4);
        }
        if (Has(7))
        {
            Grid(Paint,64,16,Forward,[](double U,double T)
            {
                const double Y=68.*(2.*U-1.);
                return Mask(false,Y,std::lerp(52.,Bonnet(End,Y).Z-.19,T));
            });
            Intake();
        }
        if (Has(14)) Tailgate();
        for (int K=0;K<2;++K)
        {
            const int S=2*K-1;
            if (Has(5+K)) Light(S);
            if (Has(8+K)) ArchSheet(S,false);
            if (Has(10+K)) Leaf(S,false);
            if (Has(12+K)) Leaf(S,true);
        }
    }

    // От torp берём только внутреннее оборудование. Сохраняем координаты
    // кресел и торпедо, а мотор с агрегатами вписываем между лонжеронами.
    bool Interior(const FRefinedSection& Source)
    {
        if (Source.Indices.empty() || Source.Indices.size()%3) return false;
        auto& G=Out[1];
        std::vector<Id> Map(Source.Vertices.size(),~Id(0));
        for (std::size_t I=0;I<Source.Indices.size();I+=3)
        {
            const auto* Face=Source.Indices.data()+I;
            bool Engine=Has(4),Cabin=Has(0);
            for (int K=0;K<3;++K)
            {
                if (Face[K]>=Source.Vertices.size()) return false;
                const auto [X,Y,Z]=Point(Source.Vertices[Face[K]]);
                const double W=std::abs(Y);
                Cabin=Cabin && X> -118. && X<73. && Z>=22. && Z<121. && W<70. &&
                    !(W>51. && (Z>94. || (X< -91. && Z<69.)));
                Engine=Engine && X>77. && X<197. && W<56. && Z>=25. && Z<91.;
            }
            if (!Cabin && !Engine) continue;
            for (int K=0;K<3;++K)
            {
                auto& Index=Map[Face[K]];
                if (Index==~Id(0))
                {
                    auto V=Source.Vertices[Face[K]];
                    if (Engine)
                    {
                        V.Position[0]=77.f+.87f*(V.Position[0]-77.f);
                        V.Position[1]*=.87f;
                        V.Position[2]*=.78f;
                        const auto N=Vec{V.Normal[0]/.87,V.Normal[1]/.87,V.Normal[2]/.78}.Unit();
                        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
                    }
                    Index=Id(G.Vertices.size());
                    G.Vertices.push_back(V);
                }
                G.Indices.push_back(Index);
            }
        }
        return !G.Indices.empty();
    }
};

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    Shell Body(Panel);
    if (Body.Has(0) || Body.Has(4))
    {
        const auto It=std::find_if(Parts.begin(),Parts.end(),[](const auto& P){return P.Material==1;});
        if (It==Parts.end() || !Body.Interior(Storage[It-Parts.begin()])) return false;
    }
    Body.Bodywork();
    if (!Body.Valid) return false;
    Storage.clear();
    Parts.clear();
    for (const unsigned M:{17,1,2,3,4,5,18})
    {
        if (Body.Out[M].Indices.empty()) continue;
        Storage.push_back(std::move(Body.Out[M]));
        Parts.push_back(Storage.back().View(M));
    }
    return !Parts.empty();
}
}
