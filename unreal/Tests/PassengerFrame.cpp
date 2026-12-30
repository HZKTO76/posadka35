// From unreal/: c++ -std=c++20 -O2 Tests/PassengerFrame.cpp -o PassengerFrame
// PassengerFrame DATA UTUGDATA OUT. Positions in the car frame, centimetres UE.
#include "../Source/Posadka35/PosadkaDuoPose.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPassenger.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaRig;
namespace fs=std::filesystem;

template<class T>
void Load(T& Object,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    if (!Object.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

void Save(const fs::path& File,const PosadkaGait::Library& Gait,const Model& Avatar,
          const PosadkaPassenger::Frame* Frame,float Time)
{
    constexpr auto Seat=PosadkaLineup::Layout(PosadkaLineup::Torp).Driver;
    const Vec Offset{float(Seat.X),float(Frame ? -Seat.Y:Seat.Y),float(Seat.Z)};
    float Bones[27*12]{};
    const bool Utug=PosadkaUtug::IsWitness(Avatar);
    auto Layer=PosadkaDuoPose::State{}.Frame(Time,Utug,true);
    if (Frame)
    {
        Layer.EyePitch=-.075f*(1.f-Frame->Glance);
        Layer.EyeYaw=-.025f-.15f*Frame->Glance;
    }
    Layer.Gaze(Avatar,Bones,0);
    Gait.Sample(Time,0,0,0,0,0,0,Bones,&Layer.Posture);
    if (Frame) PosadkaPassenger::Pose(*Frame,Bones);
    // Bake the rigid head transform into the eyes for a single skinned stream.
    const auto Head=PosadkaReunion::Gesture::Get(Bones,4);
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

    std::ofstream Out(File,std::ios::binary);
    // CAR1 includes Tsarev's driving glasses. The reader cancels its legacy
    // Saray pivot because here all vertices already include the Torp seat.
    Out.write(!Frame && !Utug ? "CAR1":"WALK",4);
    for (const auto& Part:Avatar.Parts)
        Skin(Part,Bones,Layer.Closed,[&](size_t,Vec P,Vec N,Vec)
        {
            P=P+Offset;
            if (!P.Valid(210) || !(std::abs(N.Size2()-1)<.0001f))
                throw std::runtime_error("Invalid passenger geometry");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    if (!Out.flush()) throw std::runtime_error(File.string());
}
}

int main(int argc,char** argv)
try
{
    if (argc!=4) return 2;
    const fs::path Dir(argv[3]);
    fs::create_directories(Dir);
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    std::ofstream Report(Dir/"Frames.csv");
    Report<<std::setprecision(9)<<"passenger,stage,seconds,raise,x,y,z,pitch,yaw,roll\n";
    for (bool Utug:{false,true})
    {
        const std::string Name=Utug ? "utug":"hero";
        Model Rig;
        Load(Rig,fs::path(argv[1+int(Utug)])/"runtime"/(Name+".rig"));
        if (PosadkaUtug::IsWitness(Rig)!=Utug) throw std::runtime_error("Wrong actor");
        if (!Utug && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig)))
            throw std::runtime_error("Tsarev topology");

        // Fixed aim during the brake cue. Let the actual story clock
        // smooth the raise and follow the mark between the sampled times.
        using namespace PosadkaStory;
        Campaign C;
        C.Place=Stop::Station;
        C.Mode=Phase::Brake;
        C.Lead=Utug ? Hero::Tsarev:Hero::Utyug;
        PhoneTake Take;
        Take.Tick(C,0.f,-8.f,-1.f);
        constexpr float Times[]={0.f,.24536f,1.f,3.f};
        for (int I=0;I<4;++I)
        {
            if (I==3)
            {
                C.Place=Stop::Square;
                C.Mode=Phase::Scene;
                C.Caught=true;
            }
            for (int N=0;N<126 && Take.Seconds<Times[I];++N)
                Take.Tick(C,std::min(1.f/60,Times[I]-Take.Seconds),-8.f,-1.f);
            if (Take.Seconds!=Times[I] || Take.Actor!=C.Partner() || Take.Ready()!=(I==2) ||
                (I==1 && std::abs(Take.Raise()-.55f)>.001f))
                throw std::runtime_error("Phone timing changed");
            const auto F=PosadkaPassenger::At(Utug,Take.Raise(),Take.Yaw,Take.Pitch,Take.Seconds,Take.Turn);
            if (I==3 && (F.Glance!=1.f || F.HeadYaw>-30.f)) throw std::runtime_error("Missing turn");
            const auto File=Name+"-"+std::to_string(I)+".bin";
            Save(Dir/("seat-"+File),Gait,Rig,&F,Times[I]);
            Save(Dir/("drive-"+File),Gait,Rig,nullptr,Times[I]);
            Report<<Name<<','<<I<<','<<Take.Seconds<<','<<Take.Raise()<<','<<F.X<<','<<F.Y<<','<<F.Z<<','
                  <<F.Pitch<<','<<F.Yaw<<','<<F.Roll<<'\n';
        }
    }
    // Середина первого плана разговора на площади, FOV по горизонтали.
    std::ofstream ShotFile(Dir/"Witness.csv");
    const auto View=PosadkaStory::Frame(PosadkaStory::Shot::Witness,.5);
    ShotFile<<View.X<<','<<View.Y<<','<<View.Z<<','<<View.AimX<<','<<View.AimY<<','<<View.AimZ<<','<<View.Fov<<'\n';
    if (!ShotFile.flush()) throw std::runtime_error("Witness.csv");
    if (!Report.flush()) throw std::runtime_error("Frames.csv");
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
