// StationLeverClear DATA UTUG PANELS [steer_rad=0 [steps=40 [wardrobe slot]]] [--all-gaps] [--before]
// StationLeverClear DATA UTUG PANELS --transfer|--rapid|--one-hand [steps=144 [wardrobe slot]] [--before]
// --transfer sweeps both arms from -.74 to +.74 rad, including both ends.
// --one-hand repeats the sweep with the right hand on the fully raised brake.
// Only left_* and arms are tested. Unchecked right-side counts are -1.
// left_arc_rad is the angle commanded by the steering feed after warm-up.
// --rapid matches SteeringGrip --rapid with steps/72 subdivisions and one
// sample per 120 Hz physics tick, including pauses at the steering limits.
// --before uses the previous driving pose in the sweep, the pre-lift pose for the lever.
// By default only the endpoint has gap measurements. Earlier gaps are nan.
// Legs are sampled once per actor. Later rows have -1 in the three leg columns.
// PANELS contains torp_0..14.p35 from Coachwork. Distances in mm, coordinates
// in driver-local UE cm. Counts are intersecting triangle pairs, not vertices.
#define POSADKA_CONTACT_LIBRARY
#include "PassengerClearance.cpp"
#include "PosadkaSteeringGrip.h"
#include "PosadkaLever.h"
#include "PosadkaTransfer.h"
#include "PosadkaWardrobe.h"

namespace
{
Vec Foot(Vec P,Vec A,Vec B)
{
    const Vec U=B-A;
    return A+U*std::clamp((P-A).Dot(U)/std::max(1.e-20f,U.Size2()),0.f,1.f);
}

float ToFace(Vec P,const Triangle& T)
{
    const Vec U=T.B-T.A,V=T.C-T.A,N=Cross(U,V);
    const float D=N.Size2(),X=Cross(P-T.A,V).Dot(N),Y=Cross(U,P-T.A).Dot(N);
    if (D>1.e-18f && X>=0 && Y>=0 && X+Y<=D)
    {
        const float H=(P-T.A).Dot(N);
        return H*H/D;
    }
    return std::min({(P-Foot(P,T.A,T.B)).Size2(),(P-Foot(P,T.B,T.C)).Size2(),
                     (P-Foot(P,T.C,T.A)).Size2()});
}

// Квадрат расстояния. Кроме вершин и граней, учитываем внутренние точки рёбер.
float Distance2(const Triangle& A,const Triangle& B)
{
    if (A.PiercedBy(B) || B.PiercedBy(A)) return 0.f;
    const Vec X[]={A.A,A.B,A.C,A.A},Y[]={B.A,B.B,B.C,B.A};
    float Best=1.e9f;
    for (int I=0;I<3;++I)
    {
        Best=std::min({Best,ToFace(X[I],B),ToFace(Y[I],A)});
        for (int J=0;J<3;++J)
        {
            const Vec U=X[I+1]-X[I],V=Y[J+1]-Y[J],N=Cross(U,V),W=Y[J]-X[I];
            const float D=N.Size2(),S=Cross(W,V).Dot(N),T=Cross(W,U).Dot(N);
            if (D>1.e-18f && S>0 && T>0 && S<D && T<D)
                Best=std::min(Best,(U*(S/D)-V*(T/D)-W).Size2());
        }
    }
    return Best;
}

float Bound(const Box& A,const Box& B)
{
    const Vec U=A.Lo-B.Hi,V=B.Lo-A.Hi;
    return Vec{std::max({0.f,U.X,V.X}),std::max({0.f,U.Y,V.Y}),std::max({0.f,U.Z,V.Z})}.Size2();
}

void Nearest(const Surface& Device,const Triangle& T,const Box& Bounds,float& Best,int I=0)
{
    const auto& N=Device.Tree[I];
    if (Bound(N.Bounds,Bounds)>=Best) return;
    if (N.Left>=0)
    {
        int L=N.Left,R=N.Right;
        if (Bound(Device.Tree[L].Bounds,Bounds)>Bound(Device.Tree[R].Bounds,Bounds)) std::swap(L,R);
        Nearest(Device,T,Bounds,Best,L);
        Nearest(Device,T,Bounds,Best,R);
        return;
    }
    for (int J=N.Begin;J<N.End;++J)
    {
        Box B;
        B.Include(Device.Faces[J]);
        if (Bound(B,Bounds)<Best) Best=std::min(Best,Distance2(T,Device.Faces[J]));
    }
}

enum Part { Handle, Tube, Wheel, Gear, Seats, Panels, Body, Count };
constexpr const char* Labels[]={"handle","tube","wheel","gear","seats","panels","body"};
constexpr const char* Digits[]={"thumb","index","middle","ring","little","palm"};
constexpr Vec Driver{float(Seat.X),float(Seat.Y),float(Seat.Z)};

// These are separate islands of the black trim in torp_0. Check that the
// expected lever geometry is actually present before accepting a report.
Part Classify(int Panel,int Section,uint32_t Vertex,bool Transfer)
{
    if (Panel!=0 || Section!=1) return Panels;
    if (Vertex>=92680 && Vertex<92955) return Tube;
    if (Vertex>=92955 && Vertex<93099) return Handle;
    if ((Vertex>=87040 && Vertex<92680) || (Vertex>=169225 && Vertex<174723)) return Gear;
    // Vertical straps beside the B-pillars are interleaved with the seat
    // meshes. Keep the legacy lever CSV grouping unchanged.
    if (Transfer && ((Vertex>=115514 && Vertex<116674) || (Vertex>=139086 && Vertex<140246))) return Panels;
    if (Vertex>=93099 && Vertex<165000) return Seats;
    return Panels;
}

struct Cockpit
{
    Surface Static[Body];
    std::vector<Triangle> ColumnMesh;
    // Rebuild only the steering wheel. Rotate the same source vertices each
    // time, around Cabin(0).Pivot, then move them to the Torp driver's seat.
    void Turn(float Angle)
    {
        constexpr auto Pivot=PosadkaLineup::Layout(PosadkaLineup::Torp).Pivot;
        const Vec Axis{-std::cos(.42f),0,-std::sin(.42f)};
        const float C=std::cos(Angle),S=std::sin(Angle);
        const auto Rotate=[&](Vec D)
        {
            return Vec{float(Pivot.X),float(Pivot.Y),float(Pivot.Z)}-Driver+
                   D*C+Cross(Axis,D)*S+Axis*((1.f-C)*Axis.Dot(D));
        };
        auto& Rim=Static[Wheel];
        Rim.Tree.clear();
        Rim.Faces.clear();
        for (const auto& F:ColumnMesh) Rim.Faces.push_back({Rotate(F.A),Rotate(F.B),Rotate(F.C)});
        Rim.Split(0,int(Rim.Faces.size()));
    }
    Cockpit(const fs::path& Folder,const fs::path& Data,float Angle,bool Transfer)
    {
        for (int K=0;K<=15;++K)
        {
            const bool Column=K==15;
            const auto Bytes=Read(Column ? Data/"meshes/saray_steering.p35":Folder/("torp_"+std::to_string(K)+".p35"));
            std::vector<PosadkaBake::FSection> Mesh;
            if (auto Why=PosadkaBake::Parse(Bytes,Mesh)) throw std::runtime_error(Why);
            if (Column) Check(Mesh.size()==1 && Mesh[0].NumIndices==9360,"steering topology");
            for (int J=0;J<int(Mesh.size());++J)
            {
                const auto& Section=Mesh[J];
                const auto Point=[&](uint32_t I)
                {
                    const auto V=Section.Vertex(Section.IndexAt(I));
                    const Vec P{V.Position[0],V.Position[1],V.Position[2]};
                    if (!Column) return P-Driver;
                    constexpr auto Origin=PosadkaFleet::Cabin(0).Pivot;
                    return P-Vec{float(Origin.X),float(Origin.Y),float(Origin.Z)};
                };
                for (uint32_t I=0;I<Section.NumIndices;I+=3)
                {
                    auto& Faces=Column ? ColumnMesh:Static[Classify(K,J,Section.IndexAt(I),Transfer)].Faces;
                    Faces.push_back({Point(I),Point(I+1),Point(I+2)});
                }
            }
        }
        Check(!ColumnMesh.empty(),"missing wheel");
        Turn(Angle);
        for (auto& S:Static)
        {
            if (&S==&Static[Wheel]) continue;
            Check(!S.Faces.empty(),"missing cabin part");
            S.Split(0,int(S.Faces.size()));
        }
        const auto& B=Static[Handle].Tree.front().Bounds;
        Check(Static[Handle].Faces.size()==48 && Static[Tube].Faces.size()==210 &&
              (B.Lo-Vec{-16.552f,33.402f,19.220f}).Size2()<.001f &&
              (B.Hi-Vec{-10.383f,36.898f,25.205f}).Size2()<.001f,"unexpected Torp lever");
    }
};

struct Contact
{
    int Pairs=0,Face=-1;
    Vec Position{};
    void Test(const Surface& S,const Triangle& F,const Box& Bounds,int Id,int Node=0)
    {
        const auto& N=S.Tree[Node];
        if (!Bounds.Meets(N.Bounds)) return;
        if (N.Left>=0)
        {
            Test(S,F,Bounds,Id,N.Left);
            Test(S,F,Bounds,Id,N.Right);
            return;
        }
        for (int I=N.Begin;I<N.End;++I)
        {
            const auto& T=S.Faces[I];
            if (!F.PiercedBy(T) && !T.PiercedBy(F)) continue;
            if (Pairs++==0)
            {
                Face=Id;
                Position=(F.A+F.B+F.C)*(1.f/3.f);
            }
        }
    }
};

// Right hand after skinning. Four fingers share the same proximal and distal
// bones. Separate them on the bind mesh, as in PhoneContact and SteeringGrip.
int Finger(const PosadkaRig::Vertex& V)
{
    const int J=Joint(V);
    if (J==24) return 0;
    if (J!=11 && J!=12 && J!=22) return -1;
    if (V.P.Y>.736f) return 5;
    const float Z=100.f*V.P.Z,D=73.f-100.f*V.P.Y;
    return Z>2.45f+.12f*D ? 1:Z>.25f-.16f*D ? 2:Z>-2.425f-.27f*D ? 3:4;
}
struct ArmFace {int ID,Digit;bool Distal,Sleeve;};
struct Actor
{
    PosadkaRig::Model Rig;
    std::vector<ArmFace> Arm;
    std::vector<int> Rest;
    std::vector<Vec> Positions;
    bool Utug;
    Actor(bool Other,const fs::path& Root,const fs::path& Wardrobe,int Slot):Utug(Other)
    {
        const std::string Name=Utug ? "utug":"hero";
        const auto Bytes=Read(Root/"runtime"/(Name+".rig"));
        Check(Rig.Load(Bytes.data(),Bytes.size()) && PosadkaUtug::IsWitness(Rig)==Utug,"driver rig");
        auto& Skin=Rig.Parts[PosadkaRig::Body];
        if (Slot)
        {
            const auto Suit=Read(Wardrobe/"runtime/wardrobe"/(Name+"_"+std::to_string(Slot)+".wear"));
            Check(PosadkaWardrobe::Read(Skin,Utug,Slot,Suit.data(),Suit.size()),"driver wardrobe");
        }
        Positions.resize(Skin.Rest.size());
        for (int I=0;I<int(Skin.Index.size());I+=3)
        {
            int D[3]{};
            bool Right=false,Distal=false,Sleeve=false;
            for (int K=0;K<3;++K)
            {
                const auto& V=Skin.Rest[Skin.Index[I+K]];
                const int J=Joint(V);
                D[K]=Finger(V);
                if (J==9 || J==10 || D[K]>=0)
                {
                    Right=true;
                    Sleeve|=J==9 || J==10;
                    Distal|=J!=9 || V.P.Y<=1.14f;
                }
            }
            if (Right)
            {
                const int Digit=D[0]==D[1] || D[0]==D[2] ? D[0]:D[1]==D[2] ? D[1]:-1;
                Arm.push_back({I/3,Digit,Distal,Sleeve});
            }
            else Rest.push_back(I/3);
        }
        Check(!Arm.empty() && !Rest.empty(),"driver arm topology");
    }
    Triangle Face(int I) const
    {
        const auto& Id=Rig.Parts[PosadkaRig::Body].Index;
        return {Positions[Id[3*I]],Positions[Id[3*I+1]],Positions[Id[3*I+2]]};
    }
    void CheckLegs(const Cockpit& Car) const
    {
        const auto& Mesh=Rig.Parts[PosadkaRig::Body];
        Surface Left;
        std::vector<int> Right;
        Contact Legs,Column,Stick;
        for (int I:Rest)
        {
            bool L=false,R=false,Free=true;
            for (int K=0;K<3;++K)
            {
                const auto& V=Mesh.Rest[Mesh.Index[3*I+K]];
                const int J=Joint(V);
                L|=J==13 || J==14;
                R|=J==17 || J==18;
                // Pelvic seam starts above 80 cm in both bind meshes.
                Free&=V.P.Y<=.80f;
            }
            if (R)
            {
                const auto F=Face(I);
                Box B;
                B.Include(F);
                Column.Test(Car.Static[Wheel],F,B,I);
                Stick.Test(Car.Static[Gear],F,B,I);
                if (Free && !L) Right.push_back(I);
            }
            if (Free && L && !R) Left.Faces.push_back(Face(I));
        }
        Check(!Left.Faces.empty() && !Right.empty(),"missing driver leg");
        Left.Split(0,int(Left.Faces.size()));
        for (int I:Right)
        {
            const auto F=Face(I);
            Box B;
            B.Include(F);
            Legs.Test(Left,F,B,I);
        }
        std::printf(",%d,%d,%d",Legs.Pairs,Column.Pairs,Stick.Pairs);
    }
    void Pose(float* Matrices,float Actual,bool Before,bool Transfer,float Reach=0,float Angle=0,
              const PosadkaTransfer::Frame* Target=nullptr)
    {
        const auto& Mesh=Rig.Parts[PosadkaRig::Body];
        const auto SkinWith=[&](const auto& Apply)
        {
            PosadkaRig::Skin(Mesh,Matrices,0,[&](size_t K,Vec P,Vec N,Vec T)
            {
                Apply(Mesh.Rest[K],P,&N,&T);
                Check(P.Valid(300.f) && N.Valid(2.f) && T.Valid(2.f),"invalid skinned driver");
                Positions[K]=P;
            });
        };
        if (Before)
        {
            const PosadkaSteeringGrip::Grip Rim(Matrices,3.2f*Actual);
            const PosadkaLever::Reach Hand(Matrices,Utug,Reach,Transfer,Angle);
            SkinWith([&](const auto& V,Vec& P,Vec* N,Vec* T){Hand.Apply(Rim,V,P,N,T);});
        }
        else
        {
            const auto Change=Target ? PosadkaTransfer::Pose(Matrices,Utug,3.2f*Actual,Reach,Angle,*Target)
                                     : PosadkaTransfer::Pose(Matrices,Utug,3.2f*Actual,Reach,Angle);
            SkinWith([&](const auto& V,Vec& P,Vec* N,Vec* T){Change.Apply(V,P,N,T);});
        }
    }
    void Sample(const PosadkaGait::Library& Gait,const Cockpit& Car,float Actual,int Step,float Weight,int Slot,bool MeasureGaps,bool Before,
                const PosadkaTransfer::Frame* Hands=nullptr)
    {
        float Matrices[27*12]{};
        Gait.Sample(0,0,0,0,0,0,std::clamp(Actual/.62f,-1.f,1.f),Matrices);
        const PosadkaBrakePose::Movement Move(Weight,!Before);
        Pose(Matrices,Actual,Before,false,Move.Hand,Move.Angle,Hands);
        Surface Raised[2];
        if (Move.Angle>0)
        {
            const PosadkaBrakePose::Rotation Lift(Move.Angle);
            for (int I:{Handle,Tube})
            {
                auto& Shape=Raised[I];
                for (const auto& F:Car.Static[I].Faces)
                    Shape.Faces.push_back({Lift.Point(F.A),Lift.Point(F.B),Lift.Point(F.C)});
                Shape.Split(0,int(Shape.Faces.size()));
            }
        }
        const auto Target=[&](int I)->const Surface&
        {
            return Move.Angle>0 && (I==Handle || I==Tube) ? Raised[I]:Car.Static[I];
        };
        // Стыковка нижнего края трубки с тоннелем штатная. Отдельно
        // проверяем выступающие части при всём ходе рычага.
        Contact CabinHit,Socket;
        for (int I:{Handle,Tube})
            for (const auto& F:Target(I).Faces)
            {
                Box B;
                B.Include(F);
                const auto AtPin=[](Vec P){return (P-PosadkaBrakePose::Local).Size2()<=4.f*4.f;};
                const bool AtMount=I==Tube && AtPin(F.A) && AtPin(F.B) && AtPin(F.C);
                for (int Obstacle:{Wheel,Gear,Seats,Panels})
                {
                    auto& Hits=AtMount && Obstacle==Panels ? Socket:CabinHit;
                    Hits.Test(Car.Static[Obstacle],F,B,I);
                }
            }
        // Refit the torso after sampling the pose. Only triangles inside
        // the moving forearm/hand bounds can contribute to its pair count.
        Box Reach;
        for (const auto& A:Arm) if (A.Distal) Reach.Include(Face(A.ID));
        Surface Torso;
        for (int I:Rest)
        {
            const auto F=Face(I);
            Box B;
            B.Include(F);
            if (Reach.Meets(B)) Torso.Faces.push_back(F);
        }
        if (!Torso.Faces.empty()) Torso.Split(0,int(Torso.Faces.size()));
        Contact Hits[Count]{};
        float Gap[2][6];
        for (auto& Row:Gap) std::fill_n(Row,6,1.e9f);
        for (const auto& A:Arm)
        {
            const auto F=Face(A.ID);
            Box B;
            B.Include(F);
            for (int I=0;I<Body;++I) Hits[I].Test(Target(I),F,B,A.ID);
            // Exclude the armpit where the shirt is sewn to the sleeve.
            if (A.Distal && !Torso.Faces.empty()) Hits[Body].Test(Torso,F,B,A.ID);
            if (MeasureGaps && A.Digit>=0)
                for (int I:{Handle,Tube}) Nearest(Target(I),F,B,Gap[I][A.Digit]);
        }
        const Vec Wrist=PosadkaPassenger::Get(Matrices,11).Point({-.1803f,.838f,-.005f}).UE(100);
        std::printf("%s,%d,%.6f,%d,%.6f,%.3f,%.3f,%.3f",Utug?"utug":"hero",Slot,Actual,Step,Weight,
                    Wrist.X,Wrist.Y,Wrist.Z);
        for (const auto& H:Hits) std::printf(",%d",H.Pairs);
        for (const auto& Row:Gap)
        {
            if (!MeasureGaps)
            {
                std::printf(",nan,nan,nan,nan,nan,nan,nan");
                continue;
            }
            std::printf(",%.5f",10.f*std::sqrt(*std::min_element(Row,Row+5)));
            for (float D:Row)
            {
                Check(D<1.e9f,"missing finger geometry");
                std::printf(",%.5f",10.f*std::sqrt(D));
            }
        }
        for (const auto& H:Hits)
            std::printf(",%d,%.4f,%.4f,%.4f",H.Face,H.Position.X,H.Position.Y,H.Position.Z);
        if (Hands)
        {
            Check(!CabinHit.Pairs,"lever vs interior during turn");
            for (const auto& H:Hits) Check(!H.Pairs,"right arm contact during turn");
        }
        if (Step==0) CheckLegs(Car);
        else std::printf(",-1,-1,-1");
        const auto Tip=PosadkaBrakePose::Rotation(Move.Angle).Point(Vec{-45.5f,-1,48.5f}-Driver)+Driver;
        std::printf(",%.6f,%.6f,%.6f,%d,%d\n",Move.Hand,Move.Angle,Tip.Z,CabinHit.Pairs,Socket.Pairs);
    }
};

// The body totals include the moving sleeves below the sewn shoulder.
// Knee contacts cover both upper and lower legs. Sleeve columns are subsets.
struct TransferSweep
{
    enum Zone { Knees=Count,SleeveWheel,SleeveBody,SleeveKnees,Zones };
    Actor& Model;
    PosadkaTransfer::Feed Feed;
    std::vector<ArmFace> Left;
    std::vector<int> Trunk,Legs;

    explicit TransferSweep(Actor& DriverModel):Model(DriverModel)
    {
        const auto& Mesh=Model.Rig.Parts[PosadkaRig::Body];
        for (int I:Model.Rest)
        {
            bool Arm=false,Distal=false,Sleeve=false,Leg=false;
            for (int K=0;K<3;++K)
            {
                const auto& V=Mesh.Rest[Mesh.Index[3*I+K]];
                const int J=Joint(V);
                Leg|=J==13 || J==14 || J==17 || J==18;
                if ((J>=5 && J<=8) || J==21 || J==23)
                {
                    Arm=true;
                    Distal|=J!=5 || V.P.Y<=1.14f;
                    Sleeve|=J==5 || J==6;
                }
            }
            if (Arm) Left.push_back({I,-1,Distal,Sleeve});
            else (Leg ? Legs:Trunk).push_back(I);
        }
        Check(!Left.empty() && !Trunk.empty() && !Legs.empty(),"driver transfer topology");
    }
    static void Header(bool ShowArc)
    {
        std::printf("actor,slot,steer_rad,step,left_wrist_x,left_wrist_y,left_wrist_z,"
                    "right_wrist_x,right_wrist_y,right_wrist_z");
        std::vector<std::string> Names;
        for (std::string Side:{"left_","right_"})
        {
            for (auto Name:Labels) Names.push_back(Side+Name);
            for (auto Name:{"knees","sleeve_wheel","sleeve_body","sleeve_knees"}) Names.push_back(Side+Name);
        }
        Names.push_back("arms");
        for (const auto& Name:Names) std::printf(",%s",Name.c_str());
        for (const auto& Name:Names)
            for (auto Field:{"face","x","y","z"}) std::printf(",%s_%s",Name.c_str(),Field);
        std::puts(ShowArc ? ",left_arc_rad":"");
    }
    void Sample(const PosadkaGait::Library& Gait,Cockpit& Car,int Step,int Steps,int Slot,bool Before,bool Rapid,
                const PosadkaBrakePose::Movement& Brake,bool Return=false,float Stop=0.f)
    {
        float Actual=.74f*(float(2*Step-Steps)/Steps);
        if (Rapid)
        {
            const float Key=float(Step-Steps/2)/(Steps/72);
            Actual=.74f*std::clamp(1.3f*std::sin(.174532925f*Key),-1.f,1.f);
        }
        const bool Driven=!Before && (Rapid || Brake.Hand>0 || Return);
        if (Return)
        {
            Actual=Stop/3.2f;
            Feed.Step(Stop,Model.Utug,Brake.Hand);
        }
        else if (Driven)
        {
            // Single-hand travel follows column deltas. Approach the left
            // lock over 32 physics ticks so both reach limits are sampled.
            if (!Step && Brake.Hand>0)
                for (int I=1;I<=32;++I) Feed.Step(3.2f*Actual*(I/32.f),Model.Utug,Brake.Hand);
            Feed.Step(3.2f*Actual,Model.Utug,Brake.Hand);
        }
        Car.Turn(3.2f*Actual);
        float Matrices[27*12]{};
        Gait.Sample(0,0,0,0,0,0,std::clamp(Actual/.62f,-1.f,1.f),Matrices);
        Model.Pose(Matrices,Actual,Before,true,Brake.Hand,Brake.Angle,Driven ? &Feed.Current:nullptr);
        const std::vector<ArmFace>* Arms[]={&Left,&Model.Arm};
        Box Reach,Distal,Right;
        for (int Side:{0,1})
            for (const auto& A:*Arms[Side])
            {
                const auto F=Model.Face(A.ID);
                Reach.Include(F);
                if (A.Distal) Distal.Include(F);
                if (Side==1) Right.Include(F);
            }
        // Refit only triangles that can meet an arm in this exact pose.
        Surface Torso,Knee,Opposite;
        const auto Add=[&](Surface& To,int I,const Box& Area)
        {
            const auto F=Model.Face(I);
            Box B;
            B.Include(F);
            if (Area.Meets(B)) To.Faces.push_back(F);
        };
        for (int I:Trunk) Add(Torso,I,Distal);
        for (int I:Legs) Add(Knee,I,Reach);
        for (const auto& A:Left) Add(Opposite,A.ID,Right);
        for (auto* S:{&Torso,&Knee,&Opposite})
            if (!S->Faces.empty()) S->Split(0,int(S->Faces.size()));

        Contact Hits[2][Zones]{},Between;
        if (Brake.Hand>0 && !Return) for (auto& H:Hits[1]) H.Pairs=-1;
        for (int Side:{0,1})
            for (const auto& A:*Arms[Side])
            {
                const auto F=Model.Face(A.ID);
                Box B;
                B.Include(F);
                if (Side==1)
                {
                    if (!Opposite.Faces.empty()) Between.Test(Opposite,F,B,A.ID);
                    if (Brake.Hand>0 && !Return) continue;
                }
                auto* H=Hits[Side];
                for (int I=0;I<Body;++I) H[I].Test(Car.Static[I],F,B,A.ID);
                if (A.Sleeve) H[SleeveWheel].Test(Car.Static[Wheel],F,B,A.ID);
                if (A.Distal && !Torso.Faces.empty())
                {
                    H[Body].Test(Torso,F,B,A.ID);
                    if (A.Sleeve) H[SleeveBody].Test(Torso,F,B,A.ID);
                }
                if (!Knee.Faces.empty())
                {
                    H[Knees].Test(Knee,F,B,A.ID);
                    if (A.Sleeve) H[SleeveKnees].Test(Knee,F,B,A.ID);
                }
            }
        std::printf("%s,%d,%.6f,%d",Model.Utug?"utug":"hero",Slot,Actual,Step);
        for (int J:{7,11})
        {
            const auto W=PosadkaPassenger::Get(Matrices,J).Point({J==7 ? .1803f:-.1803f,.838f,-.005f}).UE(100);
            std::printf(",%.3f,%.3f,%.3f",W.X,W.Y,W.Z);
        }
        for (const auto& Row:Hits)
            for (const auto& H:Row) std::printf(",%d",H.Pairs);
        std::printf(",%d",Between.Pairs);
        const auto Location=[](const Contact& H)
        {
            std::printf(",%d,%.4f,%.4f,%.4f",H.Face,H.Position.X,H.Position.Y,H.Position.Z);
        };
        for (const auto& Row:Hits) for (const auto& H:Row) Location(H);
        Location(Between);
        if (Driven && (Return || Brake.Hand>0)) std::printf(",%.6f",Feed.Current.Hands[0].Arc);
        std::puts("");
    }
};
}

int main(int argc,char** argv)
try
{
    (void)&Handset;
    const bool Before=argc>1 && std::string(argv[argc-1])=="--before";
    if (Before) --argc;
    const bool AllGaps=argc>1 && std::string(argv[argc-1])=="--all-gaps";
    if (AllGaps) --argc;
    const bool Pull=argc>=5 && std::string(argv[4])=="--turn-pull";
    const bool Rapid=argc>=5 && std::string(argv[4])=="--rapid";
    const bool OneHand=argc>=5 && std::string(argv[4])=="--one-hand";
    const bool Return=argc>=5 && std::string(argv[4])=="--return";
    const bool Transfer=Return || OneHand || Rapid || (argc>=5 && std::string(argv[4])=="--transfer");
    Check(((argc>=4 && argc<=6) || argc==8) && !(Transfer && AllGaps) && !((Pull || OneHand || Return) && Before),
          "StationLeverClear DATA UTUG PANELS [steer_rad|--transfer|--rapid|--one-hand|--return|--turn-pull [steps [wardrobe slot]]] [--all-gaps] [--before]");
    const float Actual=argc>=5 && !Transfer && !Pull ? std::stof(argv[4]):0.f;
    const int Steps=argc>=6 ? std::stoi(argv[5]):Return ? 40:Transfer ? 144:Pull ? 168:40;
    const int Slot=argc==8 ? std::stoi(argv[7]):0;
    const fs::path Wardrobe=argc==8 ? argv[6]:"";
    Check(std::abs(Actual)<=.74f && Steps>0 && Steps<=10000,"invalid sweep");
    Check(!Return || Steps==40,"--return expects 40 physics steps");
    Check(!Pull || Steps==168,"--turn-pull expects 168 physics steps");
    Check(!Rapid || Steps%72==0,"--rapid steps must be a multiple of 72");
    Check(argc!=8 || (Slot>0 && Slot<PosadkaWardrobe::Count),"invalid wardrobe slot");
    Cockpit Car(argv[3],argv[1],3.2f*Actual,Transfer);
    PosadkaGait::Library Gait;
    const auto Bytes=Read(fs::path(argv[1])/"runtime/hero.gait");
    Check(Gait.Load(Bytes.data(),Bytes.size()),"hero.gait");
    if (Transfer)
    {
        const PosadkaBrakePose::Movement Brake(OneHand ? 1.f:0.f,true);
        if (OneHand)
        {
            // Both drivers see the same raised lever for the whole sweep.
            const PosadkaBrakePose::Rotation Lift(Brake.Angle);
            for (int I:{Handle,Tube})
            {
                auto& Shape=Car.Static[I];
                for (auto& F:Shape.Faces) F={Lift.Point(F.A),Lift.Point(F.B),Lift.Point(F.C)};
                Shape.Tree.clear();
                Shape.Split(0,int(Shape.Faces.size()));
            }
        }
        TransferSweep::Header(OneHand || Return);
        for (bool Utug:{false,true})
        {
            Actor DriverModel(Utug,argv[Utug?2:1],Wardrobe,Slot);
            TransferSweep Sweep(DriverModel);
            if (!Return)
            {
                for (int I=0;I<=Steps;++I) Sweep.Sample(Gait,Car,I,Steps,Slot,Before,Rapid,Brake);
                continue;
            }
            // Рычаг опущен, правая кисть возвращается к ободу. Отдельно
            // проверяем наибольшее сближение у верхней точки при вывороте.
            for (float Side:{-1.f,1.f}) for (int Path=0;Path<4;++Path)
            {
                const float Stops[]={0.f,.70f,Utug ? .802f:.777f,1.14f};
                const float Peak=Side*(Path==0 ? 1.5707963f:Path==1 ? 1.984f:2.368f);
                const float Stop=Side*Stops[Path];
                Sweep.Feed={};
                for (int I=1;I<=40;++I) Sweep.Feed.Step(Peak*(I/40.f),Utug,1.f);
                for (int I=1;I<=40;++I) Sweep.Feed.Step(Peak+(Stop-Peak)*(I/40.f),Utug,1.f);
                for (int I=0;I<40;++I) Sweep.Feed.Step(Stop,Utug,1.f);
                for (int I=0;I<=Steps;++I)
                {
                    const float Weight=std::max(0.f,(8-I)/(120.f*(Utug ? .59f:.53f)));
                    Sweep.Sample(Gait,Car,I,Steps,Slot,false,false,PosadkaBrakePose::Movement(Weight,true),true,Stop);
                }
            }
        }
        return 0;
    }
    std::printf("actor,slot,steer_rad,step,weight,wrist_x,wrist_y,wrist_z");
    for (auto Name:Labels) std::printf(",%s",Name);
    for (int I:{Handle,Tube})
    {
        std::printf(",%s_min_mm",Labels[I]);
        for (auto Name:Digits) std::printf(",%s_%s_mm",Labels[I],Name);
    }
    for (auto Name:Labels) std::printf(",%s_face,%s_x,%s_y,%s_z",Name,Name,Name,Name);
    std::puts(",legs,leg_wheel,leg_gear,reach,angle_rad,tip_z_cm,lever_panels,mount");
    for (bool Utug:{false,true})
    {
        Actor DriverModel(Utug,argv[Utug?2:1],Wardrobe,Slot);
        if (!Pull)
        {
            for (int I=0;I<=Steps;++I) DriverModel.Sample(Gait,Car,Actual,I,float(I)/Steps,Slot,AllGaps || I==Steps,Before);
            continue;
        }
        // Та же дуга, пауза и обратный ход, что в FaceStage/RimDrive.inl.
        for (float Side:{-1.f,1.f})
        {
            PosadkaTransfer::Feed Feed;
            const double Out=Utug ? .43:.40,Back=Utug ? .59:.53;
            for (int I=0;I<=Steps;++I)
            {
                const double Time=I/120.;
                const float Turn=Side*.56f*std::sin(float(Time)*4.5f);
                const float Weight=float(std::clamp(std::min(Time/Out,1.-(Time-Out-.25)/Back),0.,1.));
                Car.Turn(3.2f*Turn);
                const PosadkaBrakePose::Movement Move(Weight,true);
                Feed.Step(3.2f*Turn,Utug,Move.Hand);
                DriverModel.Sample(Gait,Car,Turn,I,Weight,Slot,AllGaps || Weight==1.f,false,&Feed.Current);
            }
        }
    }
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"StationLeverClear: %s\n",E.what());
    return 1;
}
