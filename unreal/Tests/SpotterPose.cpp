// c++ -std=c++20 -UNDEBUG -O2 Tests/SpotterPose.cpp -o SpotterPose
// ./SpotterPose DATA UTUG [WEAR] > spotter.csv
#include "../Source/Posadka35/PosadkaSpotterPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
using PosadkaSpotter::Cue;
using PosadkaSpotter::Sign;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;

std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}

struct Actor
{
    Model Rig;
    std::vector<Vertex> Hands;
    void Load(const fs::path& Path,const fs::path& Wear,bool Utug)
    {
        const auto Data=Read(Path/"runtime"/(Utug ? "utug.rig":"hero.rig"));
        assert(Rig.Load(Data.data(),Data.size()) && PosadkaUtug::IsWitness(Rig)==Utug);
        assert(Utug || (PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig)));
        assert(PosadkaOral::Fit(Rig,Utug));
        auto& Part=Rig.Parts[Body];
        if (!Wear.empty())
        {
            const int Slot=PosadkaFirst::Costume(Utug);
            const auto Cloth=Read(Wear/"runtime/wardrobe"/(std::string(Utug ? "utug_":"hero_")+std::to_string(Slot)+".wear"));
            assert(PosadkaWardrobe::Read(Part,Utug,Slot,Cloth.data(),Cloth.size()));
        }
        for (const auto& V:Part.Rest)
        {
            const auto J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if (J==7 || J==8 || J==11 || J==12 || J>=21) Hands.push_back(V);
        }
        assert(Hands.size()>300);
    }
};
float Length(Vec D) {return std::sqrt(D.Size2());}
float Angle(Vec A,Vec B) {return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*57.29578f;}

Sign Command(int Tick)
{
    if (Tick<270) return Sign(Tick/45);
    if (Tick<330) return Tick%6<3 ? Sign::Right:Sign::Left;
    // Every ordered pair including direct transitions to and from the stop sign.
    const int Pair=(Tick-330)/18;
    return Sign((Tick-330)%18<9 ? Pair/6:Pair%6);
}
struct Sample
{
    Bones B{};
    float Blink=0.;
    PosadkaFace::Cue Mood{};
};
struct Totals
{
    float JointError=0,ArmSpeed=0,SkinSpeed=0,Gap=200,MaxBend=0,MaxElbow=0,MaxSwing=0;
    float BendTime=0,PeakTime=0,SpeedTime=0;
};
void Run(const Actor& Star,const PosadkaGait::Library& Gait,const Skeleton& Joints,bool Utug)
{
    constexpr int Ticks=330+36*18;
    std::vector<Sample> Baseline(Ticks+1);
    for (int Hz:{30,60,120})
    {
        Cue State;
        Totals Stats;
        std::vector<Vec> Last(Star.Hands.size());
        Vec LastWrist[2]{},LastAxis[2]{};
        const int Step=Hz/30;
        for (int Frame=0;Frame<=Ticks*Step;++Frame)
        {
            if (Frame) State.Advance(Command((Frame-1)/Step),1./Hz);
            const auto T=float(State.T);
            float Sum=0,Look=0;
            for (int I=0;I<6;++I)
            {
                const auto W=State.Weight(Sign(I)),V=State.Eyes(Sign(I));
                assert(W>=0 && V>=0 && W<=1 && V<=1);
                Sum+=W;
                Look+=V;
            }
            assert(std::abs(Sum-1)<1.e-6f && std::abs(Look-1)<1.e-6f);
            Sample Now;
            auto& B=Now.B;
            Now.Blink=PosadkaSpotter::Pose(State,Utug,Gait,Star.Rig,B.data());
            Now.Mood=PosadkaSpotter::Face(State,Utug);
            const auto Lid=Now.Mood.Lids(Now.Blink);
            assert(Lid>=0 && Lid<=1 && Now.Mood.Jaw>=0 && Now.Mood.Jaw<1 && std::abs(Now.Mood.Brow)<=1);
            if (Frame%Step==0)
            {
                auto& Expected=Baseline[Frame/Step];
                if (Hz==30) Expected=Now;
                else
                {
                    for (size_t I=0;I<B.size();++I) assert(std::abs(Expected.B[I]-B[I])<.00001f);
                    assert(Expected.Blink==Now.Blink && std::abs(Expected.Mood.Jaw-Now.Mood.Jaw)<1.e-5f);
                }
            }
            for (int J=1;J<25;++J)
            {
                const auto M=Get(B.data(),J);
                const auto A=Axes::Read(M);
                assert(std::abs(A.X.Size2()-1)<.00002f && std::abs(A.Y.Size2()-1)<.00002f &&
                       std::abs(A.Z.Size2()-1)<.00002f && Cross(A.X,A.Y).Dot(A.Z)>.99998f);
                const auto Rest=Joints[J].Rest;
                const Vec Tip=M.Point(Rest),Root=Get(B.data(),Joints[J].Parent).Point(Rest);
                Stats.JointError=std::max(Stats.JointError,Length(Tip+Root*(-1)));
            }
            Vec Wrists[2],Palms[2];
            for (int K:{0,1})
            {
                const int Arm=K==0 ? 9:5;
                const auto Point=[&](int I){return Get(B.data(),I).Point(Joints[I].Rest);};
                const auto Shoulder=Point(Arm),Elbow=Point(Arm+1),Wrist=Point(Arm+2);
                const auto Hand=Get(B.data(),Arm+2);
                const auto Axis=Hand.Rotate({1,0,0});
                const float Bend=Angle(Wrist+Elbow*(-1),Hand.Rotate({0,-1,0}));
                if (Bend>Stats.MaxBend) {Stats.MaxBend=Bend;Stats.BendTime=T;}
                Stats.MaxElbow=std::max(Stats.MaxElbow,Angle(Elbow+Shoulder*(-1),Wrist+Elbow*(-1)));
                if (Frame)
                {
                    Stats.ArmSpeed=std::max(Stats.ArmSpeed,Hz*Length(Wrist+LastWrist[K]*(-1)));
                    const float Swing=Angle(Axis,LastAxis[K])*Hz;
                    if (Swing>Stats.MaxSwing) {Stats.MaxSwing=Swing;Stats.PeakTime=T;}
                }
                LastWrist[K]=Wrist;
                LastAxis[K]=Axis;
                Wrists[K]=Wrist.UE(100);
                Palms[K]=(Axis*(K==0 ? 1:-1)).UE();
            }
            float Out[2]{},High[2]{},Inner[2]{200,200};
            size_t I=0;
            for (const auto& V:Star.Hands)
            {
                const Vec P=Bone(B.data(),V).Point(V.P).UE(100);
                assert(P.Valid(220));
                if (Frame)
                {
                    const float Speed=.01f*Hz*Length(P+Last[I]*(-1));
                    if (Speed>Stats.SkinSpeed) {Stats.SkinSpeed=Speed;Stats.SpeedTime=T;}
                }
                Last[I++]=P;
                const int K=V.P.X>0;
                const float Lateral=K ? -P.Y:P.Y;
                Inner[K]=std::min(Inner[K],Lateral);
                Out[K]=std::max(Out[K],Lateral);
                High[K]=std::max(High[K],P.Z);
            }
            Stats.Gap=std::min(Stats.Gap,Inner[0]+Inner[1]);
            const auto Head=Get(B.data(),4),Eye=Get(B.data(),25);
            const Vec Gaze=Head.Rotate(Eye.Rotate({0,0,1})).UE();
            assert(Gaze.Valid(1.001f));
            if (Frame<=270*Step && State.Held>=.61)
            {
                switch (State.Signal)
                {
                case Sign::Easy:
                    assert(Palms[0].Z<-.87f && Palms[1].Z<-.87f && Wrists[0].Z<130 && Wrists[1].Z<130);
                    break;
                case Sign::Left:
                case Sign::Right:
                {
                    const int K=State.Signal==Sign::Right;
                    assert(Out[K]>74 && Out[1-K]<41 && Wrists[K].Z-Wrists[1-K].Z>25);
                    break;
                }
                case Sign::Brake:
                    assert(High[0]>164 && High[1]>164 && Palms[0].X>.90f && Palms[1].X>.90f);
                    assert(Now.Mood.Tension>.55f && Gaze.X>.91f);
                    break;
                case Sign::Clear:
                    assert(Wrists[0].Z-Wrists[1].Z>20 && Now.Mood.Smile>.2f);
                    break;
                case Sign::Stuck:
                    assert(Palms[0].Z>.78f && Palms[1].Z>.78f && Gaze.Z<-.4f && Now.Mood.Brow<-.49f);
                    break;
                }
            }
            // One trace at native 30 Hz. Higher rates are compared with it
            // above at every common time, including the 100 ms reversals.
            if (Hz==30)
            {
                static constexpr const char* Signals[]{"Easy","Left","Right","Brake","Clear","Stuck"};
                std::printf("%s,%d,%.5f,%s,%.5f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                    Utug ? "Utug":"Tsarev",Frame,State.T,Signals[int(State.Signal)],State.Held,
                    Wrists[0].X,Wrists[0].Y,Wrists[0].Z,Wrists[1].X,Wrists[1].Y,Wrists[1].Z,
                    Palms[0].X,Palms[0].Z,Palms[1].X,Palms[1].Z,Out[0],Out[1],Gaze.X,Gaze.Y,Gaze.Z,
                    Now.Mood.Smile,Now.Mood.Brow,Now.Mood.Tension);
            }
        }
        assert(Stats.JointError<.00001f && Stats.MaxBend<42.f && Stats.MaxElbow<112.f);
        assert(Stats.ArmSpeed<3.f && Stats.SkinSpeed<5.f && Stats.Gap>17.f && Stats.MaxSwing<870.f);
        std::fprintf(stderr,"actor=%d hz=%d frames=%d joints=%.4f wrist=%.3f skin=%.3f@%.2f gap=%.2f bend=%.1f@%.2f elbow=%.1f swing=%.2f@%.2f\n",
             Utug,Hz,Ticks*Step+1,Stats.JointError*1000,Stats.ArmSpeed,Stats.SkinSpeed,Stats.SpeedTime,Stats.Gap,Stats.MaxBend,Stats.BendTime,Stats.MaxElbow,Stats.MaxSwing,Stats.PeakTime);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && argc!=4) return 2;
    const auto Data=Read(fs::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    Skeleton Joints;
    assert(Gait.Load(Data.data(),Data.size()));
    std::memcpy(Joints.data(),Data.data()+32,sizeof(Joints));
    Cue Probe;
    for (double Dt:{0.,-.01,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        Probe.Advance(Sign::Left,Dt);
    Probe.Advance(Sign(12),.1);
    assert(Probe.T==0. && Probe.Held==0. && Probe.Signal==Sign::Easy);
    Probe.Advance(Sign::Left,.05);
    assert(Probe.Eyes(Sign::Left)>Probe.Weight(Sign::Left) && Probe.Weight(Sign::Left)>.05f);
    Probe.Advance(Sign::Left,.05);
    assert(Probe.Held==.1);
    Probe.Advance(Sign::Brake,.001);
    assert(Probe.Held==.001 && Probe.Weight(Sign::Brake)<.0001f);
    Probe.Advance(Sign::Brake,.34);
    assert(Probe.Weight(Sign::Brake)>.9f);

    std::puts("actor,frame,seconds,sign,held_s,right_x_cm,right_y_cm,right_z_cm,left_x_cm,left_y_cm,left_z_cm,"
        "right_palm_x,right_palm_z,left_palm_x,left_palm_z,right_span_cm,left_span_cm,gaze_x,gaze_y,gaze_z,smile,brow,tension");
    for (bool Utug:{false,true})
    {
        Actor Star;
        Star.Load(argv[Utug ? 2:1],argc==4 ? argv[3]:"",Utug);
        Run(Star,Gait,Joints,Utug);
    }
}
