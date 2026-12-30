// C++ stream for a single inspection shot. Pass DATA UTUG WEAR OUT hero|utug idle|left|right|brake.
// The reference is the ordinary stationary on-foot layer without the spotter cue.
#include "../Source/Posadka35/PosadkaSpotterPose.h"
#include "../Source/Posadka35/PosadkaFirstCamera.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include "AttachedEyes.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;

template<class T>
void Load(T& Item,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    if (!Item.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

void Write(const fs::path& Path,const Model& Rig,const PosadkaGait::Library& Gait,bool Utug,const std::string& Signal)
{
    using PosadkaSpotter::Sign;
    float Bones[27*12]{};
    float Blink;
    PosadkaFace::Cue Cue;
    constexpr float Seconds=1.f;
    if (Signal=="idle")
    {
        const auto Layer=PosadkaDuoPose::State{}.Frame(Seconds,Utug,false);
        Blink=Layer.Closed;
        Layer.Gaze(Rig,Bones,2);
        Gait.Sample(Seconds,0,0,0,0,0,2,Bones,&Layer.Posture);
        PosadkaFooting::Align(Rig,Bones,0,0,0);
    }
    else
    {
        if (Signal!="left" && Signal!="right" && Signal!="brake") throw std::invalid_argument(Signal);
        const auto Command=Signal=="left" ? Sign::Left:Signal=="right" ? Sign::Right:Sign::Brake;
        PosadkaSpotter::Cue Take;
        for (int I=0;I<60;++I) Take.Advance(Command,1./60.);
        Blink=PosadkaSpotter::Pose(Take,Utug,Gait,Rig,Bones);
        Cue=PosadkaSpotter::Face(Take,Utug);
    }
    AttachEyes(Bones,Rig);
    const auto Head=PosadkaFirst::Get(Bones,4);
    Section Expression=Rig.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Utug);
    Cheeks.Apply(Expression,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round);
    std::ofstream Out(Path,std::ios::binary);
    Out.write("WALK",4);
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Rig.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,Cue.Lids(Blink),[&](size_t K,Vec P,Vec N,Vec)
        {
            const auto& V=Bind.Rest[K];
            if (L==Teeth) PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},Bones,V,P,K,true);
            if (L==Face || L==Hair)
            {
                Vec Delta{};
                PosadkaFace::Brow(V,Delta,Cue.Brow,Utug);
                P=P+Head.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
            }
            if (!P.Valid(255) || std::abs(N.Size2()-1)>.0001f)
                throw std::runtime_error("Invalid skinned actor");
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    if (!Out.flush()) throw std::runtime_error(Path.string());
}
}

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    const std::string Name=argv[5];
    if (Name!="hero" && Name!="utug") return 2;
    const bool Utug=Name=="utug";
    Model Rig;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig,fs::path(argv[Utug ? 2:1])/"runtime"/(Name+".rig"));
    if (PosadkaUtug::IsWitness(Rig)!=Utug) return 3;
    if (!Utug && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!PosadkaOral::Fit(Rig,Utug)) return 5;
    const int Slot=PosadkaFirst::Costume(Utug);
    const auto Id=Name+"_"+std::to_string(Slot);
    std::ifstream Wear(fs::path(argv[3])/"runtime/wardrobe"/(Id+".wear"),std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Wear),{}};
    if (!PosadkaWardrobe::Read(Rig.Parts[Body],Utug,Slot,Bytes.data(),Bytes.size())) return 5;
    const fs::path Out(argv[4]);
    fs::create_directories(Out);
    std::ofstream(Out/(Name+".slot"))<<Slot;
    Write(Out/"actor.bin",Rig,Gait,Utug,argv[6]);
}
