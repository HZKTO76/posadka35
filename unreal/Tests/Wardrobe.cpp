// From unreal/ after WardrobeBake.py. Export the same rig and skinned clothes as UPosadkaHero.
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include "../Source/Posadka35/PosadkaDuoPose.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace PosadkaRig;
std::vector<uint8_t> Bytes(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}
template<class T> void Load(T& Obj,const fs::path& Name)
{
    const auto File=Bytes(Name);
    if (!Obj.Load(File.data(),File.size())) throw std::runtime_error(Name.string());
}
void TestPacket(Section& Garment,bool Utug,int Slot,std::vector<uint8_t> File)
{
    using PosadkaWardrobe::Read;
    assert(Read(Garment,Utug,Slot,File.data(),File.size()));
    const auto* Pointer=Garment.Rest.data();
    assert(!Read(Garment,!Utug,Slot,File.data(),File.size()));
    assert(!Read(Garment,Utug,Slot%3+1,File.data(),File.size()));
    for (size_t Short:{size_t(0),size_t(27),File.size()-1})
        assert(!Read(Garment,Utug,Slot,File.data(),Short));
    for (size_t Offset:{size_t(0),size_t(4),size_t(19),size_t(23),size_t(24),
         size_t(28+52),size_t(28+56),File.size()-1})
    {
        File[Offset]^=255;
        assert(!Read(Garment,Utug,Slot,File.data(),File.size()));
        File[Offset]^=255;
    }
    assert(Pointer==Garment.Rest.data());
}
void Export(const fs::path& Path,const Model& Rig,const Section& BodyPart,const PosadkaGait::Library& G,bool Utug)
{
    const auto Acting=PosadkaDuoPose::State().Frame(1.2f,Utug,false);
    float Bones[27*12]{};
    Acting.Gaze(Rig,Bones,2.f);
    G.Sample(1.2f,0,0,0,0,0,2.f,Bones,&Acting.Posture);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    Transform Head;
    std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
    for (int J=25;J<27;++J)
    {
        auto* M=Bones+J*12;
        for (int I=0;I<4;++I)
        {
            const Vec X{M[I],M[I+4],M[I+8]};
            const Vec V=I<3 ? Head.Rotate(X):Head.Point(X);
            M[I]=V.X; M[I+4]=V.Y; M[I+8]=V.Z;
        }
    }
    std::ofstream Out(Path,std::ios::binary);
    Out.write("WALK",4);
    for (int I=0;I<LayerCount;++I)
        Skin(I==Body ? BodyPart:Rig.Parts[I],Bones,Acting.Closed,[&](size_t,Vec P,Vec N,Vec)
        {
            assert(P.Valid(220) && std::abs(N.Size2()-1)<.0001f);
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    if (!Out.flush()) throw std::runtime_error("pose");
}
int main(int argc,char** argv)
{
    if (argc<3 || argc>4) return 2;
    const fs::path Data=argv[1],Out=argv[2];
    PosadkaGait::Library G;
    Load(G,Data/"runtime/hero.gait");
    std::cout<<"role,slot,vertices,triangles,poses\n";
    for (bool Utug:{false,true})
    {
        Model Rig;
        const std::string Name=Utug ? "utug":"hero";
        Load(Rig,(Utug && argc==4 ? fs::path(argv[3]):Data)/"runtime"/(Name+".rig"));
        if (!Utug) assert(PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig));
        int Slot=0;
        do
        {
            const auto Folder=Out/Name/std::to_string(Slot);
            fs::create_directories(Folder);
            Section Garment;
            if (Slot)
            {
                const std::string Id=Name+"_"+std::to_string(Slot);
                // In a fresh checkout, fill the comparison directory from the actual cook inputs.
                if (fs::exists(Data/"runtime/wardrobe"/(Id+".wear")))
                {
                    const auto Replace=fs::copy_options::overwrite_existing;
                    fs::copy_file(Data/"runtime/wardrobe"/(Id+".wear"),Folder/"body.wear",Replace);
                    for (auto Key:{"body.png","body_n.png"})
                        fs::copy_file(Data/"wardrobe"/Id/Key,Folder/Key,Replace);
                }
                TestPacket(Garment,Utug,Slot,Bytes(Folder/"body.wear"));
            }
            assert(PosadkaUtug::IsWitness(Rig)==Utug);
            const auto& Cloth=Slot ? Garment:Rig.Parts[Body];
            Export(Folder/"pose.bin",Rig,Cloth,G,Utug);
            int Poses=0;
            for (int Hz:{30,60,120}) for (int I=0;I<Hz;++I)
            {
                float M[27*12]{};
                const float Phase=float(I)/Hz;
                const bool Drive=Phase>=.5f;
                G.Sample(Phase,Phase*2,1,Phase<.25f ? 0.f:1.f,0,0,Drive ? Phase*4-3:2,M);
                Skin(Cloth,M,0,[](size_t,Vec P,Vec N,Vec T)
                {
                    assert(P.Valid(240) && std::abs(N.Size2()-1)<.0001f && std::abs(T.Dot(N))<.001f);
                });
                ++Poses;
            }
            std::cout<<Name<<','<<Slot<<','<<Cloth.Rest.size()<<','<<Cloth.Index.size()/3<<','<<Poses<<std::endl;
            Slot=PosadkaWardrobe::Next(Slot);
        } while (Slot);
    }
}
