// МТ для штатной штамповки 21214. Размеры до масштабирования ступицы.
#pragma once
#include "P35FactoryRim.h"
#include "P35Niva.h"

namespace PosadkaBake::NivaTyre
{
using namespace Niva;
inline constexpr Surface Channel{1,0x010101,1.f,0},Wall{1,0x030303,.79f,0},
    Edge{1,0x040404,.75f,0},Tread{1,0x030303,.88f,0};
inline constexpr int PitchCount=32;

inline Vec Polar(double Angle,double Depth,double R)
{
    return {R*std::cos(Angle),Depth,R*std::sin(Angle)};
}

// Каждая шашка имеет наклонные стенки, фаску, излом по ширине и прорезь
// на беговой дорожке. Внешняя часть плеча огибает торец каркаса.
inline void Block(Car& G,int S,int I,bool Shoulder,double Offset)
{
    constexpr double Pitch=2.*Pi/PitchCount;
    const bool Long=(I%2)!=0;
    const double Angle=Pitch*(I+Offset+(Shoulder ? .38 : 0.));
    const auto At=[&](double U,double V,int Tier)
    {
        constexpr double Row[]={0.,.16,.435,.49,.545,.84,1.};
        const double A=Row[int(std::lround(6.*U))];
        const double Inset=Tier==2 ? .235 : Tier==1 ? .105 : 0.;
        const double Lo=Shoulder ? (Long ? 4.32 : 4.08) : .24;
        const double Hi=Shoulder ? (Long ? 8.42 : 8.12) : (Long ? 3.65 : 3.48);
        const double Y=std::lerp(Lo+Inset,Hi-Inset,V);
        const double Cut=std::abs(2.*V-1.);
        const double Lean=(Shoulder ? -.73 : 1.04)*(2.*V-1.)+.41*(1.-Cut);
        const double Span=(Long ? 4.23 : 3.95)-2.*Inset-.62*std::pow(Cut,4.);
        const double Notch=Shoulder && V>.79 ? .37*(1.-std::abs(2.*A-1.)) : 0.;
        const double Phase=Angle+(Lean+Span*(A-.5)+Notch)/28.;
        const double Side=std::max(0.,Y-6.);
        const double Crown=28.48-.011*std::max(0.,Y-1.)-.246*Side*Side;
        const double Sipe=A==.49 ? .15*(Shoulder ? 1.-V : V) : 0.;
        const double R=Tier==0 ? 26.55-.21*Side : Crown-(Tier==1 ? .18 : Sipe);
        return Polar(Phase,S*Y,R);
    };
    const auto Normal=Polar(Angle,0.,1.);
    const auto Tangent=Polar(Angle+.5*Pi,0.,1.);
    G.Grid(Tread,6,5,Normal,[&](double U,double V){return At(U,V,2);});
    for (int End:{0,1}) for (int Tier:{0,1})
    {
        const double Sign=2.*End-1.;
        const Surface Mat=Tier ? Edge : Wall;
        G.Grid(Mat,6,1,Right*(Sign*S),[&](double U,double T){return At(U,End,Tier+int(T));});
        G.Grid(Mat,5,1,Tangent*Sign,[&](double V,double T){return At(End,V,Tier+int(T));});
    }
}

inline bool Build(int Corner,const FSection& Stock,std::vector<FRefinedSection>& Storage,
                  std::vector<FSection>& Tyre)
{
    if (Corner<0 || Corner>3 || Stock.Material!=1 || !Stock.Vertices || !Stock.Indices ||
        !Stock.NumVertices || Stock.NumIndices%3) return false;
    Car G{false,0};
    auto& Mesh=G.Out[1];
    // Сохраняем исходные боковины, включая посадочную кромку и литое клеймо.
    // Торцы плеча соединяются с 48 вершинами каждого исходного кольца.
    unsigned Seat=0;
    std::array<std::array<Vec,48>,2> Shoulder{};
    for (unsigned I=0;I<Stock.NumIndices;I+=3)
    {
        FVertex V[3];
        double Outer=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto K=Stock.IndexAt(I+J);
            if (K>=Stock.NumVertices) return false;
            V[J]=Stock.Vertex(K);
            const double R=FactoryRim::Radius(V[J]);
            if (!std::isfinite(R) || R<18.899 || R>28.481) return false;
            Outer=std::max(Outer,R);
        }
        if (Outer>26.149) continue;
        for (const auto& P:V)
        {
            const auto [X,Y,Z]=Point(P);
            const double R=FactoryRim::Radius(P);
            if (R<18.901 && std::abs(std::abs(Y)-7.525)<.001) ++Seat;
            if (std::abs(R-26.148)<.001 && std::abs(std::abs(Y)-8.6625)<.001)
                Shoulder[Y>0][(48+int(std::lround(std::atan2(Z,X)*24./Pi)))%48]={X,Y,Z};
            Mesh.Indices.push_back(std::uint32_t(Mesh.Vertices.size()));
            Mesh.Vertices.push_back(P);
        }
    }
    if (Seat!=288) return false;
    for (const auto& Ring:Shoulder) for (const Vec P:Ring) if (P.Y==0.) return false;
    for (int J:{-1,1})
    {
        const int S=Corner%2 ? J : -J;
        G.Grid(Channel,48,5,Forward,[&](double U,double V)
        {
            // Координаты границы берём из исходной боковины. Повторный
            // расчёт через sin/cos даёт другой float и после деления
            // разрыва оставляет разные вершины у канавки и боковины.
            if (V==0.) return Shoulder[S>0][int(std::lround(48.*U))%48];
            constexpr double Profile[][2]={{8.6625,26.148},{8.46,26.42},{8.,26.62},
                                           {6.3,26.82},{3.8,26.91},{0.,26.95}};
            const auto& P=Profile[int(std::lround(5.*V))];
            return Polar(U*2.*Pi,P[0]*S,P[1]);
        });
        for (int I=0;I<PitchCount;++I)
            for (bool ShoulderRow:{false,true}) Block(G,S,I,ShoulderRow,J>0 ? .48 : 0.);
    }
    if (!G.Valid) return false;
    Storage.clear();
    Storage.push_back(std::move(Mesh));
    Tyre={Storage.front().View(1)};
    return true;
}
}
