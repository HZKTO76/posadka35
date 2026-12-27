// У 2112 задний свес 849 мм при тех же задней оси и вырезах арок,
// что у седана 2110. Номер, выхлоп и посадка фонарей смещаются вместе.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::TwelveRear
{
inline constexpr float JointZ=54.84f;

// Последняя точка фальца арки лежит на 155,19 см. На прямом участке
// укорачиваем обе щеки, с 185 см сохраняем форму всей кормы.
inline Coachwork::V3 Form(Coachwork::V3 P)
{
    P.X+=9.5*Coachwork::Step(155.25,185.,-P.X);
    return P;
}

// Нижнюю отбортовку внутренней панели поднимаем над патрубком,
// а край защиты заканчиваем за вторым изгибом трубы.
inline Coachwork::V3 Apron(Coachwork::V3 P)
{
    using Coachwork::Step;
    const double W=Step(181.,195.,-P.X)*(1.-Step(4.7,12.6,std::abs(P.Y-35.5)));
    P.Z+=7.18*W*(1.-Step(20.,35.,P.Z));
    return Form(P);
}

inline Coachwork::V3 Guard(Coachwork::V3 P)
{
    using Coachwork::Step;
    const double W=Step(176.,196.,-P.X)*(1.-Step(4.7,13.,std::abs(P.Y-35.5)));
    P.X+=6.65*W;
    return Form(P);
}

// Входной шов повторяет все 32 сектора трубы. Две опорные ленты
// доходят до наклонного листа, не выходя через его нижнюю сторону.
inline void Silencer(FRefinedSection& Mesh)
{
    using Coachwork::FrontTrim::Finish;
    constexpr Finish Zinc{0x494c49,.46f,.67f},Seam{0x626460,.39f,.75f},Band{0x1c1f1e,.53f,.54f};
    struct Row { double X,Y,H,R; Finish Metal; };
    constexpr Row Rows[]={
        {-176.8,2.54,25.55,2.54,Zinc},{-176.63,2.68,25.57,2.68,Seam},
        {-176.38,2.69,25.58,2.69,Seam},{-176.21,2.6,25.58,2.6,Zinc},
        {-175.88,2.64,25.56,2.64,Zinc},{-175.72,2.95,25.51,2.92,Zinc},
        {-175.62,5.87,25.43,3.86,Zinc},{-175.5,6.33,25.4,4.11,Seam},
        {-175.21,6.54,25.38,4.25,Seam},{-174.96,6.54,25.36,4.25,Seam},
        {-174.78,6.33,25.35,4.08,Zinc},{-172.91,6.33,25.21,4.08,Zinc},
        {-172.73,6.62,25.19,4.54,Band},{-171.29,6.62,25.08,4.54,Band},
        {-171.11,6.33,25.07,4.08,Zinc},{-162.92,6.33,24.43,4.08,Zinc},
        {-162.74,6.62,24.41,4.79,Band},{-161.3,6.62,24.3,4.79,Band},
        {-161.12,6.33,24.29,4.08,Zinc},{-158.11,6.33,24.06,4.08,Zinc},
        {-157.92,6.54,24.04,4.25,Seam},{-157.63,6.54,24.02,4.25,Seam},
        {-157.32,6.29,24.,4.08,Zinc},{-157.15,5.91,24.,3.75,Zinc},
        {-157.,.08,24.,.08,Zinc}};
    constexpr int Count=int(std::size(Rows))-1;
    Vintage::Grid(Mesh,32,Count,[&](double U,double V)
    {
        const auto& R=Rows[std::lround(Count*V)];
        const double A=2.*std::numbers::pi*U;
        FVertex P{};
        P.Position[0]=float(R.X);
        P.Position[1]=float(35.5+R.Y*std::cos(A));
        P.Position[2]=float(R.H+R.R*std::sin(A));
        Vintage::FinishVertex(P,R.Metal);
        return P;
    });
    const auto Ring=std::uint32_t(Mesh.Vertices.size())-33;
    for (std::uint32_t I=1;I<31;++I)
        Mesh.Indices.insert(Mesh.Indices.end(),{Ring,Ring+I+1,Ring+I});
}

inline bool Shift(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,bool KitOnly)
{
    if (Panel!=3 && Panel!=4 && Panel!=0 && Panel!=-1) return true;
    if (Parts.empty() || Parts.size()!=Storage.size()) return false;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto Mat=Parts[I].Material;
        if (Mat!=1 && Mat!=21 && (KitOnly || Mat!=18)) continue;
        auto& Mesh=Storage[I];
        for (auto& V:Mesh.Vertices)
        {
            if (V.Position[0]>=-155.25f) continue;
            // На цельном кузове верхнюю полку ведёт та же формовка,
            // что и углы крыльев. У отдельного бампера она здесь.
            if (Panel<=0 && V.Position[2]>=JointZ) continue;
            const bool Under=Panel<=0 && V.Position[2]<35.f;
            const bool Sheet=Under && Mat==21 && V.UV[1]>.68f;
            const bool Floor=Under && Mat==1 && Coachwork::FrontTrim::Match(V,1.,0.);
            if (!Vintage::Transform(V,Sheet ? Apron : Floor ? Guard : Form)) return false;
        }
        if (Panel<=0 && Mat==1) Silencer(Mesh);
        Parts[I]=Mesh.View(Mat);
    }
    return true;
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    return Shift(Panel,Parts,Storage,false);
}

// При смене стиля подложка и крепления отлиты заново, сама табличка
// уже установлена на штатном бампере 2112 и остаётся в его координатах.
inline bool Kit(std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    return Shift(3,Parts,Storage,true);
}
}
