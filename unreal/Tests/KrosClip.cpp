// WALK поток для Tests/KrosClip.py. Вход Утюга в 1,6 с на такте 192 при 120 Гц.
#include "../Source/Posadka35/PosadkaCarryStep.h"
#include "../Source/Posadka35/PosadkaCarryCamera.h"
#include "../Source/Posadka35/PosadkaKasperSeat.h"
#include "../Source/Posadka35/PosadkaKasperTongue.h"
#include "../Source/Posadka35/PosadkaOral.h"
#include "../Source/Posadka35/PosadkaKasperBlink.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaKrosCue.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;
using namespace PosadkaCarry;
template<class Load>
void Read(const fs::path& File,Load LoadBytes)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    if (Data.empty() || !LoadBytes(Data.data(),Data.size())) throw std::runtime_error(File.string());
}

// Report the same eye/eyelid weights sent to Skin alongside the step.
struct Delivery
{
    Motion Move;
    float Glance[2]{},Lids[2]{},Smile[2]{};
    void Append(std::ostream& Out) const
    {
        for (Vec V:{Move.Root,Move.Ankles[0],Move.Ankles[1]})
            Out<<','<<V.X<<','<<V.Y<<','<<V.Z;
        Out<<','<<Glance[0]<<','<<Glance[1]<<','<<Lids[0]<<','<<Lids[1]<<','<<Smile[0]<<','<<Smile[1];
    }
};

struct Stage
{
    Model U,K;
    std::array<float,27*12> Rest{};
    Acting::Smile Response[2];
    explicit Stage(const fs::path& Root)
    {
        PosadkaGait::Library Gait;
        Read(Root/"hero.gait",[&](auto P,auto N){return Gait.Load(P,N);});
        Read(Root/"utug.rig",[&](auto P,auto N){return U.Load(P,N) && PosadkaUtug::IsWitness(U);});
        Read(Root/"kasper.rig",[&](auto P,auto N){return K.Load(P,N);});
        Read(Root/"kasper_carry.pose",[&](auto P,auto N)
        {
            return PosadkaKasper::Seat::Apply(K,P,N,PosadkaKasper::Seat::Kind::Carry);
        });
        if (!Pose(Gait,Rest.data())) throw std::runtime_error("utug pose");
        LockSoles(U.Parts[Body],Rest.data());
        FitSuit(U.Parts[Body]);
        PosadkaOral::Fit(U,true);
        Acting::BindFace(U.Parts[Face],true,Response[0]);
        PosadkaKasper::FitTongue(K);
        Acting::BindFace(K.Parts[Face],false,Response[1]);
    }

    Delivery Export(const fs::path& Dir,float Time)
    {
        Delivery Sample{At(Time)};
        const auto& Move=Sample.Move;
        for (bool Witness:{true,false})
        {
            auto& Mesh=Witness ? U : K;
            const float T=Time+(Witness ? 0.f : Acting::FriendOffset);
            auto Bones=Rest;
            if (Witness && !Move.Apply(Bones.data())) throw std::runtime_error("reach");
            Mesh.Gaze(Bones.data(),T,2,!Witness);
            if (!Witness && !Look(K,Bones.data())) throw std::runtime_error("look");
            const auto Cue=Acting::At(T,Witness);
            Acting::Glance(Mesh,Bones.data(),Witness,Cue.Glance);
            Response[!Witness].Apply(Mesh.Parts[Face],Cue.Smile);
            const float Lid=Cue.Lids(Witness ? Blink(T) : PosadkaKasper::Blink(T));
            Sample.Glance[!Witness]=Cue.Glance;
            Sample.Lids[!Witness]=Lid;
            Sample.Smile[!Witness]=Cue.Smile;
            std::ofstream File(Dir/(Witness ? "utug.bin":"kasper.bin"),std::ios::binary);
            File.write("WALK",4);
            for (const auto& S:Mesh.Parts)
                Skin(S,Witness || &S==&Mesh.Parts[Eyes] ? Bones.data() : nullptr,Lid,[&](size_t,Vec P,Vec N,Vec)
                {
                    if (!Witness) { P=Place(P,true); N=Place(N,false); }
                    P=Move.World(P,true);
                    N=Move.World(N,false);
                    if (!P.Valid(300) || std::abs(N.Size2()-1.f)>.0001f)
                        throw std::runtime_error("invalid pose");
                    File.write(reinterpret_cast<const char*>(&P),sizeof(P));
                    File.write(reinterpret_cast<const char*>(&N),sizeof(N));
                });
            File.close();
            if (!File) throw std::runtime_error("incomplete WALK");
        }
        return Sample;
    }
};
}

int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    const int Fps=std::stoi(argv[3]);
    if (Fps<1 || 120%Fps) return 2;
    Stage Pair(argv[1]);
    PosadkaStory::KrosCue Cue;
    static_assert(PosadkaStory::KrosCue::Duration==Duration);
    Cue.Reset(PosadkaStory::Hero::Utyug);
    std::cout<<std::setprecision(12)
             <<"frame,time_s,actor_s,camera_s,eye_x_cm,eye_y_cm,eye_z_cm,aim_x_cm,aim_y_cm,aim_z_cm,"
               "lens_mm,key_s,outcome,line,prompt,root_x_cm,root_y_cm,root_z_cm,"
               "left_ankle_x_cm,left_ankle_y_cm,left_ankle_z_cm,right_ankle_x_cm,right_ankle_y_cm,right_ankle_z_cm,"
               "utug_glance,kasper_glance,utug_lids,kasper_lids,utug_smile,kasper_smile"<<std::endl;
    for (int Tick=0;Tick<120*12;++Tick)
    {
        if (!(Tick%(120/Fps)))
        {
            std::string Next;
            if (!std::getline(std::cin,Next)) return 0;
            const Shot S=WalkingCamera(float(Cue.Camera()));
            const auto Sample=Pair.Export(argv[2],float(Cue.Actors()));
            std::cout<<Tick/(120/Fps)<<','<<Cue.Time<<','<<Cue.Actors()<<','<<Cue.Camera();
            for (const auto V:{S.Eye,S.Aim}) std::cout<<','<<V.X<<','<<V.Y<<','<<V.Z;
            std::cout<<','<<S.Lens<<','<<(Tick>192 && Tick-120/Fps<=192 ? "1.6" : "")<<','
                     <<(Cue.Result()==PosadkaStory::Outcome::Success ? "success":"waiting")
                     <<','<<std::quoted(Cue.Line())<<','<<std::quoted(Cue.Prompt());
            Sample.Append(std::cout);
            std::cout<<std::endl;
        }
        Cue.Advance(1./120.,Tick==192);
    }
    return Cue.Finished() && Cue.Result()==PosadkaStory::Outcome::Success ? 0:1;
}
