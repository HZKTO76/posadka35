// ThumbGrip DATA UTUG. Расстояние между ближайшими вершинами больших
// пальцев во время перехвата. Контакт с ободом проверяет SteeringGrip.
#include "PosadkaGait.h"
#include "PosadkaTransfer.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using PosadkaRig::Vec;
std::vector<uint8_t> Read(const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}

void Check(const PosadkaGait::Library& Gait,const char* Folder,bool Utug)
{
    const char* Name=Utug ? "utug":"hero";
    const auto Bytes=Read(std::filesystem::path(Folder)/"runtime"/(std::string(Name)+".rig"));
    PosadkaRig::Model Model;
    assert(Model.Load(Bytes.data(),Bytes.size()));
    const auto& Body=Model.Parts[PosadkaRig::Body];
    std::vector<Vec> Thumb[2];
    for (int Sign:{-1,1})
    {
        float Nearest=1000.f;
        int Closest=0;
        for (int Step=0;Step<=370;++Step)
        {
            const float Steer=Sign*Step*.002f;
            float Bones[324]{};
            Gait.Sample(0,0,0,0,0,0,std::clamp(Steer/.62f,-1.f,1.f),Bones);
            const PosadkaTransfer::Pose Pose(Bones,Utug,3.2f*Steer);
            for (auto& Side:Thumb) Side.clear();
            PosadkaRig::Skin(Body,Bones,0,[&](size_t I,Vec P,Vec,Vec)
            {
                const auto& V=Body.Rest[I];
                const int Joint=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
                if (Joint!=23 && Joint!=24) return;
                Pose.Apply(V,P);
                assert(P.Valid(300.f));
                Thumb[Joint-23].push_back(P);
            });
            assert(Thumb[0].size()>20 && Thumb[1].size()>20);
            float Dist2=1.e6f;
            for (Vec A:Thumb[0]) for (Vec B:Thumb[1]) Dist2=std::min(Dist2,(A+B*(-1.f)).Size2());
            const float Gap=10.f*std::sqrt(Dist2);
            if (Gap<Nearest) {Nearest=Gap; Closest=Step;}
            if (Step==60 || Step==115)
                std::printf("%s,frame,%.3f,%.4f\n",Name,Steer,Gap);
        }
        std::printf("%s,min,%.3f,%.4f\n",Name,Sign*Closest*.002f,Nearest);
#ifndef P35_BEFORE
        assert(Nearest>20.f && Nearest<55.f);
#endif
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const auto Bytes=Read(std::filesystem::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    assert(Gait.Load(Bytes.data(),Bytes.size()));
    std::puts("actor,sample,steer_rad,thumb_gap_mm");
    Check(Gait,argv[1],false);
    Check(Gait,argv[2],true);
}
