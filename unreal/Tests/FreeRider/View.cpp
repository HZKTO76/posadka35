// Two WALK streams in seat-local coordinates followed by the actual phone
// transformed to body space. No UE lighting, clothing swaps or road impulses.
#include "PosadkaDelivery.h"
#include "PosadkaFreeRider.h"
#include "PosadkaHandset.h"
#include "PosadkaTransfer.h"
#include "PosadkaUtug.h"
#include "../WardExport.h"
#include <iostream>
#include <iterator>
#include <string_view>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

template<class T> void ReadData(T& Model,const std::filesystem::path& Path)
{
    std::ifstream F(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(F),{});
    if (!F || !Model.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

int main(int argc,char** argv)
{
    if (argc!=6) return 1;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    const auto Data=std::filesystem::path(argv[1])/"runtime";
    const auto Second=std::filesystem::path(argv[2])/"runtime";
    const bool Driver=std::string_view(argv[3])=="utug";
    const float Time=std::stof(argv[4]);
    const double Angle=std::stod(argv[5]);
    if (!std::isfinite(Angle) || std::abs(Angle)>.74 || !std::isfinite(Time) || Time<0.f) return 2;
    PosadkaGait::Library Gait;
    ReadData(Gait,Data/"hero.gait");
    const auto Phone=PosadkaPassenger::Cruise(!Driver,Time);
    for (bool Rider:{false,true})
    {
        const bool Utug=Rider ? !Driver:Driver;
        PosadkaRig::Model Hero;
        ReadData(Hero,Utug ? Second/"utug.rig":Data/"hero.rig");
        assert(PosadkaUtug::IsWitness(Hero)==Utug);
        auto L=PosadkaDuoPose::State{}.Frame(Time,Utug,true);
        if (Rider) PosadkaPassenger::Focus(Phone,L);
        PosadkaFace::SeatEyes(L,{},Utug,Time);
        if (Rider) PosadkaFace::PassengerEyes(L,Phone);
        std::array<float,27*12> Bones{};
        const float Input=Rider ? 0.f:std::clamp(float(Angle/.62),-1.f,1.f);
        L.Gaze(Hero,Bones.data(),Input);
        Gait.Sample(Time,0,0,0,0,0,Input,Bones.data(),&L.Posture);
        if (Rider)
        {
            PosadkaPassenger::Pose(Phone,Bones.data());
            WardStream(std::cout,Hero,Bones,{},L.Closed,Utug,false);
        }
        else
        {
            PosadkaTransfer::Feed Hands;
            Hands.TakeWheel(Angle,Utug);
            PosadkaTransfer::Pose Grip(Bones.data(),Utug,3.2f*.62f*float(Angle/.62),0,0,Hands.Current);
            WardStream(std::cout,Hero,Bones,{},L.Closed,Utug,false,
                [&](const auto& V,auto& P,auto& N){Grip.Apply(V,P,&N);});
        }
    }
    auto Item=PosadkaStory::Handset::Build();
    const PosadkaPassenger::Mount Mount(Phone);
    for (auto& V:Item.Vertices)
    {
        const auto P=Mount.Point(V.Position[0],V.Position[1],V.Position[2]).UE(100);
        const auto N=(Mount.Forward*V.Normal[0]+Mount.Right*V.Normal[1]+Mount.Up*V.Normal[2]).UE();
        V.Position[0]=P.X-30.f; V.Position[1]=P.Y+36.f; V.Position[2]=P.Z+24.5f;
        V.Normal[0]=N.X; V.Normal[1]=N.Y; V.Normal[2]=N.Z;
    }
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(Item.Vertices.size()),std::uint32_t(Item.Indices.size())};
    static_assert(sizeof(Item.Vertices[0])==36);
    std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    std::cout.write(reinterpret_cast<const char*>(Item.Vertices.data()),Item.Vertices.size()*sizeof(Item.Vertices[0]));
    std::cout.write(reinterpret_cast<const char*>(Item.Indices.data()),Item.Indices.size()*sizeof(Item.Indices[0]));
    return !std::cout;
}
