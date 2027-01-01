// №93. Сохраняем веса после загрузки P35H, положение в мире и матрицы позы.
// 0,6 с на развороте Утюга со скоростью 120 Гц.
#include "PosadkaSurfPose.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

template<class T> static void Load(T& Asset,const std::filesystem::path& Name)
{
    std::ifstream F(Name,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(F),{}};
    assert(F && Asset.Load(Data.data(),Data.size()));
}

int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    using namespace PosadkaSurf;
    PosadkaGait::Library G;
    PosadkaRig::Model Rig;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Rig,std::filesystem::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig);
    std::ofstream Out(argv[3],std::ios::binary);
    for (const auto& A:Rig.Parts[PosadkaRig::Body].Rest)
    {
        Out.write(reinterpret_cast<const char*>(A.Joint),4);
        Out.write(reinterpret_cast<const char*>(A.Weight),4);
    }
    Take V;
    V.Now=PosadkaSummit::Phase::Wave;V.Pick=2;V.WaveEnding=5;V.Pass=true;V.Rhythm=true;
    for (int I=222;I<294;++I)
    {
        V.T=I/120.;V.Clock=31.72+V.T;
        const auto M=Where(V,true);
        float Sample[328]={M.X,M.Y,M.Z,M.Yaw};
        auto* B=Sample+4;
        Pose(V,true,G,Rig,B);
        Out.write(reinterpret_cast<const char*>(Sample),sizeof(Sample));
        if (I%12==6)
        {
            for (int K:{15,19})
            {
                const auto F=Motion::Place(M,Motion::Get(B,K).Point({K==15 ? .095f:-.095f,.08f,0.f}));
                std::printf("%d,%d,%f,%f,%f,%f\n",I,K,M.Yaw,F.X,F.Y,F.Z);
            }
        }
    }
    Out.close();assert(Out);
}
