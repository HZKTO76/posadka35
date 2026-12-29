// Standalone check of the actual P35H v2 mesh and the runtime blink/gaze path.
// From unreal/: Kasper path/to/runtime/kasper.rig Saved/KasperPoses [Saved/Contact.bin]
#include "../Source/Posadka35/PosadkaRig.h"
#include "../Source/Posadka35/PosadkaKasperSeat.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
namespace fs=std::filesystem;
using namespace PosadkaRig;
static void Check(bool OK)
{
    if(!OK) throw std::runtime_error("Kasper regression");
}
int main(int Argc,char** Argv)
{
    const bool Seated=Argc==5 && std::strcmp(Argv[3],"--seated")==0;
    const bool Phase=Argc==5 && std::strcmp(Argv[3],"--phase")==0;
    if(Argc!=3 && Argc!=4 && !Seated && !Phase) return 2;
    // Single-pose comparisons keep the same neutral gaze in every exposure.
    float Weight=0.f;
    if(Phase)
    {
        size_t End=0;
        Weight=std::stof(Argv[4],&End);
        Check(!Argv[4][End] && Weight>=0.f && Weight<=1.f);
    }
    std::ifstream Input(Argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    Model M;
    Check(M.Load(Bytes.data(),Bytes.size()));
    if(Seated)
    {
        std::ifstream Stream(Argv[4],std::ios::binary);
        std::vector<uint8_t> Pose{std::istreambuf_iterator<char>(Stream),{}};
        Check(PosadkaKasper::Seat::Apply(M,Pose.data(),Pose.size()));
    }
    size_t Total=0,Triangles=0;
    for(const auto& S:M.Parts)
    {
        Total+=S.Rest.size();
        Triangles+=S.Index.size()/3;
        std::cout<<"vertices "<<S.Rest.size()<<" faces "<<S.Index.size()/3<<" keys "<<S.Blink.size()<<'\n';
    }
    std::cout<<"P35H "<<Bytes.size()<<" bytes "<<Total<<" vertices "<<Triangles<<" faces\n"<<std::flush;
    const fs::path Out=Argv[2];
    fs::create_directories(Out);
    for(int Step=0;Step<=(Phase ? 0 : 8);++Step)
    {
        const float Closed=Phase ? Weight : float(Step)/8.f;
        float Bones[27*12]{};
        M.Gaze(Bones,Step==0 || Step==8 ? 0.f : .91f*Step,2,true);
        std::ofstream Stream;
        const bool Capture=Step==0 || Step==8;
        if(Capture)
        {
            Stream.open(Out/(Step==0 ? "neutral.bin" : "closed.bin"),std::ios::binary);
            Stream.write("WALK",4);
        }
        size_t Sampled=0;
        for(int L=0;L<LayerCount;++L)
        {
            const auto& S=M.Parts[L];
            Skin(S,L==Eyes ? Bones : nullptr,Closed,[&](size_t I,Vec P,Vec N,Vec T)
            {
                Check(I<S.Rest.size() && P.Valid(250) && std::abs(N.Size2()-1)<.0001f &&
                      std::abs(T.Size2()-1)<.0001f && std::abs(T.Dot(N))<.001f);
                ++Sampled;
                if(Capture)
                {
                    Stream.write(reinterpret_cast<const char*>(&P),sizeof(P));
                    Stream.write(reinterpret_cast<const char*>(&N),sizeof(N));
                }
            });
        }
        Check(Sampled==Total);
        if(Capture)
        {
            Stream.close();
            Check(Stream.good());
        }
    }
    if(Argc==4)
    {
        // Store the actual UE-space face stream for a denser contact test.
        std::ofstream Sweep(Argv[3],std::ios::binary);
        Check(Sweep.good());
        for(int Step=0;Step<=32;++Step)
        {
            Skin(M.Parts[Face],nullptr,float(Step)/32.f,[&](size_t,Vec P,Vec N,Vec)
            {
                Sweep.write(reinterpret_cast<const char*>(&P),sizeof(P));
                Sweep.write(reinterpret_cast<const char*>(&N),sizeof(N));
            });
        }
        Sweep.close();
        Check(Sweep.good());
    }
    Model Short;
    Check(!Short.Load(Bytes.data(),Bytes.size()-1));
    std::cout<<"Kasper OK ("<<(Phase ? 1 : 9)<<" poses)\n";
}
