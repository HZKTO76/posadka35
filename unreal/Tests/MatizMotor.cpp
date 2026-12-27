// c++ -std=c++20 -O2 unreal/Tests/MatizMotor.cpp -o /tmp/f8cv && /tmp/f8cv
#include "../Source/PosadkaBake/Private/P35MatizMotor.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
std::size_t Inspect(int Panel)
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    assert(MatizMotor::Build(Panel,Parts,Storage));
    if (Panel>0 && Panel!=4) { assert(Parts.empty() && Storage.empty()); return 0; }
    assert(Parts.size()==1 && Storage.size()==1 && Parts[0].Material==1);
    const auto& Mesh=Storage.front();
    const auto Count=Mesh.Indices.size()/3;
    const auto Read=[&](std::size_t I){return Mesh.Vertices.at(Mesh.Indices.at(I));};
    int Intake[3]{},Wires[3]{},Rear[2]{},Bad=0;
    for (std::size_t K=0;K<Mesh.Indices.size();K+=3)
    {
        const auto A=Niva::Point(Read(K));
        const auto Face=(Niva::Point(Read(K+1))-A).Cross(Niva::Point(Read(K+2))-A);
        for (auto I=K;I<K+3;++I)
        {
            const auto V=Read(I);
            const auto [X,Y,Z]=Niva::Point(V);
            assert(X>= -131. && X<149. && std::abs(Y)<61. && Z>10.6 && Z<76.);
            assert((Panel!=4 || X>78.) && (Panel!=0 || Z<37.));
            if (Panel==4)
            {
                assert(Z<75.-(X-81.)*13./68.);
                if (Z>46.) assert(std::abs(Y)<47.);
            }
            assert(V.UV[0]<=-12.f && V.UV[1]<=-12.f && V.Color[3]==255);
            const Niva::Vec N{V.Normal[0],V.Normal[1],V.Normal[2]};
            assert(std::abs(N.Dot(N)-1.)<.0001);
            if (!(Face.Dot(N)<0.))
            {
                if (++Bad<7) std::cerr<<"Bad normal "<<Panel<<" triangle "<<K/3<<" at "<<X<<" "<<Y<<" "<<Z<<"\n";
            }
            for (int J=0;J<3;++J)
            {
                const double D=Y-12.-(J-1)*MatizMotor::Assembly::Pitch;
                if (V.Color[0]==0x6e && X>91. && X<99. && Z>61. && std::abs(D)<2.5) ++Intake[J];
                if (V.Color[0]==0x0e && X>123. && Z>61. && std::abs(D)<1.) ++Wires[J];
            }
            if (X< -125. && std::abs(Y)>53.) ++Rear[int(Y>0.)];
        }
    }
    std::cout<<"Matiz F8CV "<<Panel<<" "<<Count<<" triangles, errors "<<Bad<<std::endl;
    assert(!Bad);
    if (Panel!=0) for (int I=0;I<3;++I) assert(Intake[I] && Wires[I]);
    if (Panel!=4) assert(Rear[0] && Rear[1]);
    return Count;
}
}
int main()
{
    const auto Rails=Inspect(0),Engine=Inspect(4);
    assert(Inspect(-1)==Rails+Engine);
    for (int P=1;P<15;++P) if (P!=4) assert(!Inspect(P));
    std::vector<PosadkaBake::FRefinedSection> Storage(2);
    std::vector<PosadkaBake::FSection> Parts{Storage[0].View(23),Storage[1].View(1)};
    assert(PosadkaBake::MatizMotor::Build(0,Parts,Storage));
    assert(PosadkaBake::MatizMotor::Build(4,Parts,Storage));
    assert(Parts.size()==2 && Parts[0].Material==23 && !Parts[0].NumIndices);
    assert(Parts[1].NumIndices==3*(Rails+Engine) && Parts[1].Material==1);
    for (std::size_t K=Rails*3;K<Parts[1].NumIndices;++K)
        assert(Parts[1].Vertex(Parts[1].IndexAt(K)).Position[0]>78.);
    std::cout<<"Matiz motor OK\n";
}
