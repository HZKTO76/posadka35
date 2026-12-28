// ВАЗ-2105 и 2107. Окончательная сборка после Vintage и заводской
// арматуры. Все точки в см UE, X вперёд. Узлы остаются на своих панелях.
#pragma once
#include "P35Troyka.h"

namespace PosadkaBake::ClassicSedans
{
using namespace Coachwork::FrontTrim;
using Vintage::Grid;
using Vintage::Point;
using Vintage::Black;
using Vintage::Nickel;
using Vintage::Glint;
using Troyka::Case;
using Troyka::Metal;
using Coachwork::Step;
using Coachwork::V3;

inline constexpr Finish Polymer{0x080909,.58f,.04f},Plastic{0x111315,.40f,.07f},
    Rim{0xb9bbb6,.23f,.86f},Foil{0xd8d9d6,.16f,.74f},Graphite{0x090a0b,.37f,.24f},
    Red{0x800102,.24f,.12f},Honey{0xe13802,.17f,.11f},Milk{0x9ca6a9,.21f,.52f};

// У общего торца кузова небольшая стрела в плане, у 2107 под капотом
// дополнительно выдавлена площадка для выступающей центральной рамки.
struct Mask
{
    bool Seven;
    FVertex operator()(double Y,double Z,double D,Finish F) const
    {
        const double A=std::abs(Y),Q=Y/69.;
        const double Protrusion=Seven ? 2.2*Step(52.,36.,A) : 0.;
        const double X=206.-.05*(Z-50.)-2.17*Q*Q-1.1*Step(44.,70.,A);
        return Metal({X+Protrusion+D,Y,Z},F);
    }
};

template<class Sample>
inline void Screw(FRefinedSection& M,Sample At,double Y,double Z,double D,int S)
{
    Case(M,At,Y,Z,.34,.34,.328,D-.17,D,Smoked,Nickel,S);
    for (bool Along:{false,true})
        Grid(M,1,1,[&](double U,double V)
        {
            return At(Y+(.5-U)*(Along ? .44 : .09),Z+(.5-V)*(Along ? .09 : .44),D+.016,Black);
        },S<0);
}

// 2107 — широкая полированная окантовка, тонкие перемычки и глубокие ячейки.
// 2105 — утопленные чёрные жалюзи и короткая эмблема с красной эмалью.
inline void Radiator(FRefinedSection& M,bool Seven)
{
    const Mask At{Seven};
    const double C=Seven ? 68.3 : 67.1,H=Seven ? 13.31 : 9.05;
    const double Depth=Seven ? 3.13 : 1.13;
    const double W=37.5,Edge=Seven ? 1.72 : .85;
    Case(M,At,0,C,W,H,Seven ? 2.11 : 1.07,-3.71,Depth-.41,Graphite,Black,1);
    // Рамка со своей боковой стенкой и загнутой полкой. Объём ламелей
    // убран вглубь от полированного торца, видимого сбоку у капота.
    for (int S:{-1,1})
    {
        const auto F=Seven ? Chrome : Polymer;
        Case(M,At,S*(W-.5*Edge),C,.5*Edge,H-.18,.34,-.54,Depth+.23,F,Seven ? Glint : Plastic,1);
        Case(M,At,0,C+S*(H-.5*Edge),W-.42,.5*Edge,.37,-.57,Depth+.29,F,Seven ? Glint : Plastic,1);
        if (Seven)
        {
            Case(M,At,0,C+S*(H-Edge-.32),W-Edge,.21,.15,Depth-.39,Depth+.02,Black,Nickel,1);
            Case(M,At,S*(W-Edge-.32),C,.21,H-Edge,.15,Depth-.39,Depth+.02,Black,Nickel,1);
        }
    }
    const double Width=W-Edge-.05,Span=H-Edge;
    for (int I=-6;I<=6;++I)
    {
        const double Y=I*Width/6.51;
        Grid(M,4,12,[&](double U,double T)
            {return At(Y+(U-.5)*(Seven ? .34 : .46),C-Span+2.*Span*T,
                Depth-.43+.28*std::sin(U*std::numbers::pi),Seven ? Aluminium : Graphite);});
    }
    const int Count=Seven ? 6 : 8;
    for (int K=0;K<Count;++K)
    {
        const double Z=C+(2.*(K+.5)/Count-1.)*Span;
        Grid(M,36,6,[&](double U,double V)
        {
            const double Y=Width*(2.*U-1.),T=2.*V-1.;
            return At(Y,Z+T*(Seven ? .32 : .61),Depth+.124-.49*T*T,
                Seven ? (V<.5 ? Aluminium : Glint) : (V<.5 ? Black : Plastic));
        });
    }
    const double EW=Seven ? 2.63 : 2.16,EH=Seven ? 3.74 : 2.95;
    Case(M,At,0.,C,EW+.35,EH+.34,.59,Depth-.26,Depth+.53,Aluminium,Glint,1);
    Case(M,At,0.,C,EW,EH,.36,Depth+.49,Depth+.7,Nickel,Seven ? Graphite : Vintage::Ruby,1);
    // Рельеф ладьи, изогнутый парус и нижняя дуга.
    Grid(M,5,18,[&](double U,double V)
    {
        const double T=V*1.28-.64;
        return At(EW*(.08+.48*std::sin((T+.07)*3.3)+.18*(U-.5)),C+EH*T,
                  Depth+.82+.08*std::sin(std::numbers::pi*U),Glint);
    });
    Grid(M,20,3,[&](double U,double V)
    {
        const double T=2.*U-1.;
        return At(.79*EW*T,C+EH*(-.62+.29*T*T+.13*V),Depth+.89,Glint);
    });
}

inline void Block(FRefinedSection& M,FRefinedSection& Lamp,FRefinedSection& Lens,int S,bool Seven)
{
    const Mask At{Seven};
    const double C=54.37*S,Z=66.9;
    Case(M,At,C,Z,16.78,9.33,1.23,-4.7,.64,Rubber,Polymer,1);
    Case(M,At,C,Z,16.29,8.82,1.03,.52,.98,Graphite,Seven ? Graphite : Nickel,1);
    const double Y=50.83*S;
    Case(M,At,Y,Z,12.29,8.01,1.13,.87,1.19,Plastic,Smoked,1);
    // Гладкий отражатель прямоугольной блок-фары, не круглая оптика 2106.
    // От лампы к стенкам растёт радиус и поднимается неглубокая чашка.
    const auto Bowl=[&](double U,double V,Finish F)
    {
        const double R=U*U+V*V,D=1.23+.42*R;
        return At(Y+U*11.84,Z+V*7.42,D,F);
    };
    Grid(M,42,24,[&](double U,double V)
    {
        const int K=int(std::lround(U*42.));
        return Bowl(2.*U-1.,2.*V-1.,K%4==0 ? Rim : Foil);
    });
    Grid(Lamp,32,16,[&](double U,double V)
    {
        const double T=U*2.-1.,H=V*2.-1.;
        const double P=.723*T*std::sqrt(1.-.26*H*H),Q=.72*H*std::sqrt(1.-.26*T*T);
        auto Out=Bowl(P,Q,{0x424c50,0,0});
        Out.Position[0]+=.066f;
        Out.UV[0]=float(U); Out.UV[1]=float(1.-V);
        return Out;
    });
    Case(M,At,Y,Z,1.76,1.65,1.58,1.22,1.94,Aluminium,Rim,1);
    Case(M,At,Y,Z,.97,.91,.87,1.91,2.06,Nickel,Glint,1);
    // Узкие рёбра на внутренней стороне стекла. В центре над лампой
    // они гораздо уже, чем на периферии отражателя. Оставляем просветы
    // до эмиттера и между рёбрами для работы ближнего света.
    constexpr Finish Flare{0xdfedf1,.14f,.39f};
    for (int K=-11;K<=11;++K)
    {
        const double W=std::abs(K)<=3 ? .068 : .147;
        Grid(M,4,26,[&](double U,double V)
        {
            const double H=2.*V-1.,T=2.*U-1.;
            const double Off=1.01*K+W*T*std::lerp(.72,1.42,H*H);
            const double D=2.145+.201*(1.-H*H)*(1.-Off*Off/141.)-.066*(1.-T*T);
            return At(Y+Off,Z+7.37*H,D,U>.49 ? Flare : Vintage::Reflector);
        });
    }
    // Отдельная янтарная секция под торцевой призмой.
    Case(M,At,S*66.49,Z,3.26,7.93,.72,.91,1.94,Polymer,Honey,1);
    Grid(M,18,26,[&](double U,double V)
    {
        const int K=int(std::lround(18.*U)),J=int(std::lround(V*26.));
        return At(S*66.49+(2.*U-1.)*3.01,Z+7.58*(V*2.-1.),
                  1.96+.102*((K+J)%2),J%5 ? Amber : Honey);
    });
    Grid(Lens,86,26,[&](double U,double V)
    {
        const double T=2.*U-1.,H=2.*V-1.,R=Step(.02,.18,1.-std::max(std::abs(T),std::abs(H)));
        const double Flute=(std::lround(U*86.)%2)*.084+(std::lround(V*26.)%2)*.031;
        auto P=At(C+15.84*T,Z+8.14*H,2.22+R*(.27+.18*(1.-H*H)+Flute),Vintage::Clear);
        P.UV[0]=float(U); P.UV[1]=float(1.-V);
        return P;
    });
    // Краевые шторки замыкают торец рассеивателя при взгляде сбоку.
    for (int K:{-1,1})
    {
        Case(M,At,C+K*15.99,Z,.24,8.37,.22,.94,2.29,Smoked,Seven ? Black : Nickel,1);
        Case(M,At,C,Z+K*8.31,15.96,.23,.21,.94,2.29,Smoked,Seven ? Black : Nickel,1);
        Screw(M,At,S*39.73,Z+K*6.86,2.21,1);
    }
    Case(M,At,S*63.21,Z,.17,8.06,.14,1.02,2.25,Aluminium,Nickel,1);
}

inline void RearLight(FRefinedSection& M,FRefinedSection& Stop,FRefinedSection& Lens,int S,bool Seven)
{
    // Контакт с фактической кривизной заднего торца после Vintage::Shape.
    const auto At=[](double Y,double Z,double D,Finish F)
    {
        const double T=std::abs(Y)-55.;
        return Metal({-199.6+.111*T+.00154*T*T+.0725*(Z-73.4)-D,Y,Z},F);
    };
    const double C=55.7*S,H=73.45;
    Case(M,At,C,H,16.89,8.06,1.08,-2.7,.86,Black,Rubber,-1);
    Case(M,At,C,H,16.43,7.62,.82,.68,1.07,Smoked,Graphite,-1);
    // Верхняя красная лента, пара отражателей, секции стопов, прозрачный
    // задний ход и нижний указатель поворота, у 2105 — красный внутренний торец.
    for (int Row=0;Row<2;++Row)
    {
        const int Cells=Row ? 3 : (Seven ? 2 : 3);
        for (int K=0;K<Cells;++K)
        {
            const bool Reverse=!Row && K==(Seven ? 0 : 1),Turn=!Row && K==Cells-1;
            const bool Braking=Row && K!=1;
            const auto Tone=Reverse ? Milk : Turn ? Honey : K==1 ? Vintage::Ruby : Red;
            const double Width=32.05/Cells,Y=C+S*Width*(K+.5-.5*Cells),Z=H+(Row ? 3.61 : -3.61);
            Case(M,At,Y,Z,.5*Width-.094,3.53,.44,1.02,1.42,Graphite,Tone,-1);
            const int W=Cells==2 ? 30 : 20;
            Grid(Braking ? Stop : M,W,12,[&](double U,double V)
            {
                const double T=U*2.-1.,Q=V*2.-1.;
                const int Cell=int(std::lround(U*W)+std::lround(V*12.));
                const double D=1.46+.19*(1.-T*T)*(1.-Q*Q)+.084*(Cell%2);
                auto P=At(Y+T*(.5*Width-.31),Z+Q*3.31,D,Cell%2 ? Tone :
                    (Reverse ? Vintage::White : Turn ? Amber : Vintage::Ruby));
                if (Braking) { P.UV[0]=float(U); P.UV[1]=float(1.-V); }
                return P;
            },true);
        }
    }
    Grid(Lens,60,22,[&](double U,double V)
    {
        const double T=U*2.-1.,Q=V*2.-1.;
        auto P=At(C+16.02*T,H+7.15*Q,1.84+.26*(1.-Q*Q)*(1.-T*T),Vintage::Clear);
        P.UV[0]=float(U); P.UV[1]=float(1.-V);
        return P;
    },true);
    for (int K:{-1,1})
    {
        Case(M,At,C+K*16.18,H,.16,7.33,.145,1.02,1.93,Graphite,Black,-1);
        Case(M,At,C,H+K*7.29,16.11,.14,.128,1.02,1.93,Graphite,Black,-1);
        Screw(M,At,C+K*15.36,H,2.04,-1);
    }
}


// Цельный профиль бруса проходит радиус угла без стыка с боковым ухом.
// Разные сечения: светлый алюминий с резиновой лентой у 2105, тёмный
// энергопоглощающий профиль с отдельным блестящим верхним кантом у 2107.
inline void Buffer(FRefinedSection& M,int S,bool Seven)
{
    constexpr int Straight=36,Arc=18,Side=8,Count=Straight+Arc+Side;
    const double Reach=S>0 ? 212.7 : 209.1;
    const auto At=[&](double Y,double Z,double D,Finish F)
        {return Metal({S*(Reach+D),Y,Z},F);};
    const auto Section=[&](double U,double H,double D,Finish F)
    {
        const double Row=std::abs((2.*U-1.)*Count);
        const double T=std::min(1.,Row/Straight);
        const double Q=std::clamp((Row-Straight)/Arc,0.,1.)*std::numbers::pi*.5;
        const double Flank=std::max(0.,(Row-Straight-Arc)/Side);
        const double EndCap=Step(Straight-1.,Straight+.21,Row);
        const double Offset=D+(Seven ? .24 : .88)*EndCap;
        constexpr double Radius=10.5;
        const double Y=73.8*T+(Radius+Offset)*std::sin(Q);
        const double X=-2.78*T*T+(Radius+Offset)*std::cos(Q)-Radius-16.1*Flank;
        return At(std::copysign(Y,U-.5),45.6+H*(1.-.065*Flank),X,
                  Row>Straight-.5 && !Seven ? Polymer : F);
    };
    struct Rib {double H,D;Finish F;};
    const auto Strip=[&](Rib A,Rib B)
    {
        Grid(M,2*Count,2,[&](double U,double V)
            {return Section(U,std::lerp(A.H,B.H,V),std::lerp(A.D,B.D,V),B.F);},S<0);
    };
    const auto Extrude=[&](std::initializer_list<Rib> Ribs)
    {
        auto Prev=*Ribs.begin();
        for (auto I=Ribs.begin()+1;I!=Ribs.end();++I) {Strip(Prev,*I);Prev=*I;}
        // Торцы загибаем внутрь крыла. Прямоугольная стенка опирается на
        // внутреннее ребро бруса и не висит в воздухе при виде от арки.
        for (int K=0;K<2;++K)
            Grid(M,4,8,[&](double U,double V)
            {
                auto P=Section(K,11.4*V-5.7,-7.3+7.85*U,Polymer);
                P.Position[0]-=float(S*.18*std::sin(U*std::numbers::pi));
                return P;
            },K==1 ? S>0 : S<0);
    };
    if (Seven)
        Extrude({{-3.6,-7.5,Black},{-5.4,-6.9,Polymer},{-5.85,-5.93,Graphite},
            {-5.85,-1.13,Polymer},{-5.46,-.32,Polymer},{-4.95,.06,Plastic},
            {-3.36,.27,Polymer},{2.73,.38,Polymer},{3.13,.30,Plastic},{3.42,-.08,Graphite},
            {3.61,.21,Nickel},{4.25,.39,Glint},{5.47,.12,Chrome},{5.94,-.53,Rim},
            {6.04,-5.4,Nickel},{5.77,-6.17,Nickel},{4.21,-7.5,Black},{-3.6,-7.5,Black}});
    else
        Extrude({{-3.65,-7.5,Black},{-5.42,-6.12,Aluminium},{-5.72,-5.35,Nickel},
            {-5.72,-1.24,Rim},{-5.33,-.34,Glint},{-4.86,0.,Nickel},
            {-2.08,.03,Rim},{-1.89,-.22,Smoked},{-1.76,.48,Rubber},
            {-1.49,.85,Black},{1.45,.85,Polymer},{1.8,.48,Plastic},{1.91,-.17,Black},
            {2.23,0.,Nickel},{4.9,0.,Rim},{5.33,-.28,Glint},{5.72,-1.09,Nickel},
            {5.72,-5.65,Rim},{5.18,-6.71,Aluminium},{3.48,-7.5,Smoked},{-3.65,-7.5,Black}});
    for (int K:{-1,1})
    {
        Case(M,At,43.*K,45.6,4.03,3.1,.58,-14.63,-5.72,Graphite,Aluminium,S);
        const double Y=70.62*K;
        Case(M,At,Y,45.6,.61,.61,.58,-2.64,-1.58,Black,Seven ? Plastic : Rim,S);
        Screw(M,At,Y,45.6,-1.47,S);
    }
}

// Две площадки держат передний номер на силовой панели, включая случай,
// когда съёмный бампер уже отлетел. Штатная развёртка самого знака сохранена.
inline void NumberBracket(FRefinedSection& M,FRefinedSection& Plates,bool Seven)
{
    const double X=Seven ? 214.46 : 213.28,Z=Seven ? 45.36 : 34.88;
    for (auto& V:Plates.Vertices)
    {
        if (V.Position[0]<=0.f) continue;
        V.Position[0]=float(X+.021*(1.-std::pow(V.Position[1]/26.,2.)));
        V.Position[2]+=float(Z-34.5);
    }
    const auto At=[&](double Y,double H,double D,Finish F){return Metal({X+D,Y,H},F);};
    Case(M,At,0.,Z,26.64,6.17,.67,-1.37,-.07,Graphite,Black,1);
    for (int K:{-1,1})
    {
        Case(M,At,15.8*K,Z,1.64,3.31,.42,-14.74,-1.17,Smoked,Nickel,1);
        Screw(M,At,20.1*K,Z,.18,1);
    }
}

inline void Badge(FRefinedSection& M,bool Seven)
{
    const auto At=[](double Y,double Z,double D,Finish F)
        {return Metal({-199.56+.083*(Y-36.)+.074*(Z-86.)-D,Y,Z},F);};
    Case(M,At,42.,86.48,11.29,1.94,.4,-2.55,.91,Smoked,Rim,-1);
    Case(M,At,42.,86.48,11.07,1.72,.29,.87,1.16,Graphite,Black,-1);
    // Литеры на штатной табличке. Порядок штрихов от левого края
    // при взгляде с кормы. Размер каждого символа 1,65 × 2,26 см.
    constexpr double Strokes[][4]={{-.65,1.04,.64,1.04},{.64,1.04,.64,0.},
        {.64,0.,.64,-1.04},{.64,-1.04,-.65,-1.04},{-.65,-1.04,-.65,0.},
        {-.65,0.,-.65,1.04},{-.65,0.,.64,0.}};
    const int Legend[]={0x38,0x77,0x5e,0x77,0,0x5b,0x06,0x3f,Seven ? 0x07 : 0x6d};
    for (int K=0;K<9;++K) for (int I=0;I<7;++I)
    {
        if (!(Legend[K]&(1<<I))) continue;
        const auto [Y0,Z0,Y1,Z1]=Strokes[I];
        Grid(M,1,2,[&](double U,double T)
        {
            const double H=std::lerp(Z0,Z1,U)-.16*(T-.5)*(Y1-Y0);
            const double Y=42.+(K-4.)*2.24+std::lerp(Y0,Y1,U)+.16*(T-.5)*(Z1-Z0)+H*.12;
            return At(Y,86.47+H,1.17+.07*std::sin(T*std::numbers::pi),Glint);
        });
    }
}

inline V3 DeckFold(V3 P)
{
    const double X=P.X,A=std::abs(P.Y),Z=P.Z;
    // Кромку крышки и проём сужаем одинаково книзу. При подъёме
    // нижний угол проходит внутри верхнего края крыла, а в закрытом
    // положении обе стороны шва сохраняют общие координаты.
    if (X< -176. && A>58. && Z<95. && Z>59.)
    {
        const double H=95.-Z;
        const double Inset=.22*H*H/(H+1.5)*Step(58.,68.,A)*Step(59.,81.,Z)*Step(-176.,-194.,X);
        P.Y-=std::copysign(Inset,P.Y);
    }
    return P;
}

inline V3 Form(V3 P,bool Seven)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    if (Z<41. && std::abs(X)>151.)
    {
        P=Troyka::Apron(P);
        P.X-=(X>0. ? 3.8 : -2.6)*Step(X>0. ? 164. : 154.,196.,std::abs(X))*Step(39.,18.,Z);
    }
    P=DeckFold(P);
    // Независимые рёбра на крышке «пятёрки» и широкий центральный
    // выступ «семёрки». На стыке с крылом перемещение у листов единое.
    if (X>88. && Z>76.)
    {
        const double Run=Step(88.,178.,X);
        const double Flat=Seven ? 3.46 : 4.8;
        const double Rail=Seven ? 36.9 : 27.5+.085*(X-88.);
        const double Groove=Coachwork::Ridge(A-Rail,4.);
        const double Crest=Coachwork::Ridge(A-Rail-4.,4.78);
        const double Detail=(Seven ? .58 : .96)*Groove-.37*Crest;
        P.Z-=Step(76.,91.,Z)*Run*Flat*Step(79.,60.,A);
        P.Z+=Detail*Step(88.,116.,X)*Step(207.,185.,X)*Step(77.,90.,Z);
    }
    if (A>72. && Z<96.)
    {
        const double Span=Step(-198.,-181.,X)*Step(199.,179.,X);
        const double Lower=Step(89.,71.,std::abs(X));
        const double Press=.155*Coachwork::Ridge(Z-86.75,5.4)
                          +Lower*(.39*Coachwork::Ridge(Z-38.14,3.08)-.32*Coachwork::Ridge(Z-40.7,2.76));
        P.Y+=std::copysign(1.,Y)*Press*Span*Step(72.,78.,A);
    }
    return P;
}

inline bool RemoveOld(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (std::abs(Y)>78. && Z>72.5 && Z<75.1 && Match(V,.46,.02)) return true;
    if (Z>37.5 && Z<52.45 && std::abs(X)>152.)
        return Match(V,.22,.69) || Match(V,.34,.27) || Match(V,.41,.06) ||
               Match(V,.43,0.) || Match(V,.46,.02);
    if (X< -152. && Z<26. && Match(V,.59,.03) && V.Color[0]==4) return true;
    if (X< -194. && std::abs(Y)>38. && Z>64. && Z<81.)
        return Match(V,.21,.23) || Match(V,.20,.34) || Match(V,.27,.22) ||
               Match(V,.23,.83) || Match(V,.59,.04);
    // Удаляем старую облицовку только на цельной машине. Внутренний
    // кожух с шероховатостью .35 и крепления под ним остаются в кузове.
    return X>199.8 && std::abs(Y)<70.5 && Z>53. && Z<85. && !Match(V,.35,0.);
}


// По поверхности капота находим место двух групп вентиляционных прорезей.
// Проекция на фактический лист сохраняет опору после изменения выштамповки.
inline bool Bonnet(FRefinedSection& M,const FRefinedSection& Paint)
{
    Troyka::Bonnet(M,Paint);
    FRefinedSection Top=Paint;
    for (auto& V:Top.Vertices) std::swap(V.Position[1],V.Position[2]);
    for (int S:{-1,1}) for (int K=0;K<3;++K)
    {
        const double Y0=S*(15.8+K*11.);
        FactoryDetails::Patch Skin(Top,1,97.,Y0);
        bool OK=true;
        for (int I=-4;I<=4;++I)
            Grid(M,8,5,[&](double U,double T)
            {
                const double Q=2.*U-1.,C=std::max(0.,1.-Q*Q);
                const double X=97.+4.38*Q,Y=Y0+1.22*I+(T-.5)*(.54+.19*C);
                const double Z=Skin.Skin(X,Y);
                if (Z<89.) OK=false;
                return Metal({X,Y,Z+.053+.19*std::sin(T*std::numbers::pi)*C},T>.74 ? Graphite : Black);
            });
        if (!OK) return false;
    }
    return true;
}

inline bool Quarter(FRefinedSection& M,const FRefinedSection& Paint)
{
    // Контур лючка бензобака справа, над аркой. Четыре загнутых угла
    // повторяют наклон плеча и не меняют цвет самой крышки.
    FactoryDetails::Patch Sheet(Paint,1,-146.,76.1);
    bool OK=true;
    for (int K=0;K<4;++K)
    {
        const double A=K*.5*std::numbers::pi;
        const double X0=K==0 || K==3 ? 7.09 : -7.09,Z0=K<2 ? 5.26 : -5.26;
        const auto At=[&](double X,double Z,double T)
        {
            const double H=Sheet.Skin(X,Z);
            if (H<67.) OK=false;
            return Metal({X,H+.064+.048*std::sin(std::numbers::pi*T),Z},T<.75 ? Black : Polymer);
        };
        Grid(M,8,3,[&](double U,double T)
        {
            const double R=.98-.324*T,Angle=A+.5*std::numbers::pi*U;
            return At(-146.+X0+R*std::cos(Angle),76.1+Z0+R*std::sin(Angle),T);
        },true);
        Grid(M,12,3,[&](double U,double T)
        {
            const double R=.98-.324*T;
            return At(-146.+(K%2 ? X0+std::copysign(R,X0) : X0*(1.-2.*U)),
                      76.1+(K%2 ? Z0*(1.-2.*U) : Z0+std::copysign(R,Z0)),T);
        },true);
    }
    return OK;
}

// На исходной арматуре дверей и подголовниках встречаются обратные
// треугольники и полюса с нулевой площадью. На жёстком переломе отдельная
// нормаль нужна только той стороне, которая фактически обращена внутрь.
inline void HardwareNormals(FRefinedSection& M)
{
    std::size_t Write=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        std::array<std::uint32_t,3> Tri{M.Indices[I],M.Indices[I+1],M.Indices[I+2]};
        const auto A=Point(M.Vertices[Tri[0]]);
        const auto N=(Point(M.Vertices[Tri[2]])-A).Cross(Point(M.Vertices[Tri[1]])-A);
        if (N.Dot(N)<1.e-16) continue;
        const auto Facing=[&](std::uint32_t K)
        {
            const auto& D=M.Vertices[K].Normal;
            return N.Dot({D[0],D[1],D[2]});
        };
        const bool Flip=Facing(Tri[0])+Facing(Tri[1])+Facing(Tri[2])<0.;
        if (Flip) std::swap(Tri[1],Tri[2]);
        const double S=Flip ? -1. : 1.;
        for (auto K:Tri)
        {
            if (S*Facing(K)<=0.)
            {
                auto P=M.Vertices[K];
                const double Scale=S/std::sqrt(N.Dot(N));
                P.Normal[0]=float(N.X*Scale);
                P.Normal[1]=float(N.Y*Scale);
                P.Normal[2]=float(N.Z*Scale);
                K=std::uint32_t(M.Vertices.size());
                M.Vertices.push_back(P);
            }
            M.Indices[Write++]=K;
        }
    }
    M.Indices.resize(Write);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if ((Id!=10 && Id!=11) || Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size())
        return false;
    const bool Seven=Id==11,Whole=Panel<0;
    const auto Has=[&](int K){return Whole || Panel==K;};
    const auto Get=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    auto* MetalPart=Get(1);
    auto* Paint=Get(17);
    if (!MetalPart || (Has(0) && (!Paint || !Get(18) || !Get(4))) || (Has(1) && !Paint) ||
        ((Has(5) || Has(6)) && !Get(3)) || ((Has(0) || Has(5) || Has(6)) && !Get(5))) return false;
    auto& M=*MetalPart;
    // На разъёмном кузове лицевые панели содержат только заменяемый узел.
    // У цельной модели отделяем его по материалу, полю координат и окраске.
    if (Panel==2 || Panel==3 || (Panel>=5 && Panel<=7))
        for (auto& Mesh:Storage) Mesh={};
    if (Whole || Panel==0 || (Panel>=8 && Panel<=13))
        Vintage::Remove(M,RemoveOld);
    if (Has(0))
    {
        *Get(4)={};
        *Get(5)={};
        if (Whole) *Get(3)={};
    }
    if (Paint)
    {
        Troyka::Corners(*Paint);
        for (auto& V:Paint->Vertices) if (!Vintage::Transform(V,[&](V3 P){return Form(P,Seven);})) return false;
        // Та же формовка применяется к резинкам, петлям и установленным
        // ранее повторителям. Ручки и замки остаются из FactoryDetails.
        for (auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (X< -96. && X> -131. && Z>97. && Z<114. && std::abs(Y)>66. &&
                Match(V,.51,0.) && V.Color[0]==7) Vintage::FinishVertex(V,Seven ? Polymer : Nickel);
            if (!Vintage::Transform(V,[&](V3 P){return Form(P,Seven);})) return false;
        }
    }
    if (Has(0))
    {
        NumberBracket(M,*Get(18),Seven);
        for (int S:{-1,1}) RearLight(M,*Get(4),*Get(5),S,Seven);
        if (!Quarter(M,*Paint)) return false;
    }
    if (Has(1) && !Bonnet(M,*Paint)) return false;
    if (Has(2)) Buffer(M,1,Seven);
    if (Has(3)) Buffer(M,-1,Seven);
    if (Has(5)) Block(M,*Get(3),*Get(5),-1,Seven);
    if (Has(6)) Block(M,*Get(3),*Get(5),1,Seven);
    if (Has(7)) Radiator(M,Seven);
    if (Has(14)) Badge(M,Seven);
    HardwareNormals(M);
    for (std::size_t I=0;I<Storage.size();++I)
    {
        if (Storage[I].Indices.empty()) return false;
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
