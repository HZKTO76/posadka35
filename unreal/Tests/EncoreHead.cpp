// c++ -std=c++20 -O2 Tests/EncoreHead.cpp -o encore
// ./encore UtugData/runtime/utug.rig [headwear.p35]
#include "../Source/Posadka35/PosadkaEncoreHead.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
namespace
{
using namespace PosadkaEncore::Crown;
V Point(const PosadkaStory::Handset::Vertex& A) {return {A.Position[0],A.Position[1],A.Position[2]};}
V Normal(const PosadkaStory::Handset::Vertex& A) {return {A.Normal[0],A.Normal[1],A.Normal[2]};}
V Bind(const PosadkaRig::Vertex& R)
{
    const auto P=R.P.UE(100);
    return {P.X,P.Y,P.Z};
}
void Check(const Mesh& M,const char* File)
{
    std::map<std::pair<Id,Id>,int> Sides;
    V Lo{999,999,999},Hi{-999,-999,-999};
    for (const auto& A:M.Vertices)
    {
        const auto P=Point(A),N=Normal(A);
        assert(std::abs(N.Dot(N)-1.)<.00001 && P.Dot(P)<200.*200.);
        for (float UV:A.UV) assert(UV>=-13 && UV<=-12);
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    int Bad=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto* T=M.Indices.data()+I;
        const auto& A=M.Vertices.at(T[0]);
        const auto& B=M.Vertices.at(T[1]);
        const auto& C=M.Vertices.at(T[2]);
        const auto N=(Point(C)-Point(A)).Cross(Point(B)-Point(A));
        assert(N.Dot(N)>1.e-16);
        if (N.Dot(Normal(A)+Normal(B)+Normal(C))<=0) ++Bad;
        for (int J=0;J<3;++J) ++Sides[{T[J],T[(J+1)%3]}];
    }
    for (const auto& [K,C]:Sides) assert(C==1 && Sides.at({K.second,K.first})==1);
    std::printf("v=%zu triangles=%zu bounds=[%.3f %.3f %.3f]-[%.3f %.3f %.3f] bad=%d\n",M.Vertices.size(),
                M.Indices.size()/3,Lo.X,Lo.Y,Lo.Z,Hi.X,Hi.Y,Hi.Z,Bad);
    assert(Bad==0 && Hi.Z>180 && Hi.Z<183 && Lo.Y< -12 && Hi.Y>12);
    assert(M.Indices.size()<=50000*3 && M.Vertices.size()<30000);
    const std::uint32_t Header[]={0x4d353350,1,1,1,Id(M.Vertices.size()),Id(M.Indices.size())};
    std::vector<uint8_t> Data;
    auto Append=[&](const void* P,std::size_t Size)
    {
        const auto* B=static_cast<const uint8_t*>(P);
        Data.insert(Data.end(),B,B+Size);
    };
    Append(Header,sizeof(Header));
    Append(M.Vertices.data(),M.Vertices.size()*sizeof(M.Vertices.front()));
    Append(M.Indices.data(),M.Indices.size()*sizeof(Id));
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
    assert(Sections.size()==1 && Sections[0].Material==1);
    if (File)
    {
        std::ofstream Out(File,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        assert(Out);
    }
}

// Луч от центра черепа до внешней поверхности лица (короткий ворс отдельно).
double RadiusAt(const PosadkaRig::Section& Face,V P,V Axis)
{
    double Result=0;
    for (size_t I=0;I<Face.Index.size();I+=3)
    {
        const V A=Bind(Face.Rest[Face.Index[I]]);
        const V U=Bind(Face.Rest[Face.Index[I+1]])-A,W=Bind(Face.Rest[Face.Index[I+2]])-A;
        const V H=Axis.Cross(W),D=P-A,Q=D.Cross(U);
        const double Den=U.Dot(H);
        if (std::abs(Den)<1.e-10) continue;
        const double X=D.Dot(H)/Den,Y=Axis.Dot(Q)/Den;
        if (X>=0 && Y>=0 && X+Y<=1) Result=std::max(Result,W.Dot(Q)/Den);
    }
    return Result;
}

// Расстояние от точки оси провода до ближайшего треугольника.
double Nearest(const PosadkaRig::Section& Face,V P)
{
    double Best=99999;
    for (size_t I=0;I<Face.Index.size();I+=3)
    {
        V T[3];
        for (int J=0;J<3;++J) T[J]=Bind(Face.Rest[Face.Index[I+J]]);
        const auto N=(T[1]-T[0]).Cross(T[2]-T[0]);
        bool Inside=N.Dot(N)>1.e-14;
        for (int K=0;K<3;++K)
        {
            const auto Q=P-T[K],E=T[(K+1)%3]-T[K];
            Inside=Inside && E.Cross(Q).Dot(N)>=0;
            const auto D=Q-E*std::clamp(Q.Dot(E)/std::max(1.e-16,E.Dot(E)),0.,1.);
            Best=std::min(Best,D.Dot(D));
        }
        if (Inside)
        {
            const double H=(P-T[0]).Dot(N);
            Best=std::min(Best,H*H/N.Dot(N));
        }
    }
    return std::sqrt(Best);
}

void Fit(const PosadkaRig::Model& R)
{
    Mesh BandMesh;
    Band(BandMesh);
    double Low=99,High=-99,Centre=-99;
    for (int J=0;J<=104;++J)
    {
        for (int I:{13,18,23})
        {
            const V A=Point(BandMesh.Vertices[J*24+I]);
            const V O{A.X,0,168},D=A-O;
            const double Gap=std::sqrt(D.Dot(D))-RadiusAt(R.Parts[PosadkaRig::Face],O,D.Unit());
            if (I==18) Centre=std::max(Centre,Gap);
            Low=std::min(Low,Gap); High=std::max(High,Gap);
        }
    }
    std::printf("band gap mm [%.3f, %.3f], centre max %.3f\n",Low*10,High*10,Centre*10);
    assert(Low>0 && High<.45 && Centre<.29);
    for (double S:{-1.,1.})
    {
        const V Lateral{0,S,0};
        const double Skin=RadiusAt(R.Parts[PosadkaRig::Face],{6.67,0,163.13},Lateral);
        assert(Skin>6.55 && Skin<7.53);
        Mesh Ear;
        Cable(Ear,int(S));
        double Gap=999;
        for (int J=0;J<32;++J)
        {
            const auto Start=Ear.Vertices.size()-322+10*J;
            const auto P=(Point(Ear.Vertices[Start])+Point(Ear.Vertices[Start+5]))*.5;
            for (auto Part:{PosadkaRig::Face,PosadkaRig::Body})
                Gap=std::min(Gap,Nearest(R.Parts[Part],P)-.072);
        }
        assert(Gap>.5);
        std::printf("ear %.0f socket depth %.2f mm, wire gap %.2f mm\n",S,(Skin-6.55)*10,Gap*10);
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=2 && Argc!=3) return 2;
    std::ifstream In(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>{In},{});
    PosadkaRig::Model Rig;
    assert(Rig.Load(Bytes.data(),Bytes.size()) && PosadkaUtug::IsWitness(Rig));
    Check(PosadkaEncore::Headwear(),Argc==3 ? Argv[2]:nullptr);
    Fit(Rig);
}
