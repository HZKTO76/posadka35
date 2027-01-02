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

    // The hands and feet already have fixed targets in the cabin. Pivot
    // the hips over the cushion, loading it before the torso straightens.
    // The local rig uses metres, +X to the actor's left, +Y up, +Z forward.
    void Sit(float* B,float T) const
    {
        if (T>=.62f) return;
        const float Turn=1.f-Ease(T,.03f,.57f);
        const float Set=1.f-Ease(T,0.f,.42f);
        const float Load=Window(T,.10f,.31f,.33f,.62f);
        constexpr Vec Root{0,.94f,0};
        const auto Pelvis=Get(B,0);
        const auto R=Axes::Read(Pelvis);
        const float Angle=.17f*Side()*Turn,C=std::cos(Angle),S=std::sin(Angle);
        const auto Rotate=[&](Vec V){return Vec{C*V.X+S*V.Z,V.Y,C*V.Z-S*V.X};};
        const Vec Offset{.014f*Side()*Turn,.012f*Set-.006f*Load,.015f*Turn};
        Axes{Rotate(R.X),Rotate(R.Y),Rotate(R.Z)}.Put(B,0,Root,Pelvis.Point(Root)+Offset);
        for (int J:{0,1})
        {
            const int K=13+J*4;
            const float X=J ? -.095f:.095f;
            const Vec Base{X,.94f,0},Knee{X,.5f,0},Ankle{X,.08f,0};
            const auto Old=Get(B,K),Shin=Get(B,K+1),Foot=Get(B,K+2);
            // Keep the outer knee close to the cushion edge. The inner
            // knee needs more room under the lower arc of the wheel.
            const float Spread=J==int(Path.Passenger) ? .031f:.052f;
            const auto Pole=Shin.Point(Knee)+Get(B,0).Point(Base)*(-1.f)+Vec{(J ? -Spread:Spread)*Turn,0,0};
            const auto Toe=Get(B,K+3);
            PosadkaLeg::Leg(B,J,Foot.Point(Ankle),Axes::Read(Foot),Pole);
            // Preserve the driving key's toe angle rather than copying
            // the ankle orientation into the toe.
            const Vec Tip{X,.035f,.12f};
            Axes::Read(Toe).Put(B,K+3,Tip,Get(B,K+2).Point(Tip));
            // Carry over the original leg roll and boot orientation.
            for (int H:{K,K+1})
            {
                const auto M=Get(B,H);
                const Vec Bind=H==K ? Base:Knee;
                Axes::Aim(M.Rotate({0,-1,0}),Axes::Read(H==K ? Old:Shin).X).Put(B,H,Bind,M.Point(Bind));
            }
        }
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
        if (Gait.SupportsFootIK()) Sit(B,T);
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
