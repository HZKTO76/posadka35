// Daewoo Lanos T100, пятидверный хетчбэк. Размеры в сантиметрах UE.
// База 252, кузов 407,4 × 167,8 × 143,2. Двери, проёмы и стекло
// вычисляются на одном каркасе как для панелей, так и для цельной машины.
#pragma once
#include "P35Niva.h"

namespace PosadkaBake::LanosNose
{
using namespace Niva;
inline constexpr Surface Seat{1,0x040405,.72f,.01f},Obsidian{1,0x121518,.36f,.34f},Graphite{1,0x22282c,.39f,.53f},
    Wire{1,0x42494e,.32f,.49f},Nickel{1,0x91999d,.27f,.84f},Silver{1,0xd1d4d6,.19f,.88f},
    Foil{1,0xe6e8e6,.16f,.76f},Guide{1,0xdde8eb,.18f,.25f},
    Copper{1,0x992b01,.24f,.4f},Cherry{1,0x9a0603,.31f,.24f},Enamel{1,0x061022,.20f,.25f};

}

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
    static double Bend(double X)
    {
        if (X>=-End+12.) return (X>0 ? -17. : 8.)*Turn(X);
        // Касательная наружной четверти повторяет дугу под задним
        // фонарём. Поправка и её производная сходят к нулю до арки.
        const double D=X+End;
        return 8.*Turn(X)-.284*D*std::pow(1.-D/12.,2.);
    }
    static double Curl(double X,double Z)
    {
        const double T=std::clamp((Z-83.)/9.,0.,1.);
        return 2.8*T*T*Smooth(-171.,-End,X);
    }
    static Vec PillarSlope(int S,double X)
    {
        constexpr double H=.00001;
        const double Q=(C-X)/(C+End);
        const auto D=Upper(S,std::lerp(BackCut(H),Post(true,H),Q),H)-Upper(S,X,0.);
        return D*(1./D.Z);
    }
    // У кромок двух сеток односторонние разности дают разные блики.
    // Берём производные по общему сечению крыла и стойки.
    static void ShoulderNormal(FVertex& V,int S,double X)
    {
        const auto Along=Upper(S,X+.001,0.)-Upper(S,std::max(-End,X-.001),0.);
        const auto N=PillarSlope(S,X).Cross(Along).Unit()*S;
        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
    }
    static Vec Skin(int S,double X,double Z,double Lift=0.)
    {
        Vec P{X+Bend(X)+Curl(X,Z),S*(Half(X,Z)+Lift),Z+Rise(X)*Smooth(64.,Waist,Z)};
        if (X<C && Z>Waist-7. && Z<Waist)
        {
            // Последние 70 мм крыла заворачиваются к стеклу касательно
            // стойке. Ведём образующую с постоянной долей ширины стойки.
            constexpr double H=.00001;
            const auto D=PillarSlope(S,X);
            const double T=(Z-Waist+7.)/7.,W=(Z-Waist)*T*T*T;
            const double Rate=(Curl(X,Waist)-Curl(X,Waist-H))/H;
            P.X+=W*(D.X-Rate)*Smooth(C-Gap,-145.,X);
            P.Y+=W*D.Y;
        }
        return P;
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
            const int Height=Rows+(Back ? 48 : 20);
            const int Width=Back && D<0 ? 64 : 22;
            Grid(Paint,Width,Height,Right*S,[&](double U,double T)
            {
                const int K=int(std::lround(T*Height));
                const double Phi=.5*Pi*std::min(K,Rows)/Rows;
                const double V=std::max(K-Rows,0)/20.;
                const double Start=Hub+D*Opening*std::cos(Phi);
                const double Base=HubZ+Opening*std::sin(Phi);
                const double Z=!Back ? std::lerp(Base,Waist,V) : K<=Rows+20 ?
                    std::lerp(Base,Waist-7.,V) : Waist-7.+.25*(K-Rows-20);
                const double Limit=Back ? (D<0 ? -End : DoorCut(Z)-Gap) : (D<0 ? A+Gap : End);
                const double X=std::lerp(Start,Limit,U);
                return Skin(S,X,Back ? Z : std::lerp(Base,Deck(X)-Roll(X),V));
            });
            if (Back)
            {
                auto& Metal=Out[Paint.Id].Vertices;
                for (int I=0;I<=Width;++I)
                    ShoulderNormal(Metal[Metal.size()-Width-1+I],S,
                                   std::lerp(Hub,D<0 ? -End : C-Gap,double(I)/Width));
            }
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
        // Задняя стенка передней облицовки составная. Глубокая часть
        // подкрылка закреплена в арке и остаётся с крылом при отрыве.
        Grid(Barrel,2,36,Forward*-1.,[&](double U,double T)
        {
            const double Z=std::lerp(LowLip(false),UpperLip(false),T);
            const double Inset=std::lerp(FrontReturn(Z,LowLip(false))+.22,11.,U);
            return Corner(false,S,1.,Z)-Right*(S*Inset)+Forward*(.38+.64*U);
        });
        const auto Repeater=[&](double U,double V,double D)
            {return Skin(S,94.+4.5*Round(U),74.+2.03*Round(V),D);};
        Ring(Black,Right*S,.84,1.12,.55,.04,Repeater);
        Ring(Amber,Right*S,.004,.94,1.01,.56,Repeater,.12);
    }

    // Сечение задней двери заворачивается на борт. У стойки радиус
    // больше, чем у нитей обогрева по оси машины.
    static double Post(bool Back,double T)
    {
        return Back ? std::lerp(-End,-131.,T)+5.0*std::sin(Pi*T) :
                      std::lerp(A,6.,T)+3.6*std::sin(Pi*T);
    }
    static double Divider(double T) {return B-6.8*T;}
    static double BackCut(double T) {return C+2.55*T+27.9*std::pow(T,2.65);}
    static double Crown(double X)
    {
        const double T=(X+62.5)/68.5;
        return Eave-3.92*T*T-2.12*std::pow(T,4.);
    }
    static Vec Upper(int S,double X,double T,double Lift=0.)
    {
        // Образующие идут до тех же точек, что и торец крыла (T=0)
        // и водосток (T=1). Положение торца меняется непрерывно по высоте.
        const double L=Post(true,T),R=Post(false,T);
        const double Q=std::max(0.,(BackCut(T)-X)/(BackCut(T)-L));
        const double Base=std::lerp(C,-End,Q);
        const double Shoulder=(1.-Q*Q)*8.6*T*std::pow(1.-T,5.);
        const double Y=std::lerp(Half(Base,Waist),60.5,T)+2.46*std::sin(Pi*T)+Shoulder;
        const double X0=std::lerp(-131.,6.,(X-L)/(R-L));
        const double Z=std::lerp(Waist+Rise(X),Crown(X0),T)+3.4*std::sin(Pi*T);
        return {X+(Bend(Base)+Curl(Base,Waist))*(1.-T),S*(Y+Lift),Z};
    }
    static Vec Screen(bool Back,double U,double T,double Lift=0.)
    {
        const double Q=2.*U-1.,Bow=1.-Q*Q;
        const auto E=Upper(1,Post(Back,T),T);
        // Пояс и крыша имеют общие рёбра со стекольной рамкой.
        // В середине стекла плечо уходит вперёд, плоскость не ломается.
        const double Radius=Back ? std::lerp(8.,3.,T)+(8.+Q*Q)*std::sin(Pi*T)
                                 : std::lerp(9.5,4.,T);
        const double Drop=Bow*(std::lerp(Back ? 1.5 : 2.,5.6,T)+2.18*T*Q*Q*(1.+Q*Q));
        return {E.X+(Back ? -1. : 1.)*(Bow*Radius+.6*Lift),Q*E.Y,E.Z+Drop+.8*Lift};
    }
    static Vec Roof(double U,double T)
    {
        auto P=Screen(true,T,1.)*(1.-U)+Screen(false,T,1.)*U;
        P.Z+=Crown(std::lerp(-131.,6.,U))-Crown(6.);
        return P;
    }
    static Vec Pane(bool Back,double U,double V,double Edge,double Lift)
    {
        if (Edge<0.)
        {
            // Вальцованная кромка накрывает проём с зазором у крыла.
            // На передней стойке оставляем общий край с дверью.
            if (Back) return Screen(true,.003+.994*U,.005+.988*V);
            return Screen(false,U,V+.005*(1.-V)*(1.-std::pow(2.*U-1.,8.)));
        }
        const double Q=2.*U-1.;
        const double R=Back ? 10.6*std::pow(1.-V,4.)+10.1*std::pow(V,4.)
                            : 4.7*std::pow(1.-V,5.)+6.1*std::pow(V,5.);
        const double T=std::lerp((Back ? .021 : .049)+.012*Edge,.975-.012*Edge,V)
            +.0023*(1.-2.*V)*R*std::pow(Q,8.);
        const double Margin=((Back ? 1.32 : 2.04)+Edge+R)/(2.*Upper(1,Post(Back,T),T).Y);
        return Screen(Back,std::lerp(Margin,1.-Margin,U),T,.68*Lift);
    }
    void GlassArea(bool Back)
    {
        const auto N=Forward*(Back ? -1. : 1.)+Up;
        Window(N,104,[&](double U,double V,double Edge,double Lift)
            {return Pane(Back,U,V,Edge,Lift);},Black,64);
        if (Back)
        {
            // Каждая нить идёт по поверхности стекла. Крайние точки
            // входят в шины даже в закруглённых углах.
            for (int K=0;K<14;++K)
                Grid({1,0x4d281a,.34f,.41f},80,1,N,[&](double U,double T)
                    {return Pane(true,.039+.922*U,.114+.059*K+.00125*T,2.68,-.025);});
            for (double D:{-1.,1.})
                Grid(Barrel,1,48,N,[&](double U,double T)
                    {return Pane(true,.5+D*(.46+.005*U),.095+.81*T,2.68,-.005);});
        }
        for (int K=0;K<(Back ? 1 : 2);++K)
        {
            const double Start=Back ? .139 : .067+.44*K;
            const auto At=[&](double T,double Lift)
                {return Screen(Back,Start+(Back ? .36 : .415)*T,Back ? .215-.107*T : .119+.043*T,Lift);};
            const auto Foot=Screen(Back,Back ? .5 : Start+.351,Back ? .019 : .029,.25);
            const Vec Axis=N.Unit();
            Rod(Foot-Axis*.5,Foot+Axis*1.34,1.09,Seal,20);
            Rod(Foot+Axis*1.34,Foot+Axis*1.84,.81,Barrel,16);
            Rod(Foot+Axis*1.59,At(.51,1.5),.54,Black,12);
            for (int I=0;I<24;++I) Rod(At(I/24.,.375),At((I+1)/24.,.375),.36,Dark);
            for (int J:{-1,1})
            {
                const double T=.51+J*.23;
                Rod(At(.51,1.5),At(T,.96),.29,Black);
                for (int I:{-1,1}) Rod(At(T,.96),At(T+I*.147,.41),.198,Seal);
            }
        }
    }
    void SidePane(int S,bool Back)
    {
        Window(Right*S,56,[&](double U,double V,double Inset,double Lift)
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
        },Black,64);
        Grid(Black,8,64,Right*S,[&](double U,double T)
            {return Upper(S,Divider(T)+(Back ? -1 : 1)*(Gap+4.61*U),T,.19+.26*std::sin(Pi*U));});
        if (Back)
        {
            // Чёрный угол за опускным стеклом и вертикальная направляющая.
            Grid(Black,12,42,Right*S,[&](double U,double V)
            {
                const double T=.043+.831*V;
                const double X0=BackCut(T)+1.09+5.52*std::pow(V,6.);
                const double W=1.85+11.94*(1.-V*V);
                return Upper(S,X0+W*U,T,.39+.14*std::sin(Pi*U));
            });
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
    // У поворотника поверхность уходит за угол крыла. Направление
    // обхода задаётся порядком параметров, а не одной осью для всей фары.
    template<class Sample>
    void Patch(Surface Mat,int W,int H,int Sign,Sample At)
    {
        const auto A0=At(0.,0.);
        const auto N=(At(1./W,0.)-A0).Cross(At(0.,1./H)-A0);
        Grid(Mat,W,H,N*Sign,At);
    }
    static void Tint(FVertex& V,Surface Mat)
    {
        V.Color[0]=std::uint8_t(Mat.RGB>>16);
        V.Color[1]=std::uint8_t(Mat.RGB>>8);
        V.Color[2]=std::uint8_t(Mat.RGB);
        V.UV[0]=-12.f-Mat.R;
        V.UV[1]=-12.f-Mat.M;
    }
    struct Moulding {double R,D;Surface Mat;};
    template<class Sample,std::size_t Count>
    void Profile(int Sign,int W,Sample At,const Moulding (&Rows)[Count])
    {
        auto& M=Out[1];
        const auto Start=M.Vertices.size();
        Patch(Black,W,int(Count)-1,Sign,[&](double U,double V)
        {
            const auto L=Rows[std::lround((Count-1)*V)];
            return At(L.R*std::cos(2.*Pi*U),L.R*std::sin(2.*Pi*U),L.D);
        });
        for (auto J=Start;J<M.Vertices.size();++J)
            Tint(M.Vertices[J],Rows[(J-Start)/(W+1)].Mat);
    }

    // Общая вершина на оси исключает полюс из совпадающих треугольников.
    // Для стекла и излучателя задаём непрерывные плоские UV без шва.
    template<class Sample>
    void Disc(Surface Mat,int Sign,int W,int H,Sample At)
    {
        auto& M=Out[Mat.Id];
        const auto Start=M.Vertices.size();
        const auto UV=[&](double U,double V)
        {
            const double R=1.-.963*V;
            return Vec{R*std::cos(2.*Pi*U),R*std::sin(2.*Pi*U),R};
        };
        Patch(Mat,W,H,Sign,[&](double U,double V)
        {
            const auto P=UV(U,V);
            return At(P.X,P.Y,P.Z);
        });
        if (Mat.Id!=1) for (auto J=Start;J<M.Vertices.size();++J)
        {
            const auto K=J-Start;
            const auto P=UV(double(K%(W+1))/W,double(K/(W+1))/H);
            M.Vertices[J].UV[0]=float(.5+.5*Sign*P.X);
            M.Vertices[J].UV[1]=float(.5-.5*P.Y);
        }
        const auto Centre=Id(M.Vertices.size());
        auto C0=M.Vertices.back();
        const auto P=At(0.,0.,0.);
        const auto N=(At(.001,0.,.001)-P).Cross(At(0.,.001,.001)-P).Unit()*Sign;
        C0.Position[0]=float(P.X); C0.Position[1]=float(P.Y); C0.Position[2]=float(P.Z);
        C0.Normal[0]=float(N.X); C0.Normal[1]=float(N.Y); C0.Normal[2]=float(N.Z);
        if (Mat.Id!=1) C0.UV[0]=C0.UV[1]=.5f;
        M.Vertices.push_back(C0);
        for (Id I=Centre-W-1;I+1<Centre;++I)
            M.Indices.insert(M.Indices.end(),{Centre,I+Id(Sign>0),I+Id(Sign<0)});
    }

    // Та же линия посадки, что у Shell::Light. До Y=68 см отсчёт
    // вылета идёт от маски. Далее его направление переходит в боковое.
    static Vec Beam(int S,double U,double V,double D)
    {
        const double X=U*(1.11-.11*U*U),Y=51.31+17.39*X+2.98*V+15.1*X*X*Smooth(0.,1.,X);
        const double Z=61.4+1.83*X+(7.76+.19*X)*V*(1.27-.27*V*V);
        if (Y<=68.) return Mask(false,S*Y,Z,D)+Right*(S*.28*D*Smooth(54.,68.,Y));
        const double Station=Lanos::End-1.53*(Y-68.),W=Smooth(68.,79.,Y);
        return Skin(S,Station,Z,D*(.28+.72*W))+Forward*(D*(1.-W));
    }

    template<class Sample>
    void Mirror(int S,Sample At,double Inside,double Depth,int Flutes)
    {
        using namespace LanosNose;
        auto& M=Out[1];
        const auto Start=M.Vertices.size();
        const int W=Flutes*2;
        Patch(Chrome,W,10,S,[&](double U,double V)
        {
            const double R=std::lerp(1.,Inside,V),A0=2.*Pi*U;
            const double Facet=std::cos(Flutes*A0)*std::cos(5.*Pi*V);
            return At(R*std::cos(A0),R*std::sin(A0),Depth+.62*R*R+.059*Facet);
        });
        for (auto J=Start;J<M.Vertices.size();++J)
        {
            const int I=int(J-Start);
            Tint(M.Vertices[J],(I%(W+1)+I/(W+1)/2)%2 ? Nickel : Foil);
        }
    }

    void Reflector(int S,bool Main,bool Sport)
    {
        using namespace LanosNose;
        const auto Cell=[&](double U,double V,double D)
        {
            return Beam(S,(Main ? -.363 : .216)+(Main ? .322 : .156)*U,(Main ? .618 : .498)*V,D);
        };
        const bool Projector=Main && Sport;
        const Surface Edge=Sport ? Graphite : Chrome;
        const Moulding Cup[]={{1.04,.32,Black},{1.031,1.04,Edge},{.996,1.33,Silver},
            {.952,1.38,Edge},{.915,1.22,Nickel},{.87,1.09,Steel}};
        Profile(S,56,Cell,Cup);
        if (Projector)
        {
            const Moulding Bezel[]={{.919,1.19,Graphite},{.88,1.24,Obsidian},{.826,1.63,Wire},
                {.782,1.76,Nickel},{.75,1.79,Foil},{.701,1.74,Steel},{.683,1.58,Black},
                {.617,1.43,Dark},{.589,1.59,Chrome},{.57,1.68,White},
                {.53,1.65,Nickel},{.491,1.52,Black},{.46,1.13,Seal}};
            Profile(S,64,Cell,Bezel);
            Disc(Lamp,S,48,9,[&](double U,double V,double R)
                {return Cell(U*.487,V*.487,1.34+.94*std::sqrt(1.-.96*R*R));});
        }
        else
        {
            Mirror(S,Cell,.61,.55,Main ? 28 : 20);
            Disc(Lamp,S,40,6,[&](double U,double V,double R)
                {return Cell(U*.718,V*.718,.87+.35*R*R);});
            const Moulding Cap[]={{.21,.78,Steel},{.227,1.31,Nickel},{.204,1.53,Foil},{.166,1.56,Chrome}};
            Profile(S,24,Cell,Cap);
            Disc(Silver,S,24,3,[&](double U,double V,double R)
                {return Cell(U*.166,V*.166,1.56+.14*(1.-R*R));});
            // Ножка экрана лампы закреплена на нижней части отражателя.
            Patch(Nickel,3,5,S,[&](double U,double V)
                {return Cell((U-.5)*.084,-.98+.86*V,1.36+.052*std::sin(Pi*U));});
        }
    }

    void Indicator(int S,bool Sport,bool Factory)
    {
        using namespace LanosNose;
        const auto Bay=[&](double U,double V,double D)
            {return Beam(S,.646+.217*U,.016+.449*V,D);};
        const Moulding Cup[]={{1.027,.35,Dark},{1.01,1.08,Sport ? Graphite : Nickel},
            {.97,1.24,Chrome},{.934,1.25,Sport ? Wire : Silver},{.88,1.16,Nickel}};
        Profile(S,48,Bay,Cup);
        Mirror(S,Bay,.16,.59,22);
        const auto Bulb=[&](double U,double V,double D){return Bay(-.094+.303*U,.384*V,D);};
        const Moulding Socket[]={{1.1,.54,Black},{1.06,1.19,Chrome},{.91,1.26,Steel},{.88,1.19,Copper}};
        Profile(S,32,Bulb,Socket);
        Disc(Amber,S,32,6,[&](double U,double V,double R)
            {return Bulb(.913*U,.913*V,1.16+.77*std::sqrt(1.-.971*R*R));});
        if (Factory)
        {
            // Янтарная вставка под прозрачным колпаком. Отражатель
            // просвечивает между рёбрами на наружной дуге.
            constexpr Surface Honey{1,0xea7607,.235f,.16f},TurnLip{1,0x883005,.32f,.23f};
            const Moulding Rim[]={{1.005,1.18,TurnLip},{.986,1.48,Copper},{.928,1.52,Honey}};
            Profile(S,64,Bay,Rim);
            Disc(Honey,S,72,14,[&](double U,double V,double R)
                {return Bay(.952*U,.952*V,1.99-.51*R*R);});
            for (int I=-10;I<=10;++I)
            {
                const double AxisU=I*.085,H=std::sqrt(.811-AxisU*AxisU);
                Patch(I%3 ? Amber : Copper,4,24,S,[&](double U,double V)
                {
                    const double Y=AxisU+.058*(U-.5),Z=H*(2.*V-1.);
                    return Bay(Y,Z,2.002-.555*(Y*Y+Z*Z)+.057*std::sin(Pi*U));
                });
            }
            return;
        }
        for (int I=-6;I<=6;++I)
        {
            const double Y=I*.127,H=std::sqrt(.81-Y*Y);
            Patch(White,2,20,S,[&](double U,double V)
            {
                const double Z=H*(2.*V-1.);
                return Bay(Y+.031*(U-.5),Z,1.49+.049*std::sin(Pi*U)+.51*Smooth(.52,.13,Y*Y+Z*Z));
            });
        }
    }

    void Light(int S,int Style=0)
    {
        using namespace LanosNose;
        const auto At=[&](double U,double V,double D){return Beam(S,U,V,D);};
        const bool Sport=Style==2;
        const Surface Accent=Sport ? Obsidian : Nickel;
        Disc(Sport ? Black : Steel,S,72,10,[&](double U,double V,double R)
            {return At(.993*U,.993*V,.29+.29*R*R);});
        // Посадочная часть опускается под кромку крыла и несущей
        // панели. Снаружи остаётся только скруглённый поясок резины.
        const Moulding Edge[]={{1.026,-.10,Seat},{1.026,.09,Dark},{1.012,.43,Seal},{.994,.87,Black},
            {.982,1.38,Barrel},{.971,1.62,Accent},{.955,1.72,Accent},{.937,1.68,Black},
            {.929,1.33,Graphite},{.909,1.29,Accent},{.864,.83,Accent},{.841,.45,Seal}};
        Profile(S,96,At,Edge);
        Reflector(S,true,Sport);
        Reflector(S,false,Sport);
        Indicator(S,Sport,!Style);
        // Узкий световод в нижнем канале чёрной маски, под общей линзой.
        if (Sport)
        {
            for (int K:{0,1})
                Patch(K ? Guide : Graphite,52,4,-S,[&](double U,double V)
                {
                    const double R=.802+(V-.5)*(K ? .041 : .081);
                    const double A0=Pi*std::lerp(1.172,1.823,U);
                    const double D=K ? 1.72+.075*std::sin(Pi*V) : 1.67;
                    return At(R*std::cos(A0),R*std::sin(A0),D);
                });
        }
        if (!Style)
        {
            // Штатные вертикальные призмы повторяют изгиб колпака.
            // Концы рёбер остаются внутри уплотнителя даже у крыла.
            constexpr Surface Crystal{1,0xc3c8c7,.23f,.48f};
            for (int I=-13;I<=6;++I)
            {
                const double AxisU=.061*I,H=std::sqrt(.727-AxisU*AxisU);
                Patch(Crystal,4,28,S,[&](double U,double V)
                {
                    const double Y=AxisU+.013*(U-.5),Z=H*(2.*V-1.),R=(Y*Y+Z*Z)/(.946*.946);
                    return At(Y,Z,2.65-.64*R-.48*R*R+.049*std::sin(Pi*U));
                });
            }
        }
        Disc(Lens,S,96,16,[&](double U,double V,double R)
            {return At(.946*U,.946*V,2.94-.64*R*R-.48*R*R*R*R);});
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
        const double Pocket=Smooth(.481,.407,std::abs(Q))*Smooth(.195,.328,T)*Smooth(.766,.656,T);
        return {std::lerp(Side.X-8.*Bow,-193.,Pocket)-D,Q*Side.Y,Side.Z+1.5*T*Bow};
    }
    void Rear(int S)
    {
        const auto N=Forward*-1.+Right*(.35*S);
        Grid(Paint,12,50,N,[&](double U,double T)
        {
            const double I=std::round(50.*T);
            const double Z=I<=22. ? std::lerp(59.,Waist-7.,I/22.) : Waist-7.+.25*(I-22.);
            return TailPoint(S*std::lerp(.735,1.,U),(Z-59.)/(Waist-59.));
        });
        ShoulderNormal(Out[Paint.Id].Vertices.back(),S,-End);
        Grid(Seal,4,44,N,[&](double U,double T)
            {return TailPoint(S*(.721+.028*U),T,-1.16+.18*std::sin(Pi*U));});
        TailLight(S,false);
    }

    // Два блока на сторону. Поворотники и габариты огибают угол крыла,
    // внутренняя часть со светом заднего хода поднимается с пятой дверью.
    void TailLight(int S,bool Inner)
    {
        const auto N=Forward*-1.+Right*(S*.63);
        const int Steps=Inner ? 28 : 64;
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
            const double X=-End+(Q-1.)*89.;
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
        const int Cells=Inner ? 25 : 54;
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
        for (int K=1;K<=7;++K)
            Band({1,0x68665e,.19f,.46f},.115+K*.086,.128+K*.086,1.147,.77);
        for (int K=1;K<=5;++K)
            Band(Garnet,-.82+K*.126,-.807+K*.126,1.133,.76);
        Band(Inner ? Red : Stop,-.527,-.335,1.19,.78);
        Band(Barrel,.033,.084,1.25,.75);
        Band(Lens,-.89,.89,1.42,.62);
    }
    // Съёмная планка подсветки номера, личинка замка и шильдики
    // сидят на том же листе, что и сама ниша.
    void Garnish()
    {
        const auto N=Forward*-1.;
        Box({-193.5,0.,78.2},{1.2,54.6,13.3},Barrel,.55);
        Number(true,-195.25,78.2);
        const auto Handle=[](double U,double V,double D)
        {
            const double Q=U*.419;
            auto P=TailPoint(Q,.745+.059*V);
            P.X-=D+.69*(1.-U*U);
            return P;
        };
        Ring(Paint,N,.79,1.,2.86,-.17,Handle,.24);
        Ring(Paint,N,.003,.79,3.08,2.86,Handle,.13);
        for (int S:{-1,1})
        {
            Box({-195.68,14.5*S,85.44},{1.59,7.86,.64},Black,.29);
            Box({-195.71,14.5*S,85.14},{1.39,7.39,.27},White,.12);
        }
        const auto Lock=[&](double U,double V,double D)
            {return Handle(U*.046,V*.58,D);};
        Ring(Seal,N,.78,1.,3.64,2.97,Lock);
        Ring(Chrome,N,.005,.78,3.63,3.73,Lock);
        Box(Lock(0.,0.,3.76),{.12,.22,1.11},Dark,.05);
        const auto Badge=[](double U,double V,double D)
            {return TailPoint(.078*U,.865+.061*V,D);};
        Ring(Seal,N,.006,1.,.57,.04,Badge);
        Ring(Chrome,N,.806,1.,.73,.18,Badge,.17);
        for (int S:{-1,1})
            Grid(Chrome,5,16,N,[&](double U,double V)
                {return Badge(S*(.034+.48*V*V+.143*U),-.883+1.63*V,.81+.11*std::sin(Pi*U));});

        // Короткие штрихи повторяют кривизну двери. Надписи не зависят
        // от разрешения наклейки и остаются на оторванной пятой двери.
        const auto Letter=[&](char Ch,double Y,double Scale)
        {
            auto At=[&](double U,double V){return TailPoint((Y+Scale*(U+.24*V))/69.,.141+.052*V,.29);};
            const auto Stroke=[&](double X,double Z,double A1,double B1)
                {Rod(At(X,Z),At(A1,B1),.139,Chrome,10);};
            if (Ch=='O' || Ch=='D')
            {
                for (int I=0;I<18;++I)
                {
                    const auto Circle=[&](int K)
                    {
                        const double Angle=Pi*K/9.;
                        const double X=.5+.5*std::cos(Angle);
                        return At(Ch=='D' ? std::max(.03,X*1.44-.44) : X,.5+.5*std::sin(Angle));
                    };
                    Rod(Circle(I),Circle(I+1),.141,Chrome,10);
                }
            }
            if (Ch=='L' || Ch=='N' || Ch=='E') Stroke(0.,0.,0.,1.);
            if (Ch=='L' || Ch=='E') Stroke(0.,0.,1.,0.);
            if (Ch=='E') {Stroke(0.,1.,1.,1.);Stroke(0.,.52,.79,.52);}
            if (Ch=='A') {Stroke(0.,0.,.5,1.); Stroke(.5,1.,1.,0.); Stroke(.19,.4,.81,.4);}
            if (Ch=='N') {Stroke(0.,1.,1.,0.); Stroke(1.,0.,1.,1.);}
            if (Ch=='W')
            {
                Stroke(0.,1.,.25,0.); Stroke(.25,0.,.5,.68);
                Stroke(.5,.68,.75,0.); Stroke(.75,0.,1.,1.);
            }
            if (Ch=='S')
            {
                Stroke(1.,1.,.22,1.); Stroke(.22,1.,.02,.84); Stroke(.02,.84,.14,.59);
                Stroke(.14,.59,.88,.43); Stroke(.88,.43,1.,.17); Stroke(1.,.17,.83,0.); Stroke(.83,0.,0.,0.);
            }
        };
        for (int K=0;K<5;++K) Letter("LANOS"[K],-46.4+2.81*K,1.85);
        for (int K=0;K<6;++K) Letter("DAEWOO"[K],31.9+2.53*K,1.64);
    }

    void Tailgate()
    {
        GlassArea(true);
        const auto N=Forward*-1.;
        // Между нижней кромкой двери и возвратом пластика примерно 3 мм.
        constexpr double Base=.017;
        Grid(Paint,96,44,N,[&](double U,double T)
            {return TailPoint(.732*(2.*U-1.),std::lerp(Base,1.,T));});
        for (int S:{-1,1})
        {
            Grid(Seal,2,44,N,[&](double U,double T)
                {return TailPoint(S*(.732+.0013*U),std::lerp(Base,1.,T),-.43*U);});
            TailLight(S,true);
        }
        Garnish();
        // Загнутая верхняя кромка, третий стоп-сигнал за нижней
        // частью стекла. Обе детали следуют за дверью при отрыве.
        // Воздушный козырёк с закрытыми торцами. Концы сходят к
        // уплотнителю, передняя кромка всегда позади стыка с крышей.
        const auto Lip=[](double Q,double T,double Size)
        {
            const double Angle=2.*Pi*T,Roll=1.-.64*std::pow(Q,6.);
            const double X=std::cos(Angle)*Size*Roll;
            return Screen(true,.5+.452*Q,.986)+
                Vec{4.35*(X-Roll),0.,.08+Roll*.92*std::sin(Angle)*Size+.09*(X-Roll)};
        };
        Grid(Paint,72,24,Up,[&](double U,double T){return Lip(2.*U-1.,T,1.);});
        for (int S:{-1,1})
            Grid(Paint,24,5,Right*S,[&](double U,double T){return Lip(S,U,.001+.999*T);});
        const auto P=Screen(true,.5,.109,-4.4);
        Box(P,{3.3,27.7,2.91},Seal,1.2);
        Box(P-Forward*1.37,{.88,25.6,2.21},Stop,.38);
    }

    static double UpperLip(bool Back) {return Back ? 59. : 52.;}
    static double LowLip(bool Back) {return Back ? 24. : 20.;}
    static double FrontReturn(double Z,double Base)
    {
        // Подвороты нижней и верхней кромок имеют глубину 56 и 16,6 мм.
        return std::lerp(5.6,1.66,Smooth(Base,Base+9.,Z));
    }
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
        Grid(Paint,64,36,N,[&](double U,double T)
            {return Skirt(Back,2.*U-1.,std::lerp(Base,Top,T));});
        for (int K:{0,1})
        {
            Grid(K ? Paint : Dark,64,4,Up*(K ? 1 : -1),[&](double U,double T)
            {
                const auto P=Skirt(Back,2.*U-1.,K ? Top : Base);
                return P-N*((K ? 1.66 : 5.6)*T)+Up*((K ? .24 : -.34)*std::sin(Pi*T));
            });
            const int S=K ? 1 : -1;
            Grid(Paint,32,36,Right*S,[&](double U,double T)
                {return Corner(Back,S,U,std::lerp(Base,Top,T));});
            Grid(Barrel,Back ? 3 : 1,36,N*-1.,[&](double U,double T)
            {
                const double Z=std::lerp(Base,Top,T);
                const double Depth=Back ? 11. : FrontReturn(Z,Base);
                return Corner(Back,S,1.,Z)-Right*(S*Depth*U);
            });
            for (int L:{0,1})
                Grid(L ? Paint : Dark,32,4,Up*(L ? 1 : -1),[&](double U,double T)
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
        Grid(Seal,76,4,Up-Forward,[](double U,double V)
            {return TailPoint(.737*(2.*U-1.),.034*V,-1.17+.19*std::sin(Pi*V));});
        Grid(Paint,64,104,Up,Roof);
        // Утопленный водоотвод за уплотнителем багажника.
        for (int J:{0,1})
        {
            Grid(Seal,104,5,Up-Forward,[&](double U,double V)
                {return Screen(true,U,J ? .979+.021*V : .018*V,-1.24+.23*std::sin(Pi*V));});
            Grid(Seal,64,5,Up-Forward,[&](double U,double V)
                {return Screen(true,J ? .99+.01*V : .01*V,U,-1.1+.24*std::sin(Pi*V));});
        }
        // Съёмная перфорированная накладка по нижней кромке лобового.
        const auto Cowl=[](double U,double T,double D)
            {return Screen(false,.067+.866*U,.003+.053*T,D);};
        Grid(Seal,96,7,Forward+Up,[&](double U,double V){return Cowl(U,V,.19+.21*std::sin(Pi*V));});
        for (int I=0;I<80;++I)
            Grid(Dark,3,6,Forward+Up,[&](double U,double V)
                {return Cowl(.021+.01199*(I+.45*U+.2*V),.25+.49*V,.46);});
        for (int S:{-1,1})
            Box(Cowl(.5+S*.278,.398,.61),{1.65,2.14,.76},Black,.32);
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
            // Разбиение нижней кромки точно повторяет обе половины арки.
            const auto Section=[](double I)
                {return I<=64. ? std::lerp(-End,BackHub,I/64.) : std::lerp(BackHub,C-Gap,(I-64.)/22.);};
            const auto First=Out[Paint.Id].Vertices.size();
            Grid(Paint,86,64,Right*S,[&](double U,double T)
            {
                const double X=Section(std::round(86.*U));
                const double Ratio=std::lerp((X+End)/(C-Gap+End),U,Smooth(0.,.53,T));
                return Upper(S,std::lerp(Post(true,T),BackCut(T)-Gap,Ratio),T);
            });
            for (int I=0;I<=86;++I)
                ShoulderNormal(Out[Paint.Id].Vertices[First+I],S,Section(I));
            Grid(Seal,2,64,Right*S,[&](double U,double T)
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
