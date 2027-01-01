// From unreal/: c++ -std=c++20 -O2 Tests/PassengerFrame.cpp -o PassengerFrame
// PassengerFrame DATA UTUGDATA OUT. Positions in the car frame, centimetres UE.
#include "../Source/Posadka35/PosadkaDuoPose.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPhoneClose.h"
#include "../Source/Posadka35/PosadkaStationPose.h"
#include "../Source/Posadka35/PosadkaTransfer.h"
#include <optional>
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
          const PosadkaPassenger::Frame* Frame,float Time,PosadkaStory::Campaign Story,
          const PosadkaFace::Cue* DriverLine=nullptr,bool SteeringGrip=false,float Actual=0.f,float Brake=0.f,const PosadkaTransfer::Frame* Transfer=nullptr)
{
    constexpr auto Seat=PosadkaLineup::Layout(PosadkaLineup::Torp).Driver;
    const Vec Offset{float(Seat.X),float(Frame ? -Seat.Y:Seat.Y),float(Seat.Z)};
    float Bones[27*12]{};
    const bool Utug=PosadkaUtug::IsWitness(Avatar);
    // Each .rig is exported in both seats. The driver file belongs to
    // the other run, in which this actor was at the wheel at the station.
    if (!Frame) Story.Lead=Story.Partner();
    Story.StationDriver=Story.Lead;
    const auto Actor=Frame ? Story.Partner():Story.Lead;
    auto Cue=DriverLine ? *DriverLine:PosadkaFace::Story(Story,Actor,PosadkaStory::CurrentLine(Story),Story.Time,false);
    if (Frame) Cue=PosadkaFace::FramingPhoto(*Frame,Cue);
    const bool Close=Frame && Frame->Close;
    if (Close)
    {
        PosadkaFace::Cue Mouth;
        PosadkaFace::Say(Mouth,PosadkaStory::CurrentLine(Story).Words,float(Story.Time),4.f);
        if (!PosadkaPassenger::PhoneInsert(Story) || Cue!=Mouth)
            throw std::runtime_error("Photo should retain only the witness's articulation");
    }
    Section Expression=Avatar.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Utug);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round,Cue.Downturn);
    auto Layer=PosadkaDuoPose::State{}.Frame(Time,Utug,true);
    if (Frame) PosadkaPassenger::Focus(*Frame,Layer);
    if (!Close) PosadkaFace::SeatEyes(Layer,Cue,Utug,Time);
    if (Frame) PosadkaFace::PassengerEyes(Layer,*Frame);
    const float Turn=Frame ? 0.f:std::clamp(Actual/.62f,-1.f,1.f);
    Layer.Gaze(Avatar,Bones,Turn);
    Gait.Sample(Time,0,0,0,0,0,Turn,Bones,&Layer.Posture);
    if (Frame) PosadkaPassenger::Pose(*Frame,Bones);
    else PosadkaFace::DriverLook(Cue,Bones);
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
    const PosadkaPassenger::Mount Rig(Frame ? *Frame:PosadkaPassenger::Frame{});
    PosadkaSteeringGrip::Grip G(Bones,3.2f*Actual);
    const PosadkaBrakePose::Movement Move(Brake,true);
    std::optional<PosadkaTransfer::Pose> Change;
    if (Transfer) Change.emplace(Bones,Utug,3.2f*Actual,Move.Hand,Move.Angle,*Transfer);
    const PosadkaLever::Reach Pull(Bones,Utug,Move.Hand,SteeringGrip && !Transfer,Move.Angle);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Avatar.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,Cue.Lids(Layer.Closed),[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if (Frame && Frame->Hold()>0.f && L==Body) PosadkaPassenger::Fingers(Rig,V,P,&N);
            if (SteeringGrip && !Frame && L==Body)
            {
                if (Change) Change->Apply(V,P,&N);
                else Pull.Apply(G,V,P,&N);
            }
            if (L==Teeth) PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},Bones,V,P,K,true);
            if (L==Face || L==Hair)
            {
                Vec Delta{};
                PosadkaFace::SeatBrow(Avatar,V,Delta,Cue.Brow,Utug,Frame ? Frame->Frown():0.f);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            }
            P=P+Offset;
            if (!P.Valid(210) || !(std::abs(N.Size2()-1)<.0001f))
                throw std::runtime_error("Invalid passenger geometry");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    if (!Out.flush()) throw std::runtime_error(File.string());
}
}

#ifndef P35_PASSENGER_FRAME_LIBRARY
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
        if (!PosadkaOral::Fit(Rig,Utug)) throw std::runtime_error("Mouth topology");

        // Fixed aim during the brake cue. Let the actual story clock
        // smooth the raise and follow the mark between the sampled times.
        using namespace PosadkaStory;
        Campaign C;
        C.Place=Stop::Station;
        C.Mode=Phase::Brake;
        C.StationDriver=C.Lead=Utug ? Hero::Tsarev:Hero::Utyug;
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
            // The square shot starts after the 1 s station sample.
            C.Time=I==3 ? Times[I]-Times[I-1]:0.;
            if (C.Mode==Phase::Brake) C.Brake.Time=Times[I];
            const auto F=PosadkaPassenger::Compose(C,Take);
            if (I==3 && !(F.Glance>0.f && F.Glance<1.f && F.Offer>0.f))
                throw std::runtime_error("Missing transition to driver");
            const auto File=Name+"-"+std::to_string(I)+".bin";
            Save(Dir/("seat-"+File),Gait,Rig,&F,Times[I],C);
            Save(Dir/("drive-"+File),Gait,Rig,nullptr,Times[I],C);
            Report<<Name<<','<<I<<','<<Take.Seconds<<','<<Take.Raise()<<','<<F.X<<','<<F.Y<<','<<F.Z<<','
                  <<F.Pitch<<','<<F.Yaw<<','<<F.Roll<<'\n';
        }
        // Исходный поворот к водителю, для сравнения в том же объективе.
        C.Time=.85;
        const auto Previous=PosadkaPassenger::At(Utug,0,0,0,.85f,1.f);
        Save(Dir/("seat-"+Name+"-5.bin"),Gait,Rig,&Previous,.85f,C);
        Save(Dir/("drive-"+Name+"-5.bin"),Gait,Rig,nullptr,.85f,C);
        Report<<Name<<",5,0.85,0,"<<Previous.X<<','<<Previous.Y<<','<<Previous.Z<<','
              <<Previous.Pitch<<','<<Previous.Yaw<<','<<Previous.Roll<<'\n';
        const auto F=PosadkaPassenger::ShowPrint(Utug,.85f);
        Save(Dir/("seat-"+Name+"-4.bin"),Gait,Rig,&F,.85f,C);
        Save(Dir/("drive-"+Name+"-4.bin"),Gait,Rig,nullptr,.85f,C);
        Report<<Name<<",4,0.85,0,"<<F.X<<','<<F.Y<<','<<F.Z<<','<<F.Pitch<<','<<F.Yaw<<','<<F.Roll<<'\n';
    }
    std::ofstream CloseFile(Dir/"Close.csv");
    const auto Lens=PosadkaPassenger::CloseLens();
    CloseFile<<Lens.X<<','<<Lens.Y<<','<<Lens.Z<<','<<Lens.AimX<<','<<Lens.AimY<<','<<Lens.AimZ<<','<<Lens.Fov<<'\n';
    if (!CloseFile.flush()) throw std::runtime_error("Close.csv");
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
#endif
