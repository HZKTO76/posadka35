// 2105 и 2107 на платформе 2106. Общие примитивы отделки для других моделей.
// Применяется после Coachwork::Finish, до создания ресурсов редактора UE.
#pragma once
#include "P35Coachwork.h"
#include <numbers>

namespace PosadkaBake::Vintage
{
using Coachwork::V3;
using namespace Coachwork::FrontTrim;
inline constexpr Finish Black{0x030304,.55f,.03f},Nickel{0x929696,.23f,.88f},
    Glint{0xd9dbd7,.22f,.69f},Grey{0x42484b,.29f,.69f},Reflector{0xbec5c4,.18f,.83f},Ruby{0x670406,.21f,.12f},
    White{0xe7eaec,.20f,.34f},Light{0x424c50,0,0},Clear{0xbccad2,0,0};

inline void FinishVertex(FVertex& V,Finish F)
{
    V.Color[0]=std::uint8_t(F.RGB>>16);
    V.Color[1]=std::uint8_t(F.RGB>>8);
    V.Color[2]=std::uint8_t(F.RGB);
    V.Color[3]=255;
    V.UV[0]=-12.f-F.Rough;
    V.UV[1]=-12.f-F.Metal;
}
inline V3 Point(const FVertex& V) { return {V.Position[0],V.Position[1],V.Position[2]}; }

// Удаляем треугольники только целиком. Старые неиспользуемые вершины
// не попадают в пределы меша и не занимают память у деформируемой панели.
template<class Pick>
inline unsigned Remove(FRefinedSection& M,Pick Erase)
{
    std::vector<std::uint32_t> Remap(M.Vertices.size(),UINT32_MAX);
    FRefinedSection Kept;
    unsigned Removed=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto* Q=M.Indices.data()+I;
        if (Erase(M.Vertices[Q[0]]) && Erase(M.Vertices[Q[1]]) && Erase(M.Vertices[Q[2]]))
        {
            ++Removed;
            continue;
        }
        for (int J=0;J<3;++J)
        {
            auto& L=Remap[Q[J]];
            if (L==UINT32_MAX)
            {
                L=std::uint32_t(Kept.Vertices.size());
                Kept.Vertices.push_back(M.Vertices[Q[J]]);
            }
            Kept.Indices.push_back(L);
        }
    }
    if (Removed) M=std::move(Kept);
    return Removed;
}

// Двумерная сетка с единичными нормалями и общими вершинами в пределах
// одной полированной фаски. Направление обхода UE противоположно нормали.
template<class Sample>
inline void Grid(FRefinedSection& M,int W,int H,Sample At,bool Flip=false)
{
    const auto Base=std::uint32_t(M.Vertices.size());
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
        M.Vertices.push_back(At(double(I)/W,double(J)/H));
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const auto K=Base+std::uint32_t(J*(W+1)+I),L=K+1,Q=K+W+1;
        auto P=[&](unsigned N){ return Point(M.Vertices[N]); };
        const auto U=P(K+(I<W))-P(K-(I>0));
        const auto V=P(K+(J<H ? W+1 : 0))-P(K-(J>0 ? W+1 : 0));
        const auto N=Flip ? V.Cross(U) : U.Cross(V);
        const double D=std::sqrt(N.Dot(N));
        auto& F=M.Vertices[K];
        F.Normal[0]=float(N.X/D); F.Normal[1]=float(N.Y/D); F.Normal[2]=float(N.Z/D);
        if (I==W || J==H) continue;
        if (Flip) M.Indices.insert(M.Indices.end(),{K,L,Q,L,Q+1,Q});
        else M.Indices.insert(M.Indices.end(),{K,Q,L,L,Q,Q+1});
    }
}

struct Optics
{
    int Id;
    Builder B;
    FRefinedSection* Lamp;
    FRefinedSection* Lens;

    FVertex Sample(FRefinedSection& M,double Y,double Z,double D,Finish F,double U,double V)
    {
        if (&M==Lamp) F.RGB=0x414c50;
        auto P=B.Point(Y,Z,D,F);
        if (&M==Lamp) P.Color[0]=66;
        if (&M!=&B.Mesh) { P.UV[0]=float(U); P.UV[1]=float(1.-V); }
        return P;
    }

    void Sheet(FRefinedSection& M,double Y0,double Y1,double Z0,double Z1,double Depth,Finish F,int Ribs=0)
    {
        if (Y0>Y1) std::swap(Y0,Y1);
        const int W=Ribs ? Ribs*2 : int(std::ceil((Y1-Y0)/3.5));
        const bool Prism=Ribs && &M==Lens;
        const int H=Prism ? 16 : int(std::ceil((Z1-Z0)/3.5));
        Grid(M,W,H,[&](double U,double V)
        {
            return Sample(M,std::lerp(Y0,Y1,U),std::lerp(Z0,Z1,V),
                Depth+(Ribs && (std::lround(U*W)%2) ? .092 : 0.)+(Prism && (std::lround(V*H)%2) ? .053 : 0.),F,U,V);
        });
    }

    // Полированный торец обходит все четыре угла одной сеткой.
    // Параболический профиль оставляет узкую линию блика при повороте камеры.
    void Border(double Half,double Low,double High,double R,double D,double Width,Finish F)
    {
        struct SamplePoint {double Y,Z,NY,NZ;};
        std::vector<SamplePoint> Curve;
        const int Along=int(std::ceil((2.*Half-2.*R)/3.2));
        const int Across=int(std::ceil((High-Low-2.*R)/3.2));
        for (int K=0;K<4;++K)
        {
            const double A=(K-1)*.5*std::numbers::pi;
            const double Y=(K<2 ? 1. : -1.)*(Half-R);
            const double Z=(K==0 || K==3) ? Low+R : High-R;
            for (int Step=0;Step<=8;++Step)
            {
                const double Angle=A+Step*std::numbers::pi/16.;
                const double C=std::cos(Angle),S=std::sin(Angle);
                Curve.push_back({Y+R*C,Z+R*S,C,S});
            }
            const auto Edge=Curve.back();
            const int Steps=K%2 ? Along : Across;
            for (int I=1;I<Steps;++I)
            {
                const double T=2.*I/Steps;
                Curve.push_back({Edge.Y-(K%2 ? T*Y : 0.),Edge.Z-(K%2 ? 0. : T*(Z-.5*(Low+High))),Edge.NY,Edge.NZ});
            }
        }
        Curve.push_back(Curve.front());
        const auto Count=int(Curve.size())-1;
        Grid(B.Mesh,Count,6,[&](double U,double V)
        {
            const auto P=Curve[std::size_t(std::lround(U*Count))];
            const double Offset=(V-.5)*Width;
            return B.Point(P.Y+Offset*P.NY,P.Z+Offset*P.NZ,D+Width*(.28-.96*(V-.5)*(V-.5)),F);
        },true);
    }

    void Badge(double Z,double Depth)
    {
        auto& M=B.Mesh;
        const bool High=Id==11;
        const double Half=High ? 3.12 : 2.42,H=High ? 4.35 : 3.12;
        Sheet(M,-Half,Half,Z-H,Z+H,Depth,Id==10 ? Ruby : Blade);
        Border(Half,Z-H,Z+H,.59,Depth+.08,High ? .75 : .51,Glint);
        B.Rail(-Half*.66,Z+.52*H,Half*.66,Z+.52*H,.86,Depth+.35,White);
        B.Rail(0,Z-.66*H,0,Z+.52*H,.68,Depth+.35,White);
        B.Rail(-.87,Z-.59*H,.87,Z-.59*H,.38,Depth+.38,Nickel);
    }

    void Grille()
    {
        const bool High=Id==11;
        const double W=37.45,Low=High ? 55.65 : 58.4,Top=High ? 79. : 75.52;
        const double Depth=High ? 2.42 : .61;
        auto& M=B.Mesh;
        Sheet(M,-W,W,Low,Top,High ? .92 : -1.6,Black);
        const int Rows=High ? 6 : 7;
        for (int K=0;K<Rows;++K)
        {
            const double Z=std::lerp(Low+2.1,Top-2.1,double(K)/(Rows-1));
            B.Rail(-W,Z,W,Z,High ? .56 : 1.05,Depth,High ? Glint : Blade);
        }
        for (int K=-8;K<=8;++K)
            B.Rail(K*W/8.4,Low,K*W/8.4,Top,High ? .37 : .32,Depth-.49,High ? Nickel : Smoked);
        Border(W,Low,Top,High ? 2.1 : 1.31,Depth+.19,High ? 2.28 : .84,High ? Glint : Rubber);
        if (High)
        {
            Border(W-1.42,Low+1.42,Top-1.42,1.1,Depth-.23,.51,Nickel);
            for (int S:{-1,1})
                Grid(M,6,8,[&](double U,double V)
                {
                    return B.Point(S*(W+.91),std::lerp(Low+1.,Top-.95,V),std::lerp(-1.05,Depth+.45,U),Nickel);
                },S>0);
        }
        Badge(.5*(Low+Top),Depth+.41);
    }

    // Отдельные концентрические кольца, параболический отражатель,
    // светящийся элемент и выпуклый рассеиватель на одной оптической оси.
    void Round(double Y,double Z,double R)
    {
        auto Ring=[&](FRefinedSection& M,double A,double X,double C,double D,Finish F)
        {
            Grid(M,40,1,[&](double U,double V)
            {
                const double Angle=-2.*std::numbers::pi*U,T=R*std::lerp(A,C,V);
                const double P=T*std::cos(Angle),Q=T*std::sin(Angle);
                return Sample(M,Y+P,Z+Q,std::lerp(X,D,V),F,.5+.5*P/R,.5+.5*Q/R);
            });
        };
        auto& M=B.Mesh;
        Ring(M,.025,-.98,.45,-.8,Smoked);
        Ring(M,.45,-.8,.72,.03,Reflector);
        Ring(M,.72,.03,.84,.49,Aluminium);
        Ring(M,.84,.49,.88,.52,Rubber);
        Ring(M,.88,.52,.93,1.06,Chrome);
        Ring(M,.93,1.06,.98,.91,Nickel);
        Ring(M,.98,.91,1.04,-1.42,Smoked);
        Ring(*Lamp,.006,.12,.37,-.09,Light);
        Ring(*Lamp,.37,-.09,.62,-.40,Light);
        if (Id<10)
        {
            Ring(*Lens,.004,1.51,.48,1.27,Clear);
            Ring(*Lens,.48,1.27,.75,.94,Clear);
            Ring(*Lens,.75,.94,.87,.67,Clear);
        }
        for (int K=-5;K<=5;++K)
        {
            const double Q=K/6.5,H=R*std::sqrt(.70-Q*Q);
            B.Rail(Y+Q*R,Z-H,Y+Q*R,Z+H,.064,.54,Glass);
        }
    }

    void Head(int S)
    {
        constexpr double Inner=37.3,Outer=69.65,Top=75.7,Low=58.3;
        auto& M=B.Mesh;
        Sheet(M,S*Inner,S*Outer,Low,Top,-1.45,Black);
        const double Edge=Id==11 ? 1.31 : .66;
        Sheet(M,S*(Inner+.5),S*62.4,Low+Edge,Top-Edge,-.58,Reflector,15);
        Sheet(M,S*62.8,S*(Outer-.52),Low+Edge,Top-Edge,.39,Amber,9);
        Round(50.*S,67.,7.05);
        Sheet(*Lens,S*(Inner+.34),S*(Outer-.46),Low+.34,Top-.34,1.25,Clear,31);
        for (int K=0;K<17;++K)
            B.Rail(S*(39.+K*1.38),Low+1.,S*(39.+K*1.38),Top-1.,.095,.89,Glass);
        for (double Y:{Inner,62.6,Outer}) B.Rail(S*Y,Low,S*Y,Top,.70,1.1,Rubber);
        for (double Z:{Low,Top}) B.Rail(S*Inner,Z,S*Outer,Z,Edge,1.1,Rubber);
        for (double Y:{40.3,59.45})
            for (double Z:{60.46,73.45})
                B.Rail(S*(Y-.37),Z,S*(Y+.37),Z,.74,.82,Nickel);
        for (int K=0;K<10;++K)
        {
            const double Z=std::lerp(Low+1.56,Top-1.56,K/9.);
            B.Rail(S*63.3,Z,S*(Outer-.93),Z,.25,.71,{0xfb7820,.27f,.08f});
        }
    }
};

inline bool Front(const FVertex& V)
{
    const auto P=Point(V);
    if (P.X<198. || std::abs(P.Y)>70. || P.Z<52.6 || P.Z>76.1) return false;
    // В проёме за лампой остаётся стенка каркаса. Чёрные буферы бампера
    // имеют ту же абсциссу, но расположены ниже и имеют другую маркировку.
    return !Match(V,.35,0.) && !Match(V,.46,0.);
}

// Непрерывная формовка всей оболочки. Колёсные проёмы, петли и салон
// остаются на штатных местах. Одна функция для дверей, крыльев и каркаса.
inline V3 Shape(int Id,V3 P)
{
    const double A=std::abs(P.Y),Z=P.Z;
    const auto S=Coachwork::Step;
    const double FrontWeight=S(154.,201.,P.X),Back=S(153.,201.,-P.X);
    const double Upper=S(34.,62.,Z),Corner=S(44.,84.,A);
    P.X+=(Back-FrontWeight)*Corner*Upper*.12;
    if (Id==11) P.X+=2.2*FrontWeight*Upper*(1.-S(36.,52.,A));
    const double Ridge=Id==11 ? 3.65 : .62;
    P.Z+=S(71.,192.,P.X)*S(67.,78.,Z)*Ridge*(1.-S(33.,41.,A));
    P.Z+=Back*S(48.,88.,Z)*1.85;
    return P;
}

template<class Map>
inline bool Transform(FVertex& V,Map Form)
{
    const auto P=Point(V),Q=Form(P);
    constexpr double H=.025;
    const auto I=Form(V3{P.X+H,P.Y,P.Z})-Form(P-V3{H,0.,0.});
    const auto J=Form(V3{P.X,P.Y+H,P.Z})-Form(P-V3{0.,H,0.});
    const auto K=Form(V3{P.X,P.Y,P.Z+H})-Form(P-V3{0.,0.,H});
    const auto A=J.Cross(K),B=K.Cross(I),C=I.Cross(J);
    if (!(I.Dot(A)>1.e-7)) return false;
    const auto& N=V.Normal;
    const V3 T{N[0]*A.X+N[1]*B.X+N[2]*C.X,N[0]*A.Y+N[1]*B.Y+N[2]*C.Y,N[0]*A.Z+N[1]*B.Z+N[2]*C.Z};
    const double L=std::sqrt(T.Dot(T));
    if (!(L>1.e-15)) return false;
    V.Position[0]=float(Q.X); V.Position[1]=float(Q.Y); V.Position[2]=float(Q.Z);
    V.Normal[0]=float(T.X/L); V.Normal[1]=float(T.Y/L); V.Normal[2]=float(T.Z/L);
    return true;
}

// У 2107 металлическая накладка заканчивается ровно на ребре верхнего
// радиуса. Общая вершина двух покрытий дала бы зубчатый градиент.
inline void Bumper(FRefinedSection& M,int Id)
{
    std::vector<std::int8_t> Kind(M.Vertices.size(),-1);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        bool Band=true,Bright=true;
        for (int J=0;J<3;++J)
        {
            const auto& V=M.Vertices[M.Indices[I+J]];
            const auto P=Point(V);
            Band&=std::abs(P.X)>151. && P.Z<52.4 && P.Z>38. &&
                  (Match(V,.19,.92) || Match(V,.20,.91));
            Bright&=Id==10 ? std::abs(P.Y)<74. : P.Z>49.77;
        }
        if (!Band) continue;
        for (int J=0;J<3;++J)
        {
            auto& Index=M.Indices[I+J];
            if (Kind[Index]>=0 && Kind[Index]!=Bright)
            {
                M.Vertices.push_back(M.Vertices[Index]);
                Index=std::uint32_t(Kind.size());
                Kind.push_back(Bright);
            }
            else Kind[Index]=Bright;
        }
    }
    for (std::size_t I=0;I<Kind.size();++I)
        if (Kind[I]>=0) FinishVertex(M.Vertices[I],Kind[I] ? Glint : Blade);
}

inline bool Build(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<10 || Id>11 || Panel< -1 || Panel>14 ||
        Parts.empty() || Parts.size()!=Storage.size()) return false;
    const bool Whole=Panel<0;
    FRefinedSection* Body=nullptr;
    FRefinedSection* LightPart=nullptr;
    FRefinedSection* LensPart=nullptr;
    for (std::size_t I=0;I<Storage.size();++I)
    {
        if (Parts[I].Material==1) Body=&Storage[I];
        if (Parts[I].Material==3) LightPart=&Storage[I];
        if (Parts[I].Material==5) LensPart=&Storage[I];
    }
    if (Body && (Whole || Panel==2 || Panel==3))
    {
        Bumper(*Body,Id);
        Remove(*Body,[](const FVertex& V)
        {
            const auto P=Point(V);
            if (std::abs(P.Y)<38 || std::abs(P.Y)>46 || P.Z<37 || P.Z>54) return false;
            if (P.X>208) return Match(V,.46,0.) && V.Color[0]==6;
            return P.X< -205 && ((Match(V,.41,0.) && V.Color[0]==6) || (Match(V,.49,0.) && V.Color[0]==2));
        });
    }
    if (Whole || (Panel>=5 && Panel<=7))
    {
        if (!Body || (Panel!=7 && (!LensPart || !LightPart))) return false;
        if (Whole)
        {
            if (!Remove(*Body,Front)) return false;
            Remove(*LightPart,[](const FVertex& V){return V.Position[0]>190.;});
            Remove(*LensPart,[](const FVertex& V){return V.Position[0]>190.;});
        }
        else for (auto& Part:Storage) Part={};
        Optics O{Id,{1,*Body},LightPart,LensPart};
        if (Panel==7 || Whole) O.Grille();
        if (Panel==5 || Whole) O.Head(-1);
        if (Panel==6 || Whole) O.Head(1);
        if (!O.B.Valid) return false;
    }
    for (std::size_t I=0;I<Storage.size();++I)
    {
        auto& M=Storage[I];
        if (M.Indices.empty()) return false;
        const auto Mat=Parts[I].Material;
        for (auto& V:M.Vertices)
        {
            const auto P=Point(V);
            if (Mat==1 && Match(V,.27,.9) && std::abs(P.Y)>73.) FinishVertex(V,Rubber);
            if (std::abs(P.X)>70. && !Transform(V,[&](V3 Q){return Shape(Id,Q);})) return false;
        }
        Parts[I]=M.View(Mat);
    }
    return true;
}
}
