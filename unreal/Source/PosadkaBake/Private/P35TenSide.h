#pragma once
#include "P35TenBody.h"
#include "P35FifteenMudguards.h"

namespace PosadkaBake::TenSide
{
using TenBody::Form;
using Coachwork::Step;
using Vintage::Grid;
using Coachwork::FrontTrim::Finish;
constexpr Finish Edge{0x111416,.52f,.06f},Rubber{0x090b0d,.62f,.04f},
    Lip{0x191b1d,.46f,.05f},Gap{0x020203,.78f,.02f};

// Контур лючка правого крыла с утопленной выемкой под палец.
// Середину оставляем окрашенной тем же материалом, что и четверть.
inline bool Fuel(const FRefinedSection& Paint,FRefinedSection& Trim,bool Priora=false)
{
    const double X=Priora ? -145.3 : -140.2,Z=Priora ? 70.1 : 67.38;
    const FactoryDetails::Patch Side(Paint,1,X,Z);
    FactoryDetails::Detail Door{Trim,Side,1,X,Z};
    SamaraDoors::Track Outline;
    Outline.Make({{{-9.43,-6.21},{9.43,-6.21},{9.43,6.21},{-9.43,6.21}}},-1,Priora ? 3.15 : 1.84);
    struct Line {double Shift,Height;Finish F;};
    constexpr Line Rim[]={{.27,-.16,Edge},{.22,.063,Edge},{.14,.085,Gap},
        {-.112,.096,Gap},{-.18,.11,Lip},{-.227,-.13,Lip}};
    const int N=int(Outline.Line.size()-1);
    Grid(Trim,N,5,[&](double U,double V)
    {
        const auto [P,Normal]=Outline.Line[std::lround(N*U)];
        const auto R=Rim[std::lround(V*5.)];
        const auto At=P+Normal*R.Shift;
        return Door.Vertex(At.X,At.Y,R.Height,R.F);
    },true);
    Door.Stamp(-9.05,.05,2.5,32,{{.86,1.56,-.112,Gap},{.78,1.51,.146,Edge},
        {.71,1.34,.162,Lip},{.6,1.16,.107,Gap}});
    return Door.Valid;
}

// Накладки отформованы по отдельности. Положение стыка следует
// за каждой створкой и не переходит на соседнюю съёмную панель.
inline void Protector(int Part,int S,FRefinedSection& Trim)
{
    struct Fold {double Z,Y,Curve;Finish F;};
    constexpr Fold Rows[]={{32.32,78.5,1.,Gap},{32.24,79.61,1.05,Gap},
        {32.01,79.87,1.07,Lip},{31.73,79.98,1.07,Lip},{31.39,79.97,1.07,Edge},
        {30.82,79.92,1.08,Edge},{28.17,79.57,1.08,Edge},{24.48,78.71,1.,Rubber},
        {21.56,77.74,.91,Rubber},{20.84,77.39,.91,Edge},{20.6,76.88,.91,Rubber},
        {20.53,74.,.74,Gap}};
    Grid(Trim,Part==8 ? 10 : 78,int(std::size(Rows)-1),[&](double U,double V)
    {
        const auto R=Rows[std::lround(V*(std::size(Rows)-1))];
        const auto At=[&](double X){return Form({X,82.,R.Z}).X;};
        const double A=Part==8 ? At(93.6) : Part==10 ? At(-20.) : At(-81.3);
        const double B=Part==8 ? 94.63 : Part==10 ? At(93.3) : At(-20.);
        const double X=std::lerp(A+.12,B-.12,U);
        const double LipDepth=1.-Step(0.,.84,std::min(X-A,B-X));
        const double Y=R.Y+R.Curve*(2.16*Step(70.,90.,X)+2.29*Step(68.,81.,-X))-.79*LipDepth;
        return SamaraDoors::Metal({X,S*Y,R.Z},R.F);
    },S<0);
}

inline bool Apply(int Panel,const FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Panel<=0)
    {
        if (!Fuel(Paint,Trim)) return false;
        const auto Begin=Trim.Vertices.size();
        FifteenMudguards::Build(Trim);
        for (auto I=Begin;I<Trim.Vertices.size();++I)
            Trim.Vertices[I].Position[0]-=1.6f;
    }
    for (int S:{-1,1}) for (int Part:{8,10,12})
        if (Panel<0 || Panel==Part+(S>0)) Protector(Part,S,Trim);
    return true;
}
}
