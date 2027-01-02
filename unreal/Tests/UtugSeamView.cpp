// Контрольные позы брюк Утюга из игрового P35H, без перемещения корня.
#include "../Source/Posadka35/PosadkaWarmStage.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
namespace R=PosadkaRig;
namespace W=PosadkaWarm;

template<class T> void Load(T& Object,const std::filesystem::path& File)
{
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(Input),{}};
    if (!Input || !Object.Load(Data.data(),Data.size())) throw std::runtime_error(File.string());
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    PosadkaGait::Library G;
    R::Model Pilot;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Pilot,std::filesystem::path(argv[2])/"runtime/utug.rig");
    if (!PosadkaUtug::IsWitness(Pilot)) return 2;
    float Bones[27*12]{};
    for (int Shot=0;Shot<3;++Shot)
    {
        if (Shot==2)
        {
            W::Take V;
            V.Cut(W::Phase::Watch);
            V.Draft=3;
            V.T=339./120.;
            W::Pose(V,true,G,Pilot,Bones);
        }
        else
        {
            const float T=(Shot ? 82.f:31.f)/120.f;
            const float Phase=T*(Shot ? 550.f:200.f)/PosadkaGait::Library::StrideCm(float(Shot));
            G.Sample(T,Phase,1.f,float(Shot),0.f,0.f,2.f,Bones);
        }
        std::cout.write("WALK",4);
        for (const auto& Part:Pilot.Parts)
            R::Skin(Part,Bones,0.f,[](size_t,R::Vec At,R::Vec Normal,R::Vec)
            {
                std::cout.write(reinterpret_cast<const char*>(&At),sizeof(At));
                std::cout.write(reinterpret_cast<const char*>(&Normal),sizeof(Normal));
            });
    }
    return !std::cout;
}
