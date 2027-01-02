// №87. Экспорт плана 858/859 и опоры при уходе. Крупности только на пса.
#include "PosadkaRoccoScene.h"
#include "PosadkaPlayout.h"
#include <iostream>
#include <string_view>

namespace
{
namespace X=PosadkaRocco;
struct Lamp { X::Point P; double R,G,B,Flux,Range; bool Lobby; };
void XYZ(X::Point P){std::cout<<P.X<<' '<<P.Y<<' '<<P.Z<<' ';}
void Frame(const X::Take& V,int I,bool Legs)
{
    const auto Lens=X::Camera(V);
    std::cout<<I<<' '<<Lens.Cut<<' ';
    if (Legs)
    {
        // Обе камеры остаются на одной отметке, чтобы видеть опорный след.
        XYZ({185.,-210.,50.});XYZ({185.,40.,44.});std::cout<<62.<<' ';
    }
    else
    {
        XYZ(Lens.Eye);XYZ(Lens.Target);std::cout<<Lens.Fov<<' ';
    }
    for (int K=0;K<X::Total;++K)
    {
        const auto M=X::Motion<X::Dog::Transform>(V,K);
        XYZ(M.At);std::cout<<M.Yaw<<' '<<M.Pitch<<' '<<X::Visible(V,K)<<' ';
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
    if (argc==3 && std::string_view(argv[1])=="--piece")
    {
        const int I=std::stoi(argv[2]);
        if (I<0 || I>=X::Total) return 2;
        const auto M=X::Part(I);
        const uint32_t Header[]{0x4d353350,1,1,1,uint32_t(M.Vertices.size()),uint32_t(M.Indices.size())};
        static_assert(sizeof(M.Vertices[0])==36 && sizeof(M.Indices[0])==4);
        std::cout.write(reinterpret_cast<const char*>(Header),sizeof(Header));
        std::cout.write(reinterpret_cast<const char*>(M.Vertices.data()),Header[4]*36);
        std::cout.write(reinterpret_cast<const char*>(M.Indices.data()),Header[5]*4);
        return !std::cout;
    }
    if (argc==2 && std::string_view(argv[1])=="--counts")
    {
        std::cout<<X::Total<<' '<<X::Lights<Lamp>().size()<<'\n';return 0;
    }
    if (argc!=2 || std::string_view(argv[1])!="--mesh") return 2;
    X::Take V;
    V.Pick=3;V.Signal=7;V.Cut(X::Phase::Source);V.Clock=14.;
    PosadkaPlayout::Tail Tail;
    Tail.Arm(9.);
    std::cout.precision(12);
    int Index=0;
    for (int I=0;I<17*120;++I)
    {
        // 120 Гц симуляция, два фрагмента по 1,2 с, каждый четвёртый такт.
        const int K=I-1020,L=I-1810;
        if (K>=0 && K<144 && K%4==0) Frame(V,Index++,false);
        if (L>=0 && L<144 && L%4==0) Frame(V,Index++,true);
        const float Dt=1.f/120.f,Step=Tail.Step(V.T,Dt);
#ifdef P35_BEFORE_ROCCO
        V.Advance(Step,0,false);
#else
        V.Playout(Dt,Step,0,false);
#endif
    }
    return Index==72 && std::cout ? 0:1;
}
