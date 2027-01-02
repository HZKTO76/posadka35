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

    // The near hand finds the padded pull on the fully opened 2114 door.
    // Lead the other hand in past the jamb before the cut into the cabin.
    void Brace(float* B,float T) const
    {
        const float Weight=Ease(T,1.48f,2.06f);
        if (T<=.67f) return;
        const float S=Passenger ? -1.f:1.f;
        const auto Chest=Get(B,2);
        const auto Local=[&](Vec V){return Vec{V.Dot(Basis.X),V.Dot(Basis.Y),V.Dot(Basis.Z)};};
        if (Weight>0.f)
        {
            const Vec Base{S*.1803f,1.383f,-.005f};
            const auto Shoulder=Chest.Point(Base);
            // Wrist target in cm. At 65 degrees the top of the pull under
            // the pads is at (54, +/-129, 67.7) in body space.
            const auto Goal=Mark(37.5f,125.f,78.5f);
            const auto Delta=Goal+Shoulder*(-1.f);
            const auto Wrist=Base+Local(Delta)*(.532f/std::max(.532f,std::sqrt(Delta.Size2())));
            // Solve in vehicle axes about the actual shoulder, so elbow
            // direction is independent of the duck and chest twist.
            Basis.Put(B,2,Base,Shoulder);
            Reach(B,S,Wrist,{S*.25f,-.30f,1.f},{.08f,S,S*.18f},Weight,-.05f);
            std::memcpy(B+2*12,Chest.M,sizeof(Chest.M));
        }
        // Swivel around the shoulder-to-wrist line, clearing both knees
        // without pulling the fingertips away from the door.
        for (int J:{5,9})
        {
            const float Sign=J==5 ? 1.f:-1.f;
            const float Swing=Sign*(Sign==S ?
                0.47f*Window(T,.67f,.94f,2.26f,2.50f) : 0.46f*Ease(T,.67f,.94f)+0.1f*Ease(T,2.04f,2.44f));
            const Vec Pivot{Sign*.1803f,1.383f,-.005f},Joint{Pivot.X,1.093f,Pivot.Z},Hand{Pivot.X,.838f,Pivot.Z};
            const auto Start=Get(B,J).Point(Pivot);
            const auto Axis=(Get(B,J+2).Point(Hand)+Start*(-1.f)).Unit();
            const float C=std::cos(Swing),L=std::sin(Swing);
            const auto Turn=[&](Vec V){return V*C+Cross(Axis,V)*L+Axis*(Axis.Dot(V)*(1.f-C));};
            const auto Twist=[&](int I,Vec P,Vec At)
            {
                const auto A=Axes::Read(Get(B,I));
                return Axes{Turn(A.X),Turn(A.Y),Turn(A.Z)}.Put(B,I,P,At);
            };
            Twist(J+1,Joint,Twist(J,Pivot,Start).Point(Joint));
        }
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
            const bool Outer=(S>0.f)!=Passenger;
            const Vec Wrist=Outer ? Vec{.20f*S,1.16f+.13f*Tuck,.25f}:Vec{.20f*S,1.088f,.22f};
            const Vec Fingers=Outer ? Vec{-.40f*S,.12f+.40f*Tuck,.80f}:Vec{-.42f*S,-.26f,.72f};
            Reach(Folded,S,Wrist,Fingers,{.25f,S,0},1.f,.18f);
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
                // Let the free arm lead into the cabin as the torso turns
                // past the door. The thumb and fingertip joints follow it.
                const bool Left=(I<=8 || I==21 || I==23);
                const float Yaw=Left!=Passenger ? Turn+.13f*Ease(T,2.14f,2.49f) :
                    .05f*Step+.55f*Ease(T,1.33f,2.34f);
                const auto Spin=Orient(Yaw,-.12f*Duck);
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
        Brace(B,T);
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
