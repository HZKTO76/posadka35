// №90. Два соседних кадра Царёва на переходе со звонка к прослушиванию.
#include "PosadkaPardonScene.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>

namespace
{
namespace fs=std::filesystem;
namespace X=PosadkaPardon;
struct Lamp { X::Point P; float R,G,B,Flux,Range; bool Lobby; };

template<class T> bool Load(T& M,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    return In && M.Load(Bytes.data(),Bytes.size());
}

void Piece(int I)
{
    const auto M=X::Part(I);
    const uint32_t Header[]{0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36 && sizeof(M.Indices[0])==4);
    std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),Header[4]*36);
    std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),Header[5]*4);
}

void Frame(const X::Take& V)
{
    const auto XYZ=[](const auto& P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';};
    const auto A=X::Where(V,false);
    XYZ(A);std::cout<<A.Yaw<<' ';
    for (int I:{X::Phone,X::Playback,X::Cursor,X::Lawyer})
    {
        const auto Q=X::Motion<X::Frame>(V,I);
        XYZ(Q.P);
        std::cout<<Q.Yaw<<' '<<Q.Pitch<<' '<<X::Visible(V,I)<<' ';
    }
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
    if (argc==4 && std::string_view(argv[2])=="--piece")
    {
        Piece(std::stoi(argv[3]));
        return !std::cout;
    }
    if (argc!=3 || std::string_view(argv[2])!="--mesh") return 2;
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig;
    if (!Load(Gait,fs::path(argv[1])/"runtime/hero.gait") ||
        !Load(Rig,fs::path(argv[1])/"runtime/hero.rig") ||
        !PosadkaOral::Fit(Rig,false)) return 1;

    X::Take V;
    V.Now=X::Phase::Call;V.Rescue=4;V.Roma=true;
    constexpr int Hz=60,End=18*Hz;
    for (int I=0;I<=End;++I)
    {
        if (I) V.Advance(1./Hz,0,false);
        if (I<End-1) continue;
        assert(V.Now==(I==End ? X::Phase::Scan:X::Phase::Call));
        std::array<float,27*12> B{};
        const auto Cue=X::Face(V,false);
        const float Blink=X::Pose(V,false,Gait,Rig,B.data());
        Frame(V);
        WardStream(std::cout,Rig,B,Cue,Cue.Lids(Blink),false,false);
    }
    return !std::cout;
}
