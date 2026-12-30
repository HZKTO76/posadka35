// Tests/RowFrame DATA UTUG OUT WEAR PICK REFUSAL HIT SECONDS
// Two P35H streams with the same footsteps, eyes and faces as the live take.
#include "../Source/Posadka35/PosadkaRowPose.h"
#include "../Source/Posadka35/PosadkaRowSet.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include "AttachedEyes.h"
#include <cstdio>
#include <string_view>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;
using PosadkaStory::Handset::Mesh;

template<class T>
void Read(T& Item,const fs::path& File)
{
    std::ifstream Stream(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Stream),{}};
    if (!Item.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(File.string());
}

void WriteMesh(const fs::path& File,const Mesh& Item)
{
    std::ofstream Out(File,std::ios::binary);
    const uint32_t Fields[]{0x4d353350,1,1,1,uint32_t(Item.Vertices.size()),uint32_t(Item.Indices.size())};
    static_assert(sizeof(Item.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Fields),sizeof(Fields));
    Out.write(reinterpret_cast<const char*>(Item.Vertices.data()),Item.Vertices.size()*sizeof(Item.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(Item.Indices.data()),Item.Indices.size()*sizeof(Item.Indices[0]));
    if (!Out.flush()) throw std::runtime_error(File.string());
}

void WriteActor(const fs::path& File,const PosadkaGait::Library& Gait,const Model& Rig,
                bool Friend,const PosadkaRow::Take& Scene)
{
    float Bones[27*12]{};
    const auto Cue=PosadkaRow::Face(Scene,Friend);
    Section Expression=Rig.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Friend);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round);
    const float Blink=PosadkaRow::Pose(Scene,Friend,Gait,Rig,Bones);
    const auto Root=PosadkaRow::Stage(Friend);
    const float Angle=Root.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    const Vec Offset{Root.X,Root.Y,Root.Z};
    auto Rotate=[&](Vec P){return Vec{P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};};
    AttachEyes(Bones,Rig);
    const auto Head=PosadkaFirst::Get(Bones,4);
    std::ofstream Out(File,std::ios::binary);
    Out.write("WALK",4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Rig.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,Cue.Lids(Blink),[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if (L==Body) PosadkaRow::Grip(Scene,Friend,Bones,V,P,&N);
            // Lips are already skinned with their corrected shading basis.
            // Only the dental layer still needs the jaw offset.
            if (L==Teeth) PosadkaFirst::Mouth(Friend,{Cue.Jaw,Cue.Round},Bones,V,P,K,true);
            if (L==Face || L==Hair)
            {
                Vec Delta{};
                PosadkaFace::Brow(V,Delta,Cue.Brow,Friend);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            }
            P=Offset+Rotate(P);
            N=Rotate(N);
            if (!P.Valid(255) || std::abs(N.Size2()-1)>.0001f)
                throw std::runtime_error("Invalid skinned actor");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    if (!Out.flush()) throw std::runtime_error(File.string());
}
}

int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--lines")
    {
        const PosadkaRow::Take Duet{1,false,true,false,8.9};
        std::printf("%s\n%s\n%s\n",Duet.Opening(),Duet.Bridge(),Duet.Reply());
        return 0;
    }
    if (argc!=9) return 2;
    fs::path Out(argv[3]);
    fs::create_directories(Out);
    Model Actors[2];
    PosadkaGait::Library Gait;
    Read(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Read(Actors[0],fs::path(argv[1])/"runtime/hero.rig");
    Read(Actors[1],fs::path(argv[2])/"runtime/utug.rig");
    if (PosadkaUtug::IsWitness(Actors[0]) || !PosadkaUtug::IsWitness(Actors[1]) ||
        !PosadkaPortrait::Fit(Actors[0]) || !PosadkaScalp::Fit(Actors[0]) ||
        !PosadkaOral::Fit(Actors[0],false) || !PosadkaOral::Fit(Actors[1],true)) return 3;
    for (bool Friend:{false,true})
    {
        const int Slot=PosadkaFirst::Costume(Friend);
        const auto Id=std::string(Friend ? "utug_":"hero_")+std::to_string(Slot);
        std::ifstream Wear(fs::path(argv[4])/"runtime/wardrobe"/(Id+".wear"),std::ios::binary);
        std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Wear),{}};
        if (!PosadkaWardrobe::Read(Actors[Friend].Parts[Body],Friend,Slot,Bytes.data(),Bytes.size())) return 6;
        std::ofstream(Out/(Id.substr(0,4)+".slot"))<<Slot;
    }
    PosadkaRow::Take Scene{std::stoi(argv[5]),std::stoi(argv[6])!=0,std::stoi(argv[7])!=0,false,std::stod(argv[8])};
    if (Scene.Pick<1 || Scene.Pick>3 || !(Scene.T>=0 && Scene.T<=12.)) return 7;
    WriteMesh(Out/"stage.p35",PosadkaRow::Platform());
    auto Audio=PosadkaRow::Microphone();
    const auto M=PosadkaRow::Mic(Scene);
    for (auto& V:Audio.Vertices)
    {
        const auto Apply=[&](float* Data,bool Position)
        {
            const Vec Local{Data[0],Data[1],Data[2]};
            const Vec Global=Position ? M.Point(Local):M.Vector(Local);
            Data[0]=Global.X; Data[1]=Global.Y; Data[2]=Global.Z;
        };
        Apply(V.Position,true);
        Apply(V.Normal,false);
    }
    WriteMesh(Out/"mic.p35",Audio);
    std::ofstream Lamps(Out/"lights.csv");
    for (const auto& P:PosadkaRow::Lights)
    {
        Lamps<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.AimX<<','<<P.AimY<<','<<P.AimZ<<','
            <<P.Lumens<<','<<P.Width<<','<<P.Height<<','<<P.Range<<','
            <<P.R<<','<<P.G<<','<<P.B<<','<<P.Shadow<<'\n';
    }
    std::ofstream Shots(Out/"shots.csv");
    Shots<<"name,cut,x,y,z,ax,ay,az,fov\n";
    const auto F=PosadkaRow::ShotAt(Scene);
    Shots<<std::setprecision(10)<<Scene.T<<','<<F.Cut<<','<<F.Eye.X<<','<<F.Eye.Y<<','<<F.Eye.Z<<','
         <<F.Target.X<<','<<F.Target.Y<<','<<F.Target.Z<<','<<F.Fov<<'\n';
    for (bool Friend:{false,true})
        WriteActor(Out/(Friend ? "utug.bin":"hero.bin"),Gait,Actors[Friend],Friend,Scene);
    return Shots.flush() && Lamps.flush() ? 0:5;
}
