// City-facing entrance of Kharovskaya. Keep the existing landing, stair width,
// lateral walls and lower edge. Dimensions in centimetres in the city_39 frame.
#pragma once
#include "P35Platform.h"
#include "P35StationRails.h"
#include <numbers>

namespace PosadkaBake::Forecourt
{
using Platform::Part;

// The visible pavement varies by 2.8 mm across the bottom riser. Distribute
// the measured 1060 mm from the landing over the seven visible rises.
inline constexpr double Rise=106./7.;
inline constexpr double Run=31.1;

inline bool Quads(const FSection& S,unsigned First,unsigned Base,unsigned Count)
{
    if(!S.Vertices || !S.Indices || S.NumIndices<First*3+Count*6 || S.NumVertices<Base+4*Count)
        return false;
    constexpr uint32_t Order[]={0,1,2,0,2,3};
    for(unsigned J=0;J<Count*6;++J)
        if(S.IndexAt(First*3+J)!=Base+4*(J/6)+Order[J%6]) return false;
    return true;
}

inline void Copy(const FSection& S,Part& B)
{
    B.V.reserve(S.NumVertices+3000);
    B.I.reserve(S.NumIndices+9000);
    for(unsigned K=0;K<S.NumVertices;++K) B.V.push_back(S.Vertex(K));
    for(unsigned K=0;K<S.NumIndices;++K) B.I.push_back(S.IndexAt(K));
}

struct Landing
{
    double X,Y,Z,Dx,Dy;
    explicit Landing(const FSection& S)
    {
        const auto A=S.Vertex(1684),B=S.Vertex(1685);
        X=.5*(double(A.Position[0])+B.Position[0]);
        Y=.5*(double(A.Position[1])+B.Position[1]);
        Z=A.Position[2];
        Dx=(double(B.Position[0])-A.Position[0])/1120.;
        Dy=(double(B.Position[1])-A.Position[1])/1120.;
    }

    void Steps(Part& B) const
    {
        // Nine-millimetre rolled edge. Two shallow traction grooves in the
        // concrete, each 12 mm wide, 2 mm deep. Keep sharp groove shoulders.
        constexpr double Radius=.9,Foot=-118.;
        for(unsigned J=0;J<7;++J)
        {
            const double Front=31.+Run*J,Back=J ? Front-Run : 0.;
            const double Top=-double(J)*Rise,Low=J==6 ? Foot : -(J+1.)*Rise;
            struct Mark {double D,H;uint8_t Tone;};
            const Mark Trail[]={{2.8,0,126},{3.2,-.2,83},{3.6,-.2,74},{4.,0,124},
                                {5.3,0,120},{5.7,-.2,82},{6.1,-.2,76},{6.5,0,118},
                                {Front-Back,0,101}};
            constexpr unsigned Count=6+std::size(Trail);
            Mark P[Count]={{0,Low-Top,90}};
            for(unsigned K=0;K<=4;++K)
            {
                const double Phi=std::numbers::pi*K/8.;
                P[K+1]={Radius*(1.-std::cos(Phi)),Radius*(std::sin(Phi)-1.),122};
            }
            std::copy(std::begin(Trail),std::end(Trail),P+6);
            const auto Vertex=[&](unsigned K,unsigned H,double NX,double NT,double NZ)
            {
                const double Across=H ? 250. : -250.,Depth=Front-P[K].D;
                const uint8_t C=P[K].Tone;
                return FVertex{{float(X+Dx*Across-Dy*Depth),float(Y+Dy*Across+Dx*Depth),float(Z+Top+P[K].H)},
                    {float(Dx*NX-Dy*NT),float(Dy*NX+Dx*NT),float(NZ)},
                    {float((Across+250.)*.005),float(1.+(Depth-Top-P[K].H)*.005)},
                    {C,C,uint8_t(C+1),255}};
            };
            constexpr unsigned Order[]={0,1,2,0,2,3};
            for(unsigned K=0;K+1<Count;++K)
            {
                const auto Q=K<4 ? 1686+J*16+K*4 : uint32_t(B.V.size());
                if(K>=4)
                {
                    B.V.resize(Q+4);
                    for(auto A:Order) B.I.push_back(Q+A);
                }
                const double S=P[K+1].D-P[K].D,H=P[K+1].H-P[K].H;
                for(unsigned M=0;M<4;++M)
                {
                    const unsigned Index=K+(M>=2);
                    const double Angle=K<=4 ? (Index ? Index-1 : 0)*std::numbers::pi/8. : std::atan2(S,H);
                    B.V[Q+M]=Vertex(Index,M==1 || M==2,0.,std::cos(Angle),std::sin(Angle));
                }
            }
            // Each end cheek is closed down to a buried edge. No internal
            // vertical faces between adjacent treads. The outline is a fan.
            for(unsigned H:{0u,1u})
            {
                const auto Q=uint32_t(B.V.size());
                for(unsigned L=0;L<=Count;++L)
                {
                    const unsigned K=L<2 ? (L ? Count-1 : 0) : Count+1-L;
                    auto V=Vertex(K,H,H ? 1. : -1.,0.,0.);
                    if(L<2) V.Position[2]=float(Z+Foot);
                    V.UV[0]=float(.005*(Front-P[K].D));
                    V.UV[1]=float(1.-.005*(V.Position[2]-Z));
                    V.Color[0]=V.Color[1]=V.Color[2]=107;
                    B.V.push_back(V);
                    if(L>=2) B.I.insert(B.I.end(),{Q,Q+L-H,Q+L-1+H});
                }
            }
        }
    }

    void Guards(const FSection& Path,Part& B) const
    {
        using namespace StationRails;
        Writer W{Path,B.V,B.I,X,Y,Z,Dx,Dy,0,1168,240};
        for(double Offset:{-241.,241.})
        {
            W.Guard(Offset,Rise,true);
            // Two existing diagonal infills, fish-mouthed into the posts.
            // Their axes follow the two seats at 70 and 2020 mm.
            constexpr double First=7.,Last=202.;
            const double Slope=6.*Rise/(Last-First),Scale=std::hypot(1.,Slope);
            for(double Level:{23.,59.})
            {
                const auto End=[&](Ring R,bool Bottom)
                {
                    const double Cut=std::sqrt(Width[Leg]*Width[Leg]-R.X*R.X);
                    const double T=Bottom ? Last-Cut : First+Cut;
                    const double Height=Level-(T-First)*Slope+R.Y*Scale;
                    const double Nz=R.Y/(Width[Mid]*Scale);
                    return W.Point(Offset+R.X,T,Height,R.X/Width[Mid],Nz*Slope,Nz,
                                   (T-First)*Scale,R.UV,171);
                };
                W.Band(Mid,[&](Ring R){return End(R,false);},[&](Ring R){return End(R,true);});
            }
        }
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> CityData,
                    std::vector<FSection>& Sections,Part& Out)
{
    const bool City=Name=="city_39";
    if((!City && Name!="detail_39") || Sections.size()!=(City ? 19u : 26u)) return false;
    std::vector<FSection> Source;
    if(Parse(CityData,Source) || Source.size()!=18 || Source[5].Material!=70 ||
       !Quads(Source[5],842,1686,28)) return false;
    const Landing L(Source[5]);
    if(std::abs(std::hypot(L.Dx,L.Dy)-1.)>1.e-5) return false;
    auto& S=Sections[City ? 5 : 1];
    if(City ? (S.Material!=70 || S.NumVertices!=2466 || !Quads(S,842,1686,28)) :
              (S.Material!=66 || !Quads(S,584,1168,60))) return false;
    const auto A=StreetNormals::Read(S.Vertex(City ? 1686 : 1168).Position);
    const double Across=(A.X-L.X)*L.Dx+(A.Y-L.Y)*L.Dy;
    if(std::abs(Across-(City ? -250. : 252.25))>.01) return false;
    Part Next;
    Copy(S,Next);
    if(City) L.Steps(Next);
    else L.Guards(Source[0],Next);
    Out=std::move(Next);
    S=Out.View(S.Material);
    return true;
}
}
