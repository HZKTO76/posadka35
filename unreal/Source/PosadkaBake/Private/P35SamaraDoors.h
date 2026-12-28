// Наружная арматура ВАЗ-2108, 2109, 21099 в сантиметрах после Sputniki.
// Зеркала и рукоятки принадлежат створкам. Стекло с его UV не меняется.
#pragma once
#include "P35Sputniki.h"

namespace PosadkaBake::SamaraDoors
{
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Vintage::Grid;
using Vintage::Point;

inline constexpr Finish Felt{0x030404,.72f,.01f},Lip{0x090b0c,.54f,.035f},
    Cord{0x16191b,.42f,.07f},Black{0x010202,.63f,.01f},Polymer{0x111415,.44f,.065f},
    Grained{0x17191b,.51f,.055f},Edge{0x212528,.37f,.08f},Zinc{0x9da2a1,.21f,.77f},
    Lens{0x9cacb7,.047f,.975f},Alloy{0x383d40,.32f,.55f};

inline FVertex Metal(V3 P,Finish F)
{
    FVertex V{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
    Vintage::FinishVertex(V,F);
    return V;
}

// Геометрия дверного стекла до общей формовки. Общая функция для
// верхних углов, водоотводящей кромки и треугольной опоры зеркала.
struct Opening
{
    int Id,Side;
    const WindowFrame::Section& P;
    V3 At(double X,double H,double Lift) const
    {
        const double K=H/(P.Top-P.Base);
        const double Y=std::lerp(P.Half-7.5,.69*P.Half,K)-.8+.4*std::sin(std::numbers::pi*K);
        const int Model=Id==13 || Id==14 || Id==15 ? 4 : Id==3 ? 3 : 2;
        auto Q=Coachwork::Form(Model,X,Side*(Y+Lift),P.Base+H);
        if (Id==3) return Q;
        if (Id==14 || Id==15) return Samara::Profile(Id,Q,Model);
        if (Id!=2) Q=Samara::Profile(Id,Q,Model);
        return Sputniki::Form(Id,Q);
    }
};

struct XY
{
    double X,Y;
    XY operator+(XY B) const {return {X+B.X,Y+B.Y};}
    XY operator-(XY B) const {return {X-B.X,Y-B.Y};}
    XY operator*(double R) const {return {X*R,Y*R};}
    double Length() const {return std::hypot(X,Y);}
    XY Unit() const {return *this*(1./Length());}
    XY Right() const {return {Y,-X};}
};

// Эквидистанты внешней и внутренней губ образуют дугу с общим центром,
// включая острый угол в основании стойки. У 2108 скрытый торец за задней
// дверью доходит до границы соседней панели без вертикальной перемычки.
struct Track
{
    struct Knot {XY P,N;};
    std::vector<Knot> Line;
    void Span(XY A,XY B,XY Normal)
    {
        const int N=std::max(1,int(std::ceil((B-A).Length()/2.8)));
        for (int I=0;I<N;++I) Line.push_back({A+(B-A)*(double(I)/N),Normal});
    }
    void Make(const std::array<XY,4>& Corners,int Missing,double Round=0.)
    {
        struct Fillet {XY A,B,C,Normal;double Angle,Turn,Radius;};
        Fillet Arcs[4];
        for (int I=0;I<4;++I)
        {
            const auto P=Corners[I];
            const auto D=(P-Corners[(I+3)%4]).Unit(),E=(Corners[(I+1)%4]-P).Unit();
            const double A=std::atan2(D.X*E.Y-D.Y*E.X,D.X*E.X+D.Y*E.Y);
            const double R=(I==Missing || (I+3)%4==Missing) ? 0. : Round>0. ? Round : I>=2 ? 4.38 : 2.59;
            const double L=R*std::tan(.5*A);
            const auto N=D.Right();
            Arcs[I]={P-D*L,P+E*L,P-D*L-N*R,E.Right(),std::atan2(N.Y,N.X),A,R};
        }
        const int First=Missing<0 ? 0 : (Missing+1)%4;
        for (int J=0;J<(Missing<0 ? 4 : 3);++J)
        {
            const int I=(First+J)%4;
            const auto& A=Arcs[I];
            if (A.Radius>0.)
                for (int K=0;K<9;++K)
                {
                    const double Arc=A.Angle+A.Turn*K/9.;
                    const XY Dir{std::cos(Arc),std::sin(Arc)};
                    Line.push_back({A.C+Dir*A.Radius,Dir});
                }
            Span(A.B,Arcs[(I+1)%4].A,A.Normal);
        }
        if (Missing<0) Line.push_back(Line.front());
        else Line.push_back({Corners[Missing],Arcs[(Missing+3)%4].Normal});
    }
};

inline void Seal(FRefinedSection& M,const Opening& Frame,int Window)
{
    const auto& P=Frame.P;
    const bool Front=Window==0,Quarter=Window==2,Long=Frame.Id==12;
    const double H=P.Top-P.Base,Base=.93,Top=H-1.74;
    const double C=P.C+4.,Upper=P.C+10.,B=P.B;
    const double Gap=Long ? 0. : 1.47;
    const double Last=std::min(P.Rear+P.Upper+.44,Upper-Gap-10.5);
    // Контур обходится от левого нижнего угла против часовой стрелки.
    Track Outline;
    if (Front)
        Outline.Make({{{B+1.72,Base},{P.A-1.35,Base},{P.Header+.18,Top},{B+2.27,Top}}},-1);
    else if (!Quarter)
        Outline.Make({{{C+Gap,Base},{B-1.94,Base},{B-1.42,Top},{Upper+Gap,Top}}},Long ? 3 : -1);
    else
        Outline.Make({{{P.Foot+P.Lower+1.52,Base},{C-Gap,Base},
            {Upper-Gap,Top},{Last,Top}}},Long ? 1 : -1);
    struct Rib {double Offset,Depth;Finish Material;};
    constexpr Rib Cross[]={
        {1.44,-.42,Felt},{1.46,.45,Felt},{1.38,1.07,Lip},{1.17,1.55,Lip},
        {1.02,1.68,Cord},{.85,1.72,Cord},{.68,1.61,Lip},{.56,1.46,Black},
        {.43,1.43,Black},{.28,1.57,Lip},{.15,1.60,Cord},{-.56,1.46,Lip},
        {-1.14,1.03,Lip},{-1.38,.49,Felt},{-1.38,-.2,Felt},{-1.31,-.35,Felt},{-1.18,-.41,Felt},{1.44,-.42,Felt}};
    const int N=int(Outline.Line.size())-1;
    Grid(M,N,int(std::size(Cross))-1,[&](double U,double V)
    {
        const auto [P0,Normal]=Outline.Line[std::size_t(std::lround(N*U))];
        const auto [Off,D,F]=Cross[std::size_t(std::lround(V*(std::size(Cross)-1)))];
        const auto Point2=P0+Normal*Off;
        // Наружный скребок нижней кромки приподнят над полкой двери.
        const double LipHeight=Coachwork::Step(.6,.98,-Normal.Y)*Coachwork::Step(-.15,1.4,D);
        const double Canopy=Coachwork::Step(.41,.94,Normal.Y)*Coachwork::Step(-.4,1.5,D);
        return Metal(Frame.At(Point2.X,Point2.Y,D+.82*LipHeight+.66*Canopy),F);
    },Frame.Side>0);
}

// Утопленная чашка и горизонтальная нажимная ручка. В отличие от
// универсальной накладки, цилиндр замка находится в пятке самого рычага.
inline bool Pull(FRefinedSection& M,const FRefinedSection& Paint,int Side,bool Front,
                 const FactoryDetails::Bounds& B)
{
    if (B.A>B.B || B.B-B.A<12.) return false;
    const double X=.5*(B.A+B.B),Z=.5*(B.C+B.D);
    const FactoryDetails::Patch Sheet(Paint,Side,X,Z);
    FactoryDetails::Detail D{M,Sheet,Side,X,Z};
    D.Stamp(.23,-.24,3.15,48,{{5.34,3.96,-.21,Felt},{5.35,3.91,.06,Felt},
        {5.15,3.78,.23,Edge},{4.85,3.55,.29,Grained},{4.54,3.36,.19,Polymer},
        {4.17,2.84,.13,Lip},{3.8,1.93,.091,Black}});
    for (int K:{-1,1})
    {
        const double W=K<0 ? 1.88 : 1.44,U=K<0 ? -6.95 : 7.39;
        D.Stamp(U,.02,4.7,28,{{W,1.75,-.25,Felt},{W,1.75,.19,Felt},
            {W-.1,1.62,.30,Polymer},{W-.24,1.51,2.63,Lip},{W-.42,1.42,2.96,Polymer}});
    }
    // Захват с настоящим просветом. Профиль плавно загибается к опорам.
    constexpr double Cross[][2]={{-.94,-.86},{-1.17,-.54},{-1.19,.39},{-1.04,.68},
        {-.77,.90},{.68,1.03},{1.14,.79},{1.29,.43},{1.22,-.64},{.91,-.89},{-.94,-.86}};
    Grid(M,48,int(std::size(Cross))-1,[&](double U,double V)
    {
        const double T=2.*U-1.,K=std::abs(T),Arch=1.-T*T;
        const auto& L=Cross[std::size_t(std::lround(V*(std::size(Cross)-1)))];
        const double H=2.06+1.16*Arch-.23*Coachwork::Step(.79,1.,K);
        const double End=1.-.25*Coachwork::Step(.79,1.,K);
        return D.Vertex(.18+T*7.63,L[0]*End+.06,H+L[1]*End,V<.3 ? Lip : V<.57 ? Polymer : Edge);
    },Side>0);
    D.Stamp(.36,-.91,5.,36,{{4.63,.48,1.64,Lip},{4.61,.46,2.11,Edge},
        {4.53,.43,2.29,Grained},{4.4,.28,2.37,Polymer}});
    if (Front)
    {
        D.Stamp(-7.25,.01,2.,36,{{1.19,1.19,2.64,Felt},{1.13,1.13,3.04,Black},
            {1.01,1.01,3.18,Alloy},{.92,.92,3.23,Zinc},{.83,.83,3.19,Alloy},
            {.75,.75,3.12,Black},{.67,.67,3.14,Zinc}});
        D.Stamp(-7.25,.02,5.,16,{{.123,.47,3.119,Alloy},{.107,.435,3.164,Black}});
    }
    return D.Valid;
}

// Треугольник крепится по профилю передней стойки. Ось регулировки,
// наружная накладка и шарнир образуют непрерывную опору до кожуха.
inline V3 Pedestal(FRefinedSection& M,const Opening& Frame,bool Priora=false)
{
    const auto& P=Frame.P;
    const double X=P.A-21.8;
    const double Top=19.7*(P.Top-P.Base)/(P.A-P.Header);
    Track Foot;
    Foot.Make({{{X,.11},{P.A-1.15,.11},{X+3.75,Top},{X+.36,Top}}},-1,.83);
    const auto Local=[&](double U,double Scale,double D,Finish F)
    {
        const auto H=Foot.Line[std::size_t(std::lround(U*(Foot.Line.size()-1)))].P;
        const double A=std::lerp(X+7.,H.X,Scale),B=std::lerp(4.,H.Y,Scale);
        return Metal(Frame.At(A,B,D+.21*(1.-Scale*Scale)),F);
    };
    struct Layer {double Scale,Depth;Finish Mat;};
    constexpr Layer Rings[]={{1.,-.54,Felt},{1.,.9,Felt},{.99,1.43,Lip},{.961,1.69,Lip},
        {.927,1.65,Black},{.9,1.86,Polymer},{.85,2.23,Grained},{.77,2.41,Grained},
        {.42,2.51,Grained},{.005,2.57,Grained}};
    for (std::size_t K=1;K<std::size(Rings);++K)
    {
        const auto& A=Rings[K-1];
        const auto& B=Rings[K];
        Grid(M,int(Foot.Line.size())-1,K+2<std::size(Rings) ? 1 : 5,[&](double U,double V)
        {
            return Local(U,std::lerp(A.Scale,B.Scale,V),std::lerp(A.Depth,B.Depth,V),B.Mat);
        },Frame.Side>0);
    }
    // Внутренняя стенка скрывает торец со стороны салона. В центре
    // наружной накладки отдельная крышка, без полюса с нулевой площадью.
    for (bool Outer:{false,true})
    {
        const auto& R=Outer ? Rings[std::size(Rings)-1] : Rings[0];
        const int N=int(Foot.Line.size())-1;
        const auto First=std::uint32_t(M.Vertices.size());
        for (int I=-1;I<N;++I)
        {
            auto Cap=Local(I<0 ? 0. : double(I)/N,I<0 ? 0. : R.Scale,R.Depth,R.Mat);
            const double Sign=Outer ? 1. : -1.;
            Cap.Normal[1]=float(Frame.Side*Sign/std::hypot(1.,.405));
            Cap.Normal[2]=float(.405*Sign/std::hypot(1.,.405));
            M.Vertices.push_back(Cap);
            if (I>=0)
            {
                auto A=First+1+I,B=First+1+(I+1)%N;
                if ((Frame.Side<0)==Outer) std::swap(A,B);
                M.Indices.insert(M.Indices.end(),{First,A,B});
            }
        }
    }
    const auto Centre=Frame.At(X+6.65,5.08,1.61);
    const double Reach=Priora ? 85.2 : Frame.Id==13 || Frame.Id==14 || Frame.Id==15 ? 82.7 : 81.2;
    // Герметичный кожух оси с двумя уплотнительными буртиками.
    constexpr double Axis[][3]={{0,4.12,2.84},{.29,4.2,2.88},{.35,4.1,2.87},
        {.42,3.8,2.66},{.47,3.59,2.55},{.52,3.83,2.68},{.6,3.85,2.69},
        {.66,3.55,2.48},{.7,3.63,2.51},{.91,4.42,2.92},{1.,4.19,2.81}};
    Grid(M,40,int(std::size(Axis))-1,[&](double U,double V)
    {
        const auto& L=Axis[std::size_t(std::lround(V*(std::size(Axis)-1)))];
        const double T=L[0],A=U*2.*std::numbers::pi;
        const double Y=std::lerp(std::abs(Centre.Y),Reach,T);
        const double DX=L[1]*std::cos(A),DZ=L[2]*std::sin(A);
        return Metal({Centre.X+DX-T*3.7,Frame.Side*(Y-.34*DZ*(1.-T)),Centre.Z+DZ+1.6*T},
                     T<.42 ? Polymer : T<.52 ? Felt : T<.63 ? Edge : Lip);
    },Frame.Side>0);
    return Centre;
}

inline void Mirror(FRefinedSection& M,const Opening& Frame,bool Priora=false)
{
    const auto Base=Pedestal(M,Frame,Priora);
    const double Limit=Frame.Id==14 || Frame.Id==15 ? 101.4 : Frame.Id==13 ? 96.6 : Frame.Id==3 ? 101.9 : 94.7;
    const std::size_t Start=M.Vertices.size();
    Track Box;
    // У 2170 стекло расширено к стойке, верхняя кромка кожуха
    // понижается к наружному углу. Внутренний торец охватывает шарнир.
    if (Priora) Box.Make({{{-11.94,-5.95},{8.12,-5.17},{8.86,5.16},{-10.68,7.47}}},-1,4.16);
    else Box.Make({{{-7.47,-5.11},{8.24,-5.21},{8.51,5.92},{-8.18,5.41}}},-1,Frame.Id==14 ? 3.34 : 1.54);
    const int Count=int(Box.Line.size())-1;
    const double X=Base.X-4.84,Y=Limit-8.4,Z=Base.Z+2.43;
    // Грани кожуха сходятся к плоскому носу. У стекла небольшая выпуклость,
    // собственный уклон к водителю и заглубление за противобликовую кромку.
    const auto PointAt=[&](double U,double W,double H,double D,Finish F)
    {
        const auto Q=Box.Line[std::size_t(std::lround(U*Count))].P;
        const double A=Q.X*W,B=Q.Y*H;
        const double Rear=Coachwork::Step(0.,-2.4,D);
        const double Tilt=.129+.046*Rear;
        const double Curve=.0016*(A*A+B*B)*Rear;
        const double T=Frame.Id==14 ? 1.19 : 1.;
        const double Dome=Priora ? Coachwork::Step(-1.78,4.8,D)*(1.03-.014*A*A-.021*B*B) : 0.;
        return Metal({X+T*D-Tilt*A-.093*B+Curve+Dome,Frame.Side*(Y+A),Z+B},F);
    };
    struct Ring {double W,H,D;Finish F;};
    constexpr Ring Shell[]={{.015,.015,4.83,Grained},{.42,.48,4.71,Grained},
        {.715,.65,4.53,Grained},{.824,.72,4.34,Grained},{.89,.8,4.,Grained},
        {.94,.897,3.54,Polymer},{.97,.95,2.91,Polymer},{.986,.975,2.03,Polymer},
        {.998,.997,-1.74,Polymer},{.995,.993,-1.87,Edge},{.988,.981,-1.95,Lip},
        {.986,.981,-2.08,Felt},{1.,1.,-2.23,Black},{1.,1.,-3.38,Polymer},
        {.997,.991,-3.58,Edge},{.982,.972,-3.71,Polymer},{.95,.921,-3.79,Lip},
        {.929,.889,-3.72,Felt},{.922,.878,-3.6,Felt},{.91,.86,-2.71,Black},
        {.872,.822,-2.55,Black},{.869,.814,-2.61,Alloy},{.859,.799,-2.70,Lens},
        {.675,.628,-2.70,Lens},{.465,.432,-2.70,Lens},{.204,.19,-2.70,Lens},{.016,.015,-2.70,Lens}};
    for (std::size_t J=1;J<std::size(Shell);++J)
    {
        const auto& A=Shell[J-1];
        const auto& B=Shell[J];
        Grid(M,Count,2,[&](double U,double V)
        {
            return PointAt(U,std::lerp(A.W,B.W,V),std::lerp(A.H,B.H,V),std::lerp(A.D,B.D,V),B.F);
        },Frame.Side>0);
    }
    // Плоские торцы замыкаем веером, ось в центре не образует нулевых граней.
    for (bool Rear:{false,true})
    {
        const auto& R=Rear ? Shell[std::size(Shell)-1] : Shell[0];
        const auto Centre=std::uint32_t(M.Vertices.size());
        const double Sign=Rear ? -1. : 1.,K=Rear ? .175 : .129;
        const double Inv=Sign/std::hypot(1.,K,.093);
        for (int I=-1;I<Count;++I)
        {
            auto V=PointAt(I<0 ? 0. : double(I)/Count,I<0 ? 0. : R.W,I<0 ? 0. : R.H,R.D,R.F);
            V.Normal[0]=float(Inv); V.Normal[1]=float(Inv*K*Frame.Side); V.Normal[2]=float(Inv*.093);
            M.Vertices.push_back(V);
            if (I>=0)
            {
                auto A=Centre+1+I,B=Centre+1+(I+1)%Count;
                if ((Frame.Side>0)!=Rear) std::swap(A,B);
                M.Indices.insert(M.Indices.end(),{Centre,A,B});
            }
        }
    }
    // Крайняя точка определяется по скруглённому профилю, а не по
    // пересечению продолжений прямых сторон. Ширина по зеркалам стабильна.
    double Outer=0.;
    for (std::size_t I=Start;I<M.Vertices.size();++I)
        Outer=std::max(Outer,std::abs(double(M.Vertices[I].Position[1])));
    for (std::size_t I=Start;I<M.Vertices.size();++I)
        M.Vertices[I].Position[1]+=float(Frame.Side*(Limit-Outer));
}

// Наружная накладка B-стойки. Расположена над несущим профилем
// кузова и остаётся на нём при открытии обеих дверей.
inline void Post(FRefinedSection& M,const Opening& Frame)
{
    struct Level {double X,D;Finish F;};
    constexpr Finish Matte{0x040505,.84f,.01f};
    constexpr Level Shape[]={{-2.33,1.17,Felt},{-2.23,2.28,Lip},{-2.01,2.58,Cord},
        {-1.8,2.65,Lip},{-1.61,2.59,Lip},{-1.53,2.57,Black},{-1.43,2.65,Lip},
        {-.35,2.75,Matte},{.04,2.76,Matte},{.85,2.73,Matte},
        {1.52,2.65,Matte},{1.68,2.58,Lip},{1.78,2.63,Lip},{2.02,2.61,Cord},
        {2.31,2.27,Lip},{2.4,1.15,Felt}};
    const auto& P=Frame.P;
    Grid(M,int(std::size(Shape))-1,32,[&](double U,double T)
    {
        const auto [X,D,F]=Shape[std::size_t(std::lround(U*(std::size(Shape)-1)))];
        const double X0=P.B-.14+.62*T;
        const double H=.62+(P.Top-P.Base-1.)*T;
        const double End=Coachwork::Step(.94,1.,T)+Coachwork::Step(.05,0.,T);
        return Metal(Frame.At(X0+X*(1.+.08*T),H,D-.86*End),F);
    },Frame.Side>0);
}

inline constexpr Finish Strap{0x101112,.891f,.013f};

inline bool InsidePost(FRefinedSection& M,bool Sedan)
{
    // Исходный ремень шёл вертикально от пола и на 7 см выходил
    // за наклонное боковое стекло. Выше полки он следует наклону стойки.
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (std::abs(Y)<71. || X< -56. || X> -15. || Z<30. || V.Color[0]!=19 ||
            V.Color[1]!=19 || V.Color[2]!=19 || !Match(V,.9,0.)) continue;
        Vintage::FinishVertex(V,Strap);
        if (!Vintage::Transform(V,[Sedan](V3 Q)
        {
            const double H=std::max(0.,Q.Z-(Sedan ? 95. : 92.));
            Q.Y-=std::copysign(.397*H*Coachwork::Step(0.,6.,H),Q.Y);
            return Q;
        })) return false;
    }
    return true;
}

inline bool OriginalMirror(const FVertex& V,bool Sedan)
{
    const auto [X,Y,Z]=Point(V);
    if (std::abs(Y)<73. || X<70. || X>93. || Z<90. || Z>110.) return false;
    return (Match(V,.30,0.) && V.Color[0]==5) || (Match(V,.02,1.) && V.Color[0]==191) ||
        (V.Color[0]==3 && Match(V,.35,0.) && X>78. && X<89. && Z>(Sedan ? 96.14 : 93.4));
}

inline bool OriginalHandle(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (std::abs(Y)<79. || X< -78. || X>5. || Z<72. || Z>89.) return false;
    return Match(V,.31,.16) || Match(V,.68,.01) || Match(V,.59,.02) ||
           Match(V,.35,.09) || Match(V,.85,0.) || Match(V,.27,.86) || Match(V,.19,.92);
}

inline bool OriginalSeal(const FVertex& V,bool Long)
{
    const auto [X,Y,Z]=Point(V);
    if (Z<87. || std::abs(Y)<51. || X>101. || X< -153.) return false;
    // Сохраняем решётки вытяжки за окном (цвета 3 и 7) и нижнюю полку
    // двери. У 2108 за B-стойкой одно непрерывное боковое стекло.
    return (Match(V,.51,0.) && V.Color[0]==4) || Match(V,.51,.08) ||
           Match(V,.37,.36) || Match(V,.49,.28) || Match(V,.50,.07) ||
           (Long && Match(V,.35,0.) && V.Color[0]==4 && X< -61.);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id!=2 && Id!=12 && Id!=13) return true;
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    if (Panel>0 && (Panel<10 || Panel>13)) return true;
    const bool Sedan=Id==13,Long=Id==12,Whole=Panel<0;
    std::size_t Index=Parts.size();
    const FRefinedSection* Paint=nullptr;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==1) Index=I;
        if (Parts[I].Material==(Sedan ? 21u : 19u)) Paint=&Storage[I];
    }
    if (!Paint || Index>=Parts.size()) return false;
    auto& M=Storage[Index];
    std::array<FactoryDetails::Bounds,4> Anchors;
    for (const auto& V:M.Vertices)
    {
        if (!OriginalHandle(V) || !Match(V,.31,.16)) continue;
        const auto P=Point(V);
        Anchors[(P.X< -49. ? 2 : 0)+(P.Y>0.)].Add(P);
    }
    Vintage::Remove(M,[&](const FVertex& V)
        {return OriginalMirror(V,Sedan) || OriginalHandle(V) || OriginalSeal(V,Long);});
    if ((Whole || Panel==0) && !InsidePost(M,Sedan)) return false;
    for (int S:{-1,1})
    {
        const Opening Frame{Id,S,WindowFrame::Profiles[Sedan ? 4 : 2]};
        if (Whole || Panel==0) { Seal(M,Frame,2); Post(M,Frame); }
        for (int J=0;J<2;++J)
        {
            const int Number=2*J+(S>0);
            if (!Whole && Panel!=10+Number) continue;
            Seal(M,Frame,J);
            if (!(Long && J) && !Pull(M,*Paint,S,!J,Anchors[Number])) return false;
            if (!J) Mirror(M,Frame);
        }
    }
    Parts[Index]=M.View(1);
    return true;
}
}
