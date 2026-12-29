// Main entrance facing the bus stop. Dimensions in mm from the lower
// glass corner of the original 2 x 2.6 m opening. See TownDoor.md.
#pragma once
#include "P35Forecourt.h"
#include "P35StationDoors.h"

namespace PosadkaBake::TownDoor
{
using Platform::Part;
using StationDoors::Writer;
using StationDoors::Rect;

inline Rect Pane(bool Right)
{
    const double X=Right ? 1103. : 162.;
    return {X,817,X+735,1947,60};
}
inline constexpr Rect Transom{100,2200,1900,2520,60};

inline void Frame(Writer& W)
{
    const Rect Edge{56,8,1944,2108,42};
    W.Band({0,0,2000,2150,68},Edge.Inset(-3,68),187);
    W.Band(Edge.Inset(-3,68),Edge.Inset(0,65),212);
    W.Band(Edge.Inset(0,65),Edge,122);
    W.Band(Edge,Edge.Inset(6,42),35);
    W.Face({997,14,1003,2102,42},30);
    W.Band({0,2150,2000,2600,68},Transom.Inset(-16,68),188);
    W.Panel(Transom.Inset(0,75),true);
    for(bool Right:{false,true})
    {
        const Rect Leaf=Right ? Rect{1003,14,1938,2102,42} : Rect{62,14,997,2102,42};
        const Rect Glass=Pane(Right);
        const Rect Panel{Glass.Left,151,Glass.Right,667,68};
        W.Band(Leaf,Leaf.Inset(0,65),127);
        W.Band(Leaf.Inset(0,65),Leaf.Inset(3,68),219);
        W.Band({Leaf.Left+3,17,Leaf.Right-3,750,68},Panel.Inset(-16,68),183);
        W.Band({Leaf.Left+3,750,Leaf.Right-3,2099,68},Glass.Inset(-16,68),195);
        W.Panel(Panel,false);
        W.Panel(Glass.Inset(0,75),true);
    }
}

inline void Glaze(Writer& W)
{
    // Stay clear of the baked muntins on the old atlas. V decreases upward.
    // Sample identical gradients on the two leaves, a third on the fanlight.
    for(unsigned Id=0;Id<3;++Id)
    {
        const bool Top=Id==2;
        const auto R=Top ? Transom : Pane(Id==1);
        const auto Index=uint32_t(W.V.size());
        for(unsigned K=0;K<4;++K)
        {
            const double U=(Id==1 ? 313. : 57.)+((K==1 || K==2) ? 14. : 0.);
            const double V=Top ? (K<2 ? 200. : 174.) : (K<2 ? 144. : 50.);
            W.V.push_back(W.Vertex(R.Corner(K),{0,1,0},U*1000./512.,V*1000./320.,178));
        }
        W.Quad(Index,Index+1,Index+2,Index+3);
    }
}

inline void Hardware(Writer& W)
{
    const auto Start=W.V.size();
    W.Hinges(1941.,1872.);
    // One lock escutcheon below the inner stile, with an inset key slot.
    using StationDoors::Point;
    constexpr Rect Rim{929,679,975,747,76};
    W.Band(Rim.Inset(-2,68),Rim.Inset(-2,74),110);
    W.Band(Rim.Inset(-2,74),Rim,186);
    constexpr Rect Hole{950,702,954,727,76};
    W.Band(Rim,Hole,157);
    W.Band(Hole,Hole.Inset(0,70),85);
    W.Face(Hole.Inset(0,70),28);
    // Re-centre the trackside pull pair in the wider opening. Its mounting
    // faces now meet the surface of the leaf at T=68 instead of floating.
    W.A=W.Vertex(Point{325,0,150},{0,1,0},0,0,175);
    W.Pull(false);
    W.Pull(true);

    // MI68 is also used for profiled roofing. Run the brushed grain along
    // the steel and keep the transverse coordinate on one flat (texels 21..29).
    auto Brushed=[](FVertex& V)
    {
        const float Along=V.UV[0];
        V.UV[0]=(21.f+60.f*V.UV[1])/512.f;
        V.UV[1]=1.f-Along;
    };
    for(uint32_t K=0;K<W.Capacity;++K) Brushed(W.V[W.Base+K]);
    for(auto J=Start;J<W.V.size();++J) Brushed(W.V[J]);
}

// StreetNormals splits 54 MI66 edges before the entry, so the trim must be
// applied to the final section, just before AddSection. Source provides the
// original MI84 jamb coordinates. No other section is read from this pass.
inline bool Prepare(std::string_view Name,const std::vector<FSection>& Source,unsigned Slot,
                    FSection& S,Part& Out)
{
    if(Name!="city_39" || Source.size()!=19 || Slot>=Source.size()) return false;
    if(Slot!=2 && Slot!=3 && Slot!=14) return true;
    const auto& Glass=Source[14];
    if(Glass.Material!=84 || Glass.NumVertices!=180 || !Forecourt::Quads(Glass,48,96,1)) return false;
    if(Slot==2 && (S.Material!=68 || S.NumVertices!=4688 || !Forecourt::Quads(S,336,680,12))) return false;
    if(Slot==3 && (S.Material!=66 || S.NumVertices!=5912 || !Forecourt::Quads(S,1644,3234,9))) return false;
    if(Slot==14 && (S.Vertices!=Glass.Vertices || S.Indices!=Glass.Indices ||
                    S.NumVertices!=Glass.NumVertices || S.NumIndices!=Glass.NumIndices)) return false;
    const auto A=Glass.Vertex(96),B=Glass.Vertex(97),C=Glass.Vertex(98);
    const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
    const double Length=std::hypot(X,Y);
    if(std::abs(Length-200.)>.01 || std::abs(C.Position[2]-A.Position[2]-260.)>.01) return false;
    Part Next;
    Forecourt::Copy(S,Next);
    const uint32_t Base=Slot==2 ? 680 : Slot==3 ? 3234 : 0;
    const uint32_t Limit=Slot==2 ? 48 : Slot==3 ? 36 : 0;
    Writer W{Next.V,Next.I,A,X/Length,Y/Length,Base,0,Limit};
    if(Slot==2) Hardware(W);
    if(Slot==3) Frame(W);
    if(Slot==14) Glaze(W);
    Out=std::move(Next);
    S=Out.View(S.Material);
    return true;
}
}
