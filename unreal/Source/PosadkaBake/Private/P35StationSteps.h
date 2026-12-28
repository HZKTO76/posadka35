// Central flight, seven concrete risers. Units are centimetres.
// The original tile left 1 mm air slots between individual solid boxes.
// Join at the actual previous edge, keeping all tread heights and the run.
#pragma once
#include "P35Mesh.h"
#include <numbers>

namespace PosadkaBake::StationSteps
{
inline bool Build(const FSection& Stone,std::vector<FVertex>& V,std::vector<uint32_t>& I)
{
    if (Stone.Material!=86 || Stone.NumVertices<2410 || V.size()<1666 || I.size()<832*3)
        return false;
    constexpr uint32_t Order[]={0,1,2,0,2,3};
    for (uint32_t J=0;J<56*3;++J)
        if (I[776*3+J]!=1554+4*(J/6)+Order[J%6]) return false;

    constexpr double Radius=.9;
    // A continuous footing slightly below the lowest pavement sample.
    const double Foot=V[1554].Position[2]-1.5;
    FVertex Rear[]={V[1569],V[1568]};
    for (uint32_t K=0;K<7;++K)
    {
        const uint32_t Start=1554+K*16;
        const FVertex Front[]={V[Start],V[Start+1]};
        const double X=double(Front[1].Position[0])-Front[0].Position[0];
        const double Y=double(Front[1].Position[1])-Front[0].Position[1];
        const double W=std::hypot(X,Y);
        const double Top=V[Start+2].Position[2];
        const double Low=K==6 ? Foot : V[Start+18].Position[2];
        if (std::abs(W-660.)>.01 || Low>=Top-Radius) return false;
        const double Dx=X/W,Dy=Y/W;
        // From lower edge to rounded nose, then back to the previous riser.
        // Keep a continuous texture coordinate so the same stains do not
        // restart on every tread. Radius and wear are design estimates.
        FVertex Rows[7][2];
        for (unsigned H=0;H<2;++H)
        {
            const auto& A=Front[H];
            for (unsigned J=0;J<7;++J)
            {
                const double Phi=J==0 ? 0. : J==6 ? std::numbers::pi/2 : (J-1)*std::numbers::pi/8;
                const double C=std::cos(Phi),S=std::sin(Phi);
                auto& P=Rows[J][H];
                P=J==6 ? Rear[H] : A;
                if (J<6)
                {
                    P.Position[0]+=float(Dy*Radius*(1.-C));
                    P.Position[1]-=float(Dx*Radius*(1.-C));
                }
                P.Position[2]=float(J==0 ? Low : J==6 ? Top : Top-Radius*(1.-S));
                P.Normal[0]=float(-Dy*C);
                P.Normal[1]=float(Dx*C);
                P.Normal[2]=float(S);
                P.UV[0]=float(H*W*.005);
                const double Behind=Dy*(P.Position[0]-A.Position[0])-Dx*(P.Position[1]-A.Position[1]);
                P.UV[1]=float(1.+.2355*K+.005*(Top-P.Position[2]-Behind));
                const uint8_t Shade=J==0 ? 94 : (J>=2 && J<=5 ? 119 : 107);
                for (unsigned T=0;T<3;++T) P.Color[T]=Shade;
            }
            Rear[H]=A;
        }
        // Reuse the former buried side faces for the first two arc segments.
        for (unsigned J=0;J<6;++J)
        {
            const bool Extra=J==3 || J==4;
            const auto Q=Extra ? uint32_t(V.size()) : Start+4*(J==5 ? 3 : J);
            if (Extra)
            {
                V.resize(Q+4);
                for (unsigned D:Order) I.push_back(Q+D);
            }
            V[Q]=Rows[J][0];
            V[Q+1]=Rows[J][1];
            V[Q+2]=Rows[J+1][1];
            V[Q+3]=Rows[J+1][0];
        }
        if (K<4) continue;
        // The first four treads are fully between the flanking walls.
        // Clip the side of the fifth exactly at the masonry corner.
        for (unsigned H=0;H<2;++H)
        {
            auto Back=K==4 ? Stone.Vertex(H ? 2408 : 2393) : Rows[6][H];
            Back.Position[2]=float(Top);
            FVertex Outline[]={Front[H],Back,Back,Rows[5][H],Rows[4][H],Rows[3][H],Rows[2][H],Rows[1][H]};
            Outline[0].Position[2]=Outline[1].Position[2]=float(Foot);
            const auto Q=uint32_t(V.size());
            for (auto P:Outline)
            {
                P.Normal[0]=float(H ? Dx : -Dx);
                P.Normal[1]=float(H ? Dy : -Dy);
                P.Normal[2]=0.f;
                P.UV[0]=float(1.+.005*(Dy*(P.Position[0]-V[1554].Position[0])-
                                       Dx*(P.Position[1]-V[1554].Position[1])));
                P.UV[1]=float(1.-.005*(P.Position[2]-Foot));
                P.Color[0]=P.Color[1]=P.Color[2]=105;
                V.push_back(P);
            }
            for (uint32_t J=1;J<=6;++J)
                I.insert(I.end(),{Q,Q+J+1-H,Q+J+H});
        }
    }
    return true;
}
}
