// Харовская. После подгонки профиля KharovskStation, до StreetLamps.
// Единицы профиля в сантиметрах. Географическую привязку не меняем.
#pragma once
#include "P35StreetNormals.h"

namespace PosadkaBake::Platform
{
using StreetNormals::Vec;
struct Part
{
    std::vector<FVertex> V;
    std::vector<uint32_t> I;
    FSection View(uint32_t Id) const
    {
        return {Id,uint32_t(V.size()),uint32_t(I.size()),reinterpret_cast<const uint8_t*>(V.data()),
            reinterpret_cast<const uint8_t*>(I.data())};
    }
};
struct Storage { Part Street,Concrete,Deck; };

// S is measured along the existing run, inward from the track in D.
// The first two points are the recessed support. The overhang has a lower
// return and rounded arrises. The last notch meets the asphalt behind it.
struct Point { double D,Z; };
inline constexpr Point Shape[]={
    {6,-140},{6,-19},{5,-18},{1.25,-18},{.32,-17.35},{0,-16.4},
    {0,-1.3},{.36,-.36},{1.3,0},{149,0},{150,-.45},{151,0},{480,0},{480,-140}
};
struct Slice
{
    Vec P[14];
    double S,V[14];
    uint8_t Tint[14];
};
inline Slice Cut(Vec Front,Vec Rear,double S,double Joint,double Tone)
{
    Slice R{};
    R.S=S;
    for(int K=0;K<14;++K)
    {
        auto [D,Z]=Shape[K];
        // Small bevels meet in a recessed transverse joint. No hole through the surface.
        const double Groove=(K>=3 && K<=9) ? Joint : 0.;
        if(K<=8) D+=Groove*.65;
        if(K>=6) Z-=Groove*(K==9 ? .25 : .55);
        R.P[K]=Front+(Rear-Front)*(D/480.)+Vec{0,0,Z};
        const double Age=K==0 ? .41 : K<4 ? .67 : K==10 ? .53 : 1.;
        const double Shade=K==12 || K==11 ? .89 : (K<3 || K==10 ? .94 : Tone);
        R.Tint[K]=uint8_t(std::round(255.*Age*Shade*(1.-Groove*.48)));
    }
    R.V[8]=.013;
    for(int K=7;K>=0;--K) R.V[K]=R.V[K+1]-(R.P[K]-R.P[K+1]).Length()*.01;
    for(int K=9;K<14;++K) R.V[K]=R.V[K-1]+(R.P[K]-R.P[K-1]).Length()*.01;
    return R;
}

inline FVertex Vertex(Vec P,Vec N,double U,double V,uint8_t Tint,bool Floor,bool Asphalt)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
        {float(U),float(V)},{Tint,uint8_t(Floor?255:0),uint8_t(Asphalt?255:0),255}};
}

inline void Strip(Part& B,const Slice& L,const Slice& R,int K)
{
    const Vec A=L.P[K],C=R.P[K+1];
    const Vec N1=(C-A).Cross(L.P[K+1]-A).Unit(),N2=(R.P[K]-A).Cross(C-A).Unit();
    const Vec N=(N1+N2).Unit();
    auto Add=[&](const Slice& At,int J)
    {
        B.V.push_back(Vertex(At.P[J],N,At.S*.01,At.V[J],At.Tint[J],K>=7,K>=10));
    };
    const auto I=uint32_t(B.V.size());
    Add(L,K);Add(L,K+1);Add(R,K+1);Add(R,K);
    B.I.insert(B.I.end(),{I,I+1,I+2,I,I+2,I+3});
}

// The joint only crosses the cap. Terminate its two subdivisions on a
// planar face so the support and asphalt retain their original boundary edges.
inline void Transition(Part& B,const Slice (&R)[4],int K)
{
    const Vec N=(R[3].P[K+1]-R[0].P[K]).Cross(R[0].P[K+1]-R[0].P[K]).Unit();
    const int Fine=K==1 ? K+1 : K,Coarse=K==1 ? K : K+1;
    const auto Base=uint32_t(B.V.size());
    const auto Add=[&](const Slice& At,int J)
    {
        B.V.push_back(Vertex(At.P[J],N,At.S*.01,At.V[J],At.Tint[J],K==10,K==10));
    };
    Add(R[0],Coarse);
    for(const auto& Row:R) Add(Row,Fine);
    Add(R[3],Coarse);
    // Each short end must use its own corner. A fan from 0 to edge 3-4
    // inverts after snapping the 3 m run to Nanite's position grid.
    constexpr uint32_t Faces[][3]={{0,1,2},{0,2,3},{0,3,5},{3,4,5}};
    for(const auto& F:Faces)
        B.I.insert(B.I.end(),{Base+F[0],Base+F[1+(K==10)],Base+F[1+(K==1)]});
}

inline void End(Part& B,const Slice& R,Vec Outward)
{
    constexpr int Faces[][3]={{0,1,13},{1,2,8},{2,3,8},{3,4,8},{4,5,8},{5,6,8},{6,7,8},
        {1,8,9},{1,9,10},{1,10,13},{10,11,13},{11,12,13}};
    const auto Base=uint32_t(B.V.size());
    for(int K=0;K<14;++K)
        B.V.push_back(Vertex(R.P[K],Outward,Shape[K].D*.01,Shape[K].Z*.01,R.Tint[K],false,false));
    for(const auto& F:Faces)
    {
        const Vec N=(R.P[F[2]]-R.P[F[0]]).Cross(R.P[F[1]]-R.P[F[0]]);
        const bool Reverse=N.Dot(Outward)<0.;
        for(int K:{0,1+int(Reverse),2-int(Reverse)}) B.I.push_back(Base+uint32_t(F[K]));
    }
}

// Only remove whole, private quads. No disconnected vertices may be sent to MeshDescription.
inline bool Remaining(const FSection& Src,Part& P,bool Paint)
{
    std::vector<uint32_t> Index(Src.NumVertices,UINT32_MAX);
    uint32_t Removed=0;
    for(uint32_t J=0;J<Src.NumIndices;J+=3)
    {
        int Count=0;
        for(uint32_t K=J;K<J+3;++K)
        {
            const auto A=Src.IndexAt(K);
            if(A>=Src.NumVertices) return false;
            Count+=Paint ? (A>=4078 && A<4478) :
                ((A>=1818 && A<1830) || (A>=1834 && A<1838) ||
                 (A>=2010 && A<2206) || (A>=2402 && A<2598));
        }
        if(Count!=0 && Count!=3) return false;
        if(Count) {++Removed;continue;}
        for(uint32_t K=J;K<J+3;++K) Index[Src.IndexAt(K)]=0;
    }
    for(uint32_t K=0;K<Src.NumVertices;++K)
        if(Index[K]!=UINT32_MAX)
        {
            Index[K]=uint32_t(P.V.size());
            P.V.push_back(Src.Vertex(K));
        }
    for(uint32_t K=0;K<Src.NumIndices;++K)
        if(Index[Src.IndexAt(K)]!=UINT32_MAX) P.I.push_back(Index[Src.IndexAt(K)]);
    return Removed==(Paint?200u:204u) && P.V.size()+(Paint?400u:408u)==Src.NumVertices;
}

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="city_39" || Sections.size()!=18) return false;
    const auto& Paint=Sections[3];
    const auto& Slab=Sections[5];
    if(Paint.Material!=66 || Paint.NumVertices!=6258 || Paint.NumIndices!=9306 ||
       Slab.Material!=70 || Slab.NumVertices!=2874 || Slab.NumIndices!=4344 ||
       !Paint.Vertices || !Paint.Indices || !Slab.Vertices || !Slab.Indices) return false;
    Storage Next;
    if(!Remaining(Paint,Next.Street,true) || !Remaining(Slab,Next.Concrete,false)) return false;
    auto& B=Next.Deck;
    B.V.reserve(5828);B.I.reserve(9072);
    Vec Previous{},Back{};
    for(unsigned J=0;J<50;++J)
    {
        const unsigned Start=J ? 2402+4*(J-1) : 1834;
        const auto Position=[&](unsigned K){return StreetNormals::Read(Slab.Vertex(Start+K).Position);};
        const auto A=Position(2),C=Position(1),D=Position(3),E=Position(0);
        if(std::abs((D-A).Length()-480.)>.01 || (D-A-(E-C)).Length()>.01 ||
           std::abs(std::hypot(C.X-A.X,C.Y-A.Y)-300.)>.01 ||
           (J && ((A-Previous).Length()>.01 || (D-Back).Length()>.01))) return false;
        const auto Dir=Vec{C.X-A.X,C.Y-A.Y,0}.Unit();
        const double Light=.84+.15*((J*71+J*J*13+17)%101)/100.;
        const double S=300.*J;
        const auto At=[&](double X,double Gap)
        {
            return Cut(A+(C-A)*(X/300.),D+(E-D)*(X/300.),S+X,Gap,Light);
        };
        Slice Rows[]={At(0,J?1.:0.),At(1.25,0),At(298.75,0),At(300,J==49?0.:1.)};
        if(J==49)
        {
            // Reuse the actual last rear-wall corner, avoiding a second float rounding.
            const Vec Foot=StreetNormals::Read(Slab.Vertex(2206+48*4+1).Position);
            if((Foot-Rows[3].P[13]).Length()>.01) return false;
            Rows[3].P[13]=Foot;
        }
        for(int K=0;K<12;++K)
        {
            if(K==1 || K==10) Transition(B,Rows,K);
            else if(K==0 || K==11) Strip(B,Rows[0],Rows[3],K);
            else for(int I=0;I<3;++I) Strip(B,Rows[I],Rows[I+1],K);
        }
        if(!J) End(B,Rows[0],Dir*(-1.));
        if(J==49) End(B,Rows[3],Dir);
        Previous=C;Back=E;
    }
    Out=std::move(Next);
    Sections[3]=Out.Street.View(66);
    Sections[5]=Out.Concrete.View(70);
    Sections.push_back(Out.Deck.View(70));
    return true;
}
}
