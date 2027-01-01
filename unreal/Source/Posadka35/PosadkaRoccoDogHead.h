// Рокко. Череп с переходом ото лба к морде, веки и радужка,
// мочка носа, губы, подвижная челюсть и ушные раковины.
#pragma once
#include "PosadkaRoccoCoat.h"

namespace PosadkaRocco::Dog::Anatomy
{
using namespace Coat;

inline Finish Mask(Point P)
{
    const double X=P.X,Z=P.Z,Y=std::abs(P.Y);
    const double T=.24*std::sin(2.14*X+Y)+.18*std::sin(3.53*Y-Z);
    const double Brow=std::exp(-Sq((X-46.)/2.56)-Sq((Y-4.83)/2.14)-Sq((Z-72.31+T)/1.04));
    const double Cheek=Blend(2.47,.38,Sq((X-41.73)/4.84)+Sq((Z-66.23+T)/3.75)+Sq((Y-7.8)/3.8));
    const double Crown=Blend(71.3,76.8,Z+T)*Blend(39.,46.,X);
    const double Patch=Blend(74.,69.,Z)*Blend(4.,7.4,Y+T)*Blend(45.3,41.,X+T);
    const auto Mark=Mix(Ochre,Straw,Blend(66.2,61.,Z)*.79);
    const auto F=Mix(Soot,Rust,.29*Crown);
    const double Stripe=std::exp(-Sq((X-45.)/4.5)-Sq((Z-69.74+.47*(X-46.)+T)/1.06));
    const auto Base=Mix(F,Mark,std::max({.96*Cheek,.82*Patch,.95*Brow}));
    return Mix(Base,Soot,.91*Stripe);
}

inline void Ear(Mesh& M,double Side)
{
    const std::initializer_list<Station> Shape={
        {38.9,70.7,1.96,2.,90.,-.68},{39.,73.,3.87,2.64,90.},
        {38.78,75.9,4.17,2.48,90.,.66},{38.23,79.,3.6,2.12,90.,1.06},
        {37.9,82.,2.57,1.55,90.,1.51},{37.47,85.,1.42,.94,90.,1.86},
        {37.24,86.86,.61,.41,90.,1.94},{37.13,87.48,.105,.124,90.,1.89}};
    const auto Section=[=](double T,double C,double S)
    {
        auto V=Sample(Shape,T);
        V.Drift*=Side;
        auto P=Contour(V,Side*5.,C,S);
        // Вогнутое дно конхи, выпуклый завиток и более толстый наружный край.
        const double Fold=Blend(.065,.31,T)*Blend(1.,.74,T);
        const double Basin=Fold*std::pow(std::max(0.,-S),4.);
        const double Ridge=std::exp(-Sq((C*Side-.31+1.27*(T-.33))/.196)-Sq((T-.353)/.158));
        P.X-=V.Height*(.91-.48*Ridge)*Basin;
        P.X-=.17*Side*C*V.Width;
        P.Z+=.31*Side*C*Fold;
        return P;
    };
    Skin(M,52,38,Section,[=](Point P)
    {
        const double Z=P.Z;
        const double T=std::clamp((Z-71.)/17.,0.,1.);
        const double Centre=5.1+2.1*T;
        const double C=(Side*P.Y-Centre)/(4.17*Blend(1.05,.32,T)+.28);
        const double Inner=Blend(38.51,39.17,P.X+.117*(Z-74.)+.16*(P.Y*Side-Centre))
                          *Blend(74.3,77.,Z)*Blend(87.,84.,Z)*Blend(.83,.54,std::abs(C));
        const double Dark=Blend(76.,83.,Z+.28*std::sin(P.Y*4.12+Z));
        const double Lining=std::exp(-Sq((C+.49)/.25)-Sq((Z-78.)/2.79));
        const auto Inside=Mix({0x150807,.93f,0.f},{0x54281d,.87f,0.f},Dark);
        return Mix(Soot,Mix(Inside,Ochre,Lining*.64),Inner*.84);
    },{{-.2,Side*.07,1.},.86,1.1});
}

inline void Eye(Mesh& M,double Side)
{
    constexpr Finish BlackPupil{0x010102,.095f,0.f},IrisBrown{0x371404,.17f,0.f},
        Lid{0x090708,.47f,0.f},Line{0x100708,.24f,0.f};
    const Point Centre{47.31,Side*5.18,69.64},Forward{.827,Side*.562,0.},Across{-.562,Side*.827,.153};
    // Верхнее веко нависает над радужкой. Внутренний угол расположен
    // ниже наружного, на стыке век остаётся узкая влажная кайма.
    const auto At=[&](double U,double V,double Depth)
    {
        auto P=Offset(Offset(Centre,Across,U),Forward,Depth);
        P.Z+=V;
        return P;
    };
    const std::initializer_list<Station> LidShape={
        {-.94,0.,2.05,1.72},{-.25,0.,1.85,1.36},{.14,0.,1.64,1.03},
        {.28,0.,1.49,.89},{.32,0.,1.37,.75},{.24,0.,1.29,.65},
        {.315,0.,1.19,.61},{.436,0.,.94,.54},{.536,0.,.71,.45},
        {.621,0.,.48,.33},{.661,0.,.26,.19},{.677,0.,.03,.028}};
    Skin(M,56,44,[&](double T,double C,double S)
    {
        const auto V=Sample(LidShape,T);
        const double Y=C*Side*V.Width;
        return At(Y,V.Height*S*(1.+.13*S)*(1.-.22*C*C),
                  V.X-.075*Y*Y+.075*S*Blend(.58,.26,T));
    },[&](Point P)
    {
        const auto V=Minus(P,Centre);
        const double U=-.562*V.X+.827*Side*V.Y,H=V.Z-U*.153;
        const double R=std::hypot(U+.17,V.Z-.02);
        const double Edge=std::hypot(U/1.255,H/((1.+.18*H)*(1.-.13*U*U)*.654));
        if (Edge>1.44) return Mix(Lid,Mask(P),Blend(1.44,1.89,Edge));
        if (Edge>1.04) return Lid;
        if (Edge>.96) return Line;
        const double Fibres=.73+.18*std::sin(47.*std::atan2(H,U)+R*2.4);
        const auto Iris=Tone(IrisBrown,Fibres*Blend(.93,.66,R)*Blend(.62,-.51,H)+.12);
        const auto Pigment=Mix(BlackPupil,Iris,Blend(.34,.475,R));
        return Mix(Pigment,BlackPupil,Blend(.69,.89,R));
    });
    Oval(M,At(-.191,.21,.632),{.091,.083,.081},{0xabb5b9,.07f,0.f},14,6);
    Oval(M,At(.211,.17,.633),{.036,.04,.038},{0x525862,.08f,0.f},10,5);
}

inline void Nose(Mesh& M)
{
    constexpr Finish Leather{0x060607,.3f,0.f},Hole{0x010101,.68f,0.f};
    const std::initializer_list<Station> Form={
        {56.69,66.43,1.,.95},{57.09,66.55,2.15,1.82},{58.41,66.56,2.64,1.91},
        {59.57,66.39,2.55,1.84},{60.12,66.23,2.18,1.52},
        {60.47,66.07,1.58,1.06},{60.61,66.1,.67,.58},{60.62,66.12,.061,.08}};
    Skin(M,72,46,[&](double T,double C,double S)
    {
        auto P=Contour(Sample(Form,T),0.,C*(1.+.24*S),S);
        const double Y=std::abs(P.Y);
        const double R=Sq((Y-1.41)/.64)+Sq((P.Z-66.55+.19*(Y-1.41))/.45);
        const double Dent=Blend(.38,.65,T);
        P.X-=Dent*(.744*std::exp(-R)+.14*std::exp(-Sq(Y/.145))*Blend(66.82,65.2,P.Z));
        P.X+=.019*std::sin(15.*P.Z+P.Y)*std::sin(P.Y*23.+P.X);
        return P;
    },[&](Point P)
    {
        const double Y=std::abs(P.Y);
        const double R=Sq((Y-1.41)/.676)+Sq((P.Z-66.55+.19*(Y-1.41))/.435);
        return Mix(Leather,Hole,Blend(1.23,.5,R)*Blend(58.08,59.,P.X));
    });
    for (double S:{-1.,1.})
        Tube(M,Hole,.088,8,.165,{{59.87,S*1.66,66.11},{59.92,S*1.91,66.03},
                                 {59.72,S*2.3,66.19},{59.38,S*2.55,66.47}});
    Tube(M,LipSkin,.077,8,.12,{{60.24,0.,65.47},{59.81,0.,64.47},{58.98,0.,63.53}});
}

inline void Skull(Mesh& M)
{
    Loft(M,0.,88,5,{
        {30.,66.7,.68,.83},{31.4,67.,4.27,5.59},{34.,67.8,6.81,7.11},
        {37.,67.49,8.14,8.37},{40.,67.37,8.63,8.54},{43.,67.51,8.14,7.93},
        {45.,67.47,7.25,7.02},{46.81,67.32,6.09,5.87},{48.14,66.94,5.42,4.63},
        {49.67,66.34,4.71,3.87},{51.98,65.94,4.18,3.46},{54.62,65.69,3.78,3.22},
        {56.93,65.5,3.45,3.07},{58.31,65.31,2.52,2.36},{59.16,65.03,.62,1.05}},
        Mask,{{-1.,0.,-.26},.86,1.12});
    // Мясистая верхняя губа над у́глом пасти и парные подушечки вибрисс.
    Loft(M,0.,40,3,{
        {43.,63.24,4.96,1.12},{46.1,63.68,5.14,1.75},{49.41,63.57,4.12,1.54},
        {53.41,63.29,3.56,1.22},{56.9,63.06,3.14,1.27},{58.24,63.16,2.33,1.11},
        {58.96,63.27,.64,.5}},Plain(LipSkin));
    Loft(M,0.,30,3,{
        {44.,63.27,4.36,1.16},{49.,62.68,3.81,1.32},{54.,62.46,3.12,1.02},
        {57.,62.44,2.52,.67},{58.,62.63,1.67,.51}},Plain(Mouth));
    for (double S:{-1.,1.})
    {
        Eye(M,S);
        Loft(M,S*1.76,32,3,{
            {50.3,64.17,1.81,1.26},{53.4,64.48,2.26,1.74},
            {56.88,64.19,2.02,1.98},{58.22,64.2,1.45,1.59},{58.98,64.33,.24,.73}},
            Mask,{{-.72,0.,-.49},.49,.74});
        for (int J=0;J<10;++J)
        {
            const double X=53.31+.723*(J%5)+.14*std::sin(J),Y=4.-.061*(J%5),Z=64.22+.49*(J/5)+.09*std::sin(2.*J);
            Oval(M,{X,S*(Y-.04),Z},{.14,.1,.099},LipSkin,10,5);
            Tube(M,Sable,.017,5,.25,{{X,S*(Y-.21),Z},{X-.99,S*(Y+1.39),Z-.22},
                 {X-3.-.41*(J%4),S*(Y+2.98+.32*(J%3)),Z-1.-.23*(J%5)}});
        }
        Loft(M,S*2.26,17,3,{{56.,62.74,.5,.62,-90.},{56.,61.89,.44,.45,-90.},
             {55.8,61.25,.22,.27,-90.},{55.6,60.99,.064,.087,-90.}},Plain(Bone));
    }
    Nose(M);
}

inline void Mandible(Mesh& M)
{
    Loft(M,0.,42,3,{
        {40.,63.1,2.34,1.2},{42.3,62.82,5.17,2.78},{45.,62.06,4.89,2.41},
        {48.,61.58,4.01,1.88},{52.,61.04,3.17,1.48},{55.7,60.88,2.66,1.33},
        {57.26,61.09,2.02,1.17},{57.91,61.29,.61,.65}},
        [](Point P){return Mix(Sable,LipSkin,Blend(61.,61.63,P.Z));},{{-.91,0.,-.28},.53,.51});
    Loft(M,0.,34,3,{
        {43.,63.27,3.24,.81},{48.,62.64,3.91,.91},{52.1,62.22,2.82,.82},
        {55.71,62.03,2.34,.72},{57.29,61.84,1.87,.67},{57.74,61.77,.65,.44}},Plain(Mouth));
    Loft(M,0.,32,3,{
        {47.,62.74,2.88,.68},{52.88,62.65,2.62,.73},{55.6,62.4,2.09,.72},
        {57.71,62.11,1.87,.68},{58.07,61.83,1.47,.57},{58.22,61.61,.61,.29}},
        [](Point P){return Tone(Tongue,(1.-.41*std::exp(-Sq(P.Y/.16)))*Blend(48.,57.,P.X));});
    for (double S:{-1.,1.})
        Loft(M,S*2.12,15,3,{{56.74,61.71,.32,.44,90.},{56.81,62.45,.24,.28,90.},
            {56.83,62.73,.13,.2,90.},{56.71,62.96,.049,.063,90.}},Plain(Bone));
}
}
