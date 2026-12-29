// Central staircase facing the tracks. Measurements in cm from the front
// edge of the landing. Two-level guards and a single sloping handrail on
// each side, based on the 2013 photo. Tube sizes and bends are estimates.
#pragma once
#include "P35Mesh.h"
#include <cmath>

namespace PosadkaBake::StationRails
{
// Shared lateral coordinates on all three profiles let the mouth of each
// smaller tube finish on the exact polygonal surface of the larger tube.
constexpr double Width[]={0.,.54,1.,1.15,1.51,1.71,1.80,2.04,2.19,2.25};
constexpr int Mid=3,Leg=6,Grip=9;
struct Ring
{
    double X,Y,UV;
    Ring(int Q,int I)
    {
        const int K=I%(Q*2);
        X=Width[K<=Q ? K : Q*2-K]*(I>Q*2 ? -1. : 1.);
        const double R=Width[Q];
        Y=std::sqrt(R*R-X*X)*(I>Q && I<3*Q ? -1. : 1.);
        UV=I>2*Q ? R*(2.*std::acos(-1.)-std::acos(Y/R)) : R*std::acos(Y/R);
    }
};

struct Writer
{
    const FSection& Path;
    std::vector<FVertex>& V;
    std::vector<uint32_t>& I;
    double Ox,Oy,Oz,Dx,Dy;
    unsigned Used=0;
    // The city flight has its own original quad range and a different pitch.
    unsigned FirstSlot=640,Capacity=528;

    uint32_t Put(const FVertex& P)
    {
        V.push_back(P);
        return uint32_t(V.size()-1);
    }
    void Face(uint32_t A,uint32_t B,uint32_t C)
    {
        I.insert(I.end(),{A,B,C});
    }
    template<class Start,class End>
    void Band(int Q,Start First,End Last)
    {
        // StreetLamps compacts by first use. Preserve all 132 independent
        // quads (528 vertex slots, same indices), so later objects keep
        // their exact offsets after compaction. Share new rings past them.
        int J=0;
        for (;J<Q*4 && Used<Capacity;++J)
        {
            const Ring R(Q,J),S(Q,J+1);
            V[FirstSlot+Used++]=First(R);
            V[FirstSlot+Used++]=Last(R);
            V[FirstSlot+Used++]=Last(S);
            V[FirstSlot+Used++]=First(S);
        }
        if (J==Q*4) return;
        uint32_t A=Put(First(Ring(Q,J))),B=Put(Last(Ring(Q,J)));
        for (++J;J<=Q*4;++J)
        {
            const Ring R(Q,J);
            const auto C=Put(First(R)),D=Put(Last(R));
            Face(A,B,D);
            Face(A,D,C);
            A=C;B=D;
        }
    }
    FVertex Point(double X,double T,double Z,double Nx,double Nt,double Nz,double U,double W,uint8_t Tint) const
    {
        return {{float(Ox+Dx*X-Dy*T),float(Oy+Dy*X+Dx*T),float(Oz+Z)},
            {float(Dx*Nx-Dy*Nt),float(Dy*Nx+Dx*Nt),float(Nz)},
            {float(.01*U),float(.01*W)},{Tint,uint8_t(Tint+4),uint8_t(Tint+7),255}};
    }
    // The bottom plates are cut to the local pavement plane, including
    // cross-fall. The flat landing and its side wings share one elevation.
    double Pavement(double X,double T) const
    {
        const unsigned K=3*(X<0. ? 1448 : 1444);
        const auto A=Path.Vertex(Path.IndexAt(K)),B=Path.Vertex(Path.IndexAt(K+1)),
                   C=Path.Vertex(Path.IndexAt(K+2));
        const double U=Ox+Dx*X-Dy*T-A.Position[0],W=Oy+Dy*X+Dx*T-A.Position[1];
        const double Bx=B.Position[0]-A.Position[0],By=B.Position[1]-A.Position[1],
                     Cx=C.Position[0]-A.Position[0],Cy=C.Position[1]-A.Position[1];
        return A.Position[2]-Oz+((U*Cy-W*Cx)*(B.Position[2]-A.Position[2])+
            (Bx*W-By*U)*(C.Position[2]-A.Position[2]))/(Bx*Cy-By*Cx);
    }
    void Post(double X,double T,double H,double Angle,double SeatZ=0.)
    {
        const bool Low=Angle>0. && SeatZ==0.;
        const double Z=Low ? Pavement(X,T) : SeatZ;
        const double Up=std::acos(0.);
        const auto Seat=[&](double Radius,double Height,double A,uint8_t Tone)
        {
            return [&,Radius,Height,A,Tone](Ring R)
            {
                const double U=R.X/Width[Leg],W=-R.Y/Width[Leg];
                const double A0=X+U*Radius,B0=T+W*Radius;
                const double Base=Low && Height==0. ? Pavement(A0,B0) : Z+Height;
                if (A==Up) return Point(A0,B0,Base,0.,0.,1.,U*Radius,W*Radius,Tone);
                return Point(A0,B0,Base,U*std::cos(A),W*std::cos(A),std::sin(A),Height,R.UV*Radius/Width[Leg],Tone);
            };
        };
        Band(Leg,Seat(4.,0.,0.,111),Seat(4.,.65,0.,131));
        Band(Leg,Seat(4.,.65,Up/2.,143),Seat(3.75,.9,Up/2.,160));
        Band(Leg,Seat(3.75,.9,Up,160),Seat(2.1,.9,Up,135));
        Band(Leg,Seat(2.1,.9,Up/2.,125),Seat(Width[Leg],1.2,Up/2.,140));
        Band(Leg,Seat(Width[Leg],1.2,0.,156),[&](Ring R)
        {
            const double Depth=std::sqrt(Width[Grip]*Width[Grip]-R.X*R.X);
            const double Top=H+(R.Y*std::sin(Angle)-Depth)/std::cos(Angle);
            return Point(X+R.X,T-R.Y,Top,R.X/Width[Leg],-R.Y/Width[Leg],0.,Top-Z,R.UV,194);
        });
    }
    void Guard(double X,double Step=16.,bool LandingFoot=false)
    {
        constexpr double Height=95.,Bend=21.,Radius=14.,First=-88.,Last=234.;
        constexpr double Rear=-76.,Front=7.;
        const double Lower=LandingFoot ? 202. : 220.;
        const double Angle=std::atan(Step/31.1),Lead=Radius*std::tan(Angle*.5);
        const auto Drop=[&](double T){return Height-(T-Bend)*std::tan(Angle);};
        Post(X,Rear,Height,0.);
        Post(X,Front,Height,0.);
        Post(X,Lower,Drop(Lower),Angle,LandingFoot ? -6.*Step : 0.);
        const auto Tie=[&](Ring R,bool End)
        {
            const double Shift=std::sqrt(Width[Leg]*Width[Leg]-R.X*R.X);
            const double T=End ? Front-Shift : Rear+Shift;
            return Point(X+R.X,T,54.+R.Y,R.X/Width[Mid],0.,R.Y/Width[Mid],T-Rear,R.UV,177);
        };
        Band(Mid,[&](Ring R){return Tie(R,false);},[&](Ring R){return Tie(R,true);});
        // Sweep a continuous bent grip in the vertical plane. Close both
        // free ends with a narrow rolled lip and flat inset.
        const auto GripPoint=[&](Ring R,double T,double Z,double A,int Lip,bool Outer=false)
        {
            const double S=std::sin(A),C=std::cos(A),K=Lip ? std::sqrt(.5) : 1.;
            const double Xn=R.X/Width[Grip],Yn=R.Y/Width[Grip],Rt=Width[Grip]-(Lip && !Outer ? .2 : 0.);
            const double Shift=Outer ? 0. : .2*Lip;
            const double Length=T==First ? 0. : Bend-Lead-First+Radius*A+(T==Last ? (Last-Bend-Lead)/C : 0.);
            return Point(X+Xn*Rt,T+S*Yn*Rt+C*Shift,Z+C*Yn*Rt-S*Shift,
                K*Xn,K*(S*Yn+C*Lip),K*(C*Yn-S*Lip),Length+Shift,R.UV,198);
        };
        constexpr int Steps=4;
        const auto Arc=[&](Ring R,int J)
        {
            if (J<0) return GripPoint(R,First,Height,0.,0);
            if (J>Steps) return GripPoint(R,Last,Drop(Last),Angle,0);
            const double A=Angle*J/Steps;
            return GripPoint(R,Bend-Lead+Radius*std::sin(A),Height-Radius*(1.-std::cos(A)),A,0);
        };
        for (int J=-1;J<=Steps;++J)
            Band(Grip,[&](Ring R){return Arc(R,J);},[&](Ring R){return Arc(R,J+1);});
        for (int Sign:{-1,1})
        {
            const bool End=Sign>0;
            const double T=End ? Last : First,Z=End ? Drop(Last) : Height,A=End ? Angle : 0.;
            Band(Grip,[&](Ring R){return GripPoint(R,T,Z,A,Sign,End);},
                      [&](Ring R){return GripPoint(R,T,Z,A,Sign,!End);});
            const double Nt=Sign*std::cos(A),Nz=-Sign*std::sin(A);
            const auto Centre=Put(Point(X,T+Nt*.2,Z+Nz*.2,0.,Nt,Nz,0.,0.,169));
            uint32_t Previous=0;
            for (int J=0;J<=4*Grip;++J)
            {
                const Ring R(Grip,J);
                const double K=1.-.2/Width[Grip];
                const auto Id=Put(Point(X+R.X*K,T+Nt*.2+R.Y*K*std::sin(A),Z+Nz*.2+R.Y*K*std::cos(A),
                                        0.,Nt,Nz,R.X*K,R.Y*K,169));
                if (J) Face(End ? Previous : Id,Centre,End ? Id : Previous);
                Previous=Id;
            }
        }
    }
};

inline bool Build(const FSection& Slab,const FSection& Path,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Slab.Material!=70 || Path.Material!=63 || Slab.NumVertices<1552 || Path.NumIndices<1449*3 ||
        V.size()<1168 || I.size()<584*3) return false;
    const auto A=Slab.Vertex(1550),B=Slab.Vertex(1551);
    const double X=B.Position[0]-A.Position[0],Y=B.Position[1]-A.Position[1],L=std::hypot(X,Y);
    if (std::abs(L-1120.)>.01) return false;
    Writer W{Path,V,I,A.Position[0]+.5*X,A.Position[1]+.5*Y,A.Position[2],X/L,Y/L};
    W.Guard(-290.);
    W.Guard(390.);
    return W.Used==528;
}
}
