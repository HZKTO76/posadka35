// Passing the front sill of a parked VAZ-2114. All waypoints in body cm.
// The pawn capsule stays on its validated landing until possession succeeds.
#pragma once
#include "PosadkaLeg.h"
#include "PosadkaDoorway.h"

namespace PosadkaSill
{
using namespace PosadkaReunion::Gesture;

inline Vec Mix(Vec A,Vec B,float K) {return A*(1.f-K)+B*K;}
inline float Ease(float T,float A,float B) {return Ramp((T-A)/(B-A));}

struct Frame
{
    float Time=0.f;
    bool Passenger=false;
    // Origin and axes of the car in the walker's rig frame (metres).
    Vec Origin{};
    Axes Basis{{1,0,0},{0,1,0},{0,0,1}};

    double Steer=0.; // front wheel radians in body space, not the column angle

    Vec Vector(Vec P) const {return Basis.X*P.X+Basis.Y*P.Y+Basis.Z*P.Z;}
    Vec World(Vec P) const {return Origin+Vector(P);}
    Vec Mark(float X,float Out,float Z) const
    {
        return World({(Passenger ? -.01f:.01f)*Out,.01f*Z,.01f*X});
    }
    Axes Orient(float Yaw,float Pitch=0.f) const
    {
        const float A=Passenger ? -Yaw:Yaw;
        const float C=std::cos(A),S=std::sin(A),K=std::cos(Pitch),L=std::sin(Pitch);
        return {Vector({C,0,S}),Vector({-S*L,K,C*L}),Vector({-S*K,-L,C*K})};
    }

    void Apply(const PosadkaGait::Library& Gait,float* B) const
    {
        if (!(Time>0.f) || !Gait.SupportsFootIK()) return;
        const float T=std::min(Time,float(PosadkaDoorway::Action::Crossing));
        const float Take=Ease(T,0.f,.48f);
        // Use the existing drive key for the location of the footwell.
        float Seat[25*12];
        Gait.Sample(0,0,0,0,0,0,0,Seat);
        const Vec Anchor=Mark(-30,36,24.5f);
        const auto Goal=[&](int J,Vec P){return Anchor+Vector(Get(Seat,J).Point(P));};
        constexpr Vec Root{0,.94f,0};
        const Vec Start=Get(B,0).Point(Root);
        // Step back out of the arc, duck the header, then slide along the cushion.
        const float Back=Ease(T,.09f,.62f),Step=Ease(T,.90f,1.62f),Sink=Ease(T,1.32f,2.27f);
        const float In=Ease(T,1.62f,2.35f);
        const float X=8.f-38.f*Back+27.f*Step+11.f*Ease(T,1.68f,2.10f);
        // Leave room above the trailing boot and outside the steering rim
        // until the pelvis has turned past the front edge of the cushion.
        const float Y=148.5f+3.f*Back-45.f*Step-33.f*In+8.f*Ease(T,1.68f,2.20f)-8.f*Ease(T,2.32f,2.62f);
        const float Z=93.f-6.f*Back-10.f*Step-28.f*Sink+14.f*Ease(T,1.62f,2.15f);
        Vec Hip=Mix(Start,Mark(X,Y,Z),Take);
        const float Turn=-1.27f*Step+.16f*Ease(T,1.85f,2.28f)+.17f*Ease(T,2.25f,2.60f);
        const float Duck=.12f+.66f*Ease(T,1.24f,2.05f);
        const float Tuck=Ease(T,2.12f,2.60f);
        const float Fold=Ease(T,.58f,1.01f);
        float Folded[25*12];
        std::copy_n(B,25*12,Folded);
        for (float S:{-1.f,1.f})
        {
            const bool Left=(S>0.f)!=Passenger;
            const Vec Wrist=Left ? Vec{.20f*S,1.16f+.13f*Tuck,.25f}:Vec{.18f*S,1.00f,.155f};
            Reach(Folded,S,Wrist,{-.22f*S,Left ? .03f:-.39f,.75f},{0,1,0},1.f,.18f);
        }
        Vec Feet[2];
        Axes Boots[2];
        for (int J:{0,1})
        {
            const bool Outer=J==int(Passenger);
            const int K=15+4*J;
            const Vec Bind{J ? -.095f:.095f,.08f,0};
            const auto Shoe=Get(B,K);
            const float Drop=Outer ? Ease(T,.37f,.81f):Ease(T,.03f,.47f);
            const float Shift=Outer ? Ease(T,1.80f,2.47f):Ease(T,.76f,1.82f);
            const float Settle=Outer ? Ease(T,2.28f,2.60f):Ease(T,1.75f,2.32f);
            const Vec Plant=Mix(Shoe.Point(Bind),Outer ? Mark(-28,164,8.82f):Mark(-27,142,8.82f),Drop)+Basis.Y*(.18f*Drop*(1.f-Drop));
            const auto Lift=Outer ? Ease(T,1.75f,2.14f):Ease(T,.72f,1.31f);
            const auto Up=Plant+Basis.Y*((Outer ? .34f:.36f)*Lift);
            Feet[J]=Mix(Mix(Up,Mark(Outer ? 20:28,Outer ? 70:55,Outer ? 41:43),Shift),Goal(K,Bind),Settle);
            // Avoid folding the shin against the thigh as the outer ankle
            // passes directly below the hip. Keep the sole above the sill.
            if (Outer) Feet[J]=Feet[J]+Basis.Y*(-.035f*Window(T,1.93f,2.17f,2.31f,2.50f));
            const auto PlantAxes=Orient(.05f).BlendFrom(Axes::Read(Shoe),Drop);
            const auto Down=Axes::Read(Get(Seat,K));
            const Axes Rest{Vector(Down.X),Vector(Down.Y),Vector(Down.Z)};
            Boots[J]=Rest.BlendFrom(Orient(Outer ? .03f:.24f).BlendFrom(PlantAxes,Lift),Settle);
        }
        const auto Pelvis=Orient(Turn*.82f).BlendFrom(Axes::Read(Get(B,0)),Take);
        // Limit the hip height before solving either chain. Never stretch a
        // shin to keep a planted shoe on the road.
        for (int J:{0,1})
        {
            const Vec D=Hip+Pelvis.X*(J ? -.095f:.095f)+Feet[J]*(-1.f);
            const float Limit=std::sqrt(std::max(.01f,.858f*.858f-D.X*D.X-D.Z*D.Z));
            if (D.Y>Limit) Hip=Hip+Vec{0,-(D.Y-Limit)*Take,0};
        }
        Pelvis.Put(B,0,Root,Hip);
        // Blend orientations only. Rebuild every joint from the new parent.
        for (int I=1;I<25;++I)
        {
            if (I>=13 && I<=20) continue;
            const Vec Base=Gait.BindPoint<Vec>(I);
            const auto Old=Axes::Read(Get(B,I));
            Axes A=Old;
            if (I<=4)
            {
                const float Bend=I==1 ? Duck*.63f:I==2 ? Duck:Duck*.86f;
                A=Orient(Turn+.10f*Ease(T,2.26f,2.63f),Bend).BlendFrom(Old,Take);
                if (I==2)
                {
                    const float Twist=(Passenger ? -1.f:1.f)*Tuck*.93f;
                    const float C=std::cos(Twist),S=std::sin(Twist);
                    A={A.X*C+A.Z*S,A.Y,A.Z*C+A.X*(-S)};
                }
            }
            else
            {
                const auto Spin=Orient(Turn+.13f*Ease(T,2.14f,2.49f),-.12f*Duck);
                const auto Chest=Get(Folded,2);
                const auto Move=[&](Vec V)
                {
                    return Spin.X*V.Dot(Chest.Rotate({1,0,0}))+Spin.Y*V.Dot(Chest.Rotate({0,1,0}))
                        +Spin.Z*V.Dot(Chest.Rotate({0,0,1}));
                };
                const auto Hold=Axes::Read(Get(Folded,I));
                const Axes Held{Move(Hold.X),Move(Hold.Y),Move(Hold.Z)};
                A=Held.BlendFrom(Old,Fold);
            }
            A.Put(B,I,Base,Get(B,Gait.ParentOf(I)).Point(Base));
        }
        for (int J:{0,1})
        {
            const int K=13+4*J;
            const float S=J ? -1.f:1.f;
            const Vec Base{S*.095f,.94f,0},Knee{Base.X,.5f,0};
            const auto Old=Get(B,K);
            const auto Shin=Get(B,K+1);
            const auto Pivot=Get(B,0).Point(Base);
            const auto Axis=(Feet[J]+Pivot*(-1.f)).Unit();
            const auto Flex=[&](Vec V){return (V+Axis*(-Axis.Dot(V))).Unit();};
            const auto Pole=Vector({.17f*S+.22f*(Passenger ? -1.f:1.f)*Step*(1.f-Ease(T,2.18f,2.47f)),0,1.f});
            // Guide the trailing knee up and out through the short span.
            // Without this bias it snaps back towards the open door.
            const float Guide=J==int(Passenger) ? Window(T,1.80f,2.14f,2.34f,2.50f):0.f;
            const auto Bend=Mix(Flex(Old.Rotate({0,-1,0})),Pole+Vector({.30f*S,.55f,0})*Guide,Take);
            PosadkaLeg::Leg(B,J,Feet[J],Boots[J],Bend);
            for (int H:{K,K+1})
            {
                const auto M=Get(B,H);
                const auto Fit=Axes::Read(M);
                const auto Ref=Fit.BlendFrom(Axes::Read(H==K ? Old:Shin),Take);
                const Vec P=H==K ? Base:Knee;
                Axes::Aim(Fit.Y*(-1),Ref.X).Put(B,H,P,M.Point(P));
            }

        }
    }
};
}
