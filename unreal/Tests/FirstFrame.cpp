// From unreal/ after RestoreData and UtugBake. Export the actual recording set,
// camera transforms, skinned actors and light specs in local UE centimetres.
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaFirstDeck.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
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
using namespace PosadkaStory::FirstDeck;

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

void WriteActor(const fs::path& File,const PosadkaGait::Library& Gait,const Model& Rig,bool Friend,float Time)
{
    float Bones[27*12]{};
    const auto Diction=PosadkaFirst::Speech(Friend,Time);
    const float Blink=PosadkaFirst::Pose(Friend,Time,Gait,Rig,Bones);
    const auto Root=PosadkaFirst::Stage(Friend);
    const float Angle=Root.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    const Vec Offset{Root.X,Root.Y,Root.Z};
    auto Rotate=[&](Vec P){return Vec{P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};};
    // Head is a separate attached component in UE. The offline stream has
    // one world matrix, so concatenate it with the two eye rotations here.
    const auto Head=PosadkaFirst::Get(Bones,4);
    for (int Eye:{25,26})
    {
        float* M=Bones+12*Eye;
        for (int J=0;J<4;++J)
        {
            const Vec Local{M[J],M[J+4],M[J+8]};
            const Vec V=J<3 ? Head.Rotate(Local):Head.Point(Local);
            M[J]=V.X; M[J+4]=V.Y; M[J+8]=V.Z;
        }
    }
    std::ofstream Out(File,std::ios::binary);
    Out.write("WALK",4);
    for (const auto& Piece:Rig.Parts)
        Skin(Piece,Bones,Blink,[&](size_t K,Vec P,Vec N,Vec)
        {
            if (&Piece==&Rig.Parts[Face]) PosadkaFirst::Mouth(Friend,Diction,Bones,Piece.Rest[K],P);
            P=Offset+Rotate(P);
            N=Rotate(N);
            if (!P.Valid(255) || std::abs(N.Size2()-1)>.0001f)
                throw std::runtime_error("Invalid skinned actor");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    if (!Out.flush()) throw std::runtime_error(File.string());
}
}

int main(int argc,char** argv)
{
    if (argc<6) return 2;
    fs::path Out(argv[3]);
    fs::create_directories(Out);
    Model Actors[2];
    PosadkaGait::Library Gait;
    Read(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Read(Actors[0],fs::path(argv[1])/"runtime/hero.rig");
    Read(Actors[1],fs::path(argv[2])/"runtime/utug.rig");
    if (PosadkaUtug::IsWitness(Actors[0]) || !PosadkaUtug::IsWitness(Actors[1]) ||
        !PosadkaPortrait::Fit(Actors[0]) || !PosadkaScalp::Fit(Actors[0])) return 3;
    for (bool Friend:{false,true})
    {
        const int Slot=PosadkaFirst::Costume(Friend);
        const auto Id=std::string(Friend ? "utug_":"hero_")+std::to_string(Slot);
        std::ifstream Wear(fs::path(argv[4])/"runtime/wardrobe"/(Id+".wear"),std::ios::binary);
        std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Wear),{}};
        if (!PosadkaWardrobe::Read(Actors[Friend].Parts[Body],Friend,Slot,Bytes.data(),Bytes.size())) return 6;
        std::ofstream(Out/(Id.substr(0,4)+".slot"))<<Slot;
    }
    WriteMesh(Out/"chairs.p35",BuildStatic());
    std::ofstream Lamps(Out/"lights.csv");
    const auto O=PosadkaFirst::Origin;
    Lamps<<O.X<<','<<O.Y<<','<<O.Z<<'\n';
    auto Add=[&](const PosadkaBay::Lamp& P)
    {
        Lamps<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.AimX<<','<<P.AimY<<','<<P.AimZ<<','
            <<P.Lumens<<','<<P.Width<<','<<P.Height<<','<<P.Range<<','
            <<P.R<<','<<P.G<<','<<P.B<<','<<P.Shadow<<'\n';
    };
    for (auto P:PosadkaBay::Fixtures) Add(P);
    for (auto P:PosadkaFirst::Practical) Add(P);
    std::ofstream Shots(Out/"shots.csv");
    Shots<<"name,cut,x,y,z,ax,ay,az,fov\n";
    const bool Late=std::string(argv[5])=="--late";
    if (Late && argc<7) return 7;
    for (int I=Late ? 6:5;I<argc;++I)
    {
        const std::string Name=argv[I];
        const double Time=std::stod(Name);
        if (!(Time>=0. && Time<=12.)) return 4;
        const auto F=PosadkaFirst::Camera(Time);
        Shots<<std::setprecision(10)<<Name<<','<<F.Cut<<','<<F.Eye.X<<','<<F.Eye.Y<<','<<F.Eye.Z<<','
             <<F.Target.X<<','<<F.Target.Y<<','<<F.Target.Z<<','<<F.Fov<<'\n';
        WriteActor(Out/(Name+"-hero.bin"),Gait,Actors[0],false,float(Time));
        WriteActor(Out/(Name+"-utug.bin"),Gait,Actors[1],true,float(Time));
        WriteMesh(Out/(Name+"-transport.p35"),BuildMoving(Time,Late ? .72:0.));
    }
    return Shots.flush() && Lamps.flush() ? 0:5;
}
