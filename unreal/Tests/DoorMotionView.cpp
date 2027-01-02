// Утюг у водительской двери. Положение рук P35H, в метрах относительно стоп.
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaDoorSwing.h"
#include "../Source/Posadka35/PosadkaPanels.h"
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
    const bool Swing=argc==4 && std::string_view(argv[3])=="--swing";
    if (argc!=3 && !Clip && !Swing) return 2;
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
    constexpr int Model=PosadkaLineup::Torp;
    constexpr auto Profile=PosadkaPanels::Profile(Model,PosadkaLineup::Cars[Model].Base);
    const auto M=PosadkaDoorway::Locate(Model,8.,-148.5);
    const auto Axis=PosadkaDoorway::Hinge::From(M.Leaf(),PosadkaPanels::Cut[Profile]);
    for (int I=0;I<(Swing ? 40:Clip ? 24:3);++I)
    {
        float Progress,Seconds;
        R::Vec Normal{-1,0,0};
        PosadkaDoorway::Point Mark{M.X,M.Y,M.Z};
        if (Swing)
        {
            // Sample both closed time intervals, including the last pose just
            // before the possession transfer would reset the runtime action.
            const bool Outside=I>=21;
            PosadkaDoorway::Action A;
            if (Outside) A.Leave(1u);
            else A.Step(0.,true,false,true,true,1u);
            A.Time=double(Outside ? I-21:I)/20.;
            Progress=A.Progress();
            Seconds=.4f+float(I)/20.f;
            const auto Fraction=A.Ease(A.Stroke());
            Mark=Axis.Turn(Mark,Fraction);
            const double Rad=Axis.Degrees(Fraction)*PosadkaDoorway::Hinge::Radians;
            Normal={-float(std::cos(Rad)),0,-float(std::sin(Rad))};
            // One rigid transform (UE centimetres and degrees) per WALK pose.
            const auto Origin=Axis.Turn({},Fraction);
            const double Panel[]={Origin.X,Origin.Y,Axis.Degrees(Fraction)};
            std::cout.write(reinterpret_cast<const char*>(Panel),sizeof(Panel));
        }
        else
        {
            const bool Outside=I>=13;
            Progress=Clip ? (Outside ? 1.f-float(I-13)/10.f:float(I)/12.f):.5f*I;
            Seconds=Outside ? 1.f+.5f*(1.f-Progress):.4f+.6f*Progress;
        }
        Door.Track(Progress,{float(-148.5-Mark.Y)*.01f,float(Mark.Z)*.01f,float(Mark.X-8.)*.01f},M.Panel,1.f/20.f,Normal);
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
