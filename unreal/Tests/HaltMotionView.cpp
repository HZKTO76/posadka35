// №79. Возврат Царёва из финальной паузы по Tab.
#include "PosadkaHaltStage.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>

namespace
{
namespace fs=std::filesystem;
namespace X=PosadkaHalt;
struct Lamp { X::Site P; float R,G,B,Flux,Range; bool Lobby; };

template<class T> bool Load(T& M,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    return In && M.Load(Bytes.data(),Bytes.size());
}

void Frame(const X::Take& V)
{
    const auto XYZ=[](const auto& P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';};
    const auto A=X::Where(V,false);
    XYZ(A);std::cout<<A.Yaw<<' ';
    int J=0;
    for (const auto& L:X::Lights<Lamp>())
    {
        XYZ(L.P);
        std::cout<<L.R<<' '<<L.G<<' '<<L.B<<' '<<L.Flux*X::Dimmer(V,J++)<<' ';
    }
    std::cout<<'\n';
}
}

int main(int argc,char** argv)
{
    if (argc!=3 || std::string_view(argv[2])!="--mesh") return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    if (!Load(Gait,fs::path(argv[1])/"runtime/hero.gait") ||
        !Load(Rig,fs::path(argv[1])/"runtime/hero.rig") ||
        !PosadkaOral::Fit(Rig,false)) return 1;

    X::Take V;
    V.Cut(X::Phase::Entry);
    // Как в HaltReturn, вариант 1 при 60 Гц, ответ на первом такте выбора.
    constexpr double Dt=1./60;
    for (int Tick=0;Tick<60*60 && !V.Ready();++Tick)
        V.Advance(Dt,V.Now==X::Phase::Choice ? 1:0,V.Window());
    assert(V.Ready() && V.Caught && V.Pick==1);
    for (int Tick=-1;Tick<=48;++Tick)
    {
        if (Tick>=0) V.Advance(Dt,0,false,Tick==0);
        if (Tick>0 && Tick<48) continue;
        assert(Tick<0 || (V.Now==X::Phase::Choice && std::abs(V.T-Tick*Dt)<1.e-6));
        std::array<float,27*12> B{};
        const auto Cue=X::Face(V,false);
        const float Blink=X::Pose(V,false,Gait,Rig,B.data());
        Frame(V);
        WardStream(std::cout,Rig,B,Cue,Cue.Lids(Blink),false,false);
    }
    return !std::cout;
}
