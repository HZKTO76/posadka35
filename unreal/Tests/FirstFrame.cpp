// From unreal/ after RestoreData and UtugBake. Export the actual recording set,
// camera transforms, skinned actors and light specs in local UE centimetres.
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaEncorePose.h"
#include "../Source/Posadka35/PosadkaFingers.h"
#include "../Source/Posadka35/PosadkaEncoreHead.h"
#include "../Source/Posadka35/PosadkaEncoreTrim.h"
#include "../Source/Posadka35/PosadkaFirstTake.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaFirstDeck.h"
#include "../Source/Posadka35/PosadkaBoxKey.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include "AttachedEyes.h"
#include "../Source/Posadka35/PosadkaCafeCounter.h"
#include "../Source/Posadka35/PosadkaCafePose.h"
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

Mesh KeyMesh(PosadkaFirst::KeyFrame Frame)
{
    auto Item=PosadkaFirst::BoxKey::Build();
    auto Put=[](float (&A)[3],Vec P)
    {
        A[0]=P.X; A[1]=P.Y; A[2]=P.Z;
    };
    for (auto& Vertex:Item.Vertices)
    {
        const auto& P=Vertex.Position;
        const auto& N=Vertex.Normal;
        Put(Vertex.Position,Frame.Point({P[0],P[1],P[2]}));
        Put(Vertex.Normal,Frame.Vector({N[0],N[1],N[2]}));
    }
    return Item;
}

void WriteActor(const fs::path& File,const PosadkaGait::Library& Gait,const Model& Rig,bool Friend,float Time,float Hold,bool Encore,
                const PosadkaCafe::Take* Cafe=nullptr,bool Solo=false)
{
    float Bones[27*12]{};
    const auto Cue=Cafe ? PosadkaCafe::Face(*Cafe):PosadkaFace::Recording(Friend,Encore,Time,Hold,Solo);
    Section Expression=Rig.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Friend);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round);
    const float Blink=Cafe ? PosadkaCafe::Pose(*Cafe,Gait,Rig,Bones):
        Encore ? PosadkaEncore::Pose(Friend,Time,Gait,Rig,Bones,Solo):PosadkaFirst::Pose(Friend,Time,Gait,Rig,Bones,Hold);
    const auto Root=Cafe ? PosadkaCafe::Actor:PosadkaFirst::Stage(Friend);
    const float Angle=Root.Yaw*.01745329252f,C=std::cos(Angle),S=std::sin(Angle);
    const Vec Offset{Root.X,Root.Y,Root.Z};
    auto Rotate=[&](Vec P){return Vec{P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};};
    AttachEyes(Bones,Rig);
    const PosadkaEncore::Fingers Digits(Friend,Time,Encore ? Bones:nullptr);
    const auto Head=PosadkaFirst::Get(Bones,4);
    if (Encore && Friend)
    {
        Mesh Both;
        const auto Attach=[&](Mesh Part,int Joint)
        {
            const auto Bone=PosadkaFirst::Get(Bones,Joint);
            const auto Base=uint32_t(Both.Vertices.size());
            for (auto V:Part.Vertices)
            {
                auto Transform=[&](float* XYZ,bool Position)
                {
                    const Vec Local{-XYZ[1],XYZ[2],XYZ[0]};
                    const auto Global=Position ? Offset+Rotate(Bone.Point(Local*.01f).UE(100)):Rotate(Bone.Rotate(Local).UE());
                    if (!Global.Valid(Position ? 255:1.001f)) throw std::runtime_error("encore export");
                    XYZ[0]=Global.X; XYZ[1]=Global.Y; XYZ[2]=Global.Z;
                };
                Transform(V.Position,true);
                Transform(V.Normal,false);
                Both.Vertices.push_back(V);
            }
            for (auto I:Part.Indices) Both.Indices.push_back(Base+I);
        };
        Attach(PosadkaEncore::Headwear(),4);
        Attach(PosadkaEncore::Cape(),2);
        Attach(PosadkaEncore::Trim(Bones,Time),2);
        const auto Stem=File.stem().string();
        WriteMesh(File.parent_path()/(Stem.substr(0,Stem.size()-5)+"-bell.p35"),Both);
    }
    std::ofstream Out(File,std::ios::binary);
    Out.write("WALK",4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Rig.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,Cue.Lids(Blink),[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if (Encore && L==Body) Digits.Apply(V,P,&N);
            if (!Cafe && !Encore && Friend && L==Body) PosadkaFirst::Gather(Time,Bones,V,P,&N);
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
    if (argc<6) return 2;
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
    const bool Cafe=std::string(argv[5])=="--cafe";
    if (Cafe && argc<10) return 10;
    WriteMesh(Out/"chairs.p35",Cafe ? PosadkaCafe::Backdrop():BuildStatic());
    std::ofstream Lamps(Out/"lights.csv");
    const auto O=Cafe ? PosadkaFirst::Point{}:PosadkaFirst::Origin;
    Lamps<<O.X<<','<<O.Y<<','<<O.Z<<'\n';
    auto Add=[&](const PosadkaBay::Lamp& P)
    {
        Lamps<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.AimX<<','<<P.AimY<<','<<P.AimZ<<','
            <<P.Lumens<<','<<P.Width<<','<<P.Height<<','<<P.Range<<','
            <<P.R<<','<<P.G<<','<<P.B<<','<<P.Shadow<<'\n';
    };
    if (Cafe) for (auto P:PosadkaCafe::Light) Add(P);
    else
    {
        for (auto P:PosadkaBay::Fixtures) Add(P);
        for (auto P:PosadkaFirst::Practical) Add(P);
    }
    std::ofstream Shots(Out/"shots.csv");
    Shots<<"name,cut,x,y,z,ax,ay,az,fov\n";
    if (Cafe)
    {
        PosadkaCafe::Take Scene{true,std::stoi(argv[6])!=0,std::stoi(argv[7])!=0,true,std::stoi(argv[8]),0};
        if (Scene.Pick<1 || Scene.Pick>3) return 11;
        for (int I=9;I<argc;++I)
        {
            const std::string Name=argv[I];
            Scene.T=std::stod(Name);
            if (!(Scene.T>=0 && Scene.T<=Scene.Duration)) return 12;
            const auto F=PosadkaCafe::Camera(Scene);
            Shots<<std::setprecision(10)<<Name<<','<<F.Cut<<','<<F.Eye.X<<','<<F.Eye.Y<<','<<F.Eye.Z<<','
                 <<F.Target.X<<','<<F.Target.Y<<','<<F.Target.Z<<','<<F.Fov<<'\n';
            const bool Friend=!Scene.Author();
            WriteActor(Out/(Name+(Friend ? "-utug.bin":"-hero.bin")),Gait,Actors[Friend],Friend,float(Scene.T),0,false,&Scene);
            if (Scene.Return || Scene.Pick==1)
                WriteMesh(Out/(Name+"-transport.p35"),KeyMesh({PosadkaCafe::KeyAt(Scene),{0,1,0},{-1,0,0},{0,0,1}}));
            else if (Friend) WriteMesh(Out/(Name+"-transport.p35"),PosadkaCafe::Recorder());
        }
        std::ofstream Words(Out/"cafe.tsv");
        for (int I=0;I<1000;++I)
        {
            Scene.T=I*.01;
            Words<<I<<'\t'<<Scene.Subtitle()<<'\n';
        }
        return Shots.flush() && Lamps.flush() && Words.flush() ? 0:5;
    }
    const bool Solo=std::string(argv[5])=="--encore-solo";
    const bool Encore=Solo || std::string(argv[5])=="--encore";
    const bool Late=std::string(argv[5])=="--late";
    using Take=PosadkaStory::FirstTake;
    const bool Held=std::string(argv[5])=="--hold";
    const int Start=Held ? 7:(Late || Encore) ? 6:5;
    if (argc<=Start) return 7;
    const double Stop=Held ? std::stod(argv[6]):0.;
    if (!(std::abs(Stop)<=Take::MaxWait)) return 8;
    for (int I=Start;I<argc;++I)
    {
        const std::string Name=argv[I];
        const double Clock=std::stod(Name);
        const double Wait=std::clamp(Clock-Take::KeyContact,0.,std::abs(Stop));
        const float Hold=float(std::copysign(Wait,Stop));
        const double Time=Clock-Wait;
        if (!(Time>=0. && Time<=(Encore ? PosadkaStory::Encore::Duration:Take::Duration))) return 4;
        const auto F=Encore ? PosadkaEncore::Camera(Time):PosadkaFirst::Camera(Time,Wait);
        Shots<<std::setprecision(10)<<Name<<','<<F.Cut<<','<<F.Eye.X<<','<<F.Eye.Y<<','<<F.Eye.Z<<','
             <<F.Target.X<<','<<F.Target.Y<<','<<F.Target.Z<<','<<F.Fov<<'\n';
        WriteActor(Out/(Name+"-hero.bin"),Gait,Actors[0],false,float(Time),Hold,Encore,nullptr,Solo);
        WriteActor(Out/(Name+"-utug.bin"),Gait,Actors[1],true,float(Time),Hold,Encore,nullptr,Solo);
        if (!Encore) WriteMesh(Out/(Name+"-key.p35"),KeyMesh(PosadkaFirst::Key(float(Time),Hold)));
        WriteMesh(Out/(Name+"-transport.p35"),Encore ? BuildEncore(Clock):BuildMoving(Clock,Late ? .72:0.));
    }
    return Shots.flush() && Lamps.flush() ? 0:5;
}
