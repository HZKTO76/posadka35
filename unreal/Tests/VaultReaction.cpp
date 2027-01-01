// №93. Вход в воду, направление глаз и вынос руки относительно плеча.
// Высота всплеска и время закрытия век задаются игровыми позами.
#include "PosadkaSurfPose.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace
{
using namespace PosadkaSurf;
using namespace PosadkaSurf::Motion;
template<class T> void Load(T& Mesh,const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    assert(In && Mesh.Load(Bytes.data(),Bytes.size()));
}
void Read(const PosadkaGait::Library& G,const PosadkaRig::Model& Rig,int Hz,bool Sync,bool Before)
{
    Take V;
    V.Now=PosadkaSummit::Phase::Wave;V.Pick=2;V.WaveEnding=5;V.Rhythm=Sync;
    double Reach=0.,Error=0.,Lids=0.,Delta=0.;
    int Frames=0,Passes=0;
    for (double Wait:{0.,.63,2.94,7.21,11.48,15.7,2506.25})
    {
        ++Passes;
        for (int I=5*Hz;I<=7*Hz;++I)
        {
            V.T=double(I)/Hz;V.Clock=19.5+Wait+V.T;
            if (V.T<5.92 || V.T>6.16) continue;
            float B[324]{};
            const auto M=Where(V,true);
            const auto Closed=Pose(V,true,G,Rig,B);
            const auto At=[&](int K,Vec P){return Place(M,Get(B,K).Point(P));};
            const auto Eye=Get(B,25);
            const auto Center=Eye.Point(Rig.Centers[0]);
            const auto Origin=At(4,Center);
            const auto Look=(At(4,Center+Eye.Rotate({0,0,1}))+Origin*(-1)).Unit();
            const Vec Water{90,509.32f,-635};
            const auto Aim=(Water+Origin*(-1)).Unit();
            const auto Shoulder=At(5,{.1803f,1.383f,-.005f});
            const auto Hand=At(21,{.1673f,.6914f,-.0081f});
            const float Miss=std::acos(std::clamp(Look.Dot(Aim),-1.f,1.f))/PosadkaTerms::Players::Rad;
            Reach+=Hand.X-Shoulder.X;
            Error+=Miss;
            Lids=std::max(Lids,double(Closed));
            ++Frames;
        }
    }
    // Разность односторонних производных в см/с. Учитываем точность float
    // и участок сильного торможения в первые доли секунды под водой.
    for (bool Friend:{false,true})
    {
        const double Hit=Friend ? 6.53:5.76;
        const auto P=[&](double T)
        {
            V.T=T;
            const auto M=Where(V,Friend);
            return Vec{M.X,M.Y,M.Z};
        };
        constexpr double Step=.001;
        const auto Mid=P(Hit);
        const auto D=(P(Hit+Step)+P(Hit-Step)+Mid*(-2))*(1.f/Step);
        Delta=std::max(Delta,std::sqrt(double(D.Size2())));
    }
    assert(Frames>Hz && Passes==7);
    std::printf("%d,%d,%d,%d,%.3f,%.3f,%.4f,%.3f\n",Hz,Sync,Passes,Frames,Reach/Frames,Error/Frames,Lids,Delta);
    std::fflush(stdout);
    if (Before) return;
    assert(Reach/Frames>42. && Error/Frames<2. && Lids<.01);
    assert(Delta<3.1);
}
}
int main(int argc,char** argv)
{
    assert(argc==3 || (argc==4 && std::string_view(argv[3])=="--baseline"));
    PosadkaGait::Library G;
    PosadkaRig::Model Rig;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Rig,std::filesystem::path(argv[2])/"runtime/utug.rig");
    BridgeRig(Rig);
    std::puts("hz,beat,runs,frames,left_cm,miss_deg,lids_max,entry_delta_cm_s");
    for (int Hz:{30,60,120}) for (bool Sync:{false,true}) Read(G,Rig,Hz,Sync,argc==4);
}
