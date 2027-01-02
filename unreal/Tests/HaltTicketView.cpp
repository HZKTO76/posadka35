// №79. Реквизит и параметры кадра 727 по данным постановки C++.
#include "PosadkaHaltStage.h"
#include "PosadkaHaltBody.h"
#include <iostream>

namespace
{
namespace X=PosadkaHalt;
struct Lamp { X::Site P; float R,G,B,Flux,Range; bool Lobby; };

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
    X::Take V;
    V.Now=X::Phase::After;V.T=4.;V.Clock=29.2;V.Caught=true;V.Pick=3;V.Called=true;
    if (argc==3 && std::string_view(argv[1])=="--piece")
    {
        Piece(V,std::stoi(argv[2]));
        return !std::cout;
    }
    if (argc!=1) return 2;
    const auto Lens=X::Camera(V);
    if (Lens.Cut!=727) return 1;
    std::cout.precision(12);
    const auto XYZ=[](const auto& P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';};
    XYZ(Lens.Eye);XYZ(Lens.Target);std::cout<<Lens.Fov<<'\n';
    for (int I:{X::Cot,X::Ticket,X::TearOff})
    {
        if (!X::Visible(V,I)) return 1;
        std::cout<<I<<' ';XYZ(X::Place(V,I));
        std::cout<<X::Turn(V,I)<<' '<<X::Pitch(V,I)<<'\n';
    }
    int J=0;
    for (const auto& L:X::Lights<Lamp>())
    {
        XYZ(L.P);
        std::cout<<L.R<<' '<<L.G<<' '<<L.B<<' '<<L.Flux*X::Dimmer(V,J++)<<'\n';
    }
}
