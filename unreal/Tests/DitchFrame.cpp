// c++ -std=c++20 -O2 -UNDEBUG Tests/DitchFrame.cpp -o /tmp/DitchFrame
// /tmp/DitchFrame Content/PosadkaData /tmp/ditch.bin [seconds]
// Правой дверью управляет тот же DoorYaw, что и в игре. WALK, координаты уже в сантиметрах UE от центра машины.
#include "../Source/Posadka35/PosadkaDitchPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaRig;
namespace fs=std::filesystem;
template<class T>
void Load(T& Target,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    if (!Target.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

void Pose(const Model& Avatar,const PosadkaGait::Library& Gait,float T,std::ostream& Out)
{
    float Bones[27*12]{};
    auto Layer=PosadkaDuoPose::State{}.Frame(T,false,false);
    PosadkaDitch::Perform(true,T,1,Layer);
    Layer.Gaze(Avatar,Bones,2.f);
    Gait.Sample(T,0,0,0,0,0,2.f,Bones,&Layer.Posture);
    PosadkaDitch::Hands(true,T,1,Bones);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    const auto Cue=PosadkaDitch::Face(true,T);
    Section Expression=Avatar.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,false);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round);

    // Глаза заданы относительно головы. Перед Skin переносим их в пространство тела.
    const auto Head=PosadkaReunion::Gesture::Get(Bones,4);
    for (int I:{25,26})
    {
        auto* M=Bones+12*I;
        for (int J=0;J<4;++J)
        {
            const Vec V{M[J],M[J+4],M[J+8]};
            const Vec A=J<3 ? Head.Rotate(V):Head.Point(V);
            M[J]=A.X; M[J+4]=A.Y; M[J+8]=A.Z;
        }
    }
    Out.write("WALK",4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Avatar.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,Cue.Lids(Layer.Closed),[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if (L==Body) PosadkaDitch::Grip(true,T,V,P);
            if (L==Teeth) PosadkaFirst::Mouth(false,{Cue.Jaw,Cue.Round},Bones,V,P,K,true);
            if (L==Face || L==Hair)
            {
                Vec Delta{};
                PosadkaFace::Brow(V,Delta,Cue.Brow,false);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            }
            // Yaw −90°, стойка у правой передней двери закрытого ВАЗ-2106.
            P={25.f+P.Y,138.f-P.X,P.Z};
            N={N.Y,-N.X,N.Z};
            if (!P.Valid(290) || !(std::abs(N.Size2()-1)<.0001f))
                throw std::runtime_error("Invalid pose");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3 && argc!=4) return 2;
    const float T=argc==4 ? std::stof(argv[3]):1.8f;
    if (!(T>=0.f && T<=4.f)) return 2;
    const auto Data=fs::path(argv[1])/"runtime";
    Model Avatar;
    PosadkaGait::Library Gait;
    Load(Avatar,Data/"hero.rig");
    Load(Gait,Data/"hero.gait");
    if (PosadkaUtug::IsWitness(Avatar) || !PosadkaPortrait::Fit(Avatar) ||
        !PosadkaScalp::Fit(Avatar) || !PosadkaOral::Fit(Avatar,false))
        throw std::runtime_error("Tsarev rig");
    std::ofstream Out(argv[2],std::ios::binary);
    Pose(Avatar,Gait,T,Out);
    std::cout.precision(9);
    std::cout<<PosadkaDitch::DoorYaw(true,T)<<'\n';
    Out.close();
    return Out ? 0:1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
