// Седан 2170, ранняя маска. Крылья продолжают заводские отбортовки
// колёс и делят верхнюю линию фары со съёмным капотом.
#pragma once
#include "P35PrioraLights.h"
#include "P35OpticsDetail.h"
#include "P35PrioraBumper.h"

namespace PosadkaBake::PrioraFront
{
inline double Rear(double A)
{
    const double W=A*Outside/Width(Hinge);
    return 100.17-6.50*Step(51.,68.,W)-6.41*Step(68.,76.5,W);
}
inline V3 Bonnet(double A,double V)
{
    const double Y=Peak*A;
    const double H=Y<Tip ? Corner+.36*(1.-Y*Y/(Tip*Tip)) : Brow((Y-Tip)/(Peak-Tip));
    const double Back=A*72.67;
    const double X=std::lerp(Face(Y,H),Rear(Back),V*(.78+.22*V));
    const double Arc=.229-.122*Step(.57,1.,A);
    const double T=std::lerp(V,1.-std::pow(1.-V,15.),Arc)+.22*V*(1.-V);
    const double Ridge=.39*Step(.68,.77,A)*(1.-Step(.78,.91,A))*Step(.02,.19,V)*(1.-Step(.8,1.,V));
    const double Z=std::lerp(H+.24,96.94-.61*A*A,T)+Ridge;
    return {X,std::lerp(Y,Back,V)+.73*A*std::sin(.5*Tau*V),Z};
}
inline void Hood(FRefinedSection& Paint,FRefinedSection& Trim)
{
    const auto Surface=[](double U,double V)
    {
        auto P=Bonnet(std::abs(2.*U-1.),V);
        P.Y=std::copysign(P.Y,2.*U-1.);
        return P;
    };
    Grid(Paint,144,44,[&](double U,double V){return Sheet(Surface(U,V),1.-U,V);});
    Grid(Paint,144,5,[&](double U,double V)
    {
        auto P=Surface(U,0.);
        P.Z-=.17*std::sin(V*2.25);
        P.X-=1.04*V*V;
        return Sheet(P,1.-U,0.);
    },true);
    Grid(Trim,80,30,[&](double U,double V)
    {
        auto P=Surface(U,V);
        return Vertex(P.X-1.23,P.Y*.991,P.Z-1.34,Case);
    },true);
    for (int S:{-1,1})
        Grid(Trim,44,5,[&](double U,double V)
        {
            auto P=Bonnet(1.,1.-U);
            return Vertex(P.X,S*(P.Y-.19*std::sin(2.89*V)),P.Z-.79*V,Seal);
        },S<0);

    // Хромированная широкая «сабля» стоит на самом отгибе капота.
    // Снимается с капотом, а не с чёрной вкладкой решётки.
    constexpr Finish Plated{0xb0b7ba,.175f,.85f};
    struct Fold {double T,W,X;Finish Coat;};
    constexpr Fold Section[]={{.000,40.65,-.48,Seal},{.000,40.73,.11,Case},
        {.002,40.86,.31,Steel},{.006,40.99,.36,Plated},{.027,41.62,.35,Polish},
        {.039,41.88,.26,Plated},{.041,41.90,.12,Steel},{.042,41.93,-.24,Seal}};
    Grid(Trim,84,7,[&](double U,double V)
    {
        const auto F=Section[std::lround(V*7.)];
        const double R=std::abs(U*2.-1.);
        const auto P=Bonnet(R*F.W/Peak,F.T);
        const double Close=Step(.977,1.,R);
        return Vertex(P.X+F.X-.52*Close,std::copysign(P.Y,2.*U-1.),P.Z+.22*F.X,
            R>.997 ? Case : F.Coat);
    });
}

inline V3 Wing(double U,double V)
{
    // U идёт от фары к двери, V от линии среза старой арки к шву
    // капота. Сечение непрерывно проходит через острую линию борта.
    const auto B=Bonnet(1.,U);
    // На четвёртой части сечения кромка совпадает с ребром двери.
    const double Crease=std::asin((73.54-Split)/(B.Z-.07-Split));
    const double Angle=V<.25 ? Crease*4.*V : std::lerp(Crease,.25*Tau,(V-.25)/.75);
    const double Height=std::sin(Angle),Arc=1.-std::cos(Angle);
    const double T=std::lerp(Junction,1.,Height);
    const double Z=std::lerp(Split,B.Z-.07,Height);
    const double X0=std::lerp(TenFront::Face(Outside,Split),Hinge+.85,U);
    const double X1=std::lerp(X0,B.X,Arc*Arc);
    const double W=1.-Step(0.,.27,U);
    const double R=Lens(1.,T).X-std::lerp(TenFront::Face(Outside,Split),Bonnet(1.,0.).X,Arc*Arc);
    const double Back=Step(.67,1.,U)*(1.-Step(.75,1.,V));
    const double Door=87.26+.55*std::pow(1.-Step(Split,78.,Z),1.31);
    const double X=X1+W*R-.07*W+(Door-std::lerp(Hinge+.85,Bonnet(1.,1.).X,Arc*Arc))*Back;
    const double Mark=.17*Step(.19,.25,V)*(1.-Step(.25,.295,V))*Step(.03,.31,U);
    const double Y=std::lerp(Width(X),B.Y+.24,std::pow(Arc,2.11))+
        W*(Edge(T)-std::lerp(Outside,Peak,std::pow(Arc,2.11)));
    // Высота шва меняется вдоль крыла. Гасим поправку к двери
    // в локальном сечении до выхода на стык с капотом.
    const double Fold=Step(.61,1.,U)*Step(78.,85.,Z)*(1.-Step(.75,.976,V));
    return {X,std::lerp(Y,81.49-.296*std::max(0.,Z-81.33),Fold)+Mark,Z};
}
inline void Wings(int Panel,FRefinedSection& Paint,FRefinedSection& Trim)
{
    TenFront::Cut(Paint);
    for (int S:{-1,1})
    {
        if (Panel>=0 && Panel!=(S<0 ? 8 : 9)) continue;
        Grid(Paint,64,24,[&](double U,double V)
        {
            auto P=Wing(U,V);
            P.Y*=S;
            return Sheet(P,U,V);
        },S<0);
        Grid(Trim,64,3,[&](double U,double V)
        {
            const auto P=Wing(U,1.);
            return Vertex(P.X,S*(P.Y-.89*V),P.Z-.5*V,Seal);
        },S<0);
        Grid(Paint,24,4,[&](double U,double V)
        {
            auto P=Wing(1.,U);
            P.X+=.17*.5*(1.-std::cos(Tau*.5*V));
            P.Y=S*(P.Y-.92*V);
            return Sheet(P,1.,U);
        },S>0);
        TenFront::Repeat(Trim,S);
    }
}

struct Mask
{
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    int Style;
    static double Span(double V)
    {
        return 32.71+4.37*(1.-std::pow(1.-V,9.))+3.65*V;
    }
    FVertex Port(double R,double V,double D,Finish F) const
    {
        const double Y=R*Span(V),Z=std::lerp(Base+.11,Corner-.13,V);
        return Vertex(Face(std::abs(Y),Z)-D,Y,Z,F);
    }
    bool Build() const
    {
        for (int S:{-1,1})
            Grid(Paint,12,24,[&](double U,double V)
            {
                const double A=std::lerp(Span(V),Inboard(V)-.11,U),Z=std::lerp(Base+.11,Corner-.13,V);
                const double X=Face(A,Z)+.22*std::sin(.5*Tau*U)-.25*(1.-Step(.0,.19,U));
                return Sheet({X,S*A,Z},.5+.5*S*A/Tip,V);
            },S<0);
        Grid(Trim,56,18,[&](double U,double V){return Port(2.*U-1.,V,5.22,Soot);});
        for (int K=0;K<4;++K)
            Grid(Trim,K%2 ? 24 : 64,5,[&](double U,double V)
            {
                const double Y=K==0 ? U*2.-1. : K==1 ? 1. : K==2 ? 1.-2.*U : -1.;
                const double B=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
                constexpr double Depth[]={.25,.08,.14,.43,1.24,5.56};
                return Port(Y*(1.-.022*V),std::lerp(B,1.-B,.068*V),Depth[std::lround(V*5.)],
                    Style==1 && V<.61 ? Steel : V<.6 ? Case : Seal);
            });
        const int Count=Style==2 ? 5 : 4;
        for (int I=1;I<=Count;++I)
            Grid(Trim,56,6,[&](double U,double V)
            {
                constexpr double D[]={4.82,1.22,.81,.72,.83,1.07,4.86};
                const auto J=std::lround(V*6.);
                const double T=double(I)/(Count+1)+(V-.5)*(Style==2 ? .04 : .083);
                return Port(1.974*U-.987,T,D[J],J==3 ? (Style==1 ? Polish : Style ? Case : Nickel) :
                    Style==1 && (J==2 || J==4) ? Steel : J==1 || J==5 ? Seal : Case);
            });
        const int N=Style==2 ? 17 : 4;
        for (int J=-N;J<=N;++J)
            Grid(Trim,4,10,[&](double U,double V)
            {
                const double A=J*32./N+.38*(U-.5);
                return Port(A/Span(V),V,.015+(Style==2 ? 1.28 : 2.58)+10.*(U-.5)*(U-.5),Case);
            });
        if (Style==2) return true;
        const auto Start=Trim.Vertices.size();
        TorpGrille::Crest(Trim);
        const auto Ref=Point(TorpGrille::Badge(0.,0.,0.,TorpGrille::Blue));
        for (auto I=Start;I<Trim.Vertices.size();++I)
            if (!Vintage::Transform(Trim.Vertices[I],[&](V3 P)
            {
                const double H=(P.Z-Ref.Z)/.69;
                const auto Anchor=Point(TorpGrille::Badge(P.Y,H,0.,TorpGrille::Blue));
                const double Z=61.41+H*1.28,Y=P.Y*1.48;
                return V3{Face(std::abs(Y),Z)-.49+1.22*(P.X-Anchor.X),Y,Z};
            })) return false;
        return true;
    }
};

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Style=0)
{
    if (Style<0 || Style>2 || Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if ((Panel>1 && Panel<5) || Panel>9) return true;
    const auto Find=[&](unsigned Mat)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Mat) return &Storage[I];
        return nullptr;
    };
    if (Panel==7 && !Find(21))
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(21));
    }
    auto* Trim=Find(1);
    auto* Paint=Find(21);
    if (!Trim || ((Panel<5 || Panel>6) && !Paint)) return false;
    if (Panel<=0)
    {
        if (!Vintage::Remove(*Paint,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X>185. && std::abs(Y)<67.45 && Z<72. && V.UV[0]<.079f && FifteenFront::Pitch(V.UV[1],56);
        })) return false;
        Vintage::Remove(*Trim,TenFront::Original);
        Grid(*Trim,80,9,[](double U,double V)
        {
            const double A=(2.*U-1.)*Outside;
            const double Z=std::lerp(54.6,67.45,V);
            return Vertex(Face(std::abs(A),Z)-9.71,A*.936,Z,Soot);
        });
    }
    if (Panel<0 || Panel==1)
    {
        if (!Vintage::Remove(*Paint,FifteenFront::Bonnet)) return false;
        if (Panel==1) *Trim={};
        else Vintage::Remove(*Trim,FifteenFront::Under);
    }
    if (Panel<0 || Panel==8 || Panel==9) Wings(Panel,*Paint,*Trim);
    if (Panel<0 || Panel==1) Hood(*Paint,*Trim);
    if (Panel<0 || Panel==7)
    {
        if (Panel==7) { *Trim={}; *Paint={}; }
        if (!Mask{*Paint,*Trim,Style}.Build()) return false;
    }
    if (Panel<0 || Panel==5 || Panel==6)
    {
        auto* Glass=Find(5);
        auto* Light=Find(3);
        if (!Glass || !Light) return false;
        if (Panel<0)
        {
            if (!Vintage::Remove(*Glass,[](const FVertex& V){return V.Position[0]>188.f;})) return false;
        }
        else { *Trim={}; *Glass={}; }
        *Light={};
        for (int S:{-1,1}) if (Panel<0 || Panel==(S<0 ? 5 : 6))
        {
            Lamp{S,*Trim,*Light,*Glass,Style}.Build();
            OpticsDetail::Beads(*Trim,*Glass,OpticsDetail::Surface(1,S,*Glass));
        }
    }
    if (Panel==5 || Panel==6 || Panel==7) TorpBody::FinishFaces(*Trim,1.e-8);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
