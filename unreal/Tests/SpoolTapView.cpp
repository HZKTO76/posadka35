// №78. План 706. Дека, клавиша, свет и актёр из одного такта.
#include "PosadkaSpoolStage.h"
#include "PosadkaSpoolSet.h"
#include "PosadkaUtug.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>

namespace
{
namespace fs=std::filesystem;
namespace X=PosadkaSpool;
struct Lamp { X::Site P; float R,G,B,Flux,Range; bool Lobby; };

template<class T> bool Load(T& M,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    return In && M.Load(Bytes.data(),Bytes.size());
}

void Piece(const X::Take& V,int I)
{
    const auto M=X::Set::Piece(V,I);
    const uint32_t Header[]{0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36 && sizeof(M.Indices[0])==4);
    std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),Header[4]*36);
    std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),Header[5]*4);
}

void Frame(const X::Take& V,const PosadkaRig::Model& Rig,const float* Bones)
{
    const auto Lens=X::Camera(V);
    assert(Lens.Cut==706);
    const auto XYZ=[](const auto& P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';};
    XYZ(Lens.Eye);XYZ(Lens.Target);
    std::cout<<Lens.Fov<<' ';
    const auto U=X::Where(V,true);
    XYZ(U);std::cout<<U.Yaw<<' ';
    for (int I:{X::Desk,X::Deck,X::CueKey,X::Supply,X::TakeUp,X::Marker})
    {
        XYZ(X::Place(V,I));
        std::cout<<X::Turn(V,I)<<' '<<X::Pitch(V,I)<<' '<<X::Visible(V,I)<<' ';
    }
    int J=0;
    for (const auto& L:X::Lights<Lamp>())
    {
        XYZ(L.P);
        std::cout<<L.R<<' '<<L.G<<' '<<L.B<<' '<<L.Flux*X::Dimmer(V,J++)<<' ';
    }
    // Та же рабочая площадка и те же вершины кисти, что в SpoolTouch.
    const auto Key=X::Place(V,X::CueKey);
    double Gap=1.e3;
    for (const auto& A:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (A.P.Y<.56f || A.P.Y>.82f || A.P.X<.09f) continue;
        const auto P=PosadkaRig::Bone(Bones,A).Point(A.P).UE(100);
        Gap=std::min(Gap,std::max({std::abs(P.X+U.X-Key.X)-2.21,
            std::abs(P.Y+U.Y-Key.Y)-3.1,P.Z-Key.Z-1.824}));
    }
    std::cout<<10.*Gap<<' '<<10.*(X::KeyZ-Key.Z)<<'\n';
}
}

int main(int argc,char** argv)
{
    if (argc<4) return 2;
    // Те же ввод и шаг 1/120 с, что у первого дубля SpoolReview.
    X::Take V;
    V.Recorded=true;
    V.Cut(X::Phase::Entry);
    for (int I=0;I<2088;++I) V.Advance(1./120,I==1199 ? 1:0,false);
    assert(V.Window() && std::abs(V.T-1.8)<1.e-6);
    if (argc==5 && std::string_view(argv[3])=="--piece")
    {
        Piece(V,std::stoi(argv[4]));
        return !std::cout;
    }
    if (argc!=4 || std::string_view(argv[3])!="--mesh") return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    if (!Load(Gait,fs::path(argv[1])/"runtime/hero.gait") ||
        !Load(Rig,fs::path(argv[2])/"runtime/utug.rig") ||
        !PosadkaUtug::IsWitness(Rig) || !PosadkaOral::Fit(Rig,true)) return 1;
    std::cout.precision(10);
    for (int I=0;I<=64;++I)
    {
        if (I>0) V.Advance(1./120,0,I==1);
        if (I%4) continue;
        assert(!I || (V.Caught && std::abs(V.Hit-1.8)<1.e-6));
        std::array<float,27*12> B{};
        const auto Cue=X::Face(V,true);
        const float Blink=X::Pose(V,true,Gait,Rig,B.data());
        Frame(V,Rig,B.data());
        WardStream(std::cout,Rig,B,Cue,Cue.Lids(Blink),true,false);
    }
    return !std::cout;
}
