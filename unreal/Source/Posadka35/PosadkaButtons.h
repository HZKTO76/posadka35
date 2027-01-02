// Sewn rigid details of the witness's tuxedo. Metres, source Y up.
#pragma once
#include "PosadkaHem.h"
#include <cmath>

namespace PosadkaHem
{
template<class V> struct Button
{
    struct Basis
    {
        V Centre,Up,Across,Out;
    };
    Basis Rest{},Pose{};

    static V CrossProduct(V A,V B)
    {
        return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
    }

    // A,B,C surround the stitch on the right placket. The next vertex D
    // keeps a diagonal fold in the triangulation from tilting the button.
    template<class At>
    static Basis Frame(bool Upper,const At& Get)
    {
        const V A=Get(Upper ? 12641:12839);
        const V B=Get(Upper ? 12897:12840);
        const V C=Get(Upper ? 12896:12841);
        const V D=Get(Upper ? 12642:12899);
        V Along=B+A*(-1.f);
        V Width=C+A*(-1.f)+Along*(Upper ? -.848f:-.626f);
        if (Upper) Width=Width+(D+A*(-1.f))*.25f;
        else
        {
            Width=Width+(D+B*(-1.f))*.55f;
            Along=Along+(D+C*(-1.f))*.45f;
        }
        const V Centre=Upper ? A*.295f+B*.101f+C*.604f : A*.10f+B*.30f+C*.60f;
        const V Up=Along.Unit();
        const V Out=CrossProduct(Up,Width).Unit();
        return {Centre,Up,CrossProduct(Out,Up),Out};
    }

    V Rotate(V X) const
    {
        return Pose.Up*X.Dot(Rest.Up)+Pose.Across*X.Dot(Rest.Across)+Pose.Out*X.Dot(Rest.Out);
    }

    template<class Vertex>
    void Carry(const Vertex& Source,V& At,V& Normal,V& Tangent) const
    {
        At=Pose.Centre+Pose.Out*.00042f+Rotate(Source.P+Rest.Centre*(-1.f));
        Normal=Rotate(Source.N).Unit();
        Tangent=Rotate(Source.T);
    }

    // A small pressure zone under the shank. Keep the other side of
    // the lap free when it curls near the placket while driving.
    void Press(V P,V& At) const
    {
        const float R2=(P+Rest.Centre*(-1.f)).Size2();
        if (R2>=.075f*.075f) return;
        const V Delta=At+Pose.Centre*(-1.f);
        const float Plane=Delta.Dot(Pose.Out);
        const float D=std::max(0.f,Delta.Size2()-Plane*Plane);
        const float Depth=Plane-.00030f;
        if (D<.031f*.031f && Depth>0.f)
        {
            const float W=Ease(.031f,.015f,std::sqrt(D))*Ease(.075f,.040f,std::sqrt(R2));
            At=At+Pose.Out*(-Depth*W);
        }
    }
};
}
