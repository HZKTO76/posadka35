// Компактный пятидверный кузов M150. Координаты UE в см, вперёд +X.
// Штамповки, стёкла и фонари разделены при построении, без обрезки донора.
#pragma once
#include "P35Niva.h"
#include "../../Posadka35/PosadkaMatizParts.h"

namespace PosadkaBake::Matiz
{
using namespace Niva;
inline constexpr double FrontAxle=105.75,RearAxle=-128.75,HubZ=26.6,Opening=32.;
inline constexpr double A=73.,B=-35.,C=-133.,End=166.,Back=-167.,Waist=96.,Eave=142.;
struct Shell : Niva::Car
{
    explicit Shell(int Part) : Niva::Car{false,Part} {}
    // Одна и та же скруглённая кромка на обеих сопряжённых панелях.
    // У стойки считаем расстояние поперёк ребра в горизонтальном
    // сечении, у водостока — в вертикальном. На поясе сдвиг нулевой.
    static Vec Roll(Vec P)
    {
        if (P.Z<=Waist || std::abs(P.Y)<48.) return P;
        const double S=P.Y<0. ? -1. : 1.;
        const bool Rear=P.X<0.;
        const double Direction=Rear ? 1. : -1.;
        const double T=std::clamp((P.Z-Waist)/(Eave-Waist),0.,1.);
        const auto Edge=ScreenPoint(Rear,1.,T);
        const double X=Direction*(P.X-Edge.X),Y=std::abs(P.Y)-Edge.Y;
        if (std::abs(X)<7. && std::abs(Y)<6.)
        {
            const double Width=Rear ? 3.2 : 2.45;
            const double D=std::max(0.,Width-std::abs(X+Y));
            const double Round=.68*D*D/(4.*Width)*Smooth(0.,.19,T)*Smooth(1.,.79,T);
            P.X+=Direction*Round;
            P.Y-=S*Round;
        }
        if (P.Z>137.)
        {
            const double D=std::max(0.,4.6-std::abs(Eave-P.Z+std::abs(P.Y)-54.));
            const double Radius=std::hypot(Eave-P.Z,std::abs(P.Y)-54.);
            const double Round=D*D/(4.*4.6)*Smooth(-8.,0.,X)*Smooth(5.,2.,Radius);
            P.Y-=S*.48*Round;
            P.Z-=.42*Round;
        }
        return P;
    }
    // Завал водостоков и плавный сход крыши к рамкам стёкол.
    static Vec Profile(Vec P)
    {
        P=Roll(P);
        const double Q=std::abs(P.Y);
        const double Rear=Smooth(-75.,-126.,P.X);
        const double Drop=2.15*Rear+3.05*Smooth(-36.,14.,P.X);
        const double Corner=3.15*std::pow(Q/56.,4.);
        P.Z-=Smooth(116.,146.,P.Z)*Drop+Smooth(116.,148.,P.Z)*Corner;
        P.Z-=.86*Smooth(136.,146.,P.Z)*Smooth(-115.,-130.,P.X);
        if (P.Z>119.)
        {
            // Общий радиус перегиба у рамок. Поправка плавно исчезает
            // на прямых участках листа, стоек и стёкол.
            const bool Front=P.X>0.;
            const double V=std::min(1.,Q/54.);
            const double Edge=ScreenPoint(!Front,.5+.5*V,1.).X;
            const double Span=Front ? 8.5 : 9.5;
            const double Slope=Front ? .34+.11*V*V : .43+.04*V*V;
            // На боковом окне нет стыка с крышей в сечении X=Edge.
            // Не продолжаем линию излома поперёк стекла и задней стойки.
            const double Radius=6.*Smooth(51.,56.5,Q);
            double Offset=std::abs(P.X-Edge);
            if (Offset<Radius) Offset=.5*(Radius+Offset*Offset/Radius);
            const double D=std::max(0.,Span-Offset)*Smooth(57.,54.,Q);
            P.Z-=Smooth(119.,134.,P.Z)*Slope*D*D/(4.*Span);
        }
        return P;
    }
    static double DeckZ(double X)
    {
        const double T=std::clamp((X-A)/(End-A),0.,1.);
        return Waist-34.*T*T*(.76+.24*T);
    }
    static double Half(double X,double Z)
    {
        const double D=std::hypot(X-(X>0 ? FrontAxle : RearAxle),Z-HubZ);
        return 73.6+1.15*(1.-Smooth(Opening+1.,Opening+6.,D))
            -5.8*Smooth(44.,20.,Z)-3.45*Smooth(70.,Waist,Z)
            -14.*Smooth(137.,End,X)-7.*Smooth(-157.+11.*Smooth(55.,83.,Z),Back,X);
    }
    static Vec Wrap(double X,double Y,double Z)
    {
        const double Bend=std::pow(std::abs(Y)/72.,3.3);
        return {X+Bend*(2.5*Smooth(-160.75+5.75*Smooth(50.,82.,Z),Back,X)-17.*Smooth(138.,End,X)),Y,Z};
    }
    static double Sill(double X)
    {
        return 5.1*Smooth(-128.,17.,X)*(1.-Smooth(28.,A,X));
    }
    static Vec SkinPoint(int S,double X,double Z,double Rise=0.)
    {
        return Wrap(X,S*(Half(X,Z)+Rise),Z-Sill(X)*Smooth(67.,Waist,Z));
    }
    static double DoorEdge(double Z)
    {
        return -93.+(C+93.)*Smooth(37.,77.,Z);
    }
    // Вдоль арки ряды листа расходятся от двух ветвей одной окружности.
    // Граница двери проходит в 3–4 см от арки, не меняя её радиуса.
    static std::vector<double> QuarterRows()
    {
        std::vector<double> Rows;
        for (int I=0;I<=22;++I) Rows.push_back(HubZ+Opening*std::sin(Pi*I/44.));
        for (int K=1;K<=38;++K) Rows.push_back(std::lerp(HubZ,Waist,K/38.));
        std::sort(Rows.begin(),Rows.end());
        return Rows;
    }
    void Quarter(int S)
    {
        const auto Rows=QuarterRows();
        const int Count=int(Rows.size())-1;
        const int Cut=int(std::lower_bound(Rows.begin(),Rows.end(),HubZ+Opening)-Rows.begin());
        for (int D:{-1,1})
        {
            const int W=D<0 ? 18 : 14;
            Grid(Paint,W,Count,Right*S,[&](double U,double T)
            {
                const int K=int(std::lround(T*Count));
                const double Z=Rows[K],H=Z-HubZ;
                const double Arc=K<Cut ? std::sqrt(Opening*Opening-H*H) : 0.;
                const double X=std::lerp(RearAxle-15.*Smooth(HubZ+Opening,78.,Z)+D*Arc,D<0 ? Back : DoorEdge(Z)-.18,U);
                return SkinPoint(S,X,Z);
            });
        }
    }
    // От торца фары к передней арке крыло и бампер проходят одну дугу.
    // Начальная касательная продолжает нос, конечная уходит вдоль борта.
    static constexpr double WingStart=FrontAxle+Opening,ApronTop=56.5;
    static Vec FrontCorner(int S,double U,double Z,bool Bumper)
    {
        const auto Front=[&](double Q){return Bumper ? Lip(false,Q,Z) : Fascia(false,Q,Z);};
        const auto P=Front(S);
        const auto Tangent=(P-Front(S*.998)).Unit();
        const double X=WingStart+(Bumper ? .63 : 0.);
        const double W=Half(X,Z);
        const double Side=Bumper ? std::min(74.58,W+.55+.14*BeltRoll(false,Z)) : W;
        const auto Tail=Bumper ? Vec{X,S*Side,Z} : SkinPoint(S,X,Z);
        const double V=1.-U;
        return P*(V*V*V)+(P+Tangent*9.82)*(3.*U*V*V)
             +(Tail+Forward*6.68)*(3.*U*U*V)+Tail*(U*U*U);
    }
    // Радиус выреза 320 мм при штатном колесе 266 мм. Подворот и внутренняя
    // часть ниши построены на тех же углах, что и граница внешнего листа.
    void Wing(int S,bool FrontSide)
    {
        const auto Axis=Right*S;
        const double Hub=FrontSide ? FrontAxle : RearAxle;
        const auto Rows=QuarterRows();
        const int HalfArc=FrontSide ? 22 : int(std::lower_bound(Rows.begin(),Rows.end(),HubZ+Opening)-Rows.begin());
        const auto ArcZ=[&](double U)
        {
            const int I=int(std::lround(2.*HalfArc*U));
            return FrontSide ? HubZ+Opening*std::sin(Pi*U) : Rows[std::min(I,2*HalfArc-I)];
        };
        const auto ArcX=[&](double U)
        {
            const double H=ArcZ(U)-HubZ;
            return Hub+(U<.5 ? -1. : 1.)*std::sqrt(std::max(0.,Opening*Opening-H*H));
        };
        const auto Sheet=[&](double L,double R,int N,bool Wheel)
        {
            const auto XAt=[&](double U){return Wheel ? ArcX(U) : std::lerp(L,R,U);};
            const auto Roll=[](double X){return 6.32*Smooth(A+.18,95.,X)*Smooth(End,136.,X);};
            Grid(Paint,N,38,Axis,[&](double U,double T)
            {
                double X=XAt(U);
                const double Z=std::lerp(Wheel ? ArcZ(U) : HubZ,DeckZ(X)-Roll(X),T);
                if (Wheel) X+=.142*Opening*(2.*U-1.+std::cos(Pi*U))*Smooth(.93,1.,U)*Smooth(34.,40.,Z)*Smooth(.97,.69,T);
                const auto P=SkinPoint(S,X,Z);
                if (L!=WingStart) return P;
                // Ниже пояса оставляем внутреннюю стенку за съёмным бампером.
                return P+(FrontCorner(S,1.-U,Z,false)-P)*Smooth(42.,ApronTop,Z);
            });
            Grid(Paint,N,15,Up,[&](double U,double T)
            {
                const double X=XAt(U),Z=DeckZ(X);
                const auto Edge=Bonnet(X,HoodEdge(X)+.16);
                const double D=Roll(X);
                const double Blend=Smooth(0.,3.,D);
                const double K=std::lerp(T,std::sin(T*Pi*.5),Blend);
                const double Y=std::lerp(Edge.Y,Half(X,Z-D),K);
                const double Fall=std::lerp(T*T,1.-std::cos(T*Pi*.5),Blend);
                auto P=Wrap(X,S*Y,std::lerp(Edge.Z,Z-D,Fall));
                P.X+=(1.-K)*(Edge.X-Wrap(X,Edge.Y,0.).X);
                if (L==WingStart)
                    P=P+(FrontCorner(S,1.-U,Z-D,false)-SkinPoint(S,X,Z-D))*K;
                return P;
            });
        };
        if (FrontSide)
        {
            Sheet(A+.18,Hub-Opening,2,false);
            Sheet(0,0,44,true);
            Sheet(WingStart,End,18,false);
        }
        else Quarter(S);
        for (int K=0;K<2;++K)
            Grid(K ? Dark : Paint,2*HalfArc,K ? 5 : 2,Forward,[&](double U,double T)
            {
                auto P=SkinPoint(S,ArcX(U),ArcZ(U));
                P.Y=S*(K ? std::lerp(S*P.Y-1.65,50.8,T) : S*P.Y-1.65*T);
                return P;
            });
        Grid(Dark,2*HalfArc,8,Axis,[&](double U,double T)
            {return Vec{ArcX(U),S*50.8,std::lerp(ArcZ(U),23.,T)};});
    }

    // Световые проёмы с увеличением кривизны возле крыши.
    static double PillarX(bool RearSide,double T)
    {
        // Стойка M150 выходит к крыше над задней осью. На боковой
        // проекции касательная постепенно ложится к водостоку.
        if (RearSide) return std::lerp(Back,-125.,T)-3.18*std::sin(Pi*T)-4.3*T*(1.-std::pow(T,6.));
        // Линия передней стойки без перегиба в месте посадки стекла.
        return std::lerp(A,10.,T)+3.8*std::sin(Pi*T)+2.8*T*(1.-std::pow(T,6.));
    }
    static double SideY(double X,double T)
    {
        return std::lerp(Half(X,Waist),54.,T)+2.6*std::sin(Pi*T);
    }
    static Vec Upper(int S,double X,double T,double Offset=0.)
    {
        const double FrontX=PillarX(false,T);
        const double Drop=Sill(X)-Sill(FrontX)*Smooth(B,FrontX,X);
        return Wrap(X,S*(SideY(X,T)+Offset),std::lerp(Waist-Drop,Eave,T));
    }
    // У M150 между задней дверью и стеклом пятой двери глухая стойка.
    static double RearPost(double T)
    {
        return C+7.8*T+9.3*std::pow(T,4.);
    }
    void Sail(int S)
    {
        // Переход от плеча крыла к крыше. Две продольные границы
        // берём прямо с проёмов, без повторного загиба заднего угла.
        const auto Post=[&](double U,double T)
        {
            const auto Edge=ScreenPoint(true,(S+1)*.5,T);
            const auto Door=Upper(S,RearPost(T)-.18,T);
            const auto Base=SkinPoint(S,std::lerp(Back,C-.18,U),Waist);
            const auto Chord=SkinPoint(S,Back,Waist)*(1.-U)+SkinPoint(S,C-.18,Waist)*U;
            // Поперечное скругление к канту двери с касательной вдоль
            // борта. У пояса оставляем точное сечение заднего крыла.
            auto P=Edge*(1.-U)+Door*U+(Base-Chord)*(1.-T);
            P.Y+=S*U*(1.-U)*T*(1.-T)*(9.-5.*U);
            return P;
        };
        Grid(Paint,22,24,Right*S,Post);
        // Тонкая щель между несъёмной боковиной и завальцовкой двери.
        Grid(Seal,2,24,Right*S,[&](double U,double T)
            {return Post(.003+.014*U,T)+Right*(S*.046);});
        Grid(Seal,2,24,Right*S,[&](double U,double T)
            {return Upper(S,RearPost(T)+U-.5,T,-.39);});
        if (S==1)
        {
            // Лючок у правой задней арки. Вся окантовка следует двойной кривизне крыла.
            const auto Door=[&](double U,double V,double Lift)
            {
                const auto F=[](double D){return D*(1.5-.5*D*D);};
                return SkinPoint(S,-141.7+6.58*F(U),70.5+6.45*F(V),Lift);
            };
            Oval(Seal,Right*S,.74,1.,.09,.086,Door);
            Oval(Paint,Right*S,.005,.876,.19,.115,Door);
        }
    }
    static double CentralPost(double T){return B-3.38*T;}
    template<class Aperture>
    void FramedWindow(Vec Outside,int W,Aperture At)
    {
        // Три ряда по ширине штамповки между ребром и резиной.
        // Контур резины и само стекло строятся штатным способом.
        const auto Lip=[&](double U,double V,double D)
        {
            return At(U,V,-1.,0.)*(1.-D)+At(U,V,0.,0.)*D;
        };
        for (int K=0;K<4;++K)
            Grid(Paint,K%2 ? 24 : W,2,Outside,[&](double U,double V)
            {
                const double A0=K==1 || K==2 ? 1.-U : U;
                const double B0=K==0 || K==3 ? 0. : 1.;
                return Lip(K%2 ? B0 : A0,K%2 ? A0 : B0,V*.60);
            });
        Window(Outside,W,[&](double U,double V,double Inset,double Lift)
        {
            return Inset<0. ? Lip(U,V,.60) : At(U,V,Inset,Lift);
        },Seal,24);
    }
    void SidePane(int S,bool RearSide)
    {
        FramedWindow(Right*S,32,[&](double U,double V,double Inset,double Lift)
        {
            const bool Edge=Inset<0.;
            const double Corner=.72*std::pow(V,7.)*std::pow(2.*U-1.,8.);
            const double T=Edge ? V : (std::lerp(1.21+.76*Inset,43.4-.76*Inset,V)-Corner)/46.;
            const double Gap=Edge ? .18 : 3.07+.74*Inset;
            double L=RearSide ? RearPost(T)+Gap : CentralPost(T)+Gap;
            double R=RearSide ? CentralPost(T)-Gap : PillarX(false,T)-(Edge ? 0. : 4.67+Inset);
            if (!Edge)
            {
                // Радиус верхнего заднего угла и малая фаска у нижней точки.
                const double Round=std::pow(V,7.);
                L+=(RearSide ? 5.9 : 3.2)*Round+1.3*std::pow(1.-V,10.);
                R-=(RearSide ? 3. : 6.35)*Round;
            }
            return Upper(S,std::lerp(L,R,U),T,Lift);
        });
        Grid(Seal,2,24,Right*S,[&](double U,double T)
            {return Upper(S,CentralPost(T)+(RearSide ? -1 : 1)*(.18+.21*U),T,.018-.55*U);});
    }
    static double RearHalf(double T)
    {
        return std::lerp(Half(Back,Waist),54.,T)+.82*std::sin(Pi*T);
    }
    static Vec ScreenPoint(bool RearSide,double U,double T,double Lift=0.)
    {
        const double X=PillarX(RearSide,T),Q=2.*U-1.,Arch=1.-Q*Q;
        if (RearSide)
        {
            // Хвост стекла остаётся на кривой пояса, верхняя кромка
            // переходит в крышу. Поперечная выпуклость плавно ослабевает.
            const double W=Half(Back,Waist);
            const double Bend=Wrap(Back,Q*W,Waist).X-Back;
            const double Y=Q*RearHalf(T);
            return {X+Bend*(1.-T)-3.*Arch-Lift,Y,
                    std::lerp(Waist,Eave,T)+Arch*T*3.9+Lift*.34};
        }
        auto P=Wrap(X,Q*SideY(X,T),std::lerp(Waist,Eave,T));
        P.X+=Lift*.62+Arch*std::lerp(8.55,3.3,T);
        P.Z+=Arch*std::lerp(.85,3.9,T)+Lift*.78;
        return P;
    }
    static Vec RearAperture(double U,double V,double Inset,double Lift)
    {
        if (Inset<0.) return ScreenPoint(true,U,V);
        const double Radius=1.95*std::pow(1.-V,12.)+4.62*std::pow(V,12.);
        const double Height=std::lerp(1.17+Inset,44.55-Inset,V);
        const double T=(Height+(1.-2.*V)*Radius*.19*std::pow(2.*U-1.,10.))/46.;
        const double Margin=(2.82+Inset+Radius)/(2.*RearHalf(T));
        return ScreenPoint(true,std::lerp(Margin,1.-Margin,U),T,Lift*.61);
    }
    static Vec FrontAperture(double U,double V,double Inset,double Lift)
    {
        if (Inset<0.) return ScreenPoint(false,U,V);
        // Габарит стекла вместе с чёрной окантовкой. Радиус угла
        // набирается и по ширине, и по скату передней стойки.
        const double R=1.68*std::pow(1.-V,10.)+3.22*std::pow(V,11.);
        const double H=std::lerp(.56+.61*Inset,44.91-.54*Inset,V);
        const double T=(H+.28*(1.-2.*V)*R*std::pow(2.*U-1.,12.))/46.;
        const double Inward=1.65+.86*Inset+R;
        const double W=SideY(PillarX(false,T),T);
        return ScreenPoint(false,.5+(U-.5)*(1.-Inward/W),T,.57*Lift);
    }
    void FrontWiper(double Foot,double Start,double Finish)
    {
        const auto At=[&](double T,double Depth)
        {
            return ScreenPoint(false,std::lerp(Start,Finish,T),.085+.036*T+.008*T*(1.-T),Depth);
        };
        const auto Root=ScreenPoint(false,Foot,.007,.71);
        Rod(Root-Up*1.1,Root+Up*.66,1.05,Black,12);
        const auto Elbow=ScreenPoint(false,Foot-.044,.064,1.62);
        Rod(Root+Up*.53,Elbow,.63,Seal);
        Rod(Elbow,At(.5,1.68),.46,Black);
        // Низкая опора щётки повторяет поперечную выпуклость стекла.
        for (int K=0;K<12;++K)
        {
            const double T=K/12.,Next=(K+1)/12.;
            Rod(At(T,.37),At(Next,.37),.36,Seal);
            Rod(At(T,.67),At(Next,.67),.41,Black);
        }
        for (int I:{-1,1}) Rod(At(.5,1.68),At(.5+I*.26,.68),.39,Black);
    }
    void Glazing(bool RearSide)
    {
        FramedWindow(Forward*(RearSide ? -1. : 1.),36,[&](double U,double V,double Inset,double Lift)
        {
            return RearSide ? RearAperture(U,V,Inset,Lift) : FrontAperture(U,V,Inset,Lift);
        });
        const auto Wiper=[&](double Foot,double Start,double Finish)
        {
            auto P=[&](double T)
            {
                return ScreenPoint(RearSide,std::lerp(Start,Finish,T),.126+.067*T,1.3);
            };
            const auto Root=ScreenPoint(RearSide,Foot,.012,1.);
            Rod(Root,P(.5),.48,Black);
            Rod(Root-Up*.98,Root+Up*.75,1.21,Barrel,12);
            for (int K=0;K<9;++K) Rod(P(K/9.),P((K+1)/9.),.62,Seal);
        };
        if (RearSide)
        {
            Wiper(.52,.107,.483);
            // Корпус привода и трапециевидная крышка гайки у оси щётки.
            const auto Pivot=ScreenPoint(true,.52,.021,1.16);
            Rod(Pivot+Forward*.75,Pivot-Forward*1.18,1.67,Black,16);
            Rod(Pivot-Forward*1.09,Pivot-Forward*1.54,1.23,Seal,16);
        }
        else { FrontWiper(.405,.065,.476); FrontWiper(.828,.49,.891); }
    }
    static Vec Canopy(double U,double V)
    {
        auto P=ScreenPoint(true,V,1.)*(1.-U)+ScreenPoint(false,V,1.)*U;
        const double H=1.-std::pow(2.*U-1.,4.);
        P.Z+=2.6*H*(1.-std::pow(2.*V-1.,4.));
        return P;
    }
    void Top()
    {
        Grid(Paint,38,36,Up,Canopy);
        for (int S:{-1,1})
        {
            // Утопленный водосток, без высоких багажных дуг.
            Grid(Seal,36,6,Up,[&](double U,double V)
            {
                auto P=Canopy(.018+.966*U,.5+S*(.426+.014*V));
                P.Z+=.09+.22*std::sin(Pi*V);
                return P;
            });
        }
    }
    void Aerial()
    {
        const auto Foot=Profile(Canopy(.84,.105));
        Box(Foot+Up*.41,{5.5,2.74,1.56},Black,.68);
        const Vec Tip{Foot.X-18.,Foot.Y,151.59};
        Rod(Foot+Up*.84,Tip,.138,Black);
        Rod(Tip-Up*.48,Tip+Up*.21,.241,Seal);
    }

    // Ободки, окрашенные вставки, отражатели. У каждой кольцевой
    // поверхности свои граничные нормали для узкого блика на ребре.
    template<class Shape>
    void Oval(Surface Mat,Vec N,double Inner,double Outer,double Start,double StopAt,Shape At,double Crown=0.)
    {
        Grid(Mat,44,4,N,[&](double U,double T)
        {
            const double A0=U*2.*Pi,R=std::lerp(Inner,Outer,T);
            return At(R*std::cos(A0),R*std::sin(A0),std::lerp(Start,StopAt,T)+Crown*T*(1.-T)*4.);
        });
    }
    void DoorLeaf(int S,bool RearSide)
    {
        auto Station=[&](double U,double Z)
        {
            return RearSide ? std::lerp(DoorEdge(Z)+.18,B-.18,U) : std::lerp(B+.18,A-.18,U);
        };
        Grid(Paint,30,38,Right*S,[&](double U,double T)
        {
            const double Z=std::lerp(HubZ,Waist,T);
            return SkinPoint(S,Station(U,Z),Z);
        });
        // Завальцовка на каждой половине зазора уходит внутрь двери.
        for (int I=0;I<2;++I)
            Grid(Barrel,3,38,Forward*(I ? 1. : -1.),[&](double U,double T)
            {
                const double Z=std::lerp(HubZ,Waist,T);
                const double X=Station(I,Z);
                return SkinPoint(S,X+(.16-.32*I)*U,Z,-4.77*U);
            });
        // Выдавка вдоль обеих дверей, концы в плоскости листа.
        Grid(Paint,32,9,Right*S,[&](double U,double T)
        {
            const double Z=46.+5.1*T-3.55*(RearSide ? U-1. : U);
            const double Fade=Smooth(0.,.18,RearSide ? U : 1.-U);
            return SkinPoint(S,Station(U,Z),Z,.049+.77*std::sin(Pi*T)*Fade);
        });
        const double X=RearSide ? -112. : -17.2;
        const auto Pocket=[&](double Y,double Z,double Depth)
        {
            return SkinPoint(S,X+Y*7.36,86.9+Z*4.48,Depth);
        };
        Oval(Seal,Right*S,.006,.94,.41,.53,Pocket);
        Oval(Black,Right*S,.903,1.05,.57,.027,Pocket,.24);
        Grid(Black,20,6,Right*S,[&](double U,double T)
        {
            const double Q=1.88*(U-.5),H=std::sqrt(1.-Q*Q);
            return Pocket(Q,H*(.095+.71*T),.6+.79*std::sin(Pi*T)*H);
        });
        if (!RearSide)
        {
            Rod(SkinPoint(S,X-10.8,85.4,-.2),SkinPoint(S,X-10.8,85.4,.85),1.11,Chrome,14);
            Box(SkinPoint(S,X-10.8,85.4,.86),{1.3,.3,.37},Seal);
            // Форточка передней двери, стойка неподвижного стекла и
            // короткая ножка зеркала, закреплённая на металле под стеклом.
            Grid(Seal,3,14,Right*S,[&](double U,double T)
            {
                const double H=.036+.401*T;
                return Upper(S,39.65+1.12*U-1.45*T,H,.28);
            });
            const auto Mount=[&](double U,double V,double D)
                {return SkinPoint(S,43.2+5.6*U,90.64+2.37*V,D);};
            Oval(Seal,Right*S,.01,1.,1.26,.009,Mount,.49);
            const auto Neck=SkinPoint(S,43.2,90.64,1.);
            Rod(Neck,Vec{43.,S*76.,101.15},2.03,Black,16);
            Rod(Neck,Neck+Vec{-.07,1.25*S,2.14},2.61,Seal,16);
            // Наружный угол корпуса ниже внутреннего. У стекла свой
            // тонкий уплотнитель и кольцо отбортовки.
            const auto Mirror=[&](double Y,double Z,double Depth)
            {
                const double W=Y*(1.36-.36*Y*Y);
                const double H=Z*(1.29-.29*Z*Z);
                return Vec{41.6+Depth-3.75*W,S*(79.48+9.28*W),105.17+6.59*H-1.12*W};
            };
            Oval(Black,Forward,.002,1.,8.79,.47,Mirror,1.64);
            Oval(Seal,Forward,.91,1.,-1.07,.47,Mirror,.41);
            Oval(Black,Forward*-1.,.845,.91,-.57,-1.07,Mirror);
            Oval(Chrome,Forward*-1.,.003,.85,-.81,-.54,Mirror);
        }
        SidePane(S,RearSide);
    }

    static Vec Fascia(bool RearSide,double U,double Z,double Offset=0.)
    {
        const double X=RearSide ? Back : End;
        auto P=Wrap(X,U*Half(X,Z),Z);
        if (RearSide) P.X-=3.*(1.-U*U)*Smooth(57.,Waist,Z);
        P.X+=(RearSide ? -1. : 1.)*Offset;
        return P;
    }
#include "P35MatizRear.inl"

    // Широкий пояс на окрашенных бамперах и узкая полка над фартуком.
    static double BeltRoll(bool RearSide,double Z)
    {
        const double TopZ=RearSide ? 60.7 : 56.5;
        const double Lower=RearSide ? 41.4 : 39.1;
        return 1.62*Smooth(Lower-2.4,Lower+3.,Z)*Smooth(TopZ,TopZ-6.,Z)
              -.48*Smooth(2.2,.15,std::abs(Z-Lower))-.63*Smooth(30.,23.,Z);
    }
    static double RearCut(double Z)
    {
        return -161.5+12.38*Smooth(32.,63.,Z);
    }
    static Vec Lip(bool RearSide,double Q,double Z,double Extra=0.)
    {
        const double T=Smooth(17.,37.,Z);
        const double Bulge=RearSide ? 6.13 : 5.81;
        const double Reach=Bulge-4.3*(1.-T)+BeltRoll(RearSide,Z);
        // Угол начинается на самом бампере, до вертикальной кромки крыла.
        if (RearSide)
        {
            const double K=Q*Q;
            return {Back-Reach-Extra+1.91*K+.81*K*K*K, Q*(57.4+Extra-2.36*(1.-T)),Z};
        }
        // Верхняя кромка под повторителями уходит под нос капота.
        // Ниже пояс постепенно оборачивается вокруг переднего крыла.
        const double Rolloff=Smooth(45.,ApronTop,Z);
        const double Nose=Reach-4.69*Rolloff;
        auto P=Fascia(false,Q,Z,(Nose+Extra)*(1.-.74*Q*Q)
                                -1.42*Q*Q*Smooth(56.5,46.,Z));
        P.Y+=Q*(2.2-1.47*Rolloff+Extra);
        return P;
    }
#include "P35MatizStyle.inl"
#include "P35MatizTurbo.inl"
    void Apron(bool RearSide,int Style)
    {
        if (Style==(RearSide ? PosadkaMatiz::TurboRear : PosadkaMatiz::TurboFront))
        {
            TurboApron(RearSide);
            return;
        }
        const auto N=Forward*(RearSide ? -1. : 1.);
        const double High=RearSide ? 60.7 : ApronTop;
        const double Low=RearSide ? 22.9 : 21.3;
        // Общая ширина и касательная в точке перехода на боковую часть.
        const auto Return=[&](int S,double U,double Z)
        {
            if (!RearSide) return FrontCorner(S,U,Z,true);
            const double X=RearCut(Z);
            const double Corner=9.06;
            const auto P=Lip(RearSide,S,Z);
            const auto D=(P-Lip(RearSide,S*.998,Z)).Unit();
            const auto EndPt=SkinPoint(S,X,Z,.55+.14*BeltRoll(RearSide,Z));
            const Vec Tail{X,S*std::min(74.58,std::abs(EndPt.Y)),Z};
            const double V=1.-U;
            return P*(V*V*V)+(P+D*Corner)*(3.*U*V*V)
                 +(Tail+N*((Tail.X-P.X)*.54))*(3.*U*U*V)+Tail*(U*U*U);
        };
        const bool Deep=!RearSide && Style==3;
        const bool Lowered=Style>0 && Style!=4;
        if (Deep) DeepFront(Low,High);
        else if (!RearSide) FactoryFront(Low,High,Style==0);
        else Grid(Paint,64,44,N,[&](double U,double T)
        {
            const double Q=2.*U-1.,Z=std::lerp(Low,High,T);
            return Style ? Lip(true,Q,Z) : StockFace(true,Q,Z);
        });
        if (Style==0) RubStrip(RearSide,Return);
        if (Lowered) Skirt(RearSide,Style,Low,Return);
        for (int Sign:{-1,1}) if (Sign>0 || !Lowered)
            Grid(Paint,64,5,Up*Sign,[&](double U,double T)
            {
                const double Q=2.*U-1.,Z=Sign==1 ? High : Low;
                const auto P=Lip(RearSide,Q,Z);
                if (Sign<0) return P-N*(4.7*T)-Up*(.36*std::sin(Pi*T));
                const double Edge=RearSide ? 57.4/Half(Back,High+.11) : 1.;
                const double V=1.-std::cos(.5*Pi*T);
                return P*(1.-V)+Fascia(RearSide,Q*Edge,High+.11)*V+Up*((RearSide ? .54 : .21)*std::sin(Pi*T));
            });
        for (int S:{-1,1})
        {
            Grid(Paint,18,44,Right*S,[&](double U,double T)
                {return Return(S,U,std::lerp(Low,High,T));});
            Grid(Seal,4,22,Right*(-S),[&](double U,double T)
                {return Return(S,1.,std::lerp(Low,High,T))-Right*(S*U*10.);});
            Grid(Paint,18,RearSide ? 4 : 5,Up,[&](double U,double T)
            {
                const auto R=Return(S,U,High);
                if (RearSide)
                {
                    const double V=1.-std::cos(.5*Pi*T);
                    auto Inside=Return(S,U,High);
                    Inside.X+=3.26*(1.-U*U);
                    Inside.Y-=S*2.6*U;
                    return R*(1.-V)+Inside*V+Up*(.11*V+.54*std::sin(Pi*T));
                }
                const double V=1.-std::cos(.5*Pi*T);
                return R*(1.-V)+FrontCorner(S,U,High+.11,false)*V+Up*(.21*std::sin(Pi*T)*(1.-U*U));
            });
        }
        if (RearSide)
        {
            if (Style==3) { TailTrim(); return; }
            // У задней юбки пять неглубоких рёбер под штампованной полкой.
            for (int K=-2;K<=2;++K)
                Grid(Paint,6,12,N,[&](double U,double T)
                {
                    const double H=.06+.52*std::sin(Pi*U)*Smooth(1.,.47,T);
                    return Lip(true,K*.219+(U-.5)*.084,Low+7.25*T,H);
                });
            return;
        }
        // Плоская рамка номера опирается на криволинейную подложку.
        const auto Mount=[&](double Y,double Z,double T)
        {
            const double Q=Y/(Half(End,Z)+2.2);
            const auto P=Deep ? DeepFace(Q,Z) : Lip(false,Q,Z);
            return Vec{std::lerp(P.X-.14,173.62,T),Y,Z};
        };
        for (int S:{-1,1})
        {
            Grid(Black,32,2,Up*S,[&](double U,double T)
                {return Mount(26.*(2.*U-1.),42.6+5.82*S,T);});
            Grid(Black,16,2,Right*S,[&](double U,double T)
                {return Mount(26.*S,42.6+5.82*(2.*U-1.),T);});
        }
        Number(false,174.75,42.6);
        if (Deep || Style==0) return;
        for (int S:{-1,1})
        {
            // Противотуманные фары утоплены в вытянутые боковые ниши.
            const auto Vent=[&](double U,double V,double Rise)
                {return Lip(false,(.817+U*.141)*S,30.52+4.79*V+.68*U,Rise);};
            if (Style==4)
            {
                Oval(Paint,N,.96,1.19,1.53,.039,Vent,.36);
                Oval(Seal,N,.73,.96,.26,1.53,Vent);
                Oval(Dark,N,.004,.73,.18,.26,Vent);
                continue;
            }
            Oval(Paint,N,.966,1.182,1.2,.039,Vent,.38);
            Oval(Seal,N,.004,1.,.86,.93,Vent);
            const auto Spot=[&](double U,double V,double Rise)
                {return Vent(.117+U*.385,V*.776,Rise);};
            Oval(Barrel,N,.92,1.08,1.85,1.13,Spot);
            Oval(Chrome,N,.014,.938,1.23,1.91,Spot,-.18);
            Oval(White,N,.008,.272,2.21,1.63,Spot);
            Oval(Lens,N,.002,1.,2.64,1.92,Spot,.14);
        }
    }

    void Silencer()
    {
        // Банка закреплена под полом. После потери заднего бампера
        // выпуск и завальцованный торец патрубка остаются на кузове.
        constexpr Surface Galvanized{1,0x434038,.51f,.62f};
        Box({-137.,-36.8,17.34},{41.,17.2,10.6},Galvanized,4.19);
        Rod({-88.,-27.,17.9},{-118.,-36.8,17.4},2.12,Barrel,14);
        Rod({-156.,-36.8,17.94},{-172.2,-36.8,17.94},2.23,Galvanized,28);
        const auto Tube=[](double U,double V,double Depth)
            {return Vec{-172.2-Depth,-36.8+2.23*U,17.94+2.23*V};};
        Oval(Black,Forward*-1.,.003,.914,-2.37,0.,Tube);
        Oval(Steel,Forward*-1.,.914,1.,.0,.0,Tube,.114);
    }
    void Fixed()
    {
        Top();
        Silencer();
        Glazing(false);
        Box({-14.,0,23.5},{288.,101.,3.},Barrel);
        Box({-10.,0,24.},{164.,133.,2.},Felt);
        Box({79.,0,59.},{1.45,100.,70.},Barrel);
        Box({-132.,0,62.},{59.,103.,2.},Felt);
        Box({-103.,0,43.},{2.,101.,37.},Felt);
        for (int S:{-1,1})
        {
            Wing(S,false);
            Sail(S);
            CornerLamp(S);
            RearCheek(S);
            Box({-120.,55.*S,75.},{64.,8.,23.},Felt,2.15);
            for (int Post=0;Post<3;++Post)
                Grid(Seal,2,32,Right*S,[&](double U,double T)
                {
                    const double Z=std::lerp(HubZ,Waist,T);
                    const double X=Post==0 ? A : Post==1 ? B : DoorEdge(Z);
                    return SkinPoint(S,X+1.5*(U-.5),Z,-.81);
                });
            Rod({-93.,65.*S,26.},{72.,65.*S,26.},2.2,Barrel);
            Box({S*6.,S*46.,21.},{240.,6.,7.},Barrel);
        }
        Box({-74.,0.,16.32},{44.,32.,11.44},Barrel,3.5);
    }

#include "P35MatizFront.inl"
#include "P35MatizPrint.inl"
#include "P35MatizWide.inl"

    void Generate(int Style=0)
    {
        const bool WideBack=Panel==0 && Style>=2;
        const bool WideFront=PosadkaMatiz::FrontTrim(Panel) && Style>=3;
        if (WideBack) Style-=2;
        if (WideFront) Style=Style==4 ? 2 : 0;
        if (Has(0)) {Fixed(); Cowl();}
        if (Has(1)) HoodLeaf();
        if (Has(2)) Apron(false,Style);
        if (Has(3)) Apron(true,Style);
        if (Has(4))
            for (int S:{-1,1}) Box({117.,S*49.8,34.},{12.,2.55,4.25},Barrel,.81);
        if (Has(7)) Intake();
        if (Has(14)) Trunk();
        for (int I=0;I<2;++I)
        {
            const int S=2*I-1;

            if (Has(8+I))
            {
                Wing(S,true);
                const auto Repeat=[&](double U,double V,double D)
                    {return SkinPoint(S,91.+U*3.7,80.+V*1.96,D);};
                Oval(Seal,Right*S,.02,1.13,.46,.08,Repeat);
                Oval(Amber,Right*S,.02,1.,1.23,.56,Repeat);
            }
            if (Has(10+I)) DoorLeaf(S,false);
            if (Has(12+I)) DoorLeaf(S,true);
        }
        Form();
        if (Style && (Panel==1 || (Panel>=8 && Panel<=13))) Vinyl(Style);
        if (Style && Has(14))
        {
            if (Style==PosadkaMatiz::TurboWing) TurboSpoiler();
            else HatchSpoiler(Style);
        }
        if (Has(0)) Aerial();
        if (Panel==0 && Style==1) RoofRails();
        if (WideBack) for (int S:{-1,1}) {ArchTrim(S,true); TurboSill(S);}
        if (WideFront)
        {
            if (Panel==1) HoodVents();
            else ArchTrim(Panel==8 ? -1 : 1,false);
        }
        for (int I:{0,1}) if (Has(5+I)) RoundLight(I*2-1,Style);
    }
};

inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Style=0)
{
    if (Panel< -1 || Panel>=PosadkaMatiz::PanelCount || Parts.size()!=Storage.size() || Style<0) return false;
    if (Style>=PosadkaMatiz::Variants(Panel)) return false;
    Shell CarBody(Panel);
    CarBody.Generate(PosadkaMatiz::Effective(Panel,Style));
    if (!CarBody.Valid) return false;
    Storage.clear();
    Parts.clear();
    for (unsigned Id:{17,1,2,3,4,5,18})
    {
        if (CarBody.Out[Id].Indices.empty()) continue;
        Storage.push_back(std::move(CarBody.Out[Id]));
        Parts.push_back(Storage.back().View(Id));
    }
    return !Parts.empty();
}
}
