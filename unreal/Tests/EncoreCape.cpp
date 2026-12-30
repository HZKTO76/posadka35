// c++ -std=c++20 -O2 Tests/EncoreCape.cpp -o cape && ./cape cape.p35
#include "../Source/Posadka35/PosadkaEncoreTrim.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <stdexcept>

namespace
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Vertex;

void Save(const Mesh& M,const char* File)
{
    static_assert(sizeof(Vertex)==sizeof(PosadkaBake::FVertex));
    const std::uint32_t Header[]={0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    std::vector<std::uint8_t> Data;
    const auto Append=[&](const void* P,std::size_t N)
    {
        const auto* B=static_cast<const std::uint8_t*>(P);
        Data.insert(Data.end(),B,B+N);
    };
    Append(Header,sizeof(Header));
    Append(M.Vertices.data(),M.Vertices.size()*sizeof(Vertex));
    Append(M.Indices.data(),M.Indices.size()*sizeof(Mesh::Index));
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
    assert(Sections.size()==1 && Sections[0].Material==1);
    if (File)
    {
        std::ofstream Out(File,std::ios::binary);
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Out.close();
    }
}

void Check(const Mesh& M)
{
    assert(M.Vertices.size()<90000 && M.Indices.size()%3==0 && M.Indices.size()/3<70000);
    int Bell=0,Tip=0,Loops[2]{},Collar[2]{};
    for (const auto& V:M.Vertices)
    {
        const auto& [X,Y,Z]=V.Position;
        assert(std::abs(X)<24 && std::abs(Y)<36 && Z>102 && Z<168);
        const auto& [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        assert(V.Color[3]==255);
        const bool Rose=V.Color[0]>V.Color[1]+39 && V.Color[2]>V.Color[1];
        if (Rose && Y< -22 && Z>157) ++Tip;
        if (Rose && X>12 && std::abs(Y)<9 && Z>144) ++Loops[Y>0];
        if (X>15 && std::abs(Y)<2 && Z>140 && Z<145 && V.UV[1]<-12.8f) ++Bell;
        if (std::hypot(X-10.,std::abs(Y)-7.5,Z-152.)<.17) ++Collar[Y>0];
        for (float UV:V.UV) assert(UV>=-13.f && UV<=-12.f);
    }
    assert(Bell>80 && Tip>50 && Loops[0]>50 && Loops[1]>50);
    assert(Collar[0]>=8 && Collar[1]>=8);
    unsigned Bad=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]).Position;
        const auto& B=M.Vertices.at(M.Indices[I+1]).Position;
        const auto& C=M.Vertices.at(M.Indices[I+2]).Position;
        const double U=B[0]-A[0],V=B[1]-A[1],W=B[2]-A[2];
        const double X=C[0]-A[0],Y=C[1]-A[1],Z=C[2]-A[2];
        const double NX=V*Z-W*Y,NY=W*X-U*Z,NZ=U*Y-V*X;
        const double Area2=std::hypot(NX,NY,NZ);
        assert(Area2>1.e-9);
        double Dot=0.;
        for (int K=0;K<3;++K)
        {
            const auto& [L,H,D]=M.Vertices.at(M.Indices[I+K]).Normal;
            Dot+=L*NX+H*NY+D*NZ;
        }
        if (Dot>=0.)
        {
            if (Bad<10) std::fprintf(stderr,"reversed %zu at %.3f %.3f %.3f\n",I,A[0],A[1],A[2]);
            ++Bad;
        }
    }
    assert(Bad==0);
    std::printf("vertices=%zu triangles=%zu reversed=%u\n",M.Vertices.size(),M.Indices.size()/3,Bad);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    auto M=PosadkaEncore::Cape();
    const auto& Parts=PosadkaEncore::TrimRest().Bind;
    const auto Count=Mesh::Index(M.Vertices.size());
    M.Vertices.insert(M.Vertices.end(),Parts.Vertices.begin(),Parts.Vertices.end());
    for (auto I:Parts.Indices) M.Indices.push_back(Count+I);
    Check(M);
    Save(M,argc==2 ? argv[1]:nullptr);
}
