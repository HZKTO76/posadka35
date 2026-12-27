// c++ -std=c++20 -O2 unreal/Tests/Cabin.cpp -o cabin && node tools/test/unreal-cabin.mjs ./cabin
#include "../Source/Posadka35/PosadkaCabin.h"
#include "../Source/Posadka35/PosadkaFleet.h"
#include "../Source/Posadka35/PosadkaGait.h"
#include "../Source/Posadka35/PosadkaRig.h"
#include "../Source/Posadka35/PosadkaTraffic.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using PosadkaFleet::Cabin;
using PosadkaFleet::Point;

static std::vector<std::uint8_t> Read(const std::string& Path)
{
    std::ifstream Stream(Path,std::ios::binary);
    assert(Stream);
    return {std::istreambuf_iterator<char>(Stream),{}};
}

int main(int ArgC,char** ArgV)
{
    static_assert(&Cabin(-1)==&Cabin(0) && &Cabin(7)==&Cabin(0));
    constexpr int Count=int(PosadkaDrive::Fleet.size());
    static_assert(Count==7);
    const std::string Base=(ArgC>1 ? ArgV[1] : std::string("unreal/Content/PosadkaData/runtime"))+"/hero.";
    const auto Rig=Read(Base+"rig"), Gait=Read(Base+"gait");
    PosadkaRig::Model Hero;
    PosadkaGait::Library Motion;
    assert(Hero.Load(Rig.data(),Rig.size()) && Motion.Load(Gait.data(),Gait.size()));
    float Top=0;
    double Distance[Count]{};
    // Поза водителя одна. Для каждой модели проверяем высоту головы и обе кисти на ободе.
    for (int Frame=0;Frame<=32;++Frame)
    {
        const float T=.1f*Frame,Steer=Frame/16.f-1.f;
        float Bones[27*12]{};
        Motion.Sample(T,0,0,0,0,0,Steer,Bones);
        Hero.Gaze(Bones,T,Steer);
        double Nearest[Count][2];
        for (auto& Pair:Nearest) Pair[0]=Pair[1]=100.;
        for (const auto L:{PosadkaRig::Hair,PosadkaRig::Body})
        {
            const auto& Section=Hero.Parts[L];
            PosadkaRig::Skin(Section,Bones,0,[&](std::size_t N,PosadkaRig::Vec P,auto,auto)
            {
                Top=std::max(Top,P.Z);
                const auto& V=Section.Rest[N];
                if (L!=PosadkaRig::Body) return;
                const auto Bone=V.Joint[0];
                if (Bone!=7 && Bone!=8 && Bone!=11 && Bone!=12 && Bone<21) return;
                for (int I=0;I<Count;++I)
                {
                    const auto& Car=Cabin(I);
                    const double X=P.X+Car.Driver.X-Car.Pivot.X, Y=P.Y+Car.Driver.Y-Car.Pivot.Y;
                    const double Z=P.Z+Car.Driver.Z-Car.Pivot.Z;
                    const double Along=std::cos(.42)*X+std::sin(.42)*Z;
                    const double Across=std::cos(.42)*Z-std::sin(.42)*X;
                    auto& D=Nearest[I][V.P.X<0];
                    D=std::min(D,std::hypot(std::hypot(Across,Y)-18.2,Along));
                }
            });
        }
        for (int I=0;I<Count;++I) Distance[I]=std::max({Distance[I],Nearest[I][0],Nearest[I][1]});
    }
    const auto Print=[](Point P){std::cout<<' '<<P.X<<' '<<P.Y<<' '<<P.Z;};
    for (int I=0;I<Count;++I)
    {
        const auto& C=Cabin(I);
        assert(std::string(C.Id)==PosadkaDrive::Fleet[I].Type);
        assert(C.CenterZ-C.Extent.Z==24. && C.Parked.Z*2>C.CenterZ+C.Extent.Z);
        assert(C.CameraArm>C.Parked.X*2. && C.CameraZ<C.Parked.Z*2.);
        assert(Distance[I]<2.3);
        // Продольное, боковое и перпендикулярное сближение на границе буфера трафика.
        PosadkaTraffic::Occupant Player{0,0,0,0,0,false,C.TrafficLength,C.TrafficWidth};
        for (double Delta:{-.001,.001})
        {
            Player.X=2.34+C.TrafficLength+Delta;
            Player.Y=Player.Heading=0.;
            assert(PosadkaTraffic::Touch({},Player)==(Delta<0));
            Player.X=0.;
            Player.Y=.95+C.TrafficWidth+Delta;
            assert(PosadkaTraffic::Touch({},Player)==(Delta<0));
            Player.Heading=std::acos(-1.)*.5;
            Player.Y=.95+C.TrafficLength+Delta;
            assert(PosadkaTraffic::Touch({},Player)==(Delta<0));
        }
        std::cout<<C.Id;
        for (Point P:{C.Driver,C.Pivot,C.Extent,C.Parked,C.Light,C.Tail}) Print(P);
        std::cout<<' '<<C.CenterZ<<' '<<C.CameraArm<<' '<<C.CameraZ<<' '<<C.TrafficLength<<' '
                 <<C.TrafficWidth<<' '<<Top+C.Driver.Z<<' '<<Distance[I]<<'\n';
    }
}
