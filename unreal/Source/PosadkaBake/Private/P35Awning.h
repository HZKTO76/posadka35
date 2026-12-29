// Kharovskaya, city approach. Millimetres relative to the original door,
// +T towards the street. Cross-sections and details are estimates, see Awning.md.
#pragma once
#include "P35Forecourt.h"
#include "P35StationDoors.h"

namespace PosadkaBake::Awning
{
using Platform::Part;
using StationDoors::Writer;
using StationDoors::Point;

// The same MI68 as the blue sheet on the main roof. Only the soffit uses
// the full corrugation. Rolled trim and folds sample the flat of the sheet.
inline void Sheet(Writer& W,Point A,Point B,Point C,Point D,uint8_t Tint,bool Corrugated=false)
{
    const auto Start=W.Used<W.Capacity ? W.Base+W.Used : uint32_t(W.V.size());
    W.Flat(A,B,C,D,Tint);
    const double Span=(D-A).Length();
    for(unsigned K=0;K<4;++K)
    {
        auto& V=W.V[Start+K];
        V.Color[0]=uint8_t(Tint*58/100);
        V.Color[1]=uint8_t(Tint*82/100);
        V.Color[2]=Tint;
        if(Corrugated) continue;
        const float Along=V.UV[0];
        V.UV[0]=float((21.+8.*V.UV[1]*1000./Span)/512.);
        V.UV[1]=-Along;
    }
}

inline void Roof(Writer& W)
{
    constexpr double L=-1200,R=3200,Back=160.25,Front=2160;
    Sheet(W,{L,Back,2710},{R,Back,2710},{R,Front,2710},{L,Front,2710},83,true);
    Sheet(W,{L,Back,2710},{L,Front,2710},{L,Front,2830},{L,Back,2894},127);
    Sheet(W,{R,Front,2710},{R,Back,2710},{R,Back,2894},{R,Front,2830},127);
    Sheet(W,{R,Back,2710},{L,Back,2710},{L,Back,2890},{R,Back,2890},92);
    // Returned drip edge. The bottom face of the roll is recessed by 14 mm.
    constexpr Point Edge[]={{0,Front,2710},{0,Front,2721},{0,Front+14,2717},
                            {0,Front+16,2721},{0,Front+8,2732},{0,Front+8,2812},
                            {0,Front+12,2817},{0,Front+12,2826},{0,Front,2826}};
    auto At=[](double X,Point P)->Point{return {X,P.T,P.Z};};
    constexpr uint8_t Tints[]={82,96,138,113,121,146,119,133};
    for(unsigned J=0;J<std::size(Tints);++J)
        Sheet(W,At(L,Edge[J]),At(R,Edge[J]),At(R,Edge[J+1]),At(L,Edge[J+1]),Tints[J]);
    // End returns around the bends. Three adjacent quads keep
    // the thin edge free of coplanar backing faces.
    for(double X:{L,R})
    {
        auto Cap=[&](unsigned A,unsigned B,unsigned C,unsigned D)
        {
            if(X==R) std::swap(B,D);
            Sheet(W,At(X,Edge[A]),At(X,Edge[B]),At(X,Edge[C]),At(X,Edge[D]),113);
        };
        Cap(1,2,3,4);
        Cap(1,4,5,8);
        Cap(5,6,7,8);
    }
    // Eleven runs of sheet. Fold tops are integral with the sloping plane.
    auto Span=[&](double A,double B,double H,double K,uint8_t Shade)
    {
        const Point A0{A,Back,2890+H},A1{A,Front,2826+H};
        const Point B0{B,Back,2890+K},B1{B,Front,2826+K};
        Sheet(W,A0,A1,B1,B0,Shade);
        Sheet(W,{A,Front,2826},{B,Front,2826},B1,A1,Shade);
        Sheet(W,{B,Back,2890},{A,Back,2890},A0,B0,Shade);
    };
    double Start=L;
    for(int J=1;J<11;++J)
    {
        const double X=L+400.*J;
        Span(Start,X-11,4,4,126);
        Span(X-11,X-6,4,23,114);
        Span(X-6,X-3,23,27,144);
        Span(X-3,X+3,27,27,139);
        Span(X+3,X+6,27,23,132);
        Span(X+6,X+11,23,4,117);
        Start=X+11;
    }
    Span(Start,R,4,4,126);
}

// Four exposed anchors on each base plate. Washer and chamfered hex head
// have open seats where they meet the steel beneath.
inline void Anchor(Writer& W,double X,double T)
{
    auto P=[=](int J,int N,double Radius,double Z)->Point
    {
        const double Angle=J*2.*std::numbers::pi/N;
        return {X+Radius*std::cos(Angle),T+Radius*std::sin(Angle),Z};
    };
    for(int J=0;J<12;++J)
    {
        auto Inner=[&](int K)
        {
            return (K%2 ? (P(K-1,12,11,-105)+P(K+1,12,11,-105))*.5 : P(K,12,11,-105));
        };
        W.Flat(P(J,12,15,-108),P(J,12,15,-105),P(J+1,12,15,-105),P(J+1,12,15,-108),91);
        W.Flat(P(J,12,15,-105),Inner(J),Inner(J+1),P(J+1,12,15,-105),122);
    }
    for(int J=0;J<6;++J)
    {
        W.Flat(P(J,6,11,-105),P(J,6,11,-96),P(J+1,6,11,-96),P(J+1,6,11,-105),107);
        W.Flat(P(J,6,11,-96),P(J,6,9,-94),P(J+1,6,9,-94),P(J+1,6,11,-96),145);
    }
    for(int J:{0,3}) W.Flat(P(J,6,9,-94),P(J+3,6,9,-94),P(J+2,6,9,-94),P(J+1,6,9,-94),126);
}

inline void Post(Writer& W,double X)
{
    // Radiused 80 mm hollow section, flared weld toe and bevelled end plates.
    struct Layer {double Half,Radius,Z;uint8_t Shade;};
    constexpr Layer Stack[]={{85,11,-120,104},{85,11,-110,147},{83,9,-108,136},
                             {46,13,-108,113},{42,9,-104,155},{40,7,-101,188},
                             {40,7,2581,149},{46,13,2587,123},{78,8,2587,150},
                             {80,10,2589,163},{80,10,2600,0}};
    auto Corner=[=](const Layer& S,unsigned J)->Point
    {
        const unsigned Side=(J%24)/6;
        const double C=S.Half-S.Radius;
        const double Angle=(Side+(J%6)/5.)*std::numbers::pi*.5;
        return {X+(Side==0 || Side==3 ? C : -C)+S.Radius*std::cos(Angle),
                1960+(Side<2 ? C : -C)+S.Radius*std::sin(Angle),S.Z};
    };
    for(unsigned I=1;I<std::size(Stack);++I)
    for(unsigned J=0;J<24;++J)
    {
        const auto& A=Stack[I-1];
        const auto& B=Stack[I];
        W.Flat(Corner(A,J),Corner(B,J),Corner(B,J+1),Corner(A,J+1),A.Shade);
    }
    for(double DX:{-61.,61.})
    for(double DT:{-61.,61.}) Anchor(W,X+DX,1960+DT);
}

inline void Bracket(Writer& W,double X)
{
    // The two end cuts are flush with the inner face and the soffit.
    auto P=[=](double U,double V,bool High)->Point
    {
        return High ? Point{X+U,1390+V,2710} : Point{X+U,1920,2180+V};
    };
    constexpr double Ends[][2]={{-20,-25},{-17,-29},{17,-29},{20,-25},
                                {20,25},{17,29},{-17,29},{-20,25}};
    for(int I=0;I<8;++I)
    {
        const auto& A=Ends[I];
        const auto& B=Ends[(I+1)%8];
        W.Flat(P(A[0],A[1],false),P(A[0],A[1],true),P(B[0],B[1],true),P(B[0],B[1],false),165);
    }
}

inline void Steel(Writer& W)
{
    for(double X:{-1000.,3000.})
    {
        Post(W,X);
        Bracket(W,X);
    }
    // The open upper face of the beam seats directly against the soffit.
    constexpr double L=-1130,R=3130;
    W.Flat({L,1870,2600},{R,1870,2600},{R,2050,2600},{L,2050,2600},123);
    W.Flat({L,2050,2600},{R,2050,2600},{R,2050,2710},{L,2050,2710},177);
    W.Flat({R,1870,2600},{L,1870,2600},{L,1870,2710},{R,1870,2710},158);
    W.Flat({L,1870,2600},{L,2050,2600},{L,2050,2710},{L,1870,2710},162);
    W.Flat({R,2050,2600},{R,1870,2600},{R,1870,2710},{R,2050,2710},162);
}

inline bool Prepare(std::string_view Name,const std::vector<FSection>& Source,unsigned Slot,
                    FSection& S,Part& Out)
{
    if(Name!="city_39" || Source.size()!=19 || Slot>=Source.size()) return false;
    if(Slot!=2 && Slot!=3) return true;
    const bool RoofSlot=Slot==2;
    const auto& Glass=Source[14];
    if(Glass.Material!=84 || (Glass.NumVertices!=180 && Glass.NumVertices!=192) ||
       !Forecourt::Quads(Glass,48,96,1)) return false;
    if(RoofSlot && (S.Material!=68 || S.NumVertices!=6652 || !Forecourt::Quads(S,372,752,6))) return false;
    if(!RoofSlot && (S.Material!=66 || S.NumVertices!=6384 || !Forecourt::Quads(S,1884,3714,12))) return false;
    const auto A=Glass.Vertex(96),B=Glass.Vertex(97);
    const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
    const double Length=std::hypot(X,Y);
    if(std::abs(Length-200.)>.01) return false;
    const uint32_t Base=RoofSlot ? 752 : 3714;
    // Refuse a new export with the same indices but a different footprint.
    for(unsigned J=0;J<(RoofSlot ? 24u : 48u);++J)
    {
        const auto V=S.Vertex(Base+J);
        const double U=V.Position[0]-double(A.Position[0]),D=V.Position[1]-double(A.Position[1]);
        const double Across=10*(U*X+D*Y)/Length,Depth=10*(D*X-U*Y)/Length;
        const double Height=10*(V.Position[2]-double(A.Position[2]));
        const double Mid=RoofSlot ? 1000. : J<24 ? 3000. : -1000.;
        if(std::abs(std::abs(Across-Mid)-(RoofSlot ? 2200. : 40.))>.1 ||
           std::abs(std::abs(Depth-(RoofSlot ? 1160. : 1960.))-(RoofSlot ? 1000. : 40.))>.1 ||
           std::abs(std::abs(Height-(RoofSlot ? 2770. : 1295.))-(RoofSlot ? 60. : 1415.))>.1)
            return false;
    }
    Part Next;
    Forecourt::Copy(S,Next);
    Writer W{Next.V,Next.I,A,X/Length,Y/Length,Base,0,RoofSlot ? 24u : 48u};
    if(RoofSlot) Roof(W);
    else Steel(W);
    Out=std::move(Next);
    S=Out.View(S.Material);
    return true;
}
}
