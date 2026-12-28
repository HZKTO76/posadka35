// Ранняя 2170. Координата A идёт вдоль наружной штамповки, включая
// заворот крыла за фонарём. У стекла остаётся заводской водосток 2110.
#pragma once
#include "P35TenBoot.h"
#include "P35TenAero.h"

namespace PosadkaBake::PrioraBoot
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
using Vintage::Point;
using TenBoot::Enamel;
constexpr Finish Black{0x020303,.63f,.03f},Band{0x111315,.36f,.13f},
    Chrome{0xc3c7c6,.16f,.83f},Edge{0x797e81,.24f,.78f},White{0xe8e3db,.22f,.5f};
constexpr double Lower=56.54,Upper=88.65,Gap=.2,PlateX=-209.13,PlateZ=68.81;
constexpr int Count=92,SideCount=42,Deck=26;
inline double Joint(double H)
{
    return 51.86+.82*Step(56.,70.,H)+2.92*Step(74.,97.8,H);
}
inline double Width(double V)
{
    return 4.7+29.45*(1.-.275*V)*std::sqrt(std::max(0.,1.-std::pow(V,1.84)));
}

// Центр крышки отштампован заподлицо под прямоугольную рамку.
// Вокруг номера проём расширяется к хромированной планке подсветки.
inline double Recess(double Y,double H)
{
    const double W=29.98+.25*(H-61.);
    return Step(58.97,61.66,H)*(1.-Step(75.38,78.08,H))*(1.-Step(W-1.6,W+1.9,std::abs(Y)));
}

inline V3 Face(double A,double H,double D=0.)
{
    const double L=std::abs(A);
    const double Wrap=Step(61.,TenBoot::End,L);
    const double Bend=Step(73.,TenBoot::End,L);
    auto P=TenBoot::Rear(A,H,D);
    const double Crease=Step(75.68,76.14,H)*(1.-Step(76.15,76.65,H));
    P.X-=(5.37+.77*Step(65.,88.,H)+.23*Crease)*(1.-Wrap);
    P.Y+=std::copysign(.46*Step(58.,79.,L)*(1.-Bend),A);
    // Линия завальцовки под номером опускается ниже фонарей.
    P.Z-=1.15*(1.-Step(52.,57.,L))*(1.-Step(56.,61.,H));
    return P;
}

struct Row {double H,D;};
constexpr Row Rows[]={
    {55.83,2.64},{56.,1.17},{56.27,.41},{Lower,.16},{57.,.03},{57.8,0.},
    {58.92,0.},{59.36,0.},{60.,0.},{60.82,0.},{61.38,0.},{61.69,0.},{63.,0.},
    {65.,0.},{67.,0.},{69.,0.},{71.,0.},{73.,0.},{75.,0.},{75.38,0.},{75.8,0.},
    {76.15,-.04},{76.65,-.09},{77.,-.13},{77.54,-.08},{78.15,0.},{79.,0.},
    {81.,0.},{83.,0.},{85.,.03},{87.,.07},{Upper,.13},{90.,.19},{91.5,.24},
    {92.7,.24},{93.45,.16},{94.07,.09},{94.66,.19},{95.24,.43},{95.86,.86},
    {96.47,1.5},{97.04,2.55},{97.39,3.94},{97.65,5.49},{97.8,6.94}};
constexpr int Last=int(std::size(Rows))-1;

inline double Depth(double H)
{
    for (int I=1;I<=Last;++I) if (H<=Rows[I].H)
        return std::lerp(Rows[I-1].D,Rows[I].D,(H-Rows[I-1].H)/(Rows[I].H-Rows[I-1].H));
    return Rows[Last].D;
}

inline V3 Outside(double A,double H)
{
    auto P=Face(A,H,Depth(H));
    if (std::abs(A)<42.) P.X=std::lerp(P.X,-207.53,Recess(A,H));
    return P;
}

// Провести ребро с двери до фонаря, не втягивая боковину над лючком.
// В области стыка нужны общие касательные и совпадение всех узлов.
inline double ShoulderWidth(double X,double Z)
{
    const double D=X-155.;
    const double Top=std::max(0.,Z-80.);
    const double Ridge=Step(74.5,75.6,Z)*(1.-Step(75.6,76.15,Z));
    return 80.36-.058*D-.0025*D*D-.021*Top*Top+.18*Ridge;
}
inline double Blend(double X,double Z)
{
    return Step(150.,163.,X)*(1.-Step(176.,186.,X))*
           Step(70.,79.,Z)*(1.-Step(91.,95.16,Z));
}
inline V3 Node(double I)
{
    auto P=TenBoot::Border(I);
    P.Y=std::lerp(P.Y,ShoulderWidth(-P.X,P.Z),Blend(-P.X,P.Z));
    return P;
}
inline void Shoulder(FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X> -150. || X< -186. || std::abs(Y)<70. || Z<56. || Z>=101.) return;
    TenBoot::Shoulder(V);
    if (Z>92. && Y*V.Normal[1]>0. && V.Normal[2]>-.06f)
    {
        // Обе стороны завальцовки используют одну касательную кромки,
        // хотя верхняя полка и наружное крыло имеют разный шаг сетки.
        const double T=std::max(0.,(X-TenBoot::Axis)/(-142.89-TenBoot::Axis));
        const auto E=TenBoot::Top(TenBoot::End,T);
        const double D=std::abs(Y)-E.Y,H=Z-E.Z;
        const double K=Step(150.,157.,-X)*(1.-Step(175.,182.,-X))*(1.-Step(.16,2.43,std::hypot(D,H)));
        if (K>0.)
        {
            // Внизу скругления крупные треугольники старого крыла
            // и мелкие грани полки встречаются на одной касательной.
            const double Roll=Step(-.05,1.68,H-.89*D);
            const double A=.397+.73*Roll+.24*Step(.12,.76,T);
            const double C=std::cos(A),S=std::sin(A);
            const V3 N{std::lerp(double(V.Normal[0]),-.045*C-.18*S,K),
                       std::lerp(double(V.Normal[1]),std::copysign(C,Y),K),
                       std::lerp(double(V.Normal[2]),S,K)};
            const double R=std::sqrt(N.Dot(N));
            V.Normal[0]=float(N.X/R); V.Normal[1]=float(N.Y/R); V.Normal[2]=float(N.Z/R);
        }
    }
    const double W=Blend(-X,Z);
    if (W==0.) return;
    constexpr double E=.12;
    const double A=(ShoulderWidth(-X+E,Z)-ShoulderWidth(-X-E,Z))/(2.*E);
    const double B=(ShoulderWidth(-X,Z-E)-ShoulderWidth(-X,Z+E))/(2.*E);
    const V3 N{std::lerp(double(V.Normal[0]),A,W),std::lerp(double(V.Normal[1]),std::copysign(1.,Y),W),
               std::lerp(double(V.Normal[2]),B,W)};
    const double R=std::sqrt(N.Dot(N));
    V.Normal[0]=float(N.X/R); V.Normal[1]=float(N.Y/R); V.Normal[2]=float(N.Z/R);
    if (std::abs(X-TenBoot::Axis)>.001)
        V.Position[1]=float(std::lerp(Y,std::copysign(ShoulderWidth(-X,Z),Y),W));
    else
    {
        int I=1;
        while (I<17 && Node(I+1).Z>Z) ++I;
        const auto P=Node(I),Q=Node(I+1);
        V.Position[1]=float(std::copysign(std::lerp(P.Y,Q.Y,(Z-P.Z)/(Q.Z-P.Z)),Y));
    }
}

// На образующей соседнего крыла оставляем точные узлы исходной сетки.
// Уплотнитель фары входит в углублённую полку по всему контуру.
inline V3 Flank(double A,double H)
{
    auto P=Outside(A,H);
    const double L=std::abs(A);
    const double T=std::clamp((H-Lower)/(Upper-Lower),0.,1.);
    const double Rim=Joint(H)+Gap+Width(T);
    const double W=(1.-Step(Upper,Upper+1.55,H))*(1.-Step(Rim-.52,Rim+1.1,L));
    const double Sweep=Step(60.,88.,L);
    P.X+=1.04*W*(1.-.76*Sweep);
    P.Y-=std::copysign(1.02*W*Sweep,A);
    if (H<Lower) P.Z+=.72*(Lower-H)*(1.-Step(66.,76.,L));
    if (L<81. || H<Lower) return P;
    const double F=Step(81.,TenBoot::End,L);
    constexpr double Line[]={97.8,95.24,92.7,90.,87.,85.,81.,79.,76.65,76.15,
                             73.,71.,69.,67.,63.,61.38,58.92,Lower};
    int J=1;
    while (J<17 && H<Line[J]) ++J;
    const auto B=TenBoot::Border(J+(Line[J-1]-H)/(Line[J-1]-Line[J]));
    P.Y=std::lerp(P.Y,std::copysign(B.Y,A),F);
    P.Z=std::lerp(P.Z,B.Z,F);
    return P;
}

inline V3 DeckPoint(double A,double T)
{
    auto P=TenBoot::Top(A,T);
    const auto Delta=Outside(A,97.8)-TenBoot::Rear(A,97.8,6.94);
    return {P.X+Delta.X*(1.-T),P.Y+Delta.Y*(1.-T),P.Z+Delta.Z*(1.-T)};
}

struct Shell
{
    FRefinedSection& Paint;
    FRefinedSection& Trim;

    static V3 Skin(int S,int I,double U)
    {
        const double H=Rows[std::min(Last,I)].H;
        const double A=S ? S*std::lerp(Joint(H)+Gap,TenBoot::End,U) : (2.*U-1.)*(Joint(H)-Gap);
        if (I>Last) return DeckPoint(A,double(I-Last)/Deck);
        return S ? Flank(A,H) : Outside(A,H);
    }
    void Form(int S) const
    {
        Grid(Paint,S ? SideCount : Count,Last,[&](double U,double V)
        {
            return Enamel(Skin(S,int(std::lround(V*Last)),U),U,V);
        },S>=0);
        Grid(Paint,S ? SideCount : Count,Deck,[&](double U,double V)
        {
            return Enamel(Skin(S,Last+int(std::lround(V*Deck)),U),U,1.-V);
        },S>=0);
    }
    void Fold(int S,bool Lid) const
    {
        const auto EdgePoint=[&](double V,double Offset,double D)
        {
            const int I=int(std::lround((Last+Deck)*V));
            auto P=Skin(Lid ? 0 : S,I,Lid && S>0 ? 1. : 0.);
            const double Q=std::numbers::pi*.5*Step(35.,Last,I);
            P.X+=D*std::cos(Q);
            P.Y+=Offset;
            P.Z-=D*std::sin(Q);
            return P;
        };
        Grid(Paint,3,Last+Deck,[&](double U,double V)
        {
            return Enamel(EdgePoint(V,(Lid ? -S : S)*.18*U,1.79*U),U,V);
        },Lid==(S>0));
        if (!Lid) Grid(Trim,2,Last+Deck,[&](double U,double V)
        {
            auto P=Enamel(EdgePoint(V,-S*Gap+1.68*(U-.5),1.34),U,V);
            Vintage::FinishVertex(P,Black);
            return P;
        },true);
    }

    void Build(int Panel) const
    {
        Vintage::Remove(Paint,TenBoot::PriorPanel);
        Vintage::Remove(Trim,TenBoot::PriorTrim);
        if (Panel<=0)
        {
            for (auto& V:Paint.Vertices) TenBoot::Flank(V);
            for (int S:{-1,1}) { Form(S); Fold(S,false); }
            for (auto& V:Paint.Vertices) Shoulder(V);
            SedanDeck::Joint{true}.Drain(Trim);
        }
        if (Panel!=0)
        {
            const auto Start=Paint.Vertices.size();
            Form(0);
            for (int S:{-1,1}) Fold(S,true);
            SedanDeck::Joint{true}.Fold(Paint,Start);
        }
    }
};

inline FVertex Metal(V3 P,Finish F)
{
    auto V=Enamel(P,0.,0.);
    Vintage::FinishVertex(V,F);
    return V;
}
inline FVertex Detail(double Y,double Z,double Out,Finish F)
{
    auto P=Outside(Y,Z);
    P.X-=Out;
    return Metal(P,F);
}
inline double Round(double Q,double Power)
{
    return std::copysign(std::pow(std::abs(Q),Power),Q);
}

inline void Number(FRefinedSection& Trim,FRefinedSection& Plate)
{
    struct Bead {double W,H,D;Finish F;};
    constexpr Bead Ring[]={{27.12,6.56,-2.13,Black},{27.16,6.54,-.48,Black},
        {27.16,6.53,-.24,Band},{27.,6.42,-.11,Band},{26.47,6.17,-.1,Black},
        {26.13,5.82,-.12,Band},{25.93,5.53,-.16,Black},{.1,.05,-.16,Black}};
    Grid(Trim,100,int(std::size(Ring))-1,[&](double U,double V)
    {
        const auto& B=Ring[std::lround(V*(std::size(Ring)-1))];
        const double A=2.*std::numbers::pi*U;
        return Metal({PlateX-B.D,B.W*Round(std::cos(A),.135),PlateZ+B.H*Round(std::sin(A),.135)},B.F);
    },true);
    Grid(Plate,16,4,[](double U,double V)
    {
        return Enamel({PlateX,(U-.5)*52.,PlateZ+(.5-V)*11.2},U,V);
    });
    // Выпуклая рукоятка с хромированным козырьком, чёрным нижним
    // уплотнителем и двумя утопленными фонарями над табличкой.
    struct Lip { double Z,X; Finish F; };
    constexpr Lip RowsLip[]={{78.73,1.18,Black},{78.75,-.19,Black},{78.63,-.43,Band},
        {78.49,-.69,Edge},{78.13,-.95,Chrome},{77.38,-1.13,Chrome},{76.78,-1.12,Chrome},
        {76.51,-1.02,Edge},{76.40,-.74,Band},{76.34,-.61,Black},{76.34,3.4,Black}};
    Grid(Trim,88,int(std::size(RowsLip))-1,[&](double U,double V)
    {
        const double T=std::sin(std::numbers::pi*(U-.5)),Y=32.55*T;
        const auto& R=RowsLip[std::lround(V*(std::size(RowsLip)-1))];
        const double Tip=Step(.92,1.,std::abs(T));
        auto P=Face(Y,std::lerp(R.Z,77.66,.54*Tip)-.7*T*T);
        P.X+=R.X+1.45*Tip;
        return Metal(P,R.F);
    });
    for (int S:{-1,1}) Grid(Trim,32,5,[&](double U,double V)
    {
        const double T=2.*std::numbers::pi*U;
        const double D=V<.6 ? 1. : V<1. ? .86 : .03;
        return Metal({-212.64+D*1.08*Round(std::cos(T),.5),
            14.7*S+3.8*D*Round(std::sin(T),.5),76.7-.68*V},V<.6 ? Band : White);
    },true);
}

inline void Label(FRefinedSection& Trim,double Y,std::string_view Text)
{
    struct XY {double A,B;};
    for (std::size_t I=0;I<Text.size();++I)
    {
        const auto Line=[&](std::initializer_list<XY> Points)
        {
            auto P=*Points.begin();
            for (auto Q=Points.begin()+1;Q!=Points.end();++Q)
            {
                const double U0=Q->A-P.A,V0=Q->B-P.B,L=std::hypot(U0,V0);
                Grid(Trim,1,9,[&](double U,double V)
                {
                    const double T=U+.21*(U-.5)/L;
                    const double Z=std::lerp(P.B,Q->B,T),W=.226*std::cos(V*std::numbers::pi);
                    const double A=Y+(I-1.5)*3.29+std::lerp(P.A,Q->A,T)-V0*W/L+.30*Z;
                    const double B=82.32+Z+U0*W/L;
                    return Detail(A,B,-.06+.39*std::sin(V*std::numbers::pi),V<.16 || V>.84 ? Band : Chrome);
                });
                P=*Q;
            }
        };
        switch (Text[I])
        {
            case 'L': Line({{-1.,1.},{-1.,-1.},{1.,-1.}}); break;
            case 'A': Line({{-1.28,-1.},{-.24,1.},{.16,1.},{1.19,-1.}}); Line({{-.74,-.21},{.68,-.21}}); break;
            case 'D': Line({{-1.,-1.},{-1.,1.},{.47,1.},{.97,.62},{.94,-.54},{.45,-1.},{-1.,-1.}}); break;
            case '2': Line({{-1.,.63},{-.63,1.},{.68,1.},{.98,.67},{.88,.21},{-1.,-1.},{1.1,-1.}}); break;
            case '1': Line({{-.8,.54},{-.13,1.},{.18,1.},{.18,-1.}}); break;
            case '7': Line({{-1.,1.},{1.,1.},{-.51,-1.}}); break;
            case '0': Line({{-.61,-1.},{-1.,-.62},{-1.,.59},{-.61,1.},{.64,1.},{1.,.63},{1.,-.65},{.59,-1.},{-.61,-1.}}); break;
        }
    }
}
inline void Hardware(FRefinedSection& Trim)
{
    Label(Trim,-42.02,"LADA");
    Label(Trim,42.02,"2170");
    for (int Q=0;Q<2;++Q)
    {
        constexpr double R[]={1.,.99,.93,.87,.82,.8,.72,.6,.5,.35,.015};
        constexpr double D[]={-.22,.16,.39,.47,.41,.32,.32,.38,.48,.54,.55};
        Grid(Trim,48,10,[&](double U,double V)
        {
            const int J=int(std::lround(10.*V));
            const double A=2.*std::numbers::pi*U;
            return Detail((Q ? 37. : 0.)+(Q ? 1.39 : 4.61)*R[J]*std::cos(A),
                          (Q ? 71.6 : 83.61)+(Q ? 1.39 : 2.38)*R[J]*std::sin(A),
                          D[J],J<=1 || J>=5 ? Black : Chrome);
        },true);
    }
    Grid(Trim,1,1,[](double U,double V){return Detail(36.86+.28*U,70.87+1.26*V,.57,Edge);},true);
    // Хромированный силуэт ладьи на овальном медальоне.
    constexpr double Stroke[][4]={{-1.17,1.56,.34,1.56},{.34,1.56,1.92,-.14},
        {1.92,-.14,-1.31,-.14},{.43,1.52,-1.82,-1.18},{-2.14,-1.12,1.14,-1.12},
        {1.14,-1.12,2.12,-.68}};
    for (const auto& P:Stroke) Grid(Trim,2,6,[&](double U,double V)
    {
        const double A=P[2]-P[0],B=P[3]-P[1],T=.18*std::cos(std::numbers::pi*V)/std::hypot(A,B);
        return Detail(std::lerp(P[0],P[2],U)-B*T,83.61+std::lerp(P[1],P[3],U)+A*T,
                      .31+.43*std::sin(std::numbers::pi*V),Chrome);
    });
}
}
