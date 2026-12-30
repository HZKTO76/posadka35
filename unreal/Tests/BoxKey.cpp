// c++ -std=c++20 -O2 Tests/BoxKey.cpp -o boxkey && ./boxkey key.p35
#include "../Source/Posadka35/PosadkaBoxKey.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <stdexcept>

namespace
{
using namespace PosadkaFirst::BoxKey;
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

// Проверяем нормали и замкнутость каждого элемента с учётом жёстких швов.
void Geometry(const Mesh& M)
{
    using Node=std::array<int,3>;
    std::map<std::pair<Node,Node>,int> Edges;
    for (const auto& V:M.Vertices)
    {
        const auto& [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        for (auto X:V.Position) assert(std::isfinite(X));
        assert(V.Color[3]==255);
        for (auto UV:V.UV) assert(UV>=-13.f && UV<=-12.f);
    }
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]).Position;
        const auto& B=M.Vertices.at(M.Indices[I+1]).Position;
        const auto& C=M.Vertices.at(M.Indices[I+2]).Position;
        const double U=B[0]-A[0],V=B[1]-A[1],W=B[2]-A[2];
        const double X=C[0]-A[0],Y=C[1]-A[1],Z=C[2]-A[2];
        const double NX=V*Z-W*Y,NY=W*X-U*Z,NZ=U*Y-V*X;
        const double Area2=std::hypot(NX,NY,NZ);
        assert(Area2>1.e-8);
        Node T[3];
        for (int K=0;K<3;++K)
        {
            const auto& P=M.Vertices.at(M.Indices[I+K]);
            const auto& [L,H,D]=P.Normal;
            if (L*NX+H*NY+D*NZ>=-.15*Area2)
            {
                const auto& [A1,A2,A3]=P.Position;
                std::fprintf(stderr,"normal %zu at %f %f %f, dot=%f\n",I,A1,A2,A3,(L*NX+H*NY+D*NZ)/Area2);
                throw std::runtime_error("winding");
            }
            for (int J=0;J<3;++J) T[K][J]=int(std::lround(P.Position[J]*1.e4));
        }
        for (int K=0;K<3;++K) ++Edges[{T[K],T[(K+1)%3]}];
    }
    for (const auto& [E,N]:Edges)
    {
        if (N!=1) std::fprintf(stderr,"duplicate %d at %d %d %d\n",N,E.first[0],E.first[1],E.first[2]);
        assert(N==1 && Edges.at({E.second,E.first})==1);
    }
}

void Shape(const Mesh& M)
{
    std::array<float,3> Lo{99,99,99},Hi{-99,-99,-99};
    bool Hold[2]{},Spine[2]{},Number[2]{};
    int Teeth=0;
    std::map<float,float> Edge;
    for (const auto& V:M.Vertices)
    {
        for (int I=0;I<3;++I)
        {
            Lo[I]=std::min(Lo[I],V.Position[I]); Hi[I]=std::max(Hi[I],V.Position[I]);
        }
        const auto [X,Y,Z]=V.Position;
        const double Radius=std::hypot(X,Y-RingY);
        if (Y<-3.6f)
        {
            assert(Radius>=1.11999 && Radius<=1.32001 && std::abs(Z)<=float(GripZ));
            if (std::abs(X)<.001 && Y==float(GripY) && std::abs(Z)==float(GripZ)) Hold[Z>0]=true;
        }
        if (Y>1.f)
        {
            assert(X>=-.501f && X<=.501f && std::abs(Z)<=float(BladeZ));
            if (X==.5f && std::abs(Z)==.11f) Spine[Z>0]=true;
            auto [It,Unused]=Edge.emplace(Y,X);
            It->second=std::min(It->second,X);
        }
        const auto RGB=(std::uint32_t(V.Color[0])<<16)|(std::uint32_t(V.Color[1])<<8)|V.Color[2];
        if (RGB==Detail::Ink.RGB)
        {
            assert(std::hypot(X,Y-HeadY)<.764 && std::abs(Z)>.294);
            Number[Z>0]=true;
        }
    }
    for (auto I=std::next(Edge.begin());std::next(I)!=Edge.end();++I)
    {
        if (I->first>=5.f) continue;
        if (std::prev(I)->second<I->second && std::next(I)->second<=I->second) ++Teeth;
    }
    assert(Teeth==5);
    for (int S:{0,1}) assert(Hold[S] && Spine[S] && Number[S]);
    constexpr float Half[]={1.6f,5.5f,float(HeadZ)};
    for (int I=0;I<3;++I) assert(Lo[I]==-Half[I] && Hi[I]==Half[I]);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto M=Build();
    Geometry(M);
    Shape(M);
    Save(M,argc>1 ? argv[1]:nullptr);
    std::printf("vertices,triangles,total_bytes,ring_y_cm,ring_contact_z_cm,blade_z_cm\n"
                "%zu,%zu,%zu,%.2f,%.3f,%.3f\n",M.Vertices.size(),M.Indices.size()/3,
                sizeof(Vertex)*M.Vertices.size()+sizeof(Mesh::Index)*M.Indices.size(),GripY,GripZ,BladeZ);
}
