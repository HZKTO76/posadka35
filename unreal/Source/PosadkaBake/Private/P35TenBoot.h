// Крышка и углы задних крыльев ВАЗ-21102. Координата A идёт по
// периметру от середины кормы, H — по высоте центрального сечения.
#pragma once
#include "P35TenBody.h"
#include "P35SedanDeck.h"

namespace PosadkaBake::TenBoot
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Match;
using Vintage::Grid;
using Vintage::Point;

constexpr double Joint=55.6,Gap=.19,End=96.,Axis=-173.54,Height=97.8;
constexpr double Lower=56.54,Upper=75.43;
inline double Edge(double H)
{
    return 80.47-7.06*Step(67.,Height,H)+.135*(Step(69.,76.15,H)-Step(76.15,76.65,H));
}

inline V3 Rear(double A,double H,double Depth=0.)
{
    const double P=std::abs(A),Y=std::min(P,61.);
    const double R=std::max(0.,(P-61.)/(End-61.));
    const double Crown=Step(70.,Height,H);
    const double X=-208.55+7.2*Y*Y/3721.+.047*(H-56.)+.0017*std::pow(std::max(0.,H-75.),2.);
    const double T=R*(.32+.68*R);
    const double B=Y+(Edge(H)-61.)*R*(1.91-.91*R);
    const double Z=H-(.30+1.01*Crown)*Y*Y/3721.-R*(.62+.71*Crown);
    return {std::lerp(X+Depth,Axis,T),std::copysign(B,A),Z};
}

inline V3 Top(double A,double T)
{
    // Радиус загиба наружного листа переходит в слабо выпуклую
    // верхнюю площадку. Передний торец уходит под уплотнитель стекла.
    const auto B=Rear(A,Height,6.94);
    const double R=std::abs(A);
    const double Y=R<=Joint ? 59.18*R/Joint : std::lerp(59.18,74.78,(R-Joint)/(End-Joint));
    const double X=-143.16+.27*Step(0.,60.,Y);
    const double Z=103.2-.79*std::pow(Y/60.,2.)-1.22*Step(64.,75.,Y);
    return {std::lerp(B.X,X,T),std::lerp(B.Y,std::copysign(Y,A),T),
            std::lerp(B.Z,Z,T)+1.10*T*(1.-T)*(1.-Step(81.,End,R))};
}

// На общей образующей задаём ломаную по целым строкам боковой панели.
// Дополнительные вершины каждой из сеток лежат строго на её отрезках.
inline V3 Border(double T)
{
    const auto Node=[](double Row)
    {
        const double H=Row<9. ? std::lerp(Height,76.65,(Row-1.)/8.) :
            Row<10. ? 76.65 : std::lerp(76.15,Lower,(Row-10.)/8.);
        return Rear(End,H);
    };
    const double I=std::floor(T);
    const auto A=Node(I),B=Node(I+1.);
    return {Axis,std::lerp(A.Y,B.Y,T-I),std::lerp(A.Z,B.Z,T-I)};
}

inline FVertex Enamel(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
}

inline bool PriorPanel(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double U=V.UV[0],T=V.UV[1];
    if (X>=-141.7 || Z<49.) return false;
    if (X< -166. && U>=128./152.-.00001 && T<=19./28.+.00001) return true;
    if (Z<=90. || Z>=104.5 || std::abs(Y)>76.) return false;
    const double P=U*56.,Q=T*36.;
    // Вдоль зазора старый лист был подрезан с дробным шагом по обеим осям.
    return std::abs(std::abs(P-28.)-20.7)<.84 ||
           (std::abs(Q-std::round(Q))<.0003 && std::abs(P-std::round(P))<.0003);
}

inline bool PriorTrim(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X> -141.5 || Z<55. || Z>104.5) return false;
    const double A=std::abs(Y);
    if (Match(V,.6,0.) && A>55. && A<64. && Z>89.) return true;
    if (X> -181.) return false;
    if (Match(V,.63,0.) || Match(V,.59,.04) || Match(V,.27,.22) ||
        Match(V,.23,.44) || Match(V,.20,.34)) return true;
    if (A>29. && ((Match(V,.45,0.) && V.Color[0]==2) ||
                  (Match(V,.35,0.) && V.Color[0]==3))) return true;
    if (A>30. || X> -195.) return false;
    return Match(V,.46,0.) || Match(V,.34,0.) || Match(V,.24,.87) ||
           Match(V,.23,.73) || Match(V,.31,.37) || Match(V,.40,0.) ||
           Match(V,.50,0.) || Match(V,.81,.04) || Match(V,.39,.45);
}

// Удерживаем исходные рёбра у арки и постепенно выводим наружный
// лист к новой подштамповке. На линии 128 обе поверхности совпадают.
inline void Flank(FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double U=V.UV[0]*152.,T=V.UV[1]*28.;
    if (X>=-142. || U<116. || U>128.001 || T<.9999 || T>20. || Z<51. || std::abs(Y)<69.) return;
    const double S=Y<0. ? -1. : 1.;
    const double W=Step(124.,128.,U)*(1.-Step(18.,20.,T));
    const auto P=Border(T);
    const double A=std::lerp(X,Axis+4.*(128.-U),W);
    const double F=1.-Step(1.,std::lerp(5.,2.,W),T);
    const double Along=std::clamp((A-Axis)/(-142.89-Axis),0.,1.);
    const auto E=Top(S*End,Along);
    V.Position[0]=float(A);
    V.Position[1]=float(std::lerp(std::lerp(Y,S*P.Y,W),E.Y,F));
    V.Position[2]=float(std::lerp(std::lerp(Z,P.Z,W),E.Z,F));
}

// На стыке двух сеток плотность по вертикали различается. С обеих
// сторон берём касательную общего сечения, включая пояс штамповки.
inline void Shoulder(FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X< -186. || X> -156. || Z<54. || Z>96. || std::abs(Y)<71.) return;
    const double W=Step(156.,172.,-X)*(1.-Step(175.,186.,-X))*(1.-Step(95.2,96.,Z));
    const double H=Z+.92+1.72*Step(69.,95.,Z);
    const double Slope=(Edge(H-.12)-Edge(H+.12))/.24;
    const double XN=-.037-.122*Step(175.,186.,-X);
    auto& N=V.Normal;
    const V3 P{std::lerp(double(N[0]),XN,W),std::lerp(double(N[1]),std::copysign(1.,Y),W),
               std::lerp(double(N[2]),Slope,W)};
    const double D=std::sqrt(P.Dot(P));
    N[0]=float(P.X/D); N[1]=float(P.Y/D); N[2]=float(P.Z/D);
}

struct Press
{
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    // Последняя строка совпадает с началом верхней панели.
    struct Row {double H,D;};
    static constexpr Row Rows[]={{Lower-.78,2.83},{Lower-.37,.84},{Lower,.28},
        {57.,.05},{59.,0.},{63.,0.},{67.,0.},{71.,0.},{74.,0.},{Upper,.04},
        {75.77,.06},{76.15,-.11},{76.65,-.17},{77.,-.14},{78.,-.06},{80.,0.},
        {83.,0.},{86.,0.},{89.,0.},{91.5,.04},{93.,.13},{94.1,.35},{94.95,.68},
        {95.77,1.17},{96.48,1.92},{97.02,2.89},{97.41,4.06},{97.65,5.47},{Height,6.94}};
    static constexpr int H=int(std::size(Rows))-1,N=26;

    static V3 Face(double A,double V)
    {
        const auto I=std::lround(H*V);
        const auto R=Rows[I];
        const auto P=Rear(A,R.H,R.D);
        if (I<2 || std::abs(A)<81.) return P;
        constexpr double T[]={0.,0.,18.,17.8,17.,16.,15.,14.,13.,12.,11.,10.,
            9.,8.85,8.5,8.,7.,6.,5.,4.,3.45,3.,2.63,2.32,2.,1.63,1.34,1.14,1.};
        static_assert(std::size(T)==std::size(Rows));
        auto B=Border(T[I]);
        B.Y=std::copysign(B.Y,A);
        const double W=Step(81.,End,std::abs(A));
        return {P.X,std::lerp(P.Y,B.Y,W),std::lerp(P.Z,B.Z,W)};
    }
    void Section(double A,double B,int W)
    {
        Grid(Paint,W,H,[&](double U,double V)
        {
            return Enamel(Face(std::lerp(A,B,U),V),U,V);
        },true);
        Grid(Paint,W,N,[&](double U,double V)
        {
            return Enamel(Top(std::lerp(A,B,U),V),U,1.-V);
        },true);
    }

    // Завальцованные края обеих створок и матовая резина на дне шва.
    void JointEdge(int S,bool Lid)
    {
        const double A=S*(Joint+(Lid ? -Gap : Gap));
        for (int K=0;K<2;++K)
        {
            const auto Shape=[&](double T,double V)
            {
                auto P=K ? Top(T,V) : Face(T,V);
                const double F=K ? 1. : Step(20.,H,V*H);
                return std::pair{P,F*std::numbers::pi*.5};
            };
            Grid(Paint,3,K ? N : H,[&](double U,double V)
            {
                auto [P,Q]=Shape(A+(Lid ? -S : S)*.17*U,V);
                P.X+=1.86*U*std::cos(Q);
                P.Z-=1.86*U*std::sin(Q);
                return Enamel(P,U,V);
            },Lid==(S>0));
            if (!Lid)
                Grid(Trim,2,K ? N : H,[&](double U,double V)
                {
                    auto [P,Q]=Shape(S*Joint+.92*(2.*U-1.),V);
                    P.X+=1.24*std::cos(Q);
                    P.Z-=1.24*std::sin(Q);
                    auto Out=Enamel(P,U,V);
                    Vintage::FinishVertex(Out,Vintage::Black);
                    return Out;
                },true);
        }
    }

    void Build(int Panel,bool Hatch=false)
    {
        Vintage::Remove(Paint,PriorPanel);
        Vintage::Remove(Trim,PriorTrim);
        if (Panel<=0)
        {
            for (auto& V:Paint.Vertices) Flank(V);
            for (int S:{-1,1})
            {
                Section(S<0 ? -End : Joint+Gap,S<0 ? -Joint-Gap : End,32);
                JointEdge(S,false);
            }
            for (auto& V:Paint.Vertices) Shoulder(V);
            if (!Hatch) SedanDeck::Joint{true}.Drain(Trim);
        }
        if (Panel!=0)
        {
            const auto Start=Paint.Vertices.size();
            Section(-Joint+Gap,Joint-Gap,60);
            for (int S:{-1,1}) JointEdge(S,true);
            if (!Hatch) SedanDeck::Joint{true}.Fold(Paint,Start);
        }
    }
};
}
