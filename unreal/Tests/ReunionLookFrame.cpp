// From unreal/: c++ -std=c++20 -O2 Tests/ReunionLookFrame.cpp -o Saved/ReunionLookFrame
// Arguments: DATA UTUGDATA WALK.bin Utug(0/1) Look(0/1) FrameAt60Hz TargetYawDegrees
#include "../Source/Posadka35/PosadkaReunionPose.h"
#include "../Source/Posadka35/PosadkaReunionLook.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion;
namespace fs=std::filesystem;

template<class T> void Load(T& Object,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    if (!Object.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

float Yaw(const float* Bones,int Index)
{
    const auto Front=Gesture::Get(Bones,Index).Rotate({0,0,1});
    return std::atan2(-Front.X,Front.Z)*180.f/std::numbers::pi_v<float>;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=8) return 2;
    for (int I:{4,5}) if (std::string(argv[I])!="0" && std::string(argv[I])!="1") return 2;
    const bool Utug=std::stoi(argv[4]),After=std::stoi(argv[5]);
    const int Tick=std::stoi(argv[6]);
    const float Target=std::stof(argv[7])*std::numbers::pi_v<float>/180.f;
    if (Tick<1 || Tick>360 || !std::isfinite(Target)) return 2;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Model Rig;
    Load(Rig,Utug ? fs::path(argv[2])/"runtime/utug.rig":fs::path(argv[1])/"runtime/hero.rig");
    if (PosadkaUtug::IsWitness(Rig)!=Utug) throw std::runtime_error("actor");
    if (!Utug && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig)))
        throw std::runtime_error("Tsarev topology");

    // Both characters stand still 200 cm apart on level ground. The companion
    // tracks the lead through Duo before and after Tab, as in PosadkaWalker.
    PosadkaDuoPose::State Duo;
    constexpr int Beat=0;
    const bool First=!Utug;
    for (int I=-72;I<Tick;++I)
    {
        const float Range=((I<0)==First) ? 200.f:0.f;
        Duo.Advance(1.f/60,Utug,Range*std::cos(Target),Range*std::sin(Target),0.f);
    }
    const float Seconds=Tick/60.f,Clock=1.2f+Seconds;
    auto Layer=Duo.Frame(Clock,Utug,false);
    Perform(Beat,First,Utug,Seconds,1.f,Layer);
    if (After) Look(First,Utug,Seconds,Target,0.f,1.f,Layer,Beat,Seconds);
    std::array<float,27*12> Matrices{};
    auto* Bones=Matrices.data();
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2.f,Bones,&Layer.Posture);
    Hands(Beat,First,Utug,Seconds,1.f,Bones);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    const auto Head=Gesture::Get(Bones,4);
    for (int I:{25,26})
    {
        auto* M=Bones+12*I;
        for (int J=0;J<4;++J)
        {
            const Vec Local{M[J],M[J+4],M[J+8]};
            const Vec V=J<3 ? Head.Rotate(Local):Head.Point(Local);
            M[J]=V.X; M[J+4]=V.Y; M[J+8]=V.Z;
        }
    }

    std::ofstream Out(argv[3],std::ios::binary);
    Out.write("WALK",4);
    for (const auto& Part:Rig.Parts)
        Skin(Part,Bones,Layer.Closed,[&](size_t,Vec P,Vec N,Vec)
        {
            if (!P.Valid(220) || std::abs(N.Size2()-1)>.0001f) throw std::runtime_error("WALK vertex");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    if (!Out.flush()) throw std::runtime_error("WALK export");
    std::cout<<Yaw(Bones,4)<<' '<<Yaw(Bones,25)<<' '<<Yaw(Bones,26)<<' '<<Layer.Closed<<'\n';
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
