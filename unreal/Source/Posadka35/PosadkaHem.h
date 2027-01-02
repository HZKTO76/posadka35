// Corrective for the witness's tuxedo. Coordinates in metres, Y up.
// Keep the lap in the pelvis frame so a head turn cannot drag the cloth.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace PosadkaHem
{
inline float Ease(float A,float B,float T)
{
    const float F=std::clamp((T-A)/(B-A),0.f,1.f);
    return F*F*(3.f-2.f*F);
}

template<class Transform,class Vec>
struct Lap
{
    Transform Pelvis{};
    float Amount=0.f;
    bool Tuxedo=false;

    template<class Rest>
    Lap(const Rest& V,const float* Bones)
    {
        // P35W and other bodies do not use this cut. The independent
        // rest landmarks also survive the shoe-only copy in BridgeSoles.
        if (!Bones || V.size()!=16782 || V[13362].Joint[0]!=0 ||
            (V[6985].P+Vec{.021625f,-.997375f,-.1645f}).Size2()>1.e-10f ||
            (V[11603].P+Vec{-.15975f,-.895125f,.03525f}).Size2()>1.e-10f) return;
        Tuxedo=true;
        std::memcpy(Pelvis.M,Bones,sizeof(Pelvis.M));
        const auto Bend=[&](int I)
        {
            const float* F=Bones+12*I;
            return Bones[1]*F[1]+Bones[5]*F[5]+Bones[9]*F[9];
        };
        // Both thighs must flex together. A high knee in a stride is free.
        Amount=Ease(.25f,-.32f,std::max(Bend(13),Bend(17)));
    }

    template<class Vertex>
    void Apply(const Vertex& V,Vec& At,Vec& N,Vec& T) const
    {
        const int Bone=V.Joint[0];
        const auto P=V.P;
        if ((Bone>=5 && Bone<=12) || P.Y>=1.18f) return;
        if (P.Z<=0.f)
        {
            // Compression of the rear panel against the seat cushion.
            const float Lift=.0009f*Amount*Ease(-.06f,-.12f,P.Z)*Ease(.96f,.85f,P.Y);
            At=At+Pelvis.Rotate({0.f,.95f*Lift,.315f*Lift});
            return;
        }
        // At full flexion the lower panels lie over the thighs, curl up
        // towards the waist and rejoin the original chest above the button.
        const float W=Amount*Ease(0.f,.14f,P.Z)*Ease(1.18f,1.04f,P.Y);
        // Profile fitted in the pelvis frame. Rotate the relief (including
        // both buttons) with the panel instead of flattening the placket.
        const float Rise=P.Y-1.025f;
        const float Relief=P.Z-.156f+P.X*P.X;
        // Forward travel stays monotone across the fold. A second
        // quadratic here would bring the two layers back through each other.
        const float Roll=-.23f*Rise-.88f*P.X*P.X*Ease(1.08f,.96f,P.Y);
        // Tangent of the lap curve expressed in the tilted pelvis frame.
        constexpr float Up=.9492354f,Tilt=.3145666f;
        const float D=2.64f*Rise;
        const float Scale=1.f/std::sqrt(D*D+.23f*.23f);
        const float C=(Up*D+Tilt*.23f)*Scale;
        const float S=(Up*.23f-Tilt*D)*Scale;
        const Vec Side=Pelvis.Rotate({1.f,0.f,0.f});
        const float Lateral=(At+Pelvis.Point({0.f,0.f,0.f})*(-1.f)).Dot(Side);
        const Vec Target=Pelvis.Point({Lateral+.06f*P.X,
            1.07626f+Up*1.32f*Rise*Rise-Tilt*Roll+S*Relief,
            .16104f+Tilt*1.32f*Rise*Rise+Up*Roll+C*Relief});
        At=At*(1.f-W)+Target*W;
        // Keep the two stitch points on opposite slopes of the curl.
        // The side panels still ride on the outside of the thighs.
        if (P.Z>.070f && std::abs(P.X)<.083f)
        {
            const float Strip=Amount*Ease(.083f,.031f,std::abs(P.X))*Ease(.07f,.137f,P.Z);
            const float Lift=.019f*Ease(1.015f,1.095f,P.Y)*Ease(1.15f,1.092f,P.Y)
                            +.0135f*Ease(1.01f,.899f,P.Y);
            const float Advance=.03f*Ease(1.053f,.939f,P.Y);
            At=At+Pelvis.Rotate({0.f,Up*Lift-Tilt*Advance,Tilt*Lift+Up*Advance})*Strip;
        }
        const auto Frame=[&](Vec Rest,Vec Current)
        {
            const Vec Fold=Pelvis.Rotate({Rest.X,C*Rest.Y+S*Rest.Z,C*Rest.Z-S*Rest.Y});
            return Current*(1.f-W)+Fold*W;
        };
        N=Frame(V.N,N).Unit();
        T=Frame(V.T,T);
    }
};
}
