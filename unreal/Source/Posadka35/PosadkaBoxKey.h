// «Первый ряд». Запасной ключ от бокса в локальных сантиметрах UE.
// Ушко и кольцо со стороны −Y, конец лезвия в +Y. При смене рук
// поворачивается весь ключ, включая фрезеровку и оба витка пружины.
#pragma once
#include "PosadkaHandset.h"
#include <algorithm>

namespace PosadkaFirst::BoxKey
{
using PosadkaStory::Handset::Mesh;
inline constexpr double RingY=-4.18,GripY=-5.4,GripZ=.205,BladeZ=.145;
inline constexpr double HeadY=-1.11,HeadZ=.325;
namespace Detail
{
using P=PosadkaStory::Handset::Point;
using F=PosadkaStory::Handset::Finish;
using Axis=PosadkaStory::Handset::Axis;
using Id=Mesh::Index;
constexpr double Circle=2.*std::numbers::pi;
constexpr F Chrome{0x9c9a92,.22f,.94f},Steel{0x676965,.36f,.91f},
    Shoulder{0x807b69,.34f,.89f},Worn{0xb1a689,.31f,.91f},
    Brass{0xa15d18,.33f,.84f},Oxide{0x552d0c,.48f,.75f},
    Groove{0x353932,.46f,.84f},Cut{0x9e9880,.30f,.90f},
    Mould{0x060908,.49f,.01f},Edge{0x101513,.39f,.02f},
    Scuff{0x171a16,.41f,.02f},Gasket{0x020302,.65f,.01f},Ink{0x071516,.39f,.05f};

inline P Minus(P A,P B) {return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
inline P Plus(P A,P B) {return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline P Scale(P A,double K) {return {A.X*K,A.Y*K,A.Z*K};}
inline P Unit(P A) {return Scale(A,1./std::hypot(A.X,A.Y,A.Z));}
inline P Cross(P A,P B) {return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}

// Двойная заводная пружина. Подъём между витками занимает только
// свободный сектор в 40°, торцы обрезаны и закрыты отдельными сечениями.
inline void SplitRing(Mesh& M)
{
    constexpr Id Steps=72,Last=Steps*2-8,Sides=12;
    constexpr double R=1.22,Wire=.10;
    Id Previous=0;
    for (Id I=0;I<=Last;++I)
    {
        const double A=Circle*(I+31)/Steps,C=std::cos(A),S=std::sin(A);
        const double T=std::clamp((double(I)-Last+Steps)/8.,0.,1.);
        const double H=(2.*GripZ-2.*Wire);
        const P Centre{R*C,RingY+R*S,H*(T*T*(3.-2.*T)-.5)};
        const P Along=Unit({-R*S,R*C,H*6.*T*(1.-T)*Steps/(8.*Circle)});
        const P U{C,S,0.},V=Cross(Along,U);
        const Id Start=Id(M.Vertices.size());
        for (Id J=0;J<Sides;++J)
        {
            const double B=Circle*J/Sides;
            const auto N=Plus(Scale(U,std::cos(B)),Scale(V,std::sin(B)));
            M.Add(Plus(Centre,Scale(N,Wire)),N,(I+3*J)%17==0 ? Steel:Chrome);
        }
        if (I>0) for (Id J=0;J<Sides;++J)
        {
            const Id K=(J+1)%Sides;
            M.Indices.insert(M.Indices.end(),{Previous+J,Start+K,Previous+K,Previous+J,Start+J,Start+K});
        }
        if (I==0 || I==Last)
        {
            const P N=Scale(Along,I ? 1.:-1.);
            const Id CentreId=Id(M.Vertices.size());
            M.Add(Centre,N,Steel);
            for (Id J=0;J<Sides;++J)
            {
                const auto& X=M.Vertices[Start+J].Position;
                M.Add({X[0],X[1],X[2]},N,Steel);
                const Id A1=CentreId+1+J,B1=CentreId+1+(J+1)%Sides;
                M.Indices.insert(M.Indices.end(),{CentreId,I ? B1:A1,I ? A1:B1});
            }
        }
        Previous=Start;
    }
}

// Плоская штампованная дужка проходит сквозь кольцо в плоскости YZ.
// Внутри остаётся просвет под два витка, дальний край вплавлен в обойму.
inline void Bail(Mesh& M)
{
    constexpr Id Count=36,Sides=10;
    const Id Start=Id(M.Vertices.size());
    for (Id I=0;I<Count;++I)
    {
        const double A=Circle*I/Count,C=std::cos(A),S=std::sin(A);
        const P Centre{0.,-2.94+.491*C,.257*S};
        const P V=Unit({0.,.257*C,.491*S});
        for (Id J=0;J<Sides;++J)
        {
            const double B=Circle*J/Sides,U=std::cos(B),W=std::sin(B);
            const auto D=Plus(P{.136*U,0.,0.},Scale(V,.048*W));
            const auto N=Unit(Plus(P{U/.136,0.,0.},Scale(V,W/.048)));
            M.Add(Plus(Centre,D),N,J<7 ? Steel:Chrome);
            const Id L=Start+I*Sides,R=Start+((I+1)%Count)*Sides,K=(J+1)%Sides;
            M.Indices.insert(M.Indices.end(),{L+J,R+K,L+K,L+J,R+J,R+K});
        }
    }
}

// Литьё из тёмного пластика, стык полуформ, углублённый латунный
// шильдик и рифлёные площадки под большой палец с обеих сторон.
inline void Bow(Mesh& M)
{
    M.Part({0.,HeadY,0.},Axis::Top,.85,.88,7,{
        {-.256,.022,-90,Mould},{-.257,.105,-90,Mould},{-.304,.168,-63,Gasket},
        {-.325,.24,-90,Edge},{-.32,.44,-84,Mould},{-.29,.57,-66,Edge},
        {-.206,.67,-36,Scuff},{-.092,.719,-8,Edge},{-.033,.72,2,Mould},
        {-.018,.708,41,Gasket},{.017,.708,-41,Gasket},{.032,.72,-2,Mould},
        {.092,.719,8,Edge},{.206,.67,36,Scuff},{.29,.57,66,Edge},
        {.32,.44,84,Mould},{.325,.24,90,Edge},{.304,.168,63,Gasket},
        {.257,.105,90,Mould},{.256,.022,90,Mould}});
    for (int Side:{1,-1})
    {
        const auto A=Side>0 ? Axis::Top:Axis::Bottom;
        M.Part({0.,HeadY,0.},A,0.,0.,11,{
            {.24,.844,-90,Gasket},{.274,.865,7,Gasket},{.312,.832,72,Worn},
            {.318,.782,90,Brass},{.298,.761,135,Oxide},{.302,.713,90,Brass}});
        // Собственный знак «35» с телефона, повёрнутый в плоскость ключа.
        const auto First=M.Vertices.size();
        PosadkaStory::Handset::Emblem(M,false);
        PosadkaStory::Handset::Emblem(M,true);
        for (auto I=First;I<M.Vertices.size();++I)
        {
            auto& V=M.Vertices[I];
            const auto& Q=V.Position;
            const auto& N=V.Normal;
            const P At{-.683*(Q[1]+1.86),HeadY-.683*Side*Q[2],Side*(.296+.683*(Q[0]-.28))};
            const P Normal{-N[1],-Side*N[2],Side*N[0]};
            V={{float(At.X),float(At.Y),float(At.Z)},
               {float(Normal.X),float(Normal.Y),float(Normal.Z)},
               {-12.f-Ink.Rough,-12.f-Ink.Metal},
               {std::uint8_t(Ink.RGB>>16),std::uint8_t(Ink.RGB>>8),std::uint8_t(Ink.RGB),255}};
        }
        for (double Sign:{-1.,1.}) for (int J=-2;J<=2;++J)
        {
            M.Part({Sign*1.253,HeadY+J*.292,0.},A,0.,.106,2,{
                {.302,.035,-90,Mould},{.318,.048,9,Scuff},{.325,.021,90,Edge}});
        }
    }
}

inline void Quad(Mesh& M,P A,P B,P C,P D,F Finish)
{
    const Id I=Id(M.Vertices.size());
    const P N=Unit(Cross(Minus(C,A),Minus(D,B)));
    for (P V:{A,B,C,D}) M.Add(V,N,Finish);
    M.Indices.insert(M.Indices.end(),{I,I+2,I+1,I,I+3,I+2});
}

inline void Blade(Mesh& M)
{
    // Отпечатки фрезы образуют асимметричные зубья. По длине обеих
    // плоскостей идёт настоящий фигурный паз, на кончике сходит фаска.
    struct CutAt {double Y,Left,Right=.5,Thin=1.;};
    constexpr CutAt Stations[]={
        {.29,-.68,.68},{.71,-.68,.68},{.754,-.657,.657},{.816,-.5},
        {1.35,-.5},{1.537,-.319},{1.645,-.31},{1.847,-.5},{2.05,-.5},
        {2.333,-.221},{2.46,-.224},{2.736,-.5},{2.899,-.5},{3.042,-.374},
        {3.139,-.374},{3.281,-.5},{3.492,-.5},{3.723,-.268},{3.86,-.268},
        {4.09,-.5},{4.257,-.5},{4.531,-.216},{4.704,-.216},{5.014,-.5},
        {5.183,-.5},{5.421,-.319,.321,.754},{5.5,-.24,.246,.398}};
    constexpr int N=14;
    struct Section {P Up[N],Down[N];} Prev{};
    bool First=true;
    for (const auto& S:Stations)
    {
        constexpr double H=BladeZ;
        const double X[N]={S.Left,S.Left+.033,-.16,-.129,-.1,-.078,-.018,.020,.055,.119,
                           .157,.181,S.Right-.033,S.Right};
        constexpr double Top[N]={.104,H,H,.141,.079,.07,.07,.092,.14,H,H,H,H,.11};
        constexpr double Low[N]={.104,H,H,H,H,H,.13,.071,.061,.061,.086,H,H,.11};
        Section Next;
        for (int J=0;J<N;++J)
        {
            Next.Up[J]={X[J],S.Y,Top[J]*S.Thin};
            Next.Down[J]={X[J],S.Y,-Low[J]*S.Thin};
        }
        for (int J=0;J<N-1;++J)
        {
            if (First)
                Quad(M,Next.Up[J],Next.Down[J],Next.Down[J+1],Next.Up[J+1],Steel);
            else
            {
                const F Outer=J==0 || J==N-2 ? Worn:Shoulder;
                Quad(M,Prev.Up[J],Prev.Up[J+1],Next.Up[J+1],Next.Up[J],J>=3 && J<=6 ? Groove:Outer);
                Quad(M,Prev.Down[J+1],Prev.Down[J],Next.Down[J],Next.Down[J+1],J>=6 && J<=9 ? Groove:Outer);
            }
            if (&S==&Stations[std::size(Stations)-1])
                Quad(M,Next.Down[J],Next.Up[J],Next.Up[J+1],Next.Down[J+1],Worn);
        }
        if (!First)
        {
            Quad(M,Prev.Down[0],Prev.Up[0],Next.Up[0],Next.Down[0],S.Left==-.5 ? Cut:Worn);
            Quad(M,Prev.Up[N-1],Prev.Down[N-1],Next.Down[N-1],Next.Up[N-1],Steel);
        }
        First=false;
        Prev=Next;
    }
}
}

inline Mesh Build()
{
    Mesh M;
    M.Vertices.reserve(10400);
    M.Indices.reserve(36000);
    Detail::Bow(M);
    Detail::Blade(M);
    Detail::Bail(M);
    Detail::SplitRing(M);
    return M;
}
}
