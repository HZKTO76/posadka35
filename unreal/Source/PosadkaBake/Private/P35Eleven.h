// ВАЗ-2111. У крыши и боковин багажника общее ребро. Боковое стекло
// остаётся в проёме кузова, заднее со щёткой входит в сборку пятой двери.
#pragma once
#include "P35ElevenCargo.h"
#include "P35ElevenRails.h"
#include "P35Samara.h"

namespace PosadkaBake::Eleven
{
inline double Roof(double X,double Y)
{
    return 142.-1.7*Step(35.,169.,-X)-.00098*Y*Y;
}
inline double Eave(double X) {return 58.-2.3*Step(70.,167.,-X);}

inline void Canopy(FRefinedSection& Skin,FRefinedSection& Trim)
{
    Grid(Skin,58,54,[](double U,double V)
    {
        const double R=2.*U-1.,X=std::lerp(-29.,-169.61+3.7*R*R,V);
        const double Y=R*Eave(X);
        return Enamel({X,Y,Roof(X,Y)-.12*(1.-Step(29.,36.,-X))},U,V);
    });
    // Обжатый конец крыши под козырьком и уплотнение проёма.
    Grid(Trim,58,4,[](double U,double V)
    {
        const double R=2.*U-1.,X=-169.61+3.7*R*R,Y=R*Eave(X);
        return Detail({X+.64*V,Y,Roof(X,Y)-.07-3.37*V},Rubber);
    },true);
    for (int S:{-1,1})
    {
        // Прокатанный кант, желоб водостока и чёрная вставка.
        struct Rib {double Y,Z;};
        constexpr Rib Path[]={{-1.14,-.34},{-.88,.17},{-.4,.27},{.07,.14},{.36,-.37},{.39,-1.1},{-.15,-2.43},{-1.56,-2.68}};
        Grid(Skin,52,7,[&](double U,double V)
        {
            const auto R=Path[std::lround(7.*V)];
            const double X=std::lerp(-30.,-166.6,U),Y=Eave(X);
            return Enamel({X,S*(Y+R.Y),Roof(X,Y)+R.Z},U,V);
        },S>0);
        Grid(Trim,52,4,[&](double U,double V)
        {
            const double X=std::lerp(-29.,-166.6,U),Y=Eave(X)-1.68+.84*V;
            return Detail({X,S*Y,Roof(X,Y)+.078+.067*std::sin(V*std::numbers::pi)},Seal);
        },S>0);
        Grid(Trim,46,3,[&](double U,double V)
        {
            const double X=std::lerp(-31.,-166.6,U),Y=Eave(X);
            return Detail({X,S*(Y-.85),Roof(X,Y)-1.26-2.24*V},Rubber);
        },S>0);
    }
    ElevenRails::Build(Trim,[&](double X,double Y){return Samara::Support(Skin,X,Y);});
}

inline V3 Door(V3 P)
{
    const double D=-P.X;
    const double Lift=Step(100.,133.,P.Z)*Step(30.,84.,D);
    P.X-=13.3*Lift*Step(41.,81.,D);
    P.Z+=2.66*Lift;
    return P;
}

// Нижний край бокового окна ориентирован по выштамповке дверей.
// Дальняя часть охватывает закругление заднего крыла.
inline V3 Side(int S,double U,double V,double Depth=0.)
{
    const double Forward=105.35-8.74*V-1.68*std::sin(V*std::numbers::pi);
    const double Arc=std::max(0.,6.*U-5.);
    const auto Rear=Waist(96.-18.*Arc);
    const double X=U<5./6. ? std::lerp(-105.35,-175.54,1.2*U) : Rear.X;
    const double D=std::lerp(-X,std::lerp(96.61,166.6,U),V)+
        (Forward-std::lerp(105.35,96.61,V))*(1.-U);
    const double T=Step(108.,175.54,-X);
    const double Z0=Arc>0. ? Rear.Z : 100.08-4.92*T;
    const double Y0=Arc>0. ? Rear.Y : 76.74-3.33*T;
    const double Y=std::lerp(Y0,Eave(-D),V)-.53*V*(1.-V)+Depth;
    return {-D,S*Y,std::lerp(Z0,Roof(-D,Eave(-D))-.79,V)};
}
inline void Quarter(int S,FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Glass)
{
    auto At=[&](double U,double V,double Margin,double Depth)
    {
        const double L=std::lerp(.105,.111,V)+Margin*.013;
        const double R=std::lerp(.937,.905,V)-Margin*.013;
        const double T=(2.*U-1.)*(2.*V-1.);
        const double A=std::lerp(L,R,U)-.015*(2.*U-1.)*std::pow(T,8.);
        const double B=std::lerp(.108+.024*Margin,.933-.026*Margin,V)-.033*(2.*V-1.)*std::pow(T,8.);
        return Side(S,A,B,Depth);
    };
    for (int I=0;I<4;++I)
    {
        const int N=I%2 ? 24 : 42;
        auto Ring=[&](double U,double M,double D,bool Outer=false)
        {
            const double A=I==0 ? U : I==1 ? 1. : I==2 ? 1.-U : 0.;
            const double B=I==0 ? 0. : I==1 ? U : I==2 ? 1. : 1.-U;
            return Outer ? Side(S,A,B) : At(A,B,M,D);
        };
        Grid(Skin,N,5,[&](double U,double V)
        {
            auto P=Blend(Ring(U,0.,0.,true),Ring(U,-1.38,-.07),V);
            P.Y+=S*.115*std::sin(V*std::numbers::pi);
            return Enamel(P,U,V);
        },S<0);
        Grid(Trim,N,5,[&](double U,double V)
        {
            constexpr double M[]={-1.38,-1.17,-.98,-.49,-.12,.14},D[]={-.07,.085,.12,-.07,-.51,-.59};
            const auto K=std::lround(5.*V);
            return Detail(Ring(U,M[K],D[K]),K==2 ? Seal : Rubber);
        },S<0);
    }
    Grid(Glass,42,24,[&](double U,double V){return Window(At(U,V,.14,-.59),U,V);},S<0);
    // Сведение к плечу крыла. У нижней линии рамки нет свободного торца.
    Grid(Skin,40,5,[&](double U,double V)
    {
        const auto P=Side(S,U*5./6.,0.);
        const double T=Step(108.,175.54,-P.X);
        const V3 Q{P.X,S*(78.97-5.41*T),92.1+.46*T};
        return Enamel(Blend(Q,P,V),U,V);
    },S<0);
    // Отбортовка стойки С у подвижного стекла и вклеенный уплотнитель.
    for (bool Gasket:{false,true})
        Grid(Gasket ? Trim : Skin,5,30,[&](double U,double V)
        {
            auto P=Side(S,0.,V);
            if (Gasket)
            {
                P.X+=1.08+1.52*U;
                P.Y-=S*(2.44+1.82*U);
                return Detail(P,Seal);
            }
            P.X+=1.12*U;
            P.Y-=S*(3.03*U*U);
            return Enamel(P,U,V);
        },S>0);
    // Стойка D между рамкой стекла двери и глухим боковым окном.
    Grid(Skin,16,30,[&](double U,double V)
    {
        const auto Base=Waist(S*std::lerp(Corner,78.,U));
        const auto Top=V3{-167.35+.75*U,S*(52.15+3.55*U),137.68-1.21*U};
        const auto Q=Side(S,1.,V);
        auto P=Blend(Base,Top,V);
        P.X-=3.75*V*(1.-V);
        P=Blend(P,Q,std::pow(U,4.));
        return Enamel(P,U,V);
    },S>0);
    Grid(Trim,4,30,[&](double U,double V)
    {
        const auto P=PanePoint(S,1.-V);
        auto Q=Blend(Waist(S*Corner),{-167.35,S*52.15,137.68},V);
        Q.X-=3.75*V*(1.-V);
        return Detail(Blend(P,Q,U),Rubber);
    },S>0);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>0 && Panel!=3 && Panel<12) return true;
    if (Parts.size()!=Storage.size()) return false;
    auto Slot=[&](unsigned Material)
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return I;
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(Material));
        return Parts.size()-1;
    };
    if (Panel==14) for (auto& M:Storage) M={};
    if (Panel==12 || Panel==13)
    {
        for (auto& M:Storage) for (auto& V:M.Vertices)
            if (!Vintage::Transform(V,Door)) return false;
    }
    if (Panel<0 || Panel==3)
    {
        const auto T=Slot(1);
        for (int S:{-1,1}) TenBumperKits::Marker(Storage[T],S,true);
    }
    if (Panel<=0 || Panel==14)
    {
        const auto Paint=Slot(21),T=Slot(1),G=Slot(2),L=Slot(4);
        const auto C=Panel<=0 ? Slot(5) : T,N=Panel!=0 ? Slot(18) : T;
        auto& Skin=Storage[Paint];
        auto& Trim=Storage[T];
        auto& Glass=Storage[G];
        auto& Light=Storage[L];
        Light={};
        if (Panel<=0)
        {
            Vintage::Remove(Skin,[](const FVertex& V)
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                return (X<-31. && Z>130.) || (X<-78. && Z>99.) || (X<-140. && Z>97. && std::abs(Y)<72.);
            });
            // В сборном варианте задние двери не выделены в отдельные
            // секции. У них сохраняем стёкла вплоть до стойки С.
            Vintage::Remove(Glass,[Panel](const FVertex& V)
            {
                if (Panel==0) return V.Position[0]<-72.f;
                const auto [X,Y,Z]=Vintage::Point(V);
                return X<-72. && (std::abs(V.Normal[1])<.63 || -X>105.-.60*(Z-100.));
            });
            if (Panel<0)
                for (auto& V:Glass.Vertices)
                    if (!Vintage::Transform(V,Door)) return false;
            Vintage::Remove(Trim,[](const FVertex& V)
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                return (X<-108. && X>-201. && Z>56. && std::abs(Y)<(Z>80. ? 71. : 59.)) ||
                       (X<-79. && Z>102. && std::abs(Y)>49.) || (X<-110. && Z>91.) ||
                       (X<-34. && Z>133.);
            });
            // Прежний наружный лист заканчивается под рамкой, без
            // выступающих треугольников на её нижней отбортовке.
            for (auto& V:Skin.Vertices)
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                if (X>-106. || X<-175.55 || Z<92. || std::abs(Y)<67.) continue;
                const double Along=Step(108.,175.54,-X);
                const double Z0=100.08-4.92*Along,Y0=76.74-3.33*Along;
                const double Limit=Y0-.55*(Z-Z0)-.36;
                const double BlendIn=Step(92.,Z0,Z)*Step(106.,108.,-X);
                const double Edge=std::lerp(std::abs(Y),Limit,BlendIn);
                if (std::abs(Y)>Edge) V.Position[1]=float(std::copysign(Edge,Y));
            }
            if (Panel<0) for (int S:{-1,1})
            {
                const auto Start=Trim.Vertices.size();
                SamaraDoors::Seal(Trim,{14,S,WindowFrame::Profiles[4]},1);
                for (auto I=Start;I<Trim.Vertices.size();++I)
                    if (!Vintage::Transform(Trim.Vertices[I],Door)) return false;
            }
            Canopy(Skin,Trim);
            for (int S:{-1,1})
            {
                Press(Skin,Trim,S);
                Quarter(S,Skin,Trim,Glass);
            }
            for (auto& V:Skin.Vertices)
            {
                // Общая касательная двух сеток под поясной линией крыла.
                if (V.Position[2]<94.f) TenBoot::Shoulder(V);
            }
            Wing(Trim,Light,Storage[C]);
            Luggage(Trim);
        }
        if (Panel!=0)
        {
            Press(Skin,Trim,0);
            Garnish(Trim,Storage[N]);
            Screen(Glass,Trim);
            InnerDoor(Trim);
            Visor(Skin,Trim,Light);
        }
    }
    for (std::size_t I=0;I<Parts.size();++I)
    {
        TorpBody::FinishFaces(Storage[I],1.e-8);
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
