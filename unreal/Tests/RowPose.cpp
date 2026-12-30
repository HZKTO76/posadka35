// c++ -std=c++20 -O2 -UNDEBUG Tests/RowPose.cpp -o RowPose
// ./RowPose DATA UTUG WEAR > RowPose.csv
#include "../Source/Posadka35/PosadkaRowPose.h"
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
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
namespace Row=PosadkaRow;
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
    std::vector<Vertex> Hand;
    void Load(const fs::path& Path,const fs::path& Wear,bool Utug)
    {
        const auto Data=Read(Path/"runtime"/(Utug ? "utug.rig":"hero.rig"));
        assert(Rig.Load(Data.data(),Data.size()) && PosadkaUtug::IsWitness(Rig)==Utug);
        assert(Utug || (PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig)));
        assert(PosadkaOral::Fit(Rig,Utug));
        const int Slot=PosadkaFirst::Costume(Utug);
        const auto Cloth=Read(Wear/"runtime/wardrobe"/(std::string(Utug ? "utug_":"hero_")+std::to_string(Slot)+".wear"));
        auto& BodyPart=Rig.Parts[Body];
        assert(PosadkaWardrobe::Read(BodyPart,Utug,Slot,Cloth.data(),Cloth.size()));
        for (const auto& V:BodyPart.Rest)
        {
            const auto J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if (Utug ? (J==11 || J==12 || J==22 || J==24):(J==7 || J==8 || J==21 || J==23)) Hand.push_back(V);
        }
        assert(Hand.size()>100);
    }
};
float Length(Vec D) {return std::sqrt(D.Size2());}
Vec World(bool Utug,Vec P)
{
    const auto M=Row::Stage(Utug);
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    return {M.X+P.X*C-P.Y*S,M.Y+P.X*S+P.Y*C,M.Z+P.Z};
}
void Run(const Actor* Actors,const PosadkaGait::Library& Gait,const Skeleton& Joints,Row::Take Shot)
{
    std::vector<std::array<Bones,2>> Shared(721);
    for (int Hz:{30,60,120})
    {
        float MaxSpeed=0,JointError=0,Gap=999,MaxGap=0,Fall=0,SpeedTime=0,Under=999;
        std::vector<Vec> Old[2];
        int Count=0;
        float Words[3]{};
        for (int I=0;I<=12*Hz;++I)
        {
            Shot.T=double(I)/Hz;
            const auto Mic=Row::Mic(Shot);
            assert(Cross(Mic.X,Mic.Y).Dot(Mic.Z)>.9999f);
            float Near=1000,Lo=999,Hi=-999;
            for (bool U:{false,true})
            {
                Bones B{};
                const auto& Star=Actors[U];
                const auto Blink=Row::Pose(Shot,U,Gait,Star.Rig,B.data());
                const auto Mood=Row::Face(Shot,U);
                assert(Mood.Lids(Blink)>=0 && Mood.Lids(Blink)<=1 && std::abs(Mood.Brow)<=1);
                const int Line=Shot.T<4. ? 0:Shot.T<7.4 ? 1:2;
                if (Line<2 ? !U : (U==Shot.Answers() && !(Shot.Pick==3 && Shot.Hit)))
                    Words[Line]=std::max(Words[Line],Mood.Jaw);
                else assert(!Mood.Jaw);
                if (Shot.T<=7.10 && !Shot.Refusal)
                {
                    auto Other=Shot;
                    Other.Hit=!Shot.Hit;
                    Bones Expected{};
                    Row::Pose(Other,U,Gait,Star.Rig,Expected.data());
                    assert(Expected==B && Mood==Row::Face(Other,U));
                }
                if ((I*60)%Hz==0)
                {
                    auto& Expected=Shared[I*60/Hz][U];
                    if (Hz==30 || (Hz==60 && I%2)) Expected=B;
                    else assert(Expected==B);
                }
                for (int J=1;J<25;++J)
                {
                    const auto M=Get(B.data(),J);
                    const auto A=Axes::Read(M);
                    assert(std::abs(A.X.Size2()-1)<.00002f && std::abs(A.Y.Size2()-1)<.00002f &&
                           std::abs(A.Z.Size2()-1)<.00002f && Cross(A.X,A.Y).Dot(A.Z)>.99998f);
                    const auto Rest=Joints[J].Rest;
                    const Vec Tip=M.Point(Rest),Root=Get(B.data(),Joints[J].Parent).Point(Rest);
                    JointError=std::max(JointError,Length(Tip+Root*(-1)));
                }
                float Palm=1000;
                const auto& Fingers=Star.Hand;
                if (!I) Old[U].resize(Fingers.size());
                for (size_t K=0;K<Fingers.size();++K)
                {
                    const auto& V=Fingers[K];
                    auto Skin=Bone(B.data(),V).Point(V.P).UE(100);
                    Row::Grip(Shot,U,B.data(),V,Skin);
                    Vec P=World(U,Skin);
                    const auto D=P+Mic.At*(-1);
                    const float Z=D.Dot(Mic.X);
                    if (I)
                    {
                        const auto Speed=.01f*Hz*Length(P+Old[U][K]*(-1));
                        if (Speed>MaxSpeed) {MaxSpeed=Speed;SpeedTime=float(Shot.T);}
                    }
                    Old[U][K]=P;
                    if (Z>=-8 && Z<=8)
                    {
                        const float Dist=Length(D+Mic.X*(-Z))-1.7f;
                        Palm=std::min(Palm,Dist);
                        Near=std::min(Near,Dist);
                        Gap=std::min(Gap,Dist);
                    }
                    Under=std::min(Under,Length(D+Mic.X*(-11))-2.7f);
                    if (U) Lo=std::min(Lo,Z);
                    else Hi=std::max(Hi,Z);
                }
                if (Row::Pass(Shot) && Shot.T>=7.26 && Shot.T<=7.3) assert(Palm<.30f);
            }
            if (Near>MaxGap) {MaxGap=Near;Fall=float(Shot.T);}
            if (Row::Pass(Shot) && Shot.T>=7.23 && Shot.T<=7.31 && Lo<Hi) ++Count;
        }
        std::printf("%d,%d,%d,%d,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d\n",
            Hz,Shot.Pick,Shot.Refusal,Shot.Hit,JointError*1000,MaxSpeed,SpeedTime,Gap,MaxGap,Fall,Under,Count);
        assert(JointError<.00001f);
        assert(Gap>.10f && MaxGap<.32f && Under>0 && Count==0 && MaxSpeed<5.4f);
        assert(Words[0]>.30f && Words[1]>.30f);
        assert(Shot.Pick==3 && Shot.Hit ? Words[2]==0.f:Words[2]>.30f);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    Actor Cast[2];
    Cast[0].Load(argv[1],argv[3],false);
    Cast[1].Load(argv[2],argv[3],true);
    const auto Data=Read(fs::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    Skeleton Joints;
    assert(Gait.Load(Data.data(),Data.size()));
    std::memcpy(Joints.data(),Data.data()+32,sizeof(Joints));
    std::puts("hz,pick,refusal,hit,joint_error_mm,speed_mps,peak_s,nearest_cm,farthest_cm,farthest_s,grille_cm,overlap");
    for (int Pick:{1,2,3}) for (bool Hit:{false,true}) Run(Cast,Gait,Joints,{Pick,false,Hit,false,0.});
    Run(Cast,Gait,Joints,{1,true,false,false,0.});
}
