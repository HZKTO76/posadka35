// Second setup of the manual 2114 entry. Solve in the same local seat
// coordinates as Pilot, then return to the walker's component for skinning.
#pragma once
#include "PosadkaSillPose.h"
#include "PosadkaPassenger.h"
#include "PosadkaTransfer.h"
#include <optional>

namespace PosadkaSill
{
struct CabinShot
{
    Vec Eye,Aim; // UE body cm
    float Fov;
    static CabinShot At(float T,double Steer=0.)
    {
        const float A=Ease(T,0.f,1.f);
        // During a regrip the near hand can travel below the usual frame
        // in either direction. The parked angle stays fixed until possession,
        // including while reversing this shot.
        if (std::abs(Steer)>.03) return {{37.f,17.f,92.f+1.5f*A},{1.f,-42.f,97.f},82.f};
        // Keep the passenger's near sleeve outside the frame, including
        // when Tsarev takes the right seat in the padded jacket.
        return {{24.f,20.f-A,110.f+1.5f*A},{-14.f,-42.f,101.f+.6f*A},78.f-.5f*A};
    }
};

struct Settle
{
    const Frame& Path;
    std::optional<PosadkaTransfer::Pose> Hold;
    explicit Settle(const Frame& In):Path(In) {}
    float Clock() const {return Path.Time-float(PosadkaDoorway::Action::Interior);}
    float Key() const {return Path.Passenger ? 0.f:std::clamp(float(Path.Steer/.62),-1.f,1.f);}
    bool Inside() const {return Clock()>=0.f;}
    float Side() const {return Path.Passenger ? -1.f:1.f;}

    void Eyes(PosadkaDuoPose::Layer& Layer) const
    {
        // Look ahead before the head lifts. Keep natural blinking.
        const float T=Clock();
        Layer.EyeYaw=-Side()*.13f*(1.f-Ease(T,.04f,.27f));
        Layer.EyePitch=-.12f*(1.f-Ease(T,.10f,.33f));
    }

    void Apply(const PosadkaGait::Library& Gait,float* B,bool Utug)
    {
        Hold.reset();
        if (!Inside())
        {
            Path.Apply(Gait,B);
            return;
        }
        const float T=Clock();
        Gait.Sample(0,0,0,0,0,0,Key(),B);
        const float Lean=1.f-Ease(T,.08f,.82f);
        const float Low=1.f-Ease(T,.16f,.70f);
        const float Look=1.f-Ease(T,.12f,.63f);
        // Keep the pelvis, knees and shoes at the actual driving key.
        // Offset each global joint once, rebuilding its origin from the parent.
        const auto Bend=[&](int I,float Pitch,float Yaw)
        {
            const float C=std::cos(Yaw),S=std::sin(Yaw),K=std::cos(Pitch),L=std::sin(Pitch);
            const Axes Turn{{C,0,-S},{S*L,K,C*L},{S*K,-L,C*K}};
            const auto Old=Axes::Read(Get(B,I));
            const auto Rotate=[&](Vec P){return Turn.X*P.X+Turn.Y*P.Y+Turn.Z*P.Z;};
            const Vec Base=Gait.BindPoint<Vec>(I);
            Axes{Rotate(Old.X),Rotate(Old.Y),Rotate(Old.Z)}.Put(B,I,Base,Get(B,Gait.ParentOf(I)).Point(Base));
        };
        Bend(1,.14f*Lean,.06f*Side()*Lean);
        Bend(2,.22f*Lean,.105f*Side()*Lean);
        if (Path.Passenger)
            PosadkaPassenger::Pose(PosadkaPassenger::At(Utug,0,0,0,0),B);
        else
        {
            // MoveArm uses the two shoulder origins and the unmodified
            // hand references to solve both elbows around a stationary rim.
            for (int I:{5,9}) Bend(I,0,0);
            PosadkaTransfer::Feed Wheel;
            Wheel.TakeWheel(Path.Steer,Utug);
            auto& Hands=Wheel.Current;
            for (int I:{0,1})
            {
                const float Slide=I ? Ease(T,.04f,.52f):Ease(T,.19f,.86f);
                // Start high on the rim regardless of lock. The target includes
                // the hand-over-hand regrip already used on the road.
                const float Start=PosadkaTransfer::Shift{}.Arc+(I ? .24f:.53f);
                Hands.Hands[I].Arc+=(Start-Hands.Hands[I].Arc)*(1.f-Slide);
                Hands.Hands[I].Slide=4.f*Slide*(1.f-Slide);
            }
            Hold.emplace(B,Utug,3.2f*.62f*float(Path.Steer/.62),0.f,0.f,Hands);
        }
        Bend(3,.23f*Low,.25f*Side()*Look);
        Bend(4,.36f*Low,.53f*Side()*Look);
        const auto Anchor=Path.Mark(-30,36,24.5f);
        for (int I=0;I<25;++I)
        {
            const auto M=Get(B,I);
            const auto R=Axes::Read(M);
            Axes{Path.Vector(R.X),Path.Vector(R.Y),Path.Vector(R.Z)}.Put(B,I,{},Anchor+Path.Vector(M.Point({})));
        }
    }

    // Grip compresses the outside sleeve and wraps the fingertips in seat
    // space. Transform the whole shading basis, never translate directions.
    void Shape(const PosadkaRig::Vertex& V,Vec& P,Vec& N,Vec* Tangent=nullptr) const
    {
        if (!Hold) return;
        const auto Origin=Path.Mark(-30,36,24.5f).UE(100.f);
        const auto Local=[&](Vec D)
        {
            const Vec R{-D.Y,D.Z,D.X};
            return Vec{R.Dot(Path.Basis.Z),-R.Dot(Path.Basis.X),R.Dot(Path.Basis.Y)};
        };
        const auto Out=[&](Vec D){return Path.Vector({-D.Y,D.Z,D.X}).UE();};
        P=Local(P+Origin*(-1.f));
        N=Local(N);
        if (Tangent) *Tangent=Local(*Tangent);
        Hold->Apply(V,P,&N,Tangent);
        P=Origin+Out(P);
        N=Out(N);
        if (Tangent) *Tangent=Out(*Tangent);
    }
};
}
