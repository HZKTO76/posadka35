// c++ -std=c++20 -O1 -pipe unreal/Tests/Rotor.cpp -o Rotor
// Rotor unreal/Content/PosadkaData [каталог четырёх правых дисков или один файл .p35]
#include "../Source/PosadkaBake/Private/P35Rotor.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

Bytes Pack(const FSection& S)
{
    Bytes Data{'P','3','5','M'};
    for (const std::uint32_t Word:{1u,1u,S.Material,S.NumVertices,S.NumIndices})
    {
        const auto* P=reinterpret_cast<const std::uint8_t*>(&Word);
        Data.insert(Data.end(),P,P+4);
    }
    Data.insert(Data.end(),S.Vertices,S.Vertices+sizeof(FVertex)*S.NumVertices);
    Data.insert(Data.end(),S.Indices,S.Indices+sizeof(std::uint32_t)*S.NumIndices);
    return Data;
}

// Луч вдоль оси через обе щеки и воздушную полость.
bool Through(const FSection& S,double X,double Z)
{
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
        const double U=B.Position[0]-A.Position[0],V=B.Position[2]-A.Position[2];
        const double P=C.Position[0]-A.Position[0],Q=C.Position[2]-A.Position[2];
        const double D=U*Q-V*P;
        if (std::abs(D)<1.e-8) continue;
        const double DX=X-A.Position[0],DZ=Z-A.Position[2];
        const double F=(DX*Q-DZ*P)/D,G=(DZ*U-DX*V)/D;
        if (F>=-.00001 && G>=-.00001 && F+G<=1.00001) return false;
    }
    return true;
}

void Check(const FSection& S,int Style,double R,int Side)
{
    double Outer=0.,Low=0.,High=-10.,Dot=1.;
    int Channel=0,Dark=0,Face=0,Slots=0;
    assert(S.Material==1 && S.NumVertices<26000 && S.NumIndices<90000);
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        const double Q=std::hypot(double(V.Position[0]),double(V.Position[2])),Y=Side*V.Position[1];
        Outer=std::max(Outer,Q);
        Low=std::min(Low,Y);
        High=std::max(High,Y);
        assert(V.UV[0]<-12. && V.UV[0]>-13. && V.UV[1]<-12. && V.UV[1]>-13.);
        assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<1.e-5);
        if (Q<.54*R-.001) continue;
        assert(Y<=-3.5699 && Y>=-4.8001);
        if (Q>R-.14 && Q<R-.10 && std::abs(V.Normal[1])<.0001) ++Channel;
        if (Q>.58*R && Q<R-.5 && Y>-3.59)
        {
            ++Face;
            if (V.Color[0]<60) ++Dark;
        }
        if (std::abs(Q-(.54*R+R-.15)*.5)<.001 && Y< -3.68 && Y> -3.72) ++Slots;
    }
    assert(std::abs(Outer-R)<.0001 && std::abs(High+1.6)<.0001 && std::abs(Low+4.8)<.0001);
    assert(Channel>=120 && Face>1000 && (Dark>.85*Face)==(Style==3));
    assert(Slots==(Style>=2 ? 16 : 0));
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
        double N[3];
        for (int J=0;J<3;++J)
        {
            const int X=(J+1)%3,Y=(J+2)%3;
            N[J]=(C.Position[X]-A.Position[X])*(B.Position[Y]-A.Position[Y])-
                 (C.Position[Y]-A.Position[Y])*(B.Position[X]-A.Position[X]);
        }
        const double L=std::hypot(N[0],N[1],N[2]);
        assert(L>1.e-6);
        for (const auto& V:{A,B,C})
            Dot=std::min(Dot,(N[0]*V.Normal[0]+N[1]*V.Normal[1]+N[2]*V.Normal[2])/L);
    }
    assert(Dot>.4);

    int Clear=0;
    for (double T:{.18,.5,.82}) for (int J=0;J<112;++J) if (Rotor::Builder::Bore(J))
    {
        const double Q=.54*R+(R-.15-.54*R)*T;
        const double U=(Style>=2 ? (11*(J/14)+J%14-2)/88. : J/112.)+T/30.;
        const double A=U*Rotor::Builder::Circle;
        if (Through(S,Side*Q*std::cos(A),Q*std::sin(A))) ++Clear;
    }
    assert(Clear==(Style%2 ? 90 : 0));
}
}

int main(int argc,char** argv)
{
    if (argc>3) return 2;
    const fs::path Root=(argc>1 ? fs::path(argv[1]) : "unreal/Content/PosadkaData")/"meshes";
    const fs::path Target=argc>2 ? argv[2] : "";
    const bool Single=Target.extension()==".p35";
    const fs::path Output=Single ? fs::absolute(Target).parent_path() : Target;
    if (!Output.empty())
    {
        fs::create_directories(Output);
        if (fs::equivalent(Output,Root)) return 2;
    }
    int Count=0,Written=0;
    unsigned MaxTriangles=0;
    for (int I=0;I<4;++I) for (int D:{0,2,3}) for (int Side:{-1,1})
    {
        const auto Name="mod_disc_"+std::to_string(I)+(D ? "_s"+std::to_string(D) : "")+(Side<0 ? "_l" : "_r");
        std::ifstream In(Root/(Name+".p35"),std::ios::binary);
        assert(In);
        const Bytes Source(std::istreambuf_iterator<char>(In),{});
        std::vector<FSection> Parts;
        assert(!Parse(Source,Parts) && Parts.size()==1);
        FRefinedSection Disc;
        assert(Rotor::Prepare("mod_caliper_0_r",Parts,Disc) && Disc.Vertices.empty());
        assert(Rotor::Prepare(Name,Parts,Disc) && !Disc.Vertices.empty());
        const auto Data=Pack(Parts[0]);
        std::vector<FSection> Test;
        assert(!Parse(Data,Test) && Test.size()==1);
        Check(Test[0],I,D==2 ? 13.4 : D==3 ? 16. : 16.5,Side);
        MaxTriangles=std::max(MaxTriangles,Test[0].NumIndices/3);
        FRefinedSection Again;
        assert(Rotor::Prepare(Name,Test,Again) && Again.Vertices.empty());
        ++Count;
        const bool Selected=Single ? Target.filename()==Name+".p35" : (!D && Side>0);
        if (!Output.empty() && Selected)
        {
            std::ofstream Out(Output/(Name+".p35"),std::ios::binary);
            Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
            assert(Out.good());
            ++Written;
        }
    }
    if (Single && Written!=1) return 2;
    std::cout<<"Rotor OK: "<<Count<<" discs, "<<Written<<" exported, max "<<MaxTriangles<<" triangles\n";
}
