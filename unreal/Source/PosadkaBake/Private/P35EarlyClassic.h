// Отделка серийных 2104 и 2106 после HeatedGlass и FactoryDetails.
// Детали создаются в локальной секции своего крепления. Единицы — см UE.
#pragma once
#include "P35Troyka.h"

namespace PosadkaBake::EarlyClassic
{
using namespace Coachwork::FrontTrim;
using Coachwork::V3;
using Vintage::Point;
using Vintage::Grid;
using Vintage::Optics;
using Vintage::Black;
using Vintage::Glint;
using Vintage::Nickel;
using Vintage::Remove;
using Vintage::FinishVertex;
using Troyka::Case;
using Troyka::Metal;

inline constexpr Finish Resin{0x360203,.24f,.11f},Cherry{0x7c0203,.22f,.14f},
    Orange{0xdf3101,.21f,.15f},DarkAmber{0x731301,.24f,.12f},
    Reverse{0x8b9492,.25f,.27f},Gasket{0x040505,.63f,.01f};

// У 2106 нет решётки с общим полированным ободом, как у 2103.
// Каждая пара фар стоит в отдельном чёрном кожухе с отогнутыми краями.
inline void LampPair(Optics& O,int S)
{
    auto& B=O.B;
    auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
    Case(B.Mesh,At,S*53.63,67.,16.43,8.98,1.57,-4.16,-1.18,Gasket,Black,1);
    for (double Y:{45.65,61.59})
    {
        // Корпус и стекло на одной оси. Оптический центр смещён наружу
        // по сравнению с центром внутреннего светового элемента.
        O.Round(S*Y,67.,7.7);
        struct Layer {double R,D; Finish F;};
        constexpr Layer Rim[]={{7.98,-1.36,Black},{7.92,.01,Gasket},{7.75,.40,Blade},
            {7.62,.91,Black},{7.53,1.17,Aluminium},{7.34,1.25,Glint},
            {7.16,1.14,Nickel},{7.05,.86,Smoked}};
        Grid(B.Mesh,48,int(std::size(Rim))-1,[&](double U,double V)
        {
            const double A=U*std::numbers::pi*2.;
            const auto R=Rim[std::size_t(std::lround(V*(std::size(Rim)-1)))];
            return At(S*Y+R.R*std::cos(A),67.+R.R*std::sin(A),R.D,R.F);
        });
    }
    for (double H:{58.68,75.32})
    {
        B.Rail(37.68*S,H,69.47*S,H,1.19,.76,Blade);
        for (double Y:{39.06,68.19})
            Case(B.Mesh,At,Y*S,H,.32,.32,.28,-1.26,.88,Black,Aluminium,1);
    }
    for (double Y:{37.63,69.66})
        Grid(B.Mesh,3,8,[&](double U,double V)
            {return At(Y*S,58.71+16.58*V,-1.23+1.85*U,Blade);},(Y>50.)==(S>0));
    // Подфарники. Белая секция обращена к номеру, янтарная к крылу.
    Case(B.Mesh,At,S*55.95,54.77,13.74,2.88,.84,-.79,.58,Black,Smoked,1);
    for (int K:{0,1})
    {
        const double Y=(K ? 62.93 : 49.28)*S,W=K ? 6.18 : 6.59;
        Case(B.Mesh,At,Y,54.77,W,2.5,.54,.51,.88,K ? DarkAmber : Aluminium,K ? Orange : Reverse,1);
        O.Sheet(B.Mesh,Y-W+.22,Y+W-.22,52.58,56.95,.92,K ? Orange : Glass,19);
        for (double T:{-1.,1.})
            Case(B.Mesh,At,Y+T*(W-.54),54.77,.23,.23,.20,.82,1.14,Blade,Nickel,1);
    }
}

inline void SixGrille(Optics& O)
{
    auto& B=O.B;
    auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
    Case(B.Mesh,At,0.,67.,37.14,8.98,1.27,-4.01,-1.54,Black,Black,1);
    for (int I=-6;I<=6;++I) B.Rail(5.69*I,58.82,5.69*I,75.14,.66,-.07,Blade);
    for (int I=0;I<10;++I)
    {
        const double Z=59.19+1.73*I;
        Grid(B.Mesh,24,3,[&](double U,double V)
            {return At((2.*U-1.)*36.86,Z-.38+.27*V,-1.57+2.06*V,Blade);});
        B.Rail(-36.9,Z,36.9,Z,.43,.57,Nickel);
    }
    O.Border(36.76,58.52,75.48,.83,.63,1.01,Blade);
    O.Border(36.82,58.45,75.55,.90,.96,.28,Nickel);
    Case(B.Mesh,At,0.,67.,2.38,3.12,.53,-1.67,1.1,Blade,Glint,1);
    Case(B.Mesh,At,0.,67.,2.06,2.84,.44,1.04,1.27,Smoked,{0x05150d,.23f,.29f},1);
    B.Rail(-1.5,66.44,1.57,66.44,.28,1.47,Glint);
    B.Rail(-1.48,66.39,-.62,65.61,.28,1.47,Glint);
    B.Rail(-.62,65.61,.84,65.61,.28,1.47,Glint);
    B.Rail(.84,65.61,1.57,66.39,.28,1.47,Glint);
    B.Rail(-.38,66.34,-.38,69.16,.32,1.47,Glint);
    Grid(B.Mesh,5,5,[&](double U,double V)
        {return At(-.27+U*(.086+1.58*V),69.04-2.31*V,1.4+.13*std::sin(U*std::numbers::pi),Glint);},true);
}

// У 2104 сохраняется изгиб прямоугольного стекла у наружного угла.
// Призмы делаем в самом стекле. Механическая рамка заходит под него.
inline bool EstateFace(int Panel,FRefinedSection& M,FRefinedSection* Lens)
{
    Builder B{0,M};
    if (Panel<0 || Panel==7)
    {
        // Пара дополнительных опор под штатными горизонтальными ламелями.
        for (int I=-4;I<=4;++I) if (I)
            B.Rail(I*7.26,58.77,I*7.26,76.23,.42,.09,Blade);
        Optics O{0,{0,M},nullptr,nullptr};
        O.Border(35.08,58.64,76.36,.79,.93,.64,Gasket);
        if (!O.B.Valid) return false;
    }
    if (!Lens) return Panel==7;
    for (auto& V:Lens->Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (X<193. || Z<58. || Z>78.) continue;
        const double A=std::abs(Y);
        const double Fade=Coachwork::Step(36.,38.,A)*(1.-Coachwork::Step(66.,68.,A));
        const double Slope=.115*Fade*std::sin(5.69*Y);
        const double T=V.Normal[1]+Slope;
        const double Len=std::hypot(V.Normal[0],T,V.Normal[2]);
        if (Len<.1) continue;
        V.Normal[0]=float(V.Normal[0]/Len);
        V.Normal[1]=float(T/Len);
        V.Normal[2]=float(V.Normal[2]/Len);
    }
    for (int S:{-1,1}) if (Panel<0 || Panel==(S<0 ? 5 : 6))
    {
        for (double Z:{58.68,76.41})
        {
            B.Rail(S*35.36,Z,S*68.13,Z,.68,1.27,Gasket);
            B.Rail(S*35.63,Z+(Z<66. ? .34 : -.34),S*67.81,Z+(Z<66. ? .34 : -.34),.23,1.36,Aluminium);
        }
        for (double Y:{35.60,67.9}) B.Rail(S*Y,58.71,S*Y,76.38,.73,1.33,Gasket);
    }
    return B.Valid;
}

// Плоскость основания снята по периметру штатного посадочного места.
// У 2104 фонарь вытянут вверх и следует уклону задней стойки.
inline FVertex TailPoint(bool Estate,double Y,double Z,double D,Finish F)
{
    const double A=std::abs(Y),T=A-55.;
    const double X=Estate ? -199.83-.3625*A+.08385*Z+.003724*A*A
                           : -199.68+.111*T+.00154*T*T+.0725*(Z-72.);
    return Metal({X-D,Y,Z},F);
}

inline void RearBank(bool Estate,int S,FRefinedSection& M,FRefinedSection& Stop,FRefinedSection& Lens)
{
    const auto At=[&](double Y,double Z,double D,Finish F){return TailPoint(Estate,Y,Z,D,F);};
    const double C=S*(Estate ? 61.36 : 55.19),H=Estate ? 72. : 72.13;
    const double W=Estate ? 8.68 : 15.49,R=Estate ? 15.74 : 6.84;
    Case(M,At,C,H,W,R,1.16,-2.6,.16,Gasket,Gasket,-1);
    Case(M,At,C,H,W-.28,R-.29,.95,.11,.53,Black,Estate ? Blade : Nickel,-1);
    Case(M,At,C,H,W-.59,R-.59,.74,.48,.77,Estate ? Blade : Chrome,Black,-1);
    const auto Pane=[&](double Offset,double DZ,double Half,double Height,Finish F,bool Brake)
    {
        const double Y=C+S*Offset,Z=H+DZ;
        Case(M,At,Y,Z,Half,Height,.32,.71,1.14,Brake ? Resin : Smoked,F,-1);
        // Парные продольные и поперечные рёбра под гладким плафоном.
        const int N=std::max(8,int(Half*5.)),Rows=std::max(6,int(Height*3.));
        Grid(Brake ? Stop : M,N,Rows,[&](double U,double V)
        {
            const double X=2.*U-1.,A=2.*V-1.;
            const bool Bright=(std::lround(U*N)+std::lround(V*Rows))%2;
            auto P=At(Y+(Half-.21)*X,Z+(Height-.21)*A,1.15+.10*(1.-X*X)*(1.-A*A)+(Bright ? .071 : 0.),F);
            if (Brake) {P.UV[0]=float(U); P.UV[1]=float(1.-V);}
            return P;
        },true);
        Grid(Lens,20,12,[&](double U,double V)
        {
            const double X=2.*U-1.,A=2.*V-1.;
            const double Edge=Coachwork::Step(.0,.09,1.-std::max(std::abs(X),std::abs(A)));
            auto P=At(Y+(Half-.1)*X,Z+(Height-.1)*A,1.12+.18*Edge+.23*(1.-X*X)*(1.-A*A),Vintage::Clear);
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },true);
    };
    if (Estate)
    {
        Pane(0.,10.61,7.87,4.29,Cherry,true);
        Pane(-4.,-.08,3.86,6.19,Resin,false);
        Pane(4.,-.08,3.86,6.19,Orange,false);
        Pane(-4.,-10.71,3.86,4.18,Cherry,true);
        Pane(4.,-10.71,3.86,4.18,Reverse,false);
    }
    else
    {
        Pane(-10.63,0.,3.97,5.98,Cherry,true);
        Pane(.03,3.85,6.45,2.12,Cherry,true);
        Pane(.03,.02,6.45,1.50,Reverse,false);
        Pane(.03,-3.84,6.45,2.14,Cherry,true);
        Pane(10.68,0.,3.93,5.98,Orange,false);
    }
    for (double T:{-1.,1.})
        Case(M,At,C+T*(W-.59),H,.21,.21,.19,.56,.91,Black,Nickel,-1);
}

inline bool Rear(bool Estate,FRefinedSection& M,FRefinedSection& Stop,FRefinedSection& Lens)
{
    if (Stop.Vertices.empty()) return false;
    if (!Estate) Remove(M,Troyka::OldTail);
    else Remove(M,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        if (X> -194. || std::abs(Y)<51. || Z<55. || Z>89.) return false;
        return Match(V,.19,.29) || Match(V,.23,.78) || Match(V,.36,0.) ||
               Match(V,.34,.08) || Match(V,.35,0.) || Match(V,.46,0.);
    });
    Stop={};
    Remove(Lens,[](const FVertex& V){return V.Position[0]<-180.;});
    for (int S:{-1,1}) RearBank(Estate,S,M,Stop,Lens);
    return true;
}

// У универсала гладкий алюминиевый брус с тёмной продольной вставкой.
// Угловой башмак перекрывает загиб полки и опирается на боковину.
inline void EstateBar(FRefinedSection& M,int S)
{
    constexpr int Half=43;
    struct Row {double Z,D; Finish F;};
    constexpr Row Lip[]={{-6.28,-6.25,Smoked},{-6.27,-.9,Nickel},{-6.1,-.40,Glint},
        {-5.68,-.14,Nickel},{-3.06,-.06,Nickel},{-2.84,-.15,Smoked},{-2.62,.15,Black},
        {-2.21,.69,Gasket},{-1.81,.83,Gasket},{1.97,.83,Gasket},{2.48,.64,Gasket},
        {2.7,.15,Black},{2.88,-.09,Smoked},{3.07,-.02,Glint},{5.94,-.09,Nickel},
        {6.24,-.28,Glint},{6.38,-.68,Nickel},{6.38,-6.25,Smoked}};
    const double Base=S>0 ? 214.09 : 210.58;
    const double H=S>0 ? 43.52 : 44.08;
    const auto Path=[&](double U,double Z,double Offset,Finish F)
    {
        const double I=std::abs(2.*U-1.)*Half;
        const double T=std::min(I/25.,1.);
        const double A=std::numbers::pi*.5*std::clamp((I-25.)/11.,0.,1.);
        const double End=std::max((I-36.)/7.,0.);
        const double Y=75.73*T+(11.79+Offset)*std::sin(A);
        const double Recess=S>0 ? 1.84*(1.-Coachwork::Step(27.4,33.,Y)) : 0.;
        const double X=Base-Recess-4.8*T*T*T+(11.79+Offset)*std::cos(A)-11.79-20.*End;
        return Metal({S*X,std::copysign(Y,U-.5),H+Z},F);
    };
    Grid(M,2*Half,int(std::size(Lip))-1,[&](double U,double V)
    {
        const auto I=std::size_t(std::lround(V*(std::size(Lip)-1)));
        const auto P=Lip[I];
        const double T=Coachwork::Step(.838,.877,std::abs(2.*U-1.)*Half/25.);
        const double D=std::lerp(P.D,std::min(P.D,0.)+.96,T);
        return Path(U,P.Z*(1.+.105*T),D,T>.5 ? Gasket : P.F);
    },S<0);
    for (double U:{0.,1.})
        Grid(M,3,6,[&](double A,double V)
            {return Path(U,14.*(V-.5),std::lerp(-5.29,.96,A),Gasket);},(U<.5)==(S<0));
}

inline void Mudflaps(FRefinedSection& M,bool Estate)
{
    for (double Side:{-1.,1.})
    {
        const double Hub=Estate ? -115.5 : -115.;
        const double Y=Estate ? 72.65 : 71.75;
        const auto At=[&](double U,double V,double D,Finish F)
        {
            const double W=2.*U-1.;
            const double H=29.4-20.1*V+.62*std::pow(W,8)*V;
            const double X=Hub-35.56-2.43*V*V-.38*W*W-D;
            return Metal({X,Side*(Y+8.77*W),H},F);
        };
        for (double D:{0.,.41})
            Grid(M,12,8,[&](double U,double V){return At(U,V,D,Gasket);},(Side<0)==(D>.1));
        for (double U:{0.,1.})
            Grid(M,1,8,[&](double T,double V){return At(U,V,.41*T,Gasket);},(Side<0)==(U>.5));
        Grid(M,12,1,[&](double U,double T){return At(U,1.,.41*T,Gasket);},Side>0);
        for (int I=1;I<8;++I)
            Grid(M,4,7,[&](double U,double V)
            {
                return At(I/8.+.017*(U-.5),.18+.77*V,.405+.12*std::sin(std::numbers::pi*U),Black);
            },Side<0);
        Grid(M,12,2,[&](double U,double V)
            {return At(U,.03+.12*V,.39+.26*std::sin(std::numbers::pi*V),Smoked);},Side<0);
    }
}

inline void SixApron(FRefinedSection& M)
{
    Builder B{1,M};
    auto At=[&](double Y,double Z,double D,Finish F){return B.Point(Y,Z,D,F);};
    const auto Bracket=[](double Y,double Z,double D,Finish F)
        {return Metal({214.45+D,Y,Z},F);};
    Case(M,Bracket,0.,43.5,26.57,6.17,.62,-.51,.03,Smoked,Black,1);
    for (double Sign:{-1.,1.})
    {
        Case(M,Bracket,Sign*16.,43.5,1.34,3.24,.49,-10.51,-.39,Smoked,Nickel,1);
        // Два узких воздухозаборника на фартуке под решёткой.
        Case(M,At,Sign*17.91,54.56,16.11,1.71,.60,-.76,.41,Smoked,Black,1);
        for (double H:{53.89,54.98})
            B.Rail(Sign*2.45,H,Sign*33.32,H,.22,.60,Blade);
    }
}

// Задняя панель шестёрки — две опоры с подсветкой номера по бокам.
// Плафоны привязаны к крышке, наружные стоп-сигналы остаются на кузове.
inline void NumberLamps(FRefinedSection& M)
{
    for (double Sign:{-1.,1.})
    {
        const auto At=[&](double Y,double Z,double D,Finish F)
            {return Metal({-201.33+.058*(Z-73.)-D,Y,Z},F);};
        const double Y=Sign*32.48;
        Case(M,At,Y,72.12,4.36,6.44,.86,-2.,2.05,Black,Nickel,-1);
        Case(M,At,Y,72.12,3.94,6.05,.75,1.94,4.71,Blade,Gasket,-1);
        Grid(M,9,6,[&](double U,double V)
            {return At(Y-Sign*3.96,68.14+8.44*V,2.09+2.03*U,Reverse);},Sign<0);
        for (double Z:{68.09,76.14})
            Case(M,At,Y,Z,.33,.33,.32,4.53,4.86,Black,Nickel,-1);
    }
    const auto At=[](double Y,double Z,double D,Finish F)
        {return Metal({-200.36+.072*(Z-85.)+.00093*Y*Y-D,Y,Z},F);};
    Case(M,At,0,86.74,1.11,1.11,1.08,-1.06,.88,Smoked,Chrome,-1);
    Case(M,At,0,86.74,.75,.75,.72,.84,1.02,Black,Nickel,-1);
    Case(M,At,0,86.74,.12,.49,.08,1.,1.08,Black,Black,-1);
}

// Шильдик на крышке «Жигули 1500». На фотографии 21063 указано
// 1300, здесь объём соответствует установленному в игре мотору 1,5 л.
inline void Badge(FRefinedSection& M)
{
    const auto At=[](double Y,double Z,double D,Finish F)
        {return Metal({-199.98+.067*(Z-87.)+.00096*Y*Y-D,Y,Z},F);};
    Case(M,At,42.,87.3,13.27,1.65,.38,-1.84,.96,Nickel,Glint,-1);
    Case(M,At,37.,87.3,8.,1.43,.18,.89,1.14,Blade,Black,-1);
    // Контур каждой литеры задан отрезками в поле 2 × 2.
    struct Stroke {int X,Y,A,B;};
    const auto Letter=[&](int I,std::initializer_list<Stroke> Segments)
    {
        for (auto [X,Y,A,B]:Segments)
        {
            const double L=std::hypot(A-X,B-Y),Size=I<6 ? 1. : .80;
            Grid(M,1,2,[&](double U,double V)
            {
                const double T=.27*(V-.5)/L;
                const double H=std::lerp(Y,B,U)+T*(A-X);
                const double Offset=I<6 ? 30.32+I*2.65 : 46.42+(I-6)*2.31;
                return At(Offset+Size*(std::lerp(X,A,U)-T*(B-Y)-1.)+H*.16,
                    86.41+.88*H,I<6 ? 1.23 : 1.052,I<6 ? Glint : Blade);
            },true);
        }
    };
    Letter(0,{{0,0,2,2},{0,2,2,0},{1,0,1,2}});
    for (int I:{1,5}) Letter(I,{{0,0,0,2},{0,0,2,2},{2,0,2,2}});
    Letter(2,{{0,0,0,2},{0,2,2,2}});
    Letter(3,{{0,2,1,1},{0,0,2,2}});
    Letter(4,{{0,0,1,2},{1,2,2,2},{2,0,2,2}});
    Letter(6,{{0,1,1,2},{1,2,1,0}});
    Letter(7,{{2,2,0,2},{0,2,0,1},{0,1,2,1},{2,1,2,0},{2,0,0,0}});
    for (int I:{8,9}) Letter(I,{{0,2,2,2},{2,2,2,0},{2,0,0,0},{0,0,0,2}});
}

// Ободок и резина идут по узлам оконного проёма. Параметр UV окна
// остаётся за шейдером, кант лежит на своей секции и не затеняет салон.
inline void Seal(FRefinedSection& M,const FRefinedSection& Glass,bool Back)
{
    HeatedGlass::Sheet Pane{};
    if (Back)
    {
        if (!Pane.Read(Glass)) return;
    }
    else
    {
        bool Read[7][11]{};
        for (const auto& V:Glass.Vertices)
        {
            if (V.Position[0]<27. || V.Normal[0]<.28f) continue;
            const double U=(V.UV[0]-2.)*10.,T=V.UV[1]*6.;
            const int I=int(std::lround(U)),J=int(std::lround(T));
            if (I<0 || I>10 || J<0 || J>6 || std::abs(U-I)+std::abs(T-J)>.001) continue;
            Pane.Nodes[J][I]=Point(V);
            Read[J][I]=true;
        }
        for (auto& Row:Read) for (bool Have:Row) if (!Have) return;
    }
    const double D=Back ? 1. : -1.;
    const auto Strip=[&](bool Along,double U,double W,double H,Finish Coat)
    {
        Grid(M,Along ? 56 : 4,Along ? 4 : 32,[&](double S,double T)
        {
            const double V=Along ? T : S;
            const double Offset=U+W*(V-.5);
            const double Up=D*(H+.22*std::sin(V*std::numbers::pi));
            return Pane.At(Along ? .012+.976*S : Offset,Along ? Offset : .026+.948*T,Up,Coat);
        },Back);
    };
    for (double T:{.025,.975})
    {
        Strip(false,T,.013,-.035,Gasket);
        Strip(false,T,.0037,.181,Nickel);
    }
    for (double T:{.044,.956})
    {
        Strip(true,T,.031,-.035,Gasket);
        Strip(true,T,.008,.181,Nickel);
    }
}

inline void EstateCabin(FRefinedSection& M)
{
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (X< -1. && X> -105. && std::abs(Y)<67. && Z>46. && Z<134.)
        {
            if (Match(V,.90,0.) && V.Color[0]==14) FinishVertex(V,{0x29282a,.66f,.03f});
            else if (Match(V,.95,0.) && V.Color[0]==61)
            {
                const int Stripe=int(std::floor((Y+67.)/2.35));
                FinishVertex(V,Stripe%3==0 ? Finish{0x393637,.83f,.01f} : Finish{0x555256,.78f,.01f});
            }
            else if (Match(V,.50,0.) && V.Color[0]==204) FinishVertex(V,{0x1f2021,.57f,.02f});
        }
        if (X>79. && X<87. && Z>96. && Z<103. && Match(V,.40,.30)) FinishVertex(V,Aluminium);
    }
    const auto Dash=[](double Y,double Z,double D,Finish F)
        {return Metal({51.12-D+.07*(Z-88.),Y,Z},F);};
    Case(M,Dash,0.,88.1,12.51,2.64,.47,-1.5,.38,Blade,Black,-1);
    for (int I=-3;I<=3;++I)
        Case(M,Dash,I*3.42,88.1,1.48,2.17,.31,.26,.96,Smoked,I ? Blade : Resin,-1);
    // Решётки воздуховодов, тонкая никелированная кромка над бардачком.
    for (double C:{-60.2,60.2})
    {
        Case(M,Dash,C,87.,4.01,3.98,.93,-3.76,.51,Blade,Black,-1);
        for (int I=-3;I<=3;++I)
            Grid(M,5,3,[&](double U,double V)
                {return Dash(C+6.85*(U-.5),87.+.94*I+.33*V,.48+.54*V,Smoked);},true);
    }
    Case(M,Dash,35.,90.47,20.02,.22,.20,-2.1,.43,Blade,Aluminium,-1);
}

inline V3 Waist(V3 P)
{
    // Штамповка ниже молдинга и переход к порогу. Не смещаем стекло,
    // петли, каркас проёма и саму кромку арки.
    const double Side=Coachwork::Step(74.,80.,std::abs(P.Y));
    const double R=std::hypot(P.X-(P.X>0 ? 127. : -115.),P.Z-28.);
    const double Ridge=Coachwork::Ridge(P.Z-49.2,5.41)*Coachwork::Step(35.,39.,R);
    P.Y+=std::copysign(.67*Side*Ridge,P.Y);
    return P;
}

inline V3 EstateApron(V3 P)
{
    const bool Front=P.X>0;
    const double W=Front ? Coachwork::Step(164.,200.,P.X) : Coachwork::Step(151.,194.,-P.X);
    const double T=W*(1.-Coachwork::Step(17.,39.,P.Z));
    P.Z+=T*(Front ? 11.2 : 8.4);
    P.X+=T*(Front ? -5.6 : 4.);
    P.Y-=std::copysign(4.9*T*Coachwork::Step(65.,87.,std::abs(P.Y)),P.Y);
    return P;
}

inline void Furniture(FRefinedSection& M,bool Estate)
{
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (std::abs(Y)<77. || Z<68. || Z>91.) continue;
        // Имеющиеся ручки не дублируем. Отделяем окантовку от клавиши.
        if (X> -74. && X< -2. && Z>78. && Z<87.)
        {
            if (Match(V,.31,.16) || Match(V,.27,.86)) FinishVertex(V,Glint);
            if (Estate && Match(V,.35,.09)) FinishVertex(V,Blade);
        }
        if (!Estate && Z<75. && Match(V,.27,.90)) FinishVertex(V,Nickel);
        if (Estate && Match(V,.27,0.) && V.Color[0]==6) FinishVertex(V,Blade);
    }
}

// Заводская труба уходит под фартук справа. Монтажная часть входит
// в днище и остаётся при кузове, не зацепляя сменный задний бампер.
inline bool Tailpipe(FRefinedSection& M)
{
    if (!Remove(M,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        return X< -186. && Z<32. && std::abs(Y)>38. &&
               (Match(V,.19,.93) || Match(V,.83,0.));
    })) return false;
    struct Ring {double X,Y,Z,R; Finish F;};
    constexpr Ring Pipe[]={
        {-174.,46.,27.8,2.44,Blade},{-182.,46.,26.4,2.44,Smoked},
        {-188.,46.,24.6,2.44,Smoked},{-190.,46.,24.3,2.44,Blade},
        {-190.2,46.,24.3,2.78,Aluminium},{-191.8,46.,24.2,2.78,Smoked},
        {-192.,46.,24.2,2.44,Blade},{-197.,46.,24.2,2.44,Blade},
        {-201.,45.8,24.2,2.44,Blade},{-205.,45.3,24.2,2.44,Smoked},
        {-209.,44.4,24.1,2.44,Smoked},{-211.2,43.8,24.,2.44,Aluminium},
        {-211.31,43.8,24.,2.35,Nickel},{-211.31,43.8,24.,2.19,Blade},
        {-211.13,43.8,24.,2.12,Black},{-204.,45.4,24.1,2.12,Black},
        {-199.,46.,24.2,.01,Black}};
    constexpr int N=int(std::size(Pipe))-1;
    Grid(M,32,N,[&](double U,double V)
    {
        const auto& P=Pipe[std::size_t(std::lround(V*N))];
        const double A=2.*std::numbers::pi*U;
        return Metal({P.X,P.Y+P.R*std::cos(A),P.Z+P.R*std::sin(A)},P.F);
    },true);
    return true;
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>1 || Panel< -1 || Panel>(Id ? 14 : 17) ||
        Parts.empty() || Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    const bool Estate=Id==0,Full=Panel==-1;
    const bool Tuned=Estate && Full && Find(16);
    auto* Paint=Find(Estate ? 0 : 17);
    auto* Trim=Find(1);
    auto* Window=Find(2);
    auto* Bulb=Find(3);
    auto* Stop=Find(4);
    auto* Lens=Find(5);
    auto* Plate=Find(Estate ? 10 : 18);
    if (!Trim || ((Full || Panel==5 || Panel==6) && (!Bulb || !Lens)) ||
        ((Full || Panel==0) && !Window) || ((Full || Panel==15 || (Id && !Panel)) && !Stop)) return false;
    auto& M=*Trim;
    if (Paint)
    {
        if (!Estate) Troyka::Corners(*Paint);
        for (auto& V:Paint->Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (!Tuned && Z<41. && std::abs(X)>151. && !Vintage::Transform(V,Estate ? EstateApron : Troyka::Apron)) return false;
            if (Z>41. && Z<56. && std::abs(Y)>74. && !Vintage::Transform(V,Waist)) return false;
            // Парные неглубокие выштамповки крышки багажника 2106.
            if (!Estate && X< -137. && Z>90. && V.Normal[2]>.24)
            {
                if (!Vintage::Transform(V,[](V3 P)
                {
                    const auto S=Coachwork::Step;
                    const double End=S(137.,144.,-P.X)*(1.-S(189.,196.,-P.X));
                    const double T=std::abs(P.Y);
                    P.Z-=.69*End*S(4.,9.,T)*(1.-S(51.,58.,T))*S(90.,92.,P.Z);
                    return P;
                })) return false;
            }
        }
        if (Full || Panel==1 || (Estate && !Panel)) Troyka::Bonnet(M,*Paint);
    }
    Furniture(M,Estate);
    if (Estate)
    {
        if (!Tuned && (Full || Panel==16 || Panel==0))
        {
            if (!Tailpipe(M) && Panel!=0) return false;
        }
        // На saray_base полная оптика заменяется модулями. Узнаём штатный
        // брус по палитре и положению, сохраняя авторские обвесы saray_tuned.
        for (int S:{-1,1}) if (!Tuned && (Full || Panel==(S>0 ? 2 : 3)))
        {
            const auto Bar=[&](const FVertex& V)
            {
                const auto [X,Y,Z]=Point(V);
                return S*X>146. && Z>37. && Z<51. &&
                    ((Match(V,.36,.13) && V.Color[0]==6) || (Match(V,.21,.91) && V.Color[0]==173));
            };
            if (Remove(M,Bar)) EstateBar(M,S);
        }
        for (auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (Tuned || Z>=39. || std::abs(X)<148.) continue;
            // Рёбра, крепёж и буксировочная проушина принадлежат той же юбке.
            const bool Lower=X>197. && (Match(V,.51,0.) || Match(V,.52,0.) ||
                                       Match(V,.37,.53) || Match(V,.28,.40));
            const bool Insert=Lower || Match(V,.36,.18) || Match(V,.24,.10) || Match(V,.36,.13) ||
                              Match(V,.79,.18) || Match(V,.30,0.) || Match(V,1.,0.);
            if (Insert && !Vintage::Transform(V,EstateApron)) return false;
        }
        if ((Full || (Panel>=5 && Panel<=7)) && !EstateFace(Panel,M,Lens)) return false;
        if (Full || Panel==0)
        {
            EstateCabin(M);
            Seal(M,*Window,false);
        }
        if ((Full || Panel==14) && Window) Seal(M,*Window,true);
    }
    else
    {
        if (Full || (Panel>=5 && Panel<=7))
        {
            if (Full)
            {
                if (!Remove(M,Vintage::Front)) return false;
                Remove(*Bulb,[](const FVertex& V){return V.Position[0]>190.;});
                Remove(*Lens,[](const FVertex& V){return V.Position[0]>190.;});
            }
            else for (auto& Section:Storage) Section={};
            Optics O{1,{1,M},Bulb,Lens};
            if (Full || Panel==5) LampPair(O,-1);
            if (Full || Panel==6) LampPair(O,1);
            if (Full || Panel==7) SixGrille(O);
            if (!O.B.Valid) return false;
        }
        if (Full || Panel==0)
        {
            for (auto& V:M.Vertices)
            {
                if (V.Position[2]<21. && std::abs(V.Position[0])>151. &&
                    Match(V,1.,0.) && !Vintage::Transform(V,Troyka::Apron)) return false;
            }
            SixApron(M);
            if (!Plate) return false;
            for (auto& V:Plate->Vertices) if (V.Position[0]>0.)
            {
                V.Position[0]+=1.21f;
                V.Position[2]+=9.f;
            }
            Troyka::Cabin(M,*Window);
            Seal(M,*Window,true);
        }
        if (Full || Panel==14)
        {
            Remove(M,[](const FVertex& V)
            {
                const auto [X,Y,Z]=Point(V);
                return X< -199. && std::abs(Y)<18. && Z>79. && Z<84. &&
                    (Match(V,.23,.73) || Match(V,.34,0.) || Match(V,.4,0.) || Match(V,.31,.37));
            });
            NumberLamps(M);
            Badge(M);
        }
        if (Full || Panel==14 || Panel==0) Troyka::Moulding(M,Panel);
        if (Full || Panel==3)
            Remove(M,[](const FVertex& V)
                {return V.Position[0]< -152. && V.Position[2]<26. && Match(V,.59,.03) && V.Color[0]==4;});
    }
    if (Full || Panel==0) Mudflaps(M,Estate);
    if ((Full || Panel==0 || Panel==15) && Stop && (!Lens || !Rear(Estate,M,*Stop,*Lens))) return false;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        if (Storage[I].Indices.empty()) return false;
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
