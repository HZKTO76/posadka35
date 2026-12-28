// Последняя операция штамповки, после сборки кузова конкретной модели.
// Координаты и стрелы прогиба в сантиметрах. Выполняется только при запекании.
#pragma once
#include "P35Coachwork.h"
#include "../../Posadka35/PosadkaLineup.h"
#include <array>
#include <unordered_map>

namespace PosadkaBake::SurfaceForm
{
using Coachwork::V3;
using Coachwork::Step;

struct Die
{
    double Cowl, Nose, HalfWidth;   // рабочая зона листа между фальцами капота
    double Crown, Shoulder, Taper;  // высота свода, ось ребра, сужение к передку
    double Belt, SideBow, Rise;     // боковина, уход линии плеча к корме
    bool WholeTrim=false;
};

inline Die Profile(int Id)
{
    if (PosadkaLineup::Offroad(Id))
    {
        const double Offset=Id==9 ? 25. : 0.;
        return {88.+Offset,175.+Offset,61.,.51,44.,2.,87.,.39,0.};
    }
    if (Id==PosadkaLineup::Matiz) return {96.,161.,47.,1.1,32.,6.,68.,.49,.019};
    if (Id==PosadkaLineup::Tico) return {82.,151.,48.,.46,36.,2.,66.,.29,.005};
    if (Id==PosadkaLineup::Lanos) return {91.,190.,57.,1.07,42.,9.,67.,.53,.026};
    if (Id==PosadkaLineup::Kalina) return {108.,187.,60.,1.04,41.,7.,67.,.47,.026};
    if (Id==PosadkaLineup::Priora) return {107.,197.,62.,.96,48.,8.,72.,.44,.022};
    if (PosadkaLineup::TenFamily(Id)) return {108.,199.,62.,.92,49.,8.,71.,.42,.019};
    if (Id==6 || Id==19) return {110.,204.,62.,.89,51.,6.,Id==6 ? 71. : 68.,.42,.019};
    if (PosadkaLineup::Samara2(Id)) return {106.,197.,61.,.81,52.,7.,68.,.36,.013};
    if (PosadkaLineup::Samara(Id) || Id==8) return {103.,190.,60.,.62,53.,4.,69.,.30,.007};
    if (Id==10 || Id==11) return {94.,197.,59.,.38,Id==10 ? 31. : 39.,1.,68.,.24,0.};
    return {94.,191.,59.,.44,47.,.5,68.,.26,0.};
}

// Касательная равна нулю по контуру. В отличие от прогиба только по нормали
// все слои (наружный лист, усилитель, молдинг, полоса ДПС) движутся вместе.
inline double Bulge(double T)
{
    const double F=std::max(0.,1.-T*T);
    return F*F;
}
inline V3 Form(const Die& D,double X,double Y,double Z)
{
    const double A=std::abs(Y);
    if (X>D.Cowl && X<D.Nose && A<D.HalfWidth && Z>63. && Z<116.)
    {
        const double T=(X-D.Cowl)/(D.Nose-D.Cowl);
        const double Edge=D.Shoulder-T*D.Taper;
        const double Swage=Bulge((A-Edge)/7.)-.44*Bulge((A-Edge+6.)/5.);
        // В цельной модели нет номеров панелей. Плавно сходим к нулю
        // перед посадочной плоскостью корпуса фары и решётки.
        const double Casing=D.WholeTrim ? Step(D.Nose-38.,D.Nose-28.,X)*Step(89.,83.,Z) : 0.;
        const double Height=Step(63.,77.,Z)*Step(116.,112.,Z)*(1.-Casing);
        Z+=Height*Bulge(2.*T-1.)*(D.Crown*Bulge(A/D.HalfWidth)
            +.34*D.Crown*Swage*Step(D.HalfWidth,D.HalfWidth-7.,A));
    }
    if (A>58. && X> -89. && X<96. && Z>25. && Z<D.Belt+12.)
    {
        const double Level=Z-D.Belt+D.Rise*X;
        const double Feather=Step(-89.,-46.,X)*Step(96.,50.,X)*Step(58.,67.,A);
        const double Bow=Bulge((Level+9.)/20.);
        const double Fold=.5*Bulge(Level/6.5)-.32*Bulge((Level+6.)/5.5);
        const double Return=.64*Bulge((Level+25.)/10.);
        Y+=(Y<0. ? -1. : 1.)*D.SideBow*Feather*(Bow+Fold-Return)*Step(25.,37.,Z);
    }
    return {X,Y,Z};
}

inline V3 Point(const FVertex& V) { return {V.Position[0],V.Position[1],V.Position[2]}; }
inline V3 Axis(const FVertex& V) { return {V.Normal[0],V.Normal[1],V.Normal[2]}; }

inline void Press(const Die& D,FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const auto To=Form(D,X,Y,Z);
    if (To.Y==Y && To.Z==Z) return;
    constexpr double H=.015;
    const V3 I=Form(D,X+H,Y,Z)-Form(D,X-H,Y,Z);
    const V3 J=Form(D,X,Y+H,Z)-Form(D,X,Y-H,Z);
    const V3 K=Form(D,X,Y,Z+H)-Form(D,X,Y,Z-H);
    const V3 A=J.Cross(K),B=K.Cross(I),C=I.Cross(J);
    const auto [P,Q,R]=Axis(V);
    const V3 N{A.X*P+B.X*Q+C.X*R,A.Y*P+B.Y*Q+C.Y*R,A.Z*P+B.Z*Q+C.Z*R};
    const double L=std::sqrt(N.Dot(N));
    if (L<1.e-12) return;
    V.Position[1]=float(To.Y); V.Position[2]=float(To.Z);
    V.Normal[0]=float(N.X/L); V.Normal[1]=float(N.Y/L); V.Normal[2]=float(N.Z/L);
}

// Средняя точка кубической кривой Эрмита с касательными, спроецированными
// на плоскости концов ребра. У открытого края и шва UV нет второго лица:
// сохраняем исходную хорду, чтобы между листами не появилась щель.
using Index=std::uint32_t;
inline std::uint64_t Key(Index A,Index B)
{
    return (std::uint64_t(std::min(A,B))<<32)|std::max(A,B);
}
struct Bend
{
    double Lift=0.;
    Index Count=0, Mid=0;
};
// Разбиение только согласованных пар. При совпадающих координатах
// по разные стороны шва UV индексы и значения UV по-прежнему раздельны.
inline void Split(FRefinedSection& M,std::unordered_map<std::uint64_t,Bend>& Edges)
{
    auto& V=M.Vertices;
    auto& F=M.Indices;
    if (Edges.empty()) return;
    std::vector<Index> Out;
    Out.reserve(F.size()+Edges.size()*6);
    for (std::size_t I=0;I<F.size();I+=3)
    {
        Index Mid[3]{},Count=0;
        for (unsigned J=0;J<3;++J)
        {
            const Index A=F[I+J],B=F[I+(J+1)%3];
            const auto It=Edges.find(Key(A,B));
            if (It==Edges.end() || It->second.Count!=2 || std::abs(It->second.Lift)<.01) continue;
            auto& Arc=It->second;
            if (!Arc.Mid)
            {
                auto Vertex=Refinement::Middle(V[A],V[B]);
                for (unsigned K=0;K<3;++K)
                    Vertex.Position[K]+=float(Vertex.Normal[K]*Arc.Lift);
                Arc.Mid=Index(V.size());
                V.push_back(Vertex);
            }
            Mid[J]=Arc.Mid;
            ++Count;
        }
        if (!Count) { Out.insert(Out.end(),{F[I],F[I+1],F[I+2]}); continue; }
        // При двух делениях поворачиваем тройку, чтобы ребро C–A осталось целым.
        unsigned J=0;
        if (Count==1) while (!Mid[J]) ++J;
        if (Count==2) while (Mid[(J+2)%3]) ++J;
        const Index A=F[I+J],B=F[I+(J+1)%3],C=F[I+(J+2)%3];
        const Index U=Mid[J],W=Mid[(J+1)%3],T=Mid[(J+2)%3];
        if (Count==1) Out.insert(Out.end(),{A,U,C,U,B,C});
        if (Count==2) Out.insert(Out.end(),{A,U,C,U,B,W,U,W,C});
        if (Count==3) Out.insert(Out.end(),{A,U,T,U,B,W,T,W,C,U,W,T});
    }
    F.swap(Out);
}

inline void Curve(FRefinedSection& M)
{
    auto& V=M.Vertices;
    auto& F=M.Indices;
    std::unordered_map<std::uint64_t,Bend> Edges;
    for (std::size_t I=0;I<F.size();I+=3)
        for (unsigned J=0;J<3;++J)
        {
            const Index L=F[I+J],R=F[I+(J+1)%3];
            const auto& A=V[L]; const auto& B=V[R];
            if (A.Color[3]!=255 || B.Color[3]!=255) continue;
            const auto E=Point(B)-Point(A);
            const auto U=Axis(A),W=Axis(B);
            const double Len2=E.Dot(E);
            if (Len2<1.44 || Len2>144. || U.Dot(W)<.80) continue;
            const double S=E.Dot(U),T=E.Dot(W);
            const double Sag=(T-S)/8.;
            if (std::abs(Sag)<.021 || S*T>0. || S*S+T*T>.23*Len2) continue;
            auto& Arc=Edges[Key(L,R)];
            ++Arc.Count;
            const auto Area=E.Cross(Point(V[F[I+(J+2)%3]])-Point(A));
            // У узких треугольников прогиб ограничен высотой обоих соседей.
            const double Limit=std::min(.105,.09*std::sqrt(Area.Dot(Area)/Len2));
            const double Lift=std::min(std::abs(Sag),Limit);
            if (Arc.Count==1 || Lift<std::abs(Arc.Lift)) Arc.Lift=std::copysign(Lift,Sag);
        }
    Split(M,Edges);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    // Корпуса фар и решётка сменные. Кант MI_1 нельзя поднимать
    // вместе с капотом отдельно от отражателя MI_3 и стекла MI_5.
    if (Panel< -1 || Panel>14 || (Panel>=5 && Panel<=7)) return true;
    auto D=Profile(Id);
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto Mat=Parts[I].Material;
        const bool Paint=Mat==0 || Mat==17 || (Mat>=19 && Mat<=23);
        if (!Paint && Mat!=1) continue;
        auto& M=Storage[I];
        if (Paint) Curve(M);
        D.WholeTrim=Panel==-1 && !Paint;
        for (auto& V:M.Vertices) Press(D,V);
        Parts[I]=M.View(Mat);
    }
    return true;
}
}
