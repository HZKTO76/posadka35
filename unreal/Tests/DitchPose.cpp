// c++ -std=c++20 -O2 -UNDEBUG Tests/DitchPose.cpp -o /tmp/DitchPose
// /tmp/DitchPose Content/PosadkaData > /tmp/ditch-pose.csv
#include "../Source/Posadka35/PosadkaDitchPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;

template<class T> void Load(T& Value,const fs::path& Path,Skeleton* Joints=nullptr)
{
    std::ifstream File(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
    assert(Value.Load(Data.data(),Data.size()));
    if (Joints) std::memcpy(Joints->data(),Data.data()+32,sizeof(*Joints));
}

struct Frame
{
    Bones B{};
    PosadkaFace::Cue Mood;
    Frame(const Model& Rig,const PosadkaGait::Library& Gait,bool Success,float T,float Blend,float Start)
    {
        const float Time=Start+T;
        auto Acting=PosadkaDuoPose::State{}.Frame(Time,false,false);
        PosadkaDitch::Perform(Success,T,Blend,Acting);
        Acting.Gaze(Rig,B.data(),2.f);
        Gait.Sample(Time,0,0,0,0,0,2.f,B.data(),&Acting.Posture);
        PosadkaDitch::Hands(Success,T,Blend,B.data());
        PosadkaFooting::Align(Rig,B.data(),0,0,0);
        Mood=PosadkaDitch::Face(Success,T);
        assert(Mood.Lids(Acting.Closed)>=0 && Mood.Lids(Acting.Closed)<=1);
    }
};
float Length(Vec P) {return std::sqrt(P.Size2());}

void Run(const Model& Rig,const PosadkaGait::Library& Gait,const Skeleton& Joints,bool Success,float Offset)
{
    std::array<Bones,241> Shared{};
    // Full P35H hand patches. Keep fingertips, knuckles, thumbs and blended wrist vertices.
    std::vector<Vertex> Hands;
    for (const auto& V:Rig.Parts[Body].Rest)
    {
        const auto J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
        if (J==7 || J==8 || J==11 || J==12 || J>=21) Hands.push_back(V);
    }
    assert(Hands.size()>300);
    for (int Hz:{30,60,120})
    {
        float Separation=2,PeakSpeed=0,JointError=0,DoorGap=2,Pull=0,Reach=0,ReachX=0,ReachZ=0,Final=0,FarRight=0,FarLeft=0,TipSpeed=0;
        Vec Last{};
        int ContactCount=10000;
        std::vector<Vec> Old(Hands.size());
        for (int I=0;I<=4*Hz;++I)
        {
            const float T=float(I)/Hz;
            const Frame Now(Rig,Gait,Success,T,1,Offset),Base(Rig,Gait,Success,T,0,Offset);
            const auto& B=Now.B;
            if (I==0 || I==4*Hz) assert(B==Base.B && Now.Mood==PosadkaFace::Cue{});
            if (T<=2.55f)
            {
                const Frame Other(Rig,Gait,!Success,T,1,Offset);
                assert(B==Other.B && Now.Mood==Other.Mood);
            }
            if ((I*60)%Hz==0)
            {
                auto& Expected=Shared[I*60/Hz];
                if (Hz==30 || (Hz==60 && I%2)) Expected=B;
                else assert(Expected==B);
            }
            for (int J=0;J<25;++J)
            {
                const auto M=Get(B.data(),J);
                const auto A=Axes::Read(M);
                assert(std::abs(A.X.Size2()-1)<.00002f && std::abs(A.Y.Size2()-1)<.00002f &&
                       std::abs(A.Z.Size2()-1)<.00002f && Cross(A.X,A.Y).Dot(A.Z)>.99998f);
                if (!J || (J>=13 && J<=20))
                    assert(!std::memcmp(B.data()+12*J,Base.B.data()+12*J,12*sizeof(float)));
                if (!J) continue;
                const auto Rest=Joints[J].Rest;
                const Vec Tip=M.Point(Rest),Root=Get(B.data(),Joints[J].Parent).Point(Rest);
                JointError=std::max(JointError,Length(Tip+Root*(-1)));
            }
            const auto Wrist=Get(B.data(),7).Point(Joints[7].Rest);
            if (I>0) PeakSpeed=std::max(PeakSpeed,Hz*Length(Wrist+Last*(-1)));
            Last=Wrist;
            if (I*5==9*Hz) Pull=Wrist.Z;
            if (I==2*Hz) Pull-=Wrist.Z;
            if (I==3*Hz) Final=Wrist.Z;
            // Conservative handle/paint/glass planes of the stock 2106.
            // Re-express actual hand vertices in the moving door frame.
            const float U=Success ? std::clamp((T-2.55f)/.60f,0.f,1.f):0.f;
            const float A=-13.f*(U*U*(3-2*U))*.017453293f;
            assert(std::abs(A-PosadkaDitch::DoorYaw(Success,T))<1.e-6f);
            const float C=std::cos(A),S=std::sin(A);
            float Right=-2.f,Left=2.f;
            std::size_t K=0;
            std::array<int,4> Contact{};
            for (const auto& V:Hands)
            {
                auto Skin=Bone(B.data(),V).Point(V.P).UE(100.f);
                PosadkaDitch::Grip(Success,T,V,Skin);
                const Vec P=Vec{-Skin.Y,Skin.Z,Skin.X}*.01f;
                assert(P.Valid(2.2f));
                if (I>0) TipSpeed=std::max(TipSpeed,Hz*Length(P+Old[K]*(-1)));
                Old[K++]=P;
                const float X=.25f-P.X,Y=1.38f-P.Z;
                const float LocalY=.80f-(X-.85f)*S+(Y-.80f)*C;
                const float LocalX=.85f+(X-.85f)*C+(Y-.80f)*S;
                if (P.X>0 && P.Y>=.8188f && P.Y<=.8388f && LocalY<=.83f && LocalX>-.1831f && LocalX<-.0369f)
                {
                    const float Across=100.f*V.P.Z+.5f;
                    ++Contact[Across< -1.f ? 0:Across<1.f ? 1:Across<3.f ? 2:3];
                }
                const float Outside=P.Y<.95f ? (P.X>0 ? .8253f:.8214f):.7284f-.326f*(P.Y-.95f);
                DoorGap=std::min(DoorGap,LocalY-Outside);
                if (V.P.X>0)
                {
                    Left=std::min(Left,P.X);
                    FarLeft=std::max(FarLeft,P.Z);
                    if (I*5==9*Hz && P.Z>Reach) {Reach=P.Z; ReachX=P.X; ReachZ=P.Y;}
                }
                else
                {
                    Right=std::max(Right,P.X);
                    FarRight=std::max(FarRight,P.Z);
                }
            }
            // Across the handle, every one of the four finger bands should
            // remain within 4.7 mm of the chrome, even as the door swings.
            if (T>=1.56f && T<=3.15f)
            {
                for (int N:Contact) assert(N>=2);
                ContactCount=std::min(ContactCount,Contact[0]+Contact[1]+Contact[2]+Contact[3]);
            }
            Separation=std::min(Separation,Left-Right);
        }
        std::printf("%d,%.2f,%d,%zu,%.4f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f,%d\n",
            Hz,Offset,Success,Hands.size(),JointError*1000,PeakSpeed,TipSpeed,100*Separation,
            25-100*ReachX,138-100*Reach,100*ReachZ,100*FarLeft,100*FarRight,100*Pull,100*Final,1000*DoorGap,ContactCount);
        assert(JointError<.00001f && PeakSpeed<4.f && Separation>.02f);
        assert(Reach>.55f && Reach<.5548f && Pull>.03f && Pull<.04f);
        assert(std::abs(ReachX-.36f)<.015f && ReachZ>.818f && ReachZ<.839f);
        assert((Success ? Final<.225f:Final>.35f) && DoorGap>0 && TipSpeed<2.5f);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    const fs::path Data=fs::path(argv[1])/"runtime";
    Model Rig;
    PosadkaGait::Library Gait;
    Skeleton Joints;
    Load(Rig,Data/"hero.rig");
    Load(Gait,Data/"hero.gait",&Joints);
    assert(!PosadkaUtug::IsWitness(Rig) && PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig));
    std::puts("hz,idle_s,success,hand_vertices,joint_error_mm,max_wrist_mps,max_vertex_mps,hand_gap_cm,x_cm,y_cm,z_cm,left_max_cm,right_max_cm,tug_cm,wrist_at_3s_cm,door_proxy_gap_mm,min_grip_vertices");
    for(float Offset:{0.f,2.38f,6.79f}) for(bool Success:{false,true})
        Run(Rig,Gait,Joints,Success,Offset);
}
