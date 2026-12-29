// Kch4-276. Local millimetres in the frame of the existing monument.
// The tender, glass and cab opening are located from the exported model.
// Profile, rolled seams and external hardware are reconstructions.
#pragma once
#include "P35Kch4Front.h"

namespace PosadkaBake::KharovskLocomotive::Cab
{
using Front::Point;
using Front::Paint;
using Front::Right;
using Front::Out;
using Front::Up;
using Front::Black;
using Front::Steel;
using Front::Iron;
constexpr Paint Body{4,13,7},Lip{11,28,16},Rubber{3,4,4},Enamel{120,123,102};
constexpr double Dot(Point A,Point B){return A.X*B.X+A.T*B.T+A.Z*B.Z;}

struct Sheet
{
    Front::Writer W;
    void Face(Point A,Point B,Point C,Point D,Point Normal,Paint Colour)
    {
        if (Dot((C-A).Cross(B-A),Normal)>0.) W.Flat(A,B,C,D,Colour);
        else W.Flat(A,D,C,B,Colour);
    }

    // Follow a shallow crown across both end walls and the overhangs.
    // Each standing seam has two shoulders and a cap, formed in the skin.
    void Roof()
    {
        constexpr double T[]={-3100,-3093,-3086,-3074,-3067,-2370,-2365,-2355,-2350,
                              -1650,-1645,-1635,-1630,-933,-926,-914,-907,-900};
        constexpr double Z[]={32,40,50,50,40,40,53,53,40,40,53,53,40,40,50,50,40,32};
        const auto H=[](double X){return 3050.-X*X/5400.;};
        for (int K=-21;K<21;++K)
        {
            const double X=50.*K,Y=X+50.;
            auto P=[&](double U,double V,double Rise=0.) {return Point{U,V,H(U)+Rise};};
            for (int J=0;J<17;++J)
            {
                const double A=T[J],B=T[J+1];
                const Paint Colour=Z[J]==Z[J+1] ? (Z[J]>40 ? Front::Edge : Black) : Iron;
                Face(P(X,A,Z[J]),P(Y,A,Z[J]),P(Y,B,Z[J+1]),P(X,B,Z[J+1]),Up,Colour);
                for (double E:{-1050.,1050.})
                    if ((E==X && X<0) || (E==Y && Y>0))
                        Face(P(E,A),P(E,B),P(E,B,Z[J+1]),P(E,A,Z[J]),Right*E,Iron);
            }
            for (double Sign:{-1.,1.})
            {
                const double E=-2000.+1100.*Sign,F=-2000.+850.*Sign;
                Face(P(X,E),P(Y,E),P(Y,E,32),P(X,E,32),Out*Sign,Iron);
                if (X>=-900. && Y<=900.)
                {
                    Face(P(X,F),P(Y,F),{Y,F,800},{X,F,800},Out*Sign,Body);
                    Face(P(X,F),P(Y,F),P(Y,E),P(X,E),Up*(-1.),Rubber);
                }
                else Face(P(X,-2000),P(Y,-2000),P(Y,E),P(X,E),Up*(-1.),Rubber);
            }
        }
        Face({-900,-2850,800},{900,-2850,800},{900,-1150,800},{-900,-1150,800},Up*(-1.),Rubber);
    }

    // A raised sheet with a rolled edge and no duplicate contact plane.
    void Strip(Point O,Point A,Point B,double Depth,Paint Colour)
    {
        const Point N=A.Cross(B).Unit();
        const Point C=A-A.Unit()*4.,D=B-B.Unit()*4.,P=O+N*Depth;
        Face(P-C-D,P+C-D,P+C+D,P-C+D,N,Colour);
        for (double S:{-1.,1.})
        {
            Face(O+A*S-B,O+A*S+B,P+C*S+D,P+C*S-D,A*S,Colour);
            Face(O+B*S-A,O+B*S+A,P+D*S+C,P+D*S-C,B*S,Colour);
        }
    }

    void Rivet(Point O,Point N)
    {
        W.Turn(O,N,Up,0,11,5,10,Iron,12);
        W.Turn(O,N,Up,5,10,9,6,Front::Edge,12);
        W.Turn(O,N,Up,9,6,9,0,Front::Edge,12);
    }

    void Side(double S)
    {
        const Point N=Right*S;
        auto P=[&](double T,double Z){return Point{900*S,T,Z};};
        auto Panel=[&](double A,double B,double L,double U)
        {
            Face(P(A,L),P(A,U),P(B,U),P(B,L),N,Body);
        };
        Panel(-2850,-1150,800,1800);
        Panel(-2850,-1150,2500,2900);
        Panel(-2850,-2400,1800,2500);
        Panel(-1600,-1150,1800,2500);

        // Mitred steel surround, reveal and rubber against the existing
        // 800 x 700 pane at X = +/-920. The wall is open behind the pane.
        const Point Window=P(-2000,2150);
        const double Depth[]={0,9,39,48,48,40,26,20};
        const double Edge[]={68,60,60,51,17,9,9,0};
        const Paint Shade[]={Body,Lip,Lip,Enamel,Iron,Rubber,Rubber};
        for (int J=0;J<7;++J)
        {
            const double Step=Depth[J+1]-Depth[J];
            auto Corner=[&](int I,double Y,double Z)
            {
                return Window+N*Depth[I]+Out*((400+Edge[I])*Y)+Up*((350+Edge[I])*Z);
            };
            for (double D:{-1.,1.})
            {
                const Point F=N*(Edge[J]-Edge[J+1]);
                Face(Corner(J,D,-1),Corner(J,D,1),Corner(J+1,D,1),Corner(J+1,D,-1),F+Out*(D*Step),Shade[J]);
                Face(Corner(J,-1,D),Corner(J,1,D),Corner(J+1,1,D),Corner(J+1,-1,D),F+Up*(D*Step),Shade[J]);
            }
        }
        Strip(P(-2000,1698),Out*(490*S),Up*24.,73,Iron);
        Strip(P(-2000,903),Out*(841*S),Up*47.,14,Lip);
        for (double End:{-2778.,-1222.})
        {
            Strip(P(End,1895),Out*(32*S),Up*940.,12,Lip);
            for (int I=0;I<10;++I) Rivet(P(End,1034.+190.*I)+N*12.,N);
        }
        Strip(P(-2000,2782),Out*(740*S),Up*40.,14,Lip);
        // Handhold and mounting bosses. Shaft shoulders meet the outer
        // seats tangentially. The straight portion runs beside the window.
        for (double Z:{1160.,2390.})
        {
            const Point O=P(-2620,Z);
            W.Turn(O,N,Up,0,44,10,40,Lip,20);
            W.Turn(O,N,Up,10,40,10,0,Iron,20);
            W.Turn(O,N,Up,10,17,89,17,Steel,20);
            W.Turn(O,N,Up,89,17,89,0,Iron,20);
        }
        const Point Grip=P(-2620,0)+N*106.;
        W.Turn(Grip,Up,Right,1143,17,2407,17,Enamel,20);
        W.Turn(Grip,Up,Right,2407,17,2413,0,Steel,20);
        W.Turn(Grip,Up*(-1.),Right,-1143,17,-1137,0,Steel,20);
        // Lookout clear of the shell and its two walkways.
        const Point O{625*S,-1150,2550};
        W.Turn(O,Out,Right,0,194,14,188,Lip,40);
        W.Turn(O,Out,Right,14,188,21,178,Iron,40);
        W.Turn(O,Out,Right,21,178,21,157,Enamel,40);
        W.Turn(O,Out,Right,21,157,7,149,Rubber,40);
        W.Turn(O,Out,Right,7,149,7,0,{7,12,16},40);
        // Break up the tank side with flanged stiffeners under its rim.
        const Point Tank=N*850.;
        for (double T:{-5620.,-4820.,-3980.,-3180.})
        {
            Strip(Tank+Out*T+Up*1380.,Out*(39*S),Up*654.,21,Lip);
            for (double Z:{782.,1370.,1980.}) Rivet(Tank+Out*T+Up*Z+N*21.,N);
        }
        Strip(Tank-Out*4400.+Up*2098.,Out*(1294*S),Up*41.,30,Iron);
    }
};

inline bool Build(const FSection& Glass,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    // Both source files are fingerprinted in Locate(). Select the shell
    // geometrically so preceding lamp or running gear edits cannot shift indices.
    const double C=std::cos(Front::Pi-3.131),S=std::sin(Front::Pi-3.131);
    auto Inside=[&](const FVertex& A)
    {
        const double X=10.*(A.Position[0]-7630.),Y=10.*(A.Position[1]-7240.);
        const double T=S*X-C*Y,Z=10.*(A.Position[2]-180.13241);
        return std::abs(C*X+S*Y)<1050.1 && T>-3100.1 && T< -899.9 && Z>799.9 && Z<3020.1;
    };
    std::vector<FVertex> New;
    std::vector<uint32_t> Kept,Map(V.size(),UINT32_MAX);
    for (size_t J=0;J<I.size();J+=3)
    {
        if (Inside(V[I[J]]) && Inside(V[I[J+1]]) && Inside(V[I[J+2]])) continue;
        for (size_t K=J;K<J+3;++K)
        {
            const uint32_t Index=I[K];
            if (Map[Index]==UINT32_MAX)
            {
                Map[Index]=uint32_t(New.size());
                New.push_back(V[Index]);
            }
            Kept.push_back(Map[Index]);
        }
    }
    if (Kept.size()+22*3!=I.size()) return false;
    V.swap(New);
    I.swap(Kept);
    const size_t Start=V.size();
    Sheet Skin{{V,I}};
    Skin.Roof();
    Skin.Side(-1.);
    Skin.Side(1.);
    // Glass was transformed from the original float32 model. Match both
    // copies of every mitre exactly so they also share a quantization cell.
    if (Glass.Material!=84 || Glass.NumVertices!=8 || Glass.NumIndices!=12) return false;
    for (uint32_t J=0;J<Glass.NumVertices;++J)
    {
        const auto Pane=Glass.Vertex(J);
        unsigned Count=0;
        for (size_t K=Start;K<V.size();++K)
        {
            auto& P=V[K].Position;
            const auto& Q=Pane.Position;
            if (std::hypot(P[0]-Q[0],P[1]-Q[1],P[2]-Q[2])>.005) continue;
            std::copy_n(Q,3,P);
            ++Count;
        }
        if (Count!=2) return false;
    }
    return true;
}
}
