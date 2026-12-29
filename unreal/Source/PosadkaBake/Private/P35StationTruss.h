// Сквозные ригели над путями Харовской. Отсчёт от низа исходной балки,
// размеры в см. Пропорции и ограничения по фото в Docs/Handoff/StationTruss.md.
#pragma once
#include "P35Catenary.h"

namespace PosadkaBake::StationTruss
{
using StreetNormals::Vec;
using Catenary::Storage;
using Catenary::Up;
struct Frame
{
    Storage& Out;
    Vec Origin,Along,Side;
    unsigned Reuse;
    Vec Local(Vec P) const { return Origin+Along*P.X+Side*P.Y+Up*P.Z; }

    // Steel section, with its local Y axis perpendicular to the span of
    // this member. The first chord uses the original beam's 24 vertices.
    void Member(Vec A,Vec B,Vec Y,double Width,double Height,uint8_t Value,bool Replace=false) const
    {
        const Vec Start=Local(A),End=Local(B),X=(End-Start).Unit(),Z=X.Cross(Y);
        const Vec V=Y*(Width*.5),W=Z*(Height*.5);
        const auto First=Replace ? Reuse : uint32_t(Out.V.size());
        if(!Replace) Out.V.resize(First+24);
        unsigned K=First;
        auto Face=[&](Vec P,Vec Q,Vec R,Vec S,Vec N)
        {
            if(!Replace) Out.I.insert(Out.I.end(),{K,K+1,K+2,K,K+2,K+3});
            const auto Add=[&](Vec Point,double U,double T)
            {
                Out.V[K++]={{float(Point.X),float(Point.Y),float(Point.Z)},
                    {float(N.X),float(N.Y),float(N.Z)},{float(U*.01),float(T*.01)},
                    {Value,uint8_t(Value+2),uint8_t(Value+3),255}};
            };
            const double L=(Q-P).Length(),H=(S-P).Length();
            Add(P,0,0);Add(Q,L,0);Add(R,L,H);Add(S,0,H);
        };
        Face(Start+V-W,End+V-W,End+V+W,Start+V+W,Y);
        Face(Start+V+W,End+V+W,End-V+W,Start-V+W,Z);
        Face(Start-V+W,End-V+W,End-V-W,Start-V-W,Y*(-1.));
        Face(Start-V-W,End-V-W,End+V-W,Start+V-W,Z*(-1.));
        Face(End+V-W,End-V-W,End-V+W,End+V+W,X);
        Face(Start-V-W,Start+V-W,Start+V+W,Start-V+W,X*(-1.));
    }

    void Build() const
    {
        for(double S:{1.,-1.})
        {
            const double Y=S*23.;
            Member({-12,Y,4.2},{2872,Y,4.2},Side,10,7.6,56,S>0);
            Member({-12,Y,86},{2872,Y,86},Side,10,8,66);
            // Stagger the near and far diagonals in opposite directions.
            // Posts and braces are offset across the width of each chord.
            for(int K=0;K<52;++K)
            {
                const double X=K*55.,Rise=(K%2 ? -41. : 41.)*S;
                const double Offset=S*(K%2 ? 21.3 : 20.7);
                Member({X,Offset,45-Rise},{X+55,Offset,45+Rise},Side,3.,3.8,61);
            }
            for(int K=0;K<=52;K+=2)
            {
                const double X=K*55.;
                Member({X,25*S,4},{X,25*S,86},Side,2.8,3.4,58);
            }
        }
        for(int K=0;K<=52;K+=2)
        {
            const double X=K*55.,Edge=K%4 ? -21.8 : 21.8;
            for(double Z:{4.,86.})
                Member({X,-22,Z},{X,22,Z},Up,5.6,6.2,55);
            if(K<52) Member({X+4,Edge,85.9},{X+106,-Edge,85.9},Up,2.6,3.,57);
            if(K==0 || K==52)
                Member({X,-25.5,40.},{X,25.5,40.},Up,7.,9.,47);
        }
        // The attachment plates share the old soffit. Their 105 mm width
        // leaves room for the 65 mm diameter insulator sockets below.
        for(double X:{320.,800.}) Member({X,-22.8,3.45},{X,22.8,3.45},Up,6.9,10.5,50);
    }
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Wires)
{
    if(Name!="detail_39" || Sections.size()!=26 || Wires.V.size()!=23962 || Wires.I.size()!=63642) return false;
    auto& S=Sections[3];
    if(S.Material!=71 || S.NumVertices!=Wires.V.size() || S.NumIndices!=Wires.I.size() ||
       S.Vertices!=reinterpret_cast<const uint8_t*>(Wires.V.data()) ||
       S.Indices!=reinterpret_cast<const uint8_t*>(Wires.I.data()) ||
       KharovskStation::Hash({S.Vertices+832*sizeof(FVertex),360*sizeof(FVertex)})!=0xd6c48e886d8a774dULL) return false;
    Vec Bases[5],Axes[5];
    for(unsigned J=0;J<5;++J)
    {
        const auto A=Catenary::Anchor(S,J,1);
        Axes[J]=(Catenary::Anchor(S,J,0)-A).Unit();
        Bases[J]=A-Axes[J]*320.;
    }
    // 246 members per portal, of which one takes the old beam's place.
    Wires.V.reserve(Wires.V.size()+245*5*24);
    Wires.I.reserve(Wires.I.size()+245*5*36);
    for(unsigned J=0;J<5;++J)
        Frame{Wires,Bases[J],Axes[J],Up.Cross(Axes[J]),880+J*72}.Build();
    S={71,uint32_t(Wires.V.size()),uint32_t(Wires.I.size()),
       reinterpret_cast<const uint8_t*>(Wires.V.data()),reinterpret_cast<const uint8_t*>(Wires.I.data())};
    return true;
}
}
