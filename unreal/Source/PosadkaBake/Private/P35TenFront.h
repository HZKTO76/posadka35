// ВАЗ-2110, 2001 г. Широкий капот охватывает крылья до линии
// подштамповки дверей. Передние фонари и маска снимаются по отдельности.
#pragma once
#include "P35FifteenFront.h"
#include "P35OpticsDetail.h"

namespace PosadkaBake::TenFront
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Vintage::Point;
using Vintage::Grid;
using FifteenFront::Sheet;
using TorpGrille::Vertex;
using TorpOptics::Seal;
using TorpOptics::Case;
using TorpOptics::Polish;
using TorpOptics::Dull;
using TorpOptics::Clear;
using TorpOptics::Bulb;
using TorpOptics::Flute;
using TorpOptics::Tau;
constexpr Finish Soot{0x010102,.86f,.01f},Steel{0x767f83,.27f,.76f},
    Yellow{0xf69a19,.19f,.18f},Amber{0xca5107,.23f,.19f},Nickel{0x393f42,.41f,.3f};
constexpr double Inner=31.78,Divider=51.62,GlassEnd=64.64,Outside=80.08;

inline double Shelf(double A)
{
    return 54.-.30*std::pow(std::min(1.,A/61.),2.)-.64*std::max(0.,(A-61.)/23.);
}
inline double Base(double A) {return 58.53-.31*std::pow(A/Outside,2.);}
inline double Top(double A) {return 71.48+.84*std::pow(A/Outside,2.);}
inline double Face(double A,double Z)
{
    const double X=A<=61. ? 210.05-5.8*A*A/(61.*61.) :
        180.5+23.75*std::sqrt(std::max(0.,1.-std::pow((A-61.)/21.75,2.)));
    const double T=Z-Shelf(A);
    return X-1.34-T*(.19+.0047*T);
}

struct Frame
{
    FRefinedSection& Paint;
    FRefinedSection& Trim;
    int Style;
    static constexpr double W=Inner-.14;
    double Center() const {return Style ? 64.98 : 61.59;}
    double Height() const {return Style==2 ? 5.71 : Style==1 ? 4.86 : 2.22;}
    double Width(double V) const
    {
        return Style==2 ? 28.13+1.68*V : Style ? 29.16 : 28.59;
    }
    FVertex Port(double U,double V,double D,Finish F) const
    {
        const double Y=Width(V)*U,Z=Center()+V*Height();
        return Vertex(Face(std::abs(Y),Z)-D,Y,Z,F);
    }
    // Цельная окрашенная маска с завальцованной кромкой проёма.
    void Surround() const
    {
        struct Lip {double R,D;Finish F;};
        constexpr Lip Shape[]={{1.,0.,Case},{.993,-.04,Case},{.981,.012,Case},
            {.967,.26,Case},{.954,.55,Seal},{.944,.86,Nickel},{.929,1.44,Seal},
            {.917,3.88,Soot},{.90,4.32,Soot}};
        for (int K=0;K<4;++K)
        {
            const auto Band=[&](int L,int R,bool Body)
            {
                Grid(Body ? Paint : Trim,K%2 ? 12 : 64,R-L,[&](double U,double V)
                {
                    const int J=L+int(std::lround((R-L)*V));
                    const double X=K==0 ? 2.*U-1. : K==1 ? 1. : K==2 ? 1.-2.*U : -1.;
                    const double H=K==0 ? -1. : K==1 ? 2.*U-1. : K==2 ? 1. : 1.-2.*U;
                    const auto P=Shape[J];
                    const double Q=J ? P.R/std::pow(std::pow(X,16)+std::pow(H,16),1./16.) : 1.;
                    const double Y=J ? Width(H*Q)*X*Q : W*X;
                    const double Z=J ? Center()+Height()*H*Q :
                        std::lerp(Base(std::abs(Y))+.07,Top(std::abs(Y)),.5+.5*H);
                    const double A=Face(std::abs(Y),Z)-P.D;
                    return Body ? Sheet({A,Y,Z},.5+.5*Y/W,(Z-58.)/14.) : Vertex(A,Y,Z,P.F);
                });
            };
            Band(0,4,true);
            Band(4,8,false);
        }
        Grid(Trim,38,5,[&](double U,double V)
            {return Port(1.9*U-.95,1.9*V-.95,4.28,Soot);});
    }

    bool Emblem() const
    {
        const auto Start=Trim.Vertices.size();
        TorpGrille::Crest(Trim);
        const auto Ref=Point(TorpGrille::Badge(0.,0.,0.,TorpGrille::Blue));
        for (auto I=Start;I<Trim.Vertices.size();++I)
            if (!Vintage::Transform(Trim.Vertices[I],[&](V3 P)
            {
                const double H=(P.Z-Ref.Z)/.69;
                const auto Anchor=Point(TorpGrille::Badge(P.Y,H,0.,TorpGrille::Blue));
                const double Z=(Style ? 65.15 : 67.38)+H*.86;
                return V3{Face(std::abs(P.Y),Z)+(Style ? -1.255 : .045)+P.X-Anchor.X,P.Y,Z};
            })) return false;
        return true;
    }

    void Insert() const
    {
        if (Style==2)
        {
            // Ромбическая просечка спортивной вставки. Обе системы
            // прутков лежат за закруглённым бортиком в разных плоскостях.
            for (int S:{-1,1}) for (int I=-15;I<=15;++I)
            {
                const double X=.069*I;
                const double L=std::max(-.947,(-.952-X*S)/.232);
                const double R=std::min(.947,(.952-X*S)/.232);
                if (R-L<.03) continue;
                Grid(Trim,2,6,[&](double U,double V)
                {
                    const double H=std::lerp(L,R,V);
                    return Port(X+S*.232*H+.0086*(U-.5),H,
                        2.5+.09*S+.116*std::abs(U*2.-1.),U==.5 ? Nickel : Seal);
                });
            }
            return;
        }
        for (double Y:{-.80,-.712,-.512,-.24,0.,.24,.512,.712,.80})
            Grid(Trim,4,5,[&](double U,double V)
            {
                return Port(Y+(U-.5)*.016,V*1.92-.96,2.19+1.91*std::pow(2.*U-1.,4.),
                    U==.5 ? Nickel : Case);
            });
        for (int J=-1;J<=1;++J)
            Grid(Trim,44,5,[&](double U,double V)
            {
                const double H=Style ? .525*J+.162*(V-.5) : .52*J+.096*(V-.5);
                return Port(1.89*U-.945,H,(Style ? 1.38 : 3.61)+.63*std::pow(2.*V-1.,2.),
                    Style ? V>.3 && V<.7 ? Steel : Nickel : V>.5 ? TorpGrille::Tube : Seal);
            });
    }
};

inline bool Grille(int Style,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Style<0 || Style>2) return false;
    Paint={}; Trim={};
    const Frame Mask{Paint,Trim,Style};
    Mask.Surround();
    Mask.Insert();
    if (Style!=2 && !Mask.Emblem()) return false;
    TorpBody::FinishFaces(Trim);
    return true;
}

struct Lamp
{
    int S;
    FRefinedSection& Metal;
    FRefinedSection& Light;
    FRefinedSection& Glass;
    int Style=0;
    static constexpr Finish Graphite{0x090b0e,.285f,.26f},Charcoal{0x1a1c21,.32f,.44f},
        Copper{0x8e2604,.23f,.41f},Honey{0xf46c05,.17f,.28f},Pale{0xffb83e,.18f,.17f};

    FVertex At(double Y,double Z,double D,Finish F) const
    {
        return Vertex(Face(Y,Z)-D,S*Y,Z,F);
    }
    static FVertex UV(FVertex V,double U,double T)
    {
        V.UV[0]=float(U); V.UV[1]=float(1.-T); return V;
    }

    void Housing(bool Turn) const
    {
        const double L=Turn ? GlassEnd+.042 : Inner,R=Turn ? Outside : GlassEnd-.042;
        struct Bead {double W,D;Finish F;};
        constexpr Bead Rim[]={{.16,6.1,Case},{0.,.89,Seal},{.073,.21,Seal},
            {.22,.01,Seal},{.31,-.028,Steel},{.42,.16,Polish},{.59,1.47,Dull},{.66,2.68,Case}};
        for (int K=0;K<4;++K)
        {
            const auto Lip=[&](int J,int N)
            {
                Grid(Metal,K%2 ? 14 : Turn ? 22 : 36,N-J,[&](double U,double V)
                {
                    const auto Row=Rim[J+int(std::lround((N-J)*V))];
                    const double H=K==0 ? U : K==1 ? 1. : K==2 ? 1.-U : 0.;
                    const double T=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
                    const double Y=std::lerp(L+Row.W,R-Row.W,H);
                    const double Z=std::lerp(Base(Y)+Row.W,Top(Y)-Row.W,T);
                    const double Tuck=Turn ? .61*Step(76.,Outside,Y)*Step(.24,5.,Row.D) : 0.;
                    const auto Band=Style==2 && Row.W>=.31 ? Graphite : Row.F;
                    return At(Y-Tuck,Z,Row.D,!Style && Turn && Row.W>.31 ? Amber : Band);
                },S<0);
            };
            Lip(0,4); Lip(4,7);
        }
        Grid(Metal,20,6,[&](double U,double V)
        {
            const double Y=std::lerp(L,R,U);
            return At(Y,std::lerp(Base(Y),Top(Y),V),6.03,Case);
        },S>0);
        Grid(Glass,Turn ? 44 : 66,13,[&](double U,double V)
        {
            const double Y=std::lerp(L+.29,R-.29,U);
            const double Z=std::lerp(Base(Y)+.29,Top(Y)-.29,V);
            const double Fluting=Turn ? .021*std::cos(22.*Tau*U) : Y<Divider ? .013*std::cos(33.*Tau*U) : 0.;
            return UV(At(Y,Z,-.058-5.7*U*(1.-U)*V*(1.-V)+Fluting,
                Turn && !Style ? Finish{0xffad2c,0.f,0.f} : Clear),U,V);
        },S<0);
    }

    void Beam(bool Low) const
    {
        const double L=Low ? Divider : Inner+.42,R=Low ? GlassEnd-.49 : Divider;
        const double Y0=.5*(L+R),Z0=.5*(Base(Y0)+Top(Y0));
        Grid(Metal,28,20,[&](double U,double V)
        {
            const double Y=std::lerp(L,R,U),Z=std::lerp(Base(Y)+.42,Top(Y)-.42,V);
            const double R2=4.*(std::pow(U-.5,2.)+std::pow(V-.5,2.));
            const double F=std::cos(14.*Tau*U)*std::cos(10.*Tau*V);
            const double D=.86+4.7*std::pow(std::max(0.,1.-R2),1.44)+.084*F;
            const bool Shade=Style==2 && R2>(Low ? .39 : .85);
            return At(Y,Z,D,Shade ? (F>0. ? Charcoal : Graphite) : F>0. ? Polish : Steel);
        },S<0);
        const double Radius=Low ? 4.38 : 1.89;
        struct Band {double R,D;Finish F;};
        constexpr Band Ring[]={{1.,4.91,Dull},{1.,1.28,Steel},{.992,.91,Polish},
            {.92,.84,Polish},{.86,.93,Nickel},{.82,1.14,Seal},{.75,1.3,Case},{.737,1.32,Steel}};
        const double Bias=Low ? 0. : 2.4;
        Grid(Metal,36,7,[&](double U,double V)
        {
            const auto Q=Ring[int(std::lround(V*7.))];
            return At(Y0+Q.R*Radius*std::cos(Tau*U),Z0+Q.R*Radius*std::sin(Tau*U),Q.D+Bias,
                Style==2 && Q.R>.992 ? Charcoal : Q.F);
        },S<0);
        Grid(Light,36,9,[&](double U,double V)
        {
            const double T=V*1.558,A=std::cos(T)*std::cos(Tau*U),B=std::cos(T)*std::sin(Tau*U);
            const double D=1.24+Bias-(Low ? 1.08 : 1.46)*std::sin(T);
            return UV(At(Y0+.74*Radius*A,Z0+.74*Radius*B,D,Low ? Finish{0x556067,0.f,0.f} : Bulb),
                .5+.5*A,.5+.5*B);
        },S<0);
        const auto Cap=std::uint32_t(Light.Vertices.size()-37);
        for (unsigned I=1;I<35;++I)
            Light.Indices.insert(Light.Indices.end(),{Cap,Cap+I+(S>0),Cap+I+(S<0)});
    }

    void Indicator() const
    {
        // Чашка с вертикальными призмами за внешним рассеивателем.
        // Узкий пояс вокруг неё затенён окантовкой. Фасеты к центру
        // разворачиваются к колбе, к краям выходят на полку корпуса.
        constexpr double L=GlassEnd+.59,R=Outside-.57,Y0=(L+R)*.5;
        const double Z0=(Base(Y0)+Top(Y0))*.5;
        Grid(Metal,64,40,[&](double U,double V)
        {
            const double Y=std::lerp(L,R,U),Z=std::lerp(Base(Y)+.56,Top(Y)-.56,V);
            const double A=2.*U-1.,B=2.*V-1.;
            const double Bowl=std::max(0.,1.-A*A-B*B);
            const double Prism=std::cos(Tau*16.*U),Ring=std::cos(Tau*10.*V);
            const double D=1.19+3.96*Bowl+.143*Prism+.088*Ring;
            const bool Edge=std::max(std::abs(A),std::abs(B))>.89;
            const auto F=Style==2 && Bowl<.26 ? Graphite : Edge ? (Style ? Dull : Copper) :
                Style ? (Prism+Ring>.1 ? Polish : Steel) :
                    Bowl>.82 ? Amber : Prism+Ring>.1 ? Pale : Honey;
            return At(Y,Z,D,F);
        },S<0);
        // Цоколь и выпуклая колба. У прозрачного рассеивателя сама
        // колба янтарная. Это отдельная деталь вне излучателя фар MI3.
        struct Lathe {double R,D; Finish F;};
        constexpr Lathe Socket[]={{1.66,5.24,Case},{1.66,4.29,Nickel},{1.60,4.12,Polish},
            {1.42,4.01,Steel},{1.29,4.07,Seal},{1.18,4.09,Case},{1.14,3.90,Steel},
            {1.12,3.63,Dull},{1.16,3.59,Polish},{1.08,3.48,Nickel},{.92,3.47,Seal}};
        Grid(Metal,36,10,[&](double U,double V)
        {
            const auto& Row=Socket[std::lround(10.*V)];
            return At(Y0+Row.R*std::cos(Tau*U),Z0+Row.R*std::sin(Tau*U),Row.D,Row.F);
        },S<0);
        constexpr Lathe Globe[]={{.93,3.53,Copper},{.99,3.18,Amber},{1.19,2.84,Honey},
            {1.28,2.56,Pale},{1.29,2.24,Honey},{1.23,1.99,Amber},{1.11,1.78,Honey},
            {.92,1.59,Honey},{.68,1.45,Pale},{.42,1.36,Honey},{.19,1.33,Amber},{.07,1.32,Amber}};
        Grid(Metal,36,11,[&](double U,double V)
        {
            const auto& Row=Globe[std::lround(11.*V)];
            return At(Y0+Row.R*std::cos(Tau*U),Z0+Row.R*std::sin(Tau*U),Row.D,
                Style ? Row.F : (V<.2 ? Copper : V<.7 ? Amber : Pale));
        },S<0);
        const auto Cap=std::uint32_t(Metal.Vertices.size()-37);
        for (unsigned I=1;I<35;++I)
            Metal.Indices.insert(Metal.Indices.end(),{Cap,Cap+I+(S>0),Cap+I+(S<0)});
    }

    void Build() const
    {
        Housing(false); Housing(true); Beam(false); Beam(true);
        // На лампе дальнего света стекло рифлёное. У линзы ближнего
        // света оставляем гладкое окно, у указателя поворота — призмы.
        for (int I=0;I<34;++I)
            Grid(Metal,2,5,[&](double U,double V)
            {
                const double Y=Inner+.74+.548*I+.126*(U-.5);
                return At(Y,std::lerp(Base(Y)+.68,Top(Y)-.68,V),.21+.1*std::abs(2.*U-1.),
                    U==.5 ? Flute : Dull);
            },S<0);
        Grid(Metal,4,8,[&](double U,double V)
        {
            const double Y=Divider+.45*(U-.5);
            return At(Y,std::lerp(Base(Y)+.6,Top(Y)-.6,V),.52+1.19*std::pow(2.*U-1.,2.),
                Style==2 ? Graphite : U==.5 ? Polish : Dull);
        },S<0);
        Indicator();
        OpticsDetail::Beads(Metal,Glass,OpticsDetail::Surface(1,S,Glass));
    }
};

constexpr double Hinge=87.26,Split=65.85;
inline double Width(double X)
{
    return Outside+1.44*(1.-Step(Hinge,118.,X))+1.73*Step(88.,126.,X)*(1.-Step(149.,183.,X));
}
inline double HingeLine(double X)
{
    return Top(Outside)+1.55*(1.-Step(Hinge,Face(Outside,Top(Outside)),X));
}

// Наружная часть капота загибается вниз до продольного шва. По нему
// проходит также верхняя кромка каждого из двух крыльев.
inline V3 HoodPoint(double U,double T)
{
    // Частые сечения на отогнутых бортах капота и плавный выход
    // к нижним углам ветрового стекла у оси петель.
    const double A=1.-std::pow(1.-std::abs(2.*U-1.),1.34),Y=Outside*A;
    const double Rear=100.17-6.50*Step(51.,68.,Y)-6.41*Step(68.,76.5,Y);
    const double X=std::lerp(Face(Y,Top(Y)),Rear,T);
    const double Mid=std::lerp(Top(Y),96.9-.63*Y*Y/(Outside*Outside),.804*T+.196*(1.-std::pow(1.-T,16.)));
    const double Edge=HingeLine(std::lerp(Face(Outside,Top(Outside)),Hinge,T));
    const double Ridge=.37*Step(44.,48.,Y)*(1.-Step(50.,62.,Y))*Step(.07,.28,T);
    const double Z=.32+std::lerp(Mid,Edge,std::pow(A,9.+32.*Step(.27,1.,T)))+Ridge;
    return {X,std::copysign(A*Width(X),2.*U-1.),Z};
}

inline void Hood(FRefinedSection& Paint,FRefinedSection& Trim)
{
    Grid(Paint,128,40,[](double U,double V){return Sheet(HoodPoint(U,V),1.-U,V);});
    Grid(Paint,128,4,[](double U,double V)
    {
        auto P=HoodPoint(U,0.);
        P.Z-=.19*std::sin(V*2.43);
        P.X-=.55*V*V;
        return Sheet(P,1.-U,0.);
    },true);
    Grid(Trim,64,32,[](double U,double V)
    {
        auto P=HoodPoint(U,V);
        return Vertex(P.X-.82,P.Y*.992,P.Z-1.35,Case);
    },true);
    for (int S:{-1,1})
    {
        Grid(Trim,40,4,[&](double U,double V)
        {
            auto P=HoodPoint(S<0 ? 0. : 1.,1.-U);
            return Vertex(P.X,P.Y-S*.24*std::sin(V*2.96),P.Z-.51*V,Seal);
        },S<0);
    }
}

inline void Bridge(FRefinedSection& Paint,FRefinedSection& Trim)
{
    for (int S:{-1,0,1})
    {
        const double L=S<0 ? -Outside : S>0 ? Inner+.074 : -Inner+.074;
        const double R=S<0 ? -Inner-.074 : S>0 ? Outside : Inner-.074;
        Grid(Paint,60,9,[&](double U,double V)
        {
            const double Y=std::lerp(L,R,U),A=std::abs(Y);
            const double Z=std::lerp(Shelf(A)+.025,Base(A)-.091,V);
            const double D=.11-.16*std::sin(V*std::numbers::pi)+.59*std::pow(V,13.);
            return Sheet({Face(A,Z)-D,Y,Z},.5+.5*Y/Outside,V);
        });
    }
    Grid(Trim,86,5,[](double U,double V)
    {
        const double Y=Outside*(2.*U-1.),A=std::abs(Y);
        const double Z=std::lerp(Shelf(A)-.44,Base(A)+.8,V);
        return Vertex(Face(A,Z)-.96,Y*.986,Z,Seal);
    });
    Grid(Trim,74,9,[](double U,double V)
    {
        const double Y=(Outside-1.1)*(2.*U-1.),A=std::abs(Y);
        const double Z=std::lerp(Base(A),Top(A)+.69,V);
        return Vertex(Face(A,Z)-7.19,Y,Z,Soot);
    });
}

inline void Repeat(FRefinedSection& Trim,int S)
{
    struct Band {double X,Z,H;Finish F;};
    constexpr Band Rows[]={{4.67,1.83,-.37,Case},{4.61,1.79,.17,Seal},{4.47,1.65,.31,Seal},
        {4.31,1.52,.34,Steel},{4.2,1.43,.38,Amber},{4.12,1.39,.71,Yellow},
        {3.91,1.25,.87,Amber},{3.76,1.16,.96,Yellow},{2.65,.72,1.03,Yellow},{.15,.08,1.1,Amber}};
    Grid(Trim,40,int(std::size(Rows))-1,[&](double U,double V)
    {
        const auto K=int(std::lround(V*(std::size(Rows)-1)));
        const auto P=Rows[K];
        const auto Shape=[](double Q){return std::copysign(std::pow(std::abs(Q),.54),Q);};
        const double X=100.45+P.X*Shape(std::cos(Tau*U));
        const double Z=68.77+P.Z*Shape(std::sin(Tau*U));
        const double D=K>=5 && K<9 ? .034*std::cos(20.*Tau*U) : 0.;
        return Vertex(X,S*(Width(X)+P.H+D),Z,P.F);
    },S>0);
    auto Center=Vertex(100.45,S*(Width(100.45)+1.1),68.77,Yellow);
    Center.Normal[1]=float(S);
    const auto N=std::uint32_t(Trim.Vertices.size());
    Trim.Vertices.push_back(Center);
    for (unsigned K=0;K<40;++K)
        Trim.Indices.insert(Trim.Indices.end(),{N,N-41+K+(S<0),N-41+K+(S>0)});
}

inline bool UpperWing(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    return X>86.94 && Z>Split && Z<96.1 && std::abs(Y)>66.25 &&
        (X>=94. || V.UV[0]<.383f || V.UV[0]>.92f);
}
inline bool OldWing(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (UpperWing(V)) return true;
    return Z>53.1 && X>=Face(Outside,Z) && std::abs(Y)>66.25;
}

// Разрез нижнего листа на высоте верхней точки арки. При изменении
// размеров новых вырезов сохраняем UV и положение кромки колеса.
inline void Cut(FRefinedSection& M)
{
    FRefinedSection Out;
    std::vector<std::uint32_t> Index(M.Vertices.size(),UINT32_MAX);
    const auto Add=[&](FVertex P)
    {
        const auto K=std::uint32_t(Out.Vertices.size());
        Out.Vertices.push_back(P);
        return K;
    };
    const auto Copy=[&](std::uint32_t I)
    {
        if (Index[I]==UINT32_MAX) Index[I]=Add(M.Vertices[I]);
        return Index[I];
    };
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        auto I=M.Indices.data()+K;
        const bool Remove[]={OldWing(M.Vertices[I[0]]),OldWing(M.Vertices[I[1]]),OldWing(M.Vertices[I[2]])};
        const int Count=int(Remove[0])+int(Remove[1])+int(Remove[2]);
        if (Count==3) continue;
        const auto VertexAt=[&](int J)->const FVertex&{return M.Vertices[I[J]];};
        if (!Count || !(VertexAt(0).Position[2]>51. && VertexAt(1).Position[2]>51. && VertexAt(2).Position[2]>51.))
        {
            for (int J=0;J<3;++J) Out.Indices.push_back(Copy(I[J]));
            continue;
        }
        std::uint32_t FaceIds[4]{};
        unsigned N=0;
        for (int J=0;J<3;++J)
        {
            const int L=(J+1)%3;
            if (!Remove[J]) FaceIds[N++]=Copy(I[J]);
            if (Remove[J]==Remove[L]) continue;
            const auto& A=VertexAt(Remove[J] ? L : J);
            const auto& B=VertexAt(Remove[J] ? J : L);
            double T=1.;
            if (A.Position[2]<=53.1 && B.Position[2]>53.1)
                T=(53.1-A.Position[2])/(B.Position[2]-A.Position[2]);
            if (A.Position[2]<Split && B.Position[2]>Split)
                T=(Split-A.Position[2])/(B.Position[2]-A.Position[2]);
            const auto Limit=[](const FVertex& P){return Face(Outside,P.Position[2])-P.Position[0];};
            const double LA=Limit(A),LB=Limit(B);
            if (LA>0. && LB<0.) T=std::min(T,LA/(LA-LB));
            FVertex P=A;
            for (int D=0;D<3;++D) P.Position[D]=float(std::lerp(A.Position[D],B.Position[D],T));
            for (int D=0;D<2;++D) P.UV[D]=float(std::lerp(A.UV[D],B.UV[D],T));
            FaceIds[N++]=Add(P);
        }
        for (unsigned J=2;J<N;++J)
            Out.Indices.insert(Out.Indices.end(),{FaceIds[0],FaceIds[J-1],FaceIds[J]});
    }
    M=std::move(Out);
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (X>172. && Z<25. && std::abs(Y)>45.)
            V.Position[2]+=float(3.5*Step(172.,189.,X)*(1.-Step(19.,25.,Z)));
        if (std::abs(Y)<66.2 || X<87. || Z>Split+.01 || Z<51. || V.UV[0]>.384f) continue;
        // Отбортовка продолжается до полки бампера, а за перемычкой
        // плавно заворачивается внутрь. Видимого среза у лампы нет.
        const double Corner=Step(163.,185.,X)*Step(51.4,53.,Z)*(1.-Step(190.,194.5,X));
        // Продлеваем гладкую часть крыла до перемычки фары, не
        // затрагивая кант арки. Нормаль следует новой кривизне листа.
        const double Fair=Step(151.,165.,X)*(1.-Step(177.,185.,X))*Step(54.,60.,Z);
        const double W=std::lerp(std::max(Step(61.7,Split,Z),Corner),1.,Fair);
        if (Fair>0.)
        {
            const double Slope=(Width(X-.1)-Width(X+.1))/.2;
            const V3 N{std::lerp(double(V.Normal[0]),Slope,Fair),
                std::lerp(double(V.Normal[1]),std::copysign(1.,Y),Fair),V.Normal[2]*(1.-Fair)};
            const double Len=std::sqrt(N.Dot(N));
            if (Len>1.e-8)
            {
                V.Normal[0]=float(N.X/Len);
                V.Normal[1]=float(N.Y/Len);
                V.Normal[2]=float(N.Z/Len);
            }
        }
        V.Position[0]+=float(.68*Step(187.,189.6,X)*(1.-Step(53.1,54.7,Z))*Corner);
        V.Position[1]=float(std::lerp(Y,std::copysign(Width(X),Y),W));
    }
    // Попавшие ровно на срез три точки не образуют поверхность.
    std::size_t Count=0;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto P=[&](int J){return Point(M.Vertices[M.Indices[K+J]]);};
        const auto A=P(0);
        if (A.X>86. && std::abs(A.Y)>66. && A.Z>=53. && A.Z<=Split+.01)
        {
            const auto N=(P(2)-A).Cross(P(1)-A);
            if (N.Dot(N)<1.e-13) continue;
        }
        for (int J=0;J<3;++J) M.Indices[Count++]=M.Indices[K+J];
    }
    M.Indices.resize(Count);
}

inline void Wings(int Panel,FRefinedSection& Paint,FRefinedSection& Trim)
{
    Cut(Paint);
    for (int S:{-1,1})
    {
        if (Panel>=0 && Panel!=(S<0 ? 8 : 9)) continue;
        const double A=Face(Outside,Top(Outside));
        Grid(Paint,56,7,[&](double U,double V)
        {
            const double Z=std::lerp(Split,HingeLine(std::lerp(Hinge,A,U)),V);
            const double X=std::lerp(Hinge+.85*(1.-Step(Split,74.,Z)),Face(Outside,Z)-.11,U);
            return Sheet({X,S*Width(X),Z},U,V);
        },S>0);
        Repeat(Trim,S);
    }
}

inline bool Original(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X<185. || Z<54. || Z>70.5 || std::abs(Y)>69.) return false;
    return Match(V,.35,0.) || Match(V,.55,.03) || Match(V,.46,.02) ||
        Match(V,.27,.64) || Match(V,.25,.86) || Match(V,.23,.88) ||
        Match(V,.21,.15) || Match(V,.19,.92) || Match(V,.19,.35) ||
        Match(V,.18,.83) || Match(V,.34,.27) || Match(V,.22,.69) || Match(V,.20,.34);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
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
        Vintage::Remove(*Trim,Original);
    }
    if (Panel<0 || Panel==1)
    {
        if (!Vintage::Remove(*Paint,FifteenFront::Bonnet)) return false;
        if (Panel==1) *Trim={};
        else Vintage::Remove(*Trim,FifteenFront::Under);
    }
    if (Panel<0 || Panel==8 || Panel==9) Wings(Panel,*Paint,*Trim);
    if (Panel<0 || Panel==1) Hood(*Paint,*Trim);
    if (Panel<=0) Bridge(*Paint,*Trim);
    if (Panel<0)
    {
        const Frame Mask{*Paint,*Trim,0};
        Mask.Surround(); Mask.Insert();
        if (!Mask.Emblem()) return false;
    }
    if (Panel==7 && !Grille(0,*Paint,*Trim)) return false;
    if (Panel<0 || Panel==5 || Panel==6)
    {
        auto* Lens=Find(5);
        auto* Light=Find(3);
        if (!Lens || !Light) return false;
        if (Panel<0)
        {
            if (!Vintage::Remove(*Lens,[](const FVertex& V){return V.Position[0]>188.f;})) return false;
        }
        else { *Trim={}; *Lens={}; }
        *Light={};
        for (int S:{-1,1}) if (Panel<0 || Panel==(S<0 ? 5 : 6))
            Lamp{S,*Trim,*Light,*Lens}.Build();
    }
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
