// Trackside doors of Kharovskaya. Millimetres from the lower left
// glass corner, X across the opening, T towards the tracks, Z up.
// See StationDoors.md for photographic constraints vs design estimates.
#pragma once
#include "P35Mesh.h"
#include <numbers>

namespace PosadkaBake::StationDoors
{
struct Point
{
    double X,T,Z;
    Point operator+(Point P) const {return {X+P.X,T+P.T,Z+P.Z};}
    Point operator-(Point P) const {return {X-P.X,T-P.T,Z-P.Z};}
    Point operator*(double K) const {return {X*K,T*K,Z*K};}
    double Length() const {return std::hypot(X,T,Z);}
    Point Cross(Point P) const {return {T*P.Z-Z*P.T,Z*P.X-X*P.Z,X*P.T-T*P.X};}
};

struct Rect
{
    double Left,Bottom,Right,Top,Depth;
    Point Corner(unsigned I) const
    {
        return {I==1 || I==2 ? Right : Left,Depth,I>=2 ? Top : Bottom};
    }
    Rect Inset(double Margin,double T) const
    {
        return {Left+Margin,Bottom+Margin,Right-Margin,Top-Margin,T};
    }
};

struct Writer
{
    std::vector<FVertex>& V;
    std::vector<uint32_t>& I;
    FVertex A;
    double Dx,Dy;
    uint32_t Base,Used=0,Capacity=24;

    FVertex Vertex(Point P,Point N,double U,double W,uint8_t Shade) const
    {
        return {{float(A.Position[0]+.1*(Dx*P.X-Dy*P.T)),float(A.Position[1]+.1*(Dy*P.X+Dx*P.T)),
                 float(A.Position[2]+.1*P.Z)},
                {float(Dx*N.X-Dy*N.T),float(Dy*N.X+Dx*N.T),float(N.Z)},
                {float(U*.001),float(W*.001)},{Shade,uint8_t(Shade+2),uint8_t(Shade+1),255}};
    }

    void Quad(uint32_t A0,uint32_t A1,uint32_t A2,uint32_t A3)
    {
        I.insert(I.end(),{A0,A1,A2,A0,A2,A3});
    }

    // Each trackside frame and pull had six quads. Keep the source slots
    // occupied so no downstream vertex or face ranges need renumbering.
    void Flat(Point P,Point Q,Point R,Point S,uint8_t Shade)
    {
        const Point N=(R-P).Cross(Q-P);
        const double U=(Q-P).Length(),W=(S-P).Length();
        const uint32_t Start=Used<Capacity ? Base+Used : uint32_t(V.size());
        if (Used>=Capacity)
        {
            V.resize(Start+4);
            Quad(Start,Start+1,Start+2,Start+3);
        }
        const Point Unit=N*(1./N.Length());
        V[Start]=Vertex(P,Unit,0,0,Shade);
        V[Start+1]=Vertex(Q,Unit,U,0,Shade);
        V[Start+2]=Vertex(R,Unit,U,W,Shade);
        V[Start+3]=Vertex(S,Unit,0,W,Shade);
        Used+=4;
    }

    void Face(Rect R,uint8_t Shade)
    {
        Flat(R.Corner(0),R.Corner(1),R.Corner(2),R.Corner(3),Shade);
    }
    void Band(Rect P,Rect Q,uint8_t Shade)
    {
        for (unsigned K=0;K<4;++K)
        {
            const unsigned J=(K+1)%4;
            Flat(P.Corner(K),P.Corner(J),Q.Corner(J),Q.Corner(K),Shade);
        }
    }
    void Panel(Rect R,bool Glazed)
    {
        Band(R.Inset(-16,68),R.Inset(-13,73),187);
        Band(R.Inset(-13,73),R.Inset(-4,75),211);
        if (Glazed)
        {
            Band(R.Inset(-4,75),R,43);
            Band(R,R.Inset(0,60),61);
        }
        else
        {
            Band(R.Inset(-4,75),R.Inset(3,49),161);
            Face(R.Inset(3,49),185);
        }
    }

    // Preserve the original rear glazing and the jamb survey points.
    // Each new outer pane samples only the glass part of the MI84 atlas.
    void Panes()
    {
        for (double X:{210.,790.})
        for (double Z:{605.,1230.})
        {
            const Rect Pane{X,Z,X+350,Z+550,60};
            const auto Start=uint32_t(V.size());
            for (unsigned K=0;K<4;++K)
            {
                const auto P=Pane.Corner(K);
                auto G=Vertex(P,{0,1,0},0,0,178);
                G.UV[0]=float((X<500 ? .086 : .586)+(P.X-X)*.000234);
                G.UV[1]=float(.455-(P.Z-605)*.00035);
                V.push_back(G);
            }
            Quad(Start,Start+1,Start+2,Start+3);
        }
    }

    void Frame()
    {
        // Returned frame edges and a recessed dark seal behind the leaves.
        const Rect Edge{56,8,1294,1906,42};
        Band({0,0,1350,2950,68},Edge.Inset(-3,68),193);
        Band(Edge.Inset(-3,68),Edge.Inset(0,65),211);
        Band(Edge.Inset(0,65),Edge,119);
        Band(Edge,Edge.Inset(6,42),32);
        Face({672,14,678,1900,42},28);
        for (int Half:{0,1})
        {
            const Rect Leaf=Half ? Rect{678,14,1288,1900,42} : Rect{62,14,672,1900,42};
            Band(Leaf,Leaf.Inset(0,65),130);
            Band(Leaf.Inset(0,65),Leaf.Inset(3,68),221);
            const double X=Half ? 790. : 210.;
            const double L=Leaf.Left+3,H=Leaf.Right-3;
            Face({L,17,X-16,1897,68},197);
            Face({X+366,17,H,1897,68},197);
            double Bottom=17;
            for (double Start:{117.,605.,1230.})
            {
                const bool Glazed=Start>500.;
                const double Top=Glazed ? Start+550 : 523.;
                Face({X-16,Bottom,X+366,Start-16,68},Bottom<20 ? 174 : 197);
                Panel({X,Start,X+350,Top,75},Glazed);
                Bottom=Top+16;
            }
            Face({X-16,Bottom,X+366,1897,68},197);
        }
    }

    // Truncated cylinders and bent round tubes. The seam duplicates
    // only the end vertex on each ring, for continuous steel UVs.
    struct Ring
    {
        Point Centre,U,W;
        double Radius;
    };
    void Sweep(std::span<const Ring> Path,uint32_t Sides,uint8_t Shade,bool Mirror=false)
    {
        double Along=0.;
        for (size_t J=0;J<Path.size();++J)
        {
            const Ring& R=Path[J];
            if (J) Along+=(R.Centre-Path[J-1].Centre).Length();
            for (uint32_t K=0;K<=Sides;++K)
            {
                const double Phi=(Mirror ? -2. : 2.)*std::numbers::pi*K/Sides;
                Point N=R.U*std::cos(Phi)+R.W*std::sin(Phi);
                Point P=R.Centre+N*R.Radius;
                if (Mirror) {P.X=1350-P.X;N.X=-N.X;}
                const uint32_t Q=uint32_t(V.size());
                V.push_back(Vertex(P,N,Along,std::abs(Phi)*R.Radius,Shade));
                if (J && K) Quad(Q-Sides-2,Q-1,Q,Q-Sides-1);
            }
        }
    }

    void Pull(bool Mirror)
    {
        constexpr Point Up{0,0,1},Across{1,0,0},Out{0,1,0};
        // Each end is seated on its own stepped washer. Tube centre
        // radius 27 at the returns and 120 at the D-shaped grip.
        for (double Z:{750.,990.})
        {
            const Ring Foot[]={{{630,68,Z},Up,Across,21},{{630,73,Z},Up,Across,21}};
            Sweep(Foot,16,151,Mirror);
            for (unsigned K=0;K<16;++K)
            {
                auto Rim=[=](unsigned J,double R) -> Point
                {
                    const double P=(Mirror ? -1. : 1.)*std::numbers::pi*J/8.;
                    return {(Mirror ? 720. : 630.)+(Mirror ? -1. : 1.)*R*std::sin(P),73,Z+R*std::cos(P)};
                };
                Flat(Rim(K,21),Rim(K,13),Rim(K+1,13),Rim(K+1,21),175);
            }
        }
        std::vector<Ring> Path{{{630,73,750},Up,Across,13}};
        for (int K=0;K<=5;++K)
        {
            const double P=std::numbers::pi*K/10.,C=std::cos(P),S=std::sin(P);
            Path.push_back({{603+27*C,107+27*S,750},Up,Across*C+Out*S,13});
        }
        for (int K=0;K<=16;++K)
        {
            const double P=std::numbers::pi*K/16.,C=std::cos(P),S=std::sin(P);
            Path.push_back({{556-120*S,134,870-120*C},Up*C+Across*S,Out,13});
        }
        for (int K=0;K<=5;++K)
        {
            const double P=std::numbers::pi*K/10.,C=std::cos(P),S=std::sin(P);
            Path.push_back({{603+27*S,107+27*C,990},Up*(-1),Out*C+Across*S,13});
        }
        Path.push_back({{630,73,990},Up*(-1),Across,13});
        Sweep(Path,16,184,Mirror);
    }

    void Hinges(double Right=1291.,double Upper=1676.)
    {
        for (double X:{59.,Right})
        for (double Z:{230.,(230.+Upper)*.5,Upper})
        {
            const Rect Pad{X-23,Z-41,X+23,Z+41,72};
            Band(Pad.Inset(0,68),Pad,140);
            Face(Pad,153);
            const Ring Barrel[]={{{X,85,Z-41},{1,0,0},{0,1,0},13},
                                 {{X,85,Z},{1,0,0},{0,1,0},13},
                                 {{X,85,Z+41},{1,0,0},{0,1,0},13}};
            Sweep(Barrel,12,176);
            for (double Sign:{-1.,1.})
            {
                const Point P{X,85,Z+Sign*41},N{0,0,Sign};
                const auto Q=uint32_t(V.size());
                for (uint32_t K=0;K<12;++K)
                {
                    const double Angle=-Sign*std::numbers::pi*K/6;
                    const Point R{13*std::cos(Angle),13*std::sin(Angle),0};
                    V.push_back(Vertex(P+R,N,R.X+13,R.T+13,156));
                    if (K>=2) I.insert(I.end(),{Q,Q+K-1,Q+K});
                }
            }
        }
    }
};

inline bool OuterGlass(const FSection& Glass,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Glass.Material!=84 || Glass.NumVertices<52 || V.size()!=Glass.NumVertices) return false;
    for (uint32_t J:{40u,48u})
    {
        const auto A=Glass.Vertex(J),B=Glass.Vertex(J+1);
        const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
        const double W=std::hypot(X,Y);
        if (std::abs(W-135.)>.01) return false;
        Writer Door{V,I,A,X/W,Y/W,0};
        Door.Panes();
    }
    return true;
}

inline bool Build(const FSection& Glass,bool Steel,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Glass.Material!=84 || Glass.NumVertices<52) return false;
    for (uint32_t J:{0u,1u})
    {
        const uint32_t Slot=3*(Steel ? 312+12*J : 1302+34*J);
        if (I.size()<Slot+36) return false;
        const uint32_t Base=I[Slot];
        if (size_t(Base)+24>V.size()) return false;
        constexpr unsigned Order[]={0,1,2,0,2,3};
        for (uint32_t K=0;K<36;++K)
            if (I[Slot+K]!=Base+4*(K/6)+Order[K%6]) return false;
        const auto A=Glass.Vertex(40+J*8),B=Glass.Vertex(41+J*8),C=Glass.Vertex(42+J*8);
        const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
        const double W=std::hypot(X,Y);
        if (std::abs(W-135.)>.01 || std::abs(C.Position[2]-A.Position[2]-295.)>.01) return false;
        Writer Door{V,I,A,X/W,Y/W,Base};
        if (Steel) {Door.Hinges();Door.Pull(false);Door.Pull(true);}
        else Door.Frame();
    }
    return true;
}
}
