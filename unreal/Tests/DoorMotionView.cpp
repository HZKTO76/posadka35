// Утюг у водительской двери. Положение рук P35H, в метрах относительно стоп.
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaDoorwayPose.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "WardExport.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
namespace R=PosadkaRig;

template<class T> void Load(T& Object,const std::filesystem::path& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(Input),{}};
    if (!Input || !Object.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}
}

int main(int argc,char** argv)
{
    const bool Clip=argc==4 && std::string_view(argv[3])=="--clip";
    if (argc!=3 && !Clip) return 2;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    PosadkaGait::Library G;
    R::Model Pilot;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    if (!PosadkaUtug::IsWitness(Pilot)) return 2;
    std::array<float,27*12> Matrices{};
    auto* Bones=Matrices.data();
    PosadkaDoorway::Pose Door;
    for (int I=0;I<(Clip ? 24:3);++I)
    {
        const bool Outside=I>=13;
        const float Progress=Clip ? (Outside ? 1.f-float(I-13)/10.f:float(I)/12.f):.5f*I;
        const float Seconds=Outside ? 1.f+.5f*(1.f-Progress):.4f+.6f*Progress;
        const auto M=PosadkaDoorway::Locate(PosadkaLineup::Torp,8.,-148.5);
        Door.Track(Progress,{float(-148.5-M.Y)*.01f,float(M.Z)*.01f,float(M.X-8.)*.01f},M.Panel,1.f/20.f);
        auto Layer=PosadkaDuoPose::State{}.Frame(Seconds,true,false);
        Door.Look(Layer);
        G.Sample(Seconds,0,0,0,0,0,2.f,Bones,&Layer.Posture);
        PosadkaFooting::Align(Pilot,Bones,0,0,0);
        Door.Hand(Bones);
        Layer.Gaze(Pilot,Bones,2.f);
        // Include the runtime neutral expression. Export both eyes in
        // actor space and turn off the hospital-specific root transform.
        WardStream(std::cout,Pilot,Matrices,{},Layer.Closed,true,false);
    }
    return !std::cout;
}
