// №79. Подход к койке, выход за врачом и передача билета. Изображение из игровых сеток, один такт у камеры и актёров.
#include "PosadkaHaltStage.h"
#include "PosadkaHaltBody.h"
#include "PosadkaUtug.h"
#include "WardExport.h"
#include <iostream>
#include <iterator>

namespace
{
namespace X=PosadkaHalt;
struct Lamp { X::Site P; float R,G,B,Flux,Range; bool Lobby; };

template<class T> bool Load(T& M,const std::filesystem::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
    return In && M.Load(Bytes.data(),Bytes.size());
}

void Piece(const X::Take& V,int I)
{
    const auto M=X::Part(V,I);
    const uint32_t Header[]{0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36 && sizeof(M.Indices[0])==4);
    std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),Header[4]*36);
    std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),Header[5]*4);
}
}

int main(int argc,char** argv)
{
    if (argc<6) return 2;
    X::Take V;
    V.Cut(X::Phase::Entry);
    const bool Entry=std::string_view(argv[5])=="--entry";
    if (!Entry)
    {
        // Вариант 1 в HaltReview. Выбор на отметке 14 с, E на 10,2 с.
        for (int I=0;I<1680;++I) V.Advance(1./120.,I==1679 ? 1:0,I==1224);
        if (V.Now!=X::Phase::Source || !V.Caught || V.Pick!=1) return 1;
    }
    if (std::string_view(argv[5])=="--lamps")
    {
        std::cout<<X::Lights<Lamp>().size()<<'\n';
        return 0;
    }
    if (std::string_view(argv[5])=="--count")
    {
        std::cout<<int(X::Total)<<'\n';
        return 0;
    }
    if (argc==7 && std::string_view(argv[5])=="--piece")
    {
        Piece(V,std::stoi(argv[6]));
        return !std::cout;
    }
    const bool Paper=std::string_view(argv[5])=="--paper";
    const bool Detail=Entry || Paper || std::string_view(argv[5])=="--door";
    if ((Detail && argc<7) || std::string_view(argv[Detail ? 6:5])!="--mesh") return 2;
    const int Start=std::stoi(argv[3]),End=std::stoi(argv[4]);
    if (Start<0 || End<Start || (Entry ? End>=X::Seconds*V.Parts()*120:Paper ? End>=480:End>1860)) return 2;
    if (Paper)
    {
        // От начала Source до первого такта After в плане 1 прошло 15,5 с.
        // Проводим обе фазы, чтобы сохранить накопленные часы и позы.
        for (int I=0;I<1860;++I)
        {
            if (V.Now==X::Phase::After) return 1;
            V.Advance(1./120.,0,false);
        }
        if (V.Now!=X::Phase::After || V.T!=0.) return 1;
    }
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    namespace fs=std::filesystem;
    if (!Load(Gait,fs::path(argv[1])/"runtime/hero.gait") ||
        !Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig") ||
        !Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig") ||
        !PosadkaOral::Fit(Rig[0],false) || !PosadkaOral::Fit(Rig[1],true) ||
        !PosadkaUtug::IsWitness(Rig[1])) return 1;
    const auto XYZ=[](const auto& P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';};
    std::cout.precision(10);
    for (int I=0;I<=End;++I)
    {
        if (I) V.Advance(1./120.,0,false);
        if (I<Start || (I-Start)%(Detail ? 8:16)) continue;
        const auto Lens=X::Camera(V);
        std::cout<<I<<' '<<Lens.Cut<<' ';
        XYZ(Lens.Eye);XYZ(Lens.Target);
        std::cout<<Lens.Fov<<' ';
        for (int K=0;K<X::Total;++K)
        {
            XYZ(X::Place(V,K));
            std::cout<<X::Turn(V,K)<<' '<<X::Pitch(V,K)<<' '<<X::Visible(V,K)<<' ';
        }
        int J=0;
        for (const auto& L:X::Lights<Lamp>())
        {
            XYZ(L.P);
            std::cout<<L.R<<' '<<L.G<<' '<<L.B<<' '<<L.Flux*X::Dimmer(V,J++)<<' ';
        }
        for (bool U:{false,true})
        {
            const auto M=X::Where(V,U);
            XYZ(M);std::cout<<M.Yaw<<' ';
        }
        std::cout<<'\n';
        for (bool U:{false,true})
        {
            std::array<float,27*12> B{};
            const auto Cue=X::Face(V,U);
            const float Blink=X::Pose(V,U,Gait,Rig[U],B.data());
            WardStream(std::cout,Rig[U],B,Cue,Cue.Lids(Blink),U,false);
        }
    }
    return !std::cout;
}
