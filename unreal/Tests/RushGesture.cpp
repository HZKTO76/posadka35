// №93. Куда направлены глаза и ладони в прорыве. На входе те же P35G/P35H, что и в RushPose.
#include "PosadkaRushPose.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string_view>

namespace
{
using namespace PosadkaRush::Movement;
template<class M> void Read(M& Mesh,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<unsigned char> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && Mesh.Load(Data.data(),Data.size()));
}
float Length(Vec A){return std::sqrt(A.Size2());}
float Error(Vec A,Vec B)
{
    return std::acos(std::clamp(A.Unit().Dot(B.Unit()),-1.f,1.f))*180.f/std::numbers::pi_v<float>;
}

void Check(const PosadkaGait::Library& G,const PosadkaRig::Model* Rig,int Hz,bool Sync,bool Before)
{
    PosadkaSummit::Take V;
    V.Now=PosadkaSummit::Phase::Wave;V.Pick=1;V.WaveEnding=4;V.Pass=true;
    Vec Previous{},Last[2]{};
    double ErrorSum=0.,Peak=0.,Front=0.,Reach=999.,ArmPeak=0.,AimDelta=0.;
    float WristBend=0.f,ReachBend=0.f;
    int Frames=0,Matched[2]{},Samples[2]{};
    for (int J=0;J<=6*Hz;++J)
    {
        const double T=V.T;
        Vec Target{};
        for (int U:{0,1})
        {
            float B[324]{};
            const auto Lid=PosadkaRush::Pose(V,U,G,Rig[U],B);
            const auto M=PosadkaRush::Where(V,U);
            const auto World=[&](int K,Vec P){return Place(M,Get(B,K).Point(P));};
            const auto Wrist=World(11,{-.1803f,.838f,-.005f});
            if (T>=2. && T<=(U ? 5.60:4.85)) ArmPeak=std::max(ArmPeak,double(Length(Wrist+Last[U]*(-1)))*Hz);
            Last[U]=Wrist;
            for (int K:{5,9})
            {
                const float Angle=Error(Get(B,K+1).Rotate({0,-1,0}),Get(B,K+2).Rotate({0,-1,0}));
                if (T>3.4 && T<4.84) WristBend=std::max(WristBend,Angle);
                if (U && K==9 && T>=5.15 && T<5.65) ReachBend=std::max(ReachBend,Angle);
            }
            if (T>3.4 && T<4.84)
            {
                // Измеряем в системе бегуна, относительно центра груди и таза.
                const float Arm=Get(B,11).Point({-.1803f,.838f,-.005f}).Z-Get(B,7).Point({.1803f,.838f,-.005f}).Z;
                const float Step=Get(B,19).Point({-.095f,.08f,0}).Z-Get(B,15).Point({.095f,.08f,0}).Z;
                if (std::abs(Step)>.16f) {++Samples[U];Matched[U]+=Arm*Step<0.f;}
            }
            if (!U)
            {
                Target=World(4,{0,1.635f,.021f})*.75f+World(2,{0,1.38f,0})*.25f;
                continue;
            }
            const auto Eye=Get(B,25);
            const auto Origin=Eye.Point(Rig[U].Centers[0]);
            const auto At=World(4,Origin);
            const auto Forward=World(4,Origin+Eye.Rotate({0,0,1}))+At*(-1);
            const auto Palm=World(12,{-.1783f,.723f,-.0027f});
            const auto Shoulder=World(9,{-.1803f,1.383f,-.005f});
            const double Miss=Error(Target+At*(-1),Forward);
            if (T>1.14 && T<1.25) AimDelta=std::max(AimDelta,double(Error(Previous,Forward))*Hz);
            Previous=Forward;
            if (T>=5.2-1.e-6 && T<5.62)
            {
                ++Frames;ErrorSum+=Miss;
                Peak=std::max(Peak,Miss);
                Front=std::max(Front,double((Palm+Shoulder*(-1)).Dot((Target+Shoulder*(-1)).Unit())));
                Reach=std::min(Reach,double(Length(Target+Palm*(-1))));
            }
            if (!Before && T>=5.2 && T<5.62) assert(Lid<.05f);
        }
        if (J<6*Hz) V.Advance(1./Hz,0,Sync && J==int(1.8*Hz),false);
    }
    assert(Frames && Samples[0] && Samples[1] && Sync==V.Rhythm);
    std::printf("%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",Hz,Sync,Matched[0],Samples[0],
        Matched[1],Samples[1],ErrorSum/Frames,Peak,Front,Reach,ArmPeak,AimDelta,WristBend,ReachBend);
    std::fflush(stdout);
    if (Before) return;
    for (int U:{0,1}) assert(Samples[U]>Hz && Matched[U]==Samples[U]);
    assert(ErrorSum/Frames<4. && Peak<6. && AimDelta<250.);
    assert(Front>52. && Reach<(Sync ? 65.:75.) && ArmPeak<610.);
    assert(WristBend<22.f && ReachBend<22.f);
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || (argc==4 && std::string_view(argv[3])=="--baseline"));
    PosadkaGait::Library G;
    PosadkaRig::Model Rig[2];
    Read(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Read(Rig[0],std::filesystem::path(argv[1])/"runtime/hero.rig");
    Read(Rig[1],std::filesystem::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig[0]);BridgeRig(Rig[1]);
    std::puts("hz,rhythm,opposite0,frames0,opposite1,frames1,gaze_deg,gaze_max_deg,reach_cm,remaining_cm,wrist_cm_s,join_deg_s,run_bend_deg,reach_bend_deg");
    for (int Hz:{30,60,120}) for (bool Sync:{false,true}) Check(G,Rig,Hz,Sync,argc==4);
}
