// Опоры оторванной панели в локальных метрах Three. Поиск ведём уже
// после деформации. Все выходные точки принадлежат исходному мешу.
#pragma once
#include "PosadkaSoft.h"
#include <limits>

namespace PosadkaPanels
{
namespace HullDetail
{
using PosadkaSoft::Vec;
inline Vec Normal(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}

// Вектор от ближайшей точки треугольника. Проверять
// только расстояния до плоскостей нельзя, особенно у тонких кромок.
inline Vec Gap(Vec P,Vec AB,Vec AC,Vec PlaneGap)
{
    const double D1=P.Dot(AB),D2=P.Dot(AC);
    if (D1<=0. && D2<=0.) return P;
    const Vec B=P-AB;
    const double D3=B.Dot(AB),D4=B.Dot(AC);
    if (D3>=0. && D4<=D3) return B;
    if (D1>=0. && D3<=0. && D1*D4<=D3*D2)
        return P-AB*(D1/(D1-D3));
    const Vec C=P-AC;
    const double D5=C.Dot(AB),D6=C.Dot(AC);
    if (D6>=0. && D5<=D6) return C;
    if (D2>=0. && D6<=0. && D5*D2<=D1*D6)
        return P-AC*(D2/(D2-D6));
    const double U=D4-D3,V=D5-D6;
    if (U>=0. && V>=0. && D3*D6<=D5*D4)
        return B-(AC-AB)*(U/(U+V));
    return PlaneGap;
}

struct Face
{
    unsigned A,B,C;
    Vec N,AB,AC;
};
struct Sample
{
    Vec P,Gap{};
    double Distance=0.;
};
}

// Инкрементальная оболочка. Пока не достигнут лимит, точка в пределах
// допуска от оболочки не может расширить опору ни по одной оси сильнее
// допуска. Цена шага зависит от числа ещё не покрытых точек.
inline std::vector<PosadkaSoft::Vec> Outline(std::span<const PosadkaSoft::Vec> Points)
{
    using namespace HullDetail;
    constexpr double Tolerance=.006;
    constexpr unsigned Limit=120;
    if (Points.empty()) return {};
    const auto Farthest=[&](auto Score)
    {
        Vec Best=Points.front();
        double High=-1.;
        for (Vec P:Points)
        {
            const double D=Score(P);
            if (D>High) { High=D; Best=P; }
        }
        return Best;
    };
    const Vec A=Farthest([&](Vec P){return (P-Points.front()).Squared();});
    const Vec B=Farthest([&](Vec P){return (P-A).Squared();});
    const Vec Line=B-A;
    if (Line.Squared()<1.e-20) return {A};
    const Vec C=Farthest([&](Vec P){return Normal(Line,P-A).Squared();});
    const Vec N=Normal(Line,C-A);
    if (N.Squared()<1.e-20*Line.Squared()) return {A,B};
    const Vec Unit=N*(1./std::sqrt(N.Squared()));
    const Vec D=Farthest([&](Vec P){return std::abs(Unit.Dot(P-A));});
    // Плоской штамповке для обхода граней достаточно временной вершины
    // в 0.01 мм над центром основания. В набор контактов она не попадает.
    const bool Flat=std::abs(Unit.Dot(D-A))<1.e-8;
    std::vector<Vec> Result{A,B,C,Flat ? (A+B+C)*(1./3.)+Unit*1.e-5 : D};
    const Vec Inside=(A+B+C+Result[3])*.25;
    std::vector<Sample> Active;
    Active.reserve(Points.size());
    for (Vec P:Points) Active.push_back({P});
    std::vector<Face> Faces;
    Faces.reserve(Limit*2);
    const auto Add=[&](unsigned I,unsigned J,unsigned K)
    {
        const auto Origin=Result[I];
        const auto AB=Result[J]-Origin,AC=Result[K]-Origin;
        auto Axis=Normal(AB,AC);
        if (Axis.Squared()<1.e-28) return;
        Axis=Axis*(1./std::sqrt(Axis.Squared()));
        if (Axis.Dot(Inside-Origin)>0.) Axis=Axis*(-1.);
        Faces.push_back({I,J,K,Axis,AB,AC});
    };
    Add(0,1,2); Add(0,1,3); Add(0,2,3); Add(1,2,3);
    using Edge=std::pair<unsigned,unsigned>;
    std::vector<Edge> Boundary;
    std::size_t Start=0;
    while (Result.size()<Limit)
    {
        Vec Next{};
        double Peak=Tolerance*Tolerance;
        std::size_t Size=0;
        for (auto& Q:Active)
        {
            // Вектор от проекции на выпуклую оболочку задаёт опорную
            // плоскость. Если новая вершина за ней, проекция не меняется.
            // Иначе ближайшая точка сместится на одну из новых граней,
            // либо вершина меша уже внутри оболочки.
            if (!Start || Q.Gap.Dot(Result.back()-Q.P)+Q.Distance>1.e-15)
            {
                double Best=std::numeric_limits<double>::max();
                for (std::size_t I=Start;I<Faces.size();++I)
                {
                    const auto& F=Faces[I];
                    const auto R=Q.P-Result[F.A];
                    const double H=R.Dot(F.N);
                    if (H<=1.e-11 || H*H>=Best) continue;
                    const Vec V=Gap(R,F.AB,F.AC,F.N*H);
                    if (V.Squared()<Best) { Best=V.Squared(); Q.Gap=V; }
                }
                if (Best==std::numeric_limits<double>::max() || Best<=Tolerance*Tolerance) continue;
                Q.Distance=Best;
            }
            if (Q.Distance>Peak) { Peak=Q.Distance; Next=Q.P; }
            Active[Size++]=Q;
        }
        if (!Size) break;
        Active.resize(Size);
        Boundary.clear();
        // У удаляемых граней общие рёбра встречаются дважды.
        const auto Toggle=[&](unsigned I,unsigned J)
        {
            const Edge E=std::minmax(I,J);
            const auto It=std::find(Boundary.begin(),Boundary.end(),E);
            if (It==Boundary.end()) Boundary.push_back(E);
            else { *It=Boundary.back(); Boundary.pop_back(); }
        };
        std::erase_if(Faces,[&](const Face& F)
        {
            const auto Origin=Result[F.A];
            if ((Next-Origin).Dot(F.N)<=1.e-11) return false;
            Toggle(F.A,F.B); Toggle(F.B,F.C); Toggle(F.C,F.A);
            return true;
        });
        Start=Faces.size();
        const unsigned K=unsigned(Result.size());
        Result.push_back(Next);
        for (auto [I,J]:Boundary) Add(I,J,K);
    }
    if (Flat) Result.erase(Result.begin()+3);
    return Result;
}
}
