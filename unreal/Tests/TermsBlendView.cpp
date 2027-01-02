// №92. Две пары локальных сеток WALK без промежуточных файлов.
#include "PosadkaTermsPose.h"
#include "PosadkaUtug.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>

namespace fs=std::filesystem;
namespace X=PosadkaTerms;

template<class T> bool Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    return In && M.Load(Data.data(),Data.size());
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    if (!Load(Gait,fs::path(argv[1])/"runtime/hero.gait") ||
        !Load(Rig,fs::path(argv[2])/"runtime/utug.rig") ||
        !PosadkaUtug::IsWitness(Rig) || !PosadkaOral::Fit(Rig,true)) return 1;

    // Как в TermsPose, первая ветка передачи ключей.
    PosadkaClash::Take Start;
    Start.Game.FirstUtug=true;
    Start.Game.Now=PosadkaBend::Phase::Done;
    Start.Clock=16.9;Start.T=1.8;Start.Grip=5.66;Start.Pull=9.6;
    Start.Live=true;
    PosadkaChapters::Reading Book;
    Book.Page=92;Book.Choice[91]=3;
    X::Take V;
    V.Begin(Start,Book);
    for (int Tick:{0,14})
    {
        for (int I=0;I<Tick;++I) V.Advance(.01);
        assert(std::abs(V.Clock-.01*Tick)<1.e-6);
        std::array<float,27*12> Pose{};
        const float Blink=X::Pose(V,1,Gait,Rig,Pose.data());
        for (const auto& Cue:{X::RoadFace(V,1),X::Face(V,1)})
        {
            // WardStream переводит кости глаз в координаты модели.
            auto B=Pose;
            WardStream(std::cout,Rig,B,Cue,Cue.Lids(Blink),true,false);
        }
    }
    return !std::cout;
}
