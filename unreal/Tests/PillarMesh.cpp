// Левый борт 21214. Локальная реакция кузова без движения шасси, 300 мс.
#include "ImpactMesh.h"
#include "../Source/PosadkaBake/Private/P35Niva.h"
#include "../Source/Posadka35/PosadkaMirror.h"
#include <memory>

int main(int Argc,char** Argv)
{
    namespace fs=std::filesystem;
    namespace N=PosadkaBake::Niva;
    using namespace ImpactMesh;
    if (Argc!=4) throw std::runtime_error("PillarMesh stock_dir split_mirror_dir output_dir");
    const fs::path Stock(Argv[1]),Split(Argv[2]),Output(Argv[3]);
    auto Car=std::make_unique<PosadkaDamage::Bodies>();
    if (!Car->Load(1,DebrisFixture::Read("Content/PosadkaData/runtime/klassik.soft")) || !Car->Select(1,17))
        throw std::runtime_error("21214");
    constexpr double X=N::Pillar,Speed=7.;
    const Point Upper{X,-std::lerp(78.5,65.,.75),std::lerp(N::Belt,N::Gutter,.75)};
    const Point Middle{X,-N::Car::Width(X,76.)+.68,76.},Lower{X,-78.57,35.};
    const Point Sites[]={Upper,Middle,Lower};
    const std::string Names[]={"high","door","sill"};
    std::cout<<"case,speed_mps,hit_cm,applied_cm,sill_mm,door_mm,upper_mm,broken_beams,door_mask,mode\n";
    for (int Case=0;Case<3;++Case) for (bool After:{false,true})
    {
        const std::string Name=Names[Case]+(After ? "_after" : "_before");
        const auto Dest=Output/Name;
        fs::create_directories(Dest);
        Car->Repair();
        auto& Body=Car->Shell();
        auto& Parts=Car->Panels();
        const auto P=Sites[Case];
        // До изменения MoveSwept ограничивал Z относительно центра бокса 86,5 см.
        const double Height=After ? P.Z : std::clamp(P.Z,47.5,101.5);
        const Vec At=Vec{-P.Y,Height,P.X}*.01,In{-1.,0.,0.};
        const double Half=After ? .09 : 0.;
        if (!Body.Hit(At,In,Speed,.18,0.,Half)) throw std::runtime_error("impact");
        Parts.Hit(7,At,In,Speed,.18,0.,Half);
        for (int Step=0;Step<36;++Step)
        {
            if (Body.Active()) Body.Step(PosadkaDrive::StepTime);
            if (Parts.Active() || Parts.HasDebris()) Parts.Step(PosadkaDrive::StepTime,Body,{});
        }
        if (!Car->Refresh()) throw std::runtime_error("grid");
        Field Core,Scratch;
        const auto& Shared=Car->CommitFoundation(Core);
        for (int K:{0,10,12})
        {
            Pose T{};
            const auto* Grid=&Shared;
            if (K)
            {
                const int I=K-2;
                T=Parts.Get(I,{});
                if (const auto* Frozen=Parts.Frozen(I)) Grid=Frozen;
                else if (Parts.BuildLive(I,Car->Grid,Scratch)) Grid=&Scratch;
            }
            const auto File="klassik_"+std::to_string(K)+".p35";
            Mesh((K==10 ? Split : Stock)/File,Dest/File,Grid,T);
        }
        const PosadkaMirror::Mount Head;
        auto M=Head.Render(-1,Head.Deflection(-1,Parts,Car->Grid));
        PosadkaLampPose::Compose(M,Parts.Get(8,{}));
        Mesh(Split/"niva_mirror_l.p35",Dest/"niva_mirror_l.p35",nullptr,M);
        std::cout<<Name<<','<<Speed<<','<<P.Z<<','<<Height<<','<<Shared.At(Lower).Y*10.<<','
                 <<Shared.At(Middle).Y*10.<<','<<Shared.At(Upper).Y*10.<<','<<Body.BrokenBeams()<<','
                 <<Parts.Broken(8)<<','<<Parts.Get(8,{}).Mode<<'\n';
    }
}
