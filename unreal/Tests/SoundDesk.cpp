// Из unreal/ — c++ -std=c++20 -O2 Tests/SoundDesk.cpp -o desk
// ./desk [static.p35 moving.p35 0.5]
#include "../Source/Posadka35/PosadkaSoundDesk.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <utility>

namespace
{
using namespace PosadkaStory::SoundDesk;

void Save(const Mesh& M,const char* File)
{
    static_assert(sizeof(PosadkaStory::Handset::Vertex)==sizeof(PosadkaBake::FVertex));
    const std::uint32_t Header[]={0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    std::vector<std::uint8_t> Data;
    const auto Append=[&](const void* P,std::size_t N)
    {
        const auto* B=static_cast<const std::uint8_t*>(P);
        Data.insert(Data.end(),B,B+N);
    };
    Append(Header,sizeof(Header));
    Append(M.Vertices.data(),M.Vertices.size()*sizeof(PosadkaStory::Handset::Vertex));
    Append(M.Indices.data(),M.Indices.size()*sizeof(Mesh::Index));
    std::vector<PosadkaBake::FSection> Sections;
    assert(!PosadkaBake::Parse(Data,Sections) && Sections.size()==1 && Sections[0].Material==1);
    if (File)
    {
        std::ofstream Out(File,std::ios::binary);
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Out.close();
    }
}

void Geometry(const Mesh& M)
{
    using Node=std::array<int,3>;
    std::map<std::pair<Node,Node>,int> Edges;
    for (const auto& V:M.Vertices)
    {
        const auto& [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        for (const auto P:V.Position) assert(std::isfinite(P));
        for (const auto U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]).Position;
        const auto& B=M.Vertices.at(M.Indices[I+1]).Position;
        const auto& C=M.Vertices.at(M.Indices[I+2]).Position;
        const double U=B[0]-A[0],V=B[1]-A[1],W=B[2]-A[2];
        const double X=C[0]-A[0],Y=C[1]-A[1],Z=C[2]-A[2];
        const double NX=V*Z-W*Y,NY=W*X-U*Z,NZ=U*Y-V*X,Area=std::hypot(NX,NY,NZ);
        assert(Area>1.e-8);
        Node T[3];
        for (int K=0;K<3;++K)
        {
            const auto& P=M.Vertices.at(M.Indices[I+K]);
            const auto& [L,H,D]=P.Normal;
            if (L*NX+H*NY+D*NZ>=-.15*Area)
            {
                const auto& [PX,PY,PZ]=P.Position;
                std::fprintf(stderr,"Bad winding %zu at %f %f %f\n",I,PX,PY,PZ);
                std::abort();
            }
            for (int J=0;J<3;++J) T[K][J]=int(std::lround(P.Position[J]*1.e4));
        }
        for (int K=0;K<3;++K) ++Edges[{T[K],T[(K+1)%3]}];
    }
    for (const auto& [E,N]:Edges)
        assert(N==1 && Edges.at({E.second,E.first})==1);
}

void Workspace(const Mesh& Body)
{
    int Feet=0;
    for (const auto& V:Body.Vertices)
    {
        const auto& [X,Y,Z]=V.Position;
        assert(Z>=-108.f && std::abs(Y)<33.f && X>=-14.2f && X<32.f);
        if (Z==-108.f && (X==-11.f || X==26.f) && std::abs(Y)==26.f) ++Feet;
        if (std::abs(Y)<=5.f && X<=6.f) assert(Z<=-1.35f);
    }
    assert(Feet==4);
}

void Travel(const Mesh& Start)
{
    for (int Hz:{30,60,120})
    {
        int Previous=100000;
        for (int I=-1;I<=Hz+1;++I)
        {
            const double S=std::clamp(double(I)/Hz,0.,1.);
            const auto Moving=BuildMoving(double(I)/Hz);
            assert(Moving.Indices==Start.Indices && Moving.Vertices.size()==Start.Vertices.size());
            bool Contact=false;
            int Lit=0;
            for (std::size_t J=0;J<Moving.Vertices.size();++J)
            {
                const auto& V=Moving.Vertices[J];
                const auto& Ref=Start.Vertices[J];
                const auto& [X,Y,Z]=V.Position;
                assert(Y==Ref.Position[1] && Z==Ref.Position[2] && Z<=0.f);
                if (std::abs(Y)<=1.2f)
                {
                    assert(std::abs(X-Ref.Position[0]+6.*S)<1.e-6);
                    assert(std::abs(X+6.*S)<.875 && Z>=-1.35f);
                    Contact|=X==float(-6.*S) && Y==0 && Z==0 && V.Normal[2]>.99f;
                }
                else
                {
                    assert(X==Ref.Position[0] && Z<=-1.35f && std::abs(Y)<5.f);
                    if (X>3.8) assert((V.Color[0]==255)==(S>.984));
                    else Lit+=V.Color[1]>200 || V.Color[0]>200;
                }
            }
            assert(Contact && Lit<=Previous && (Lit==0)==(S==1.));
            Previous=Lit;
        }
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=1 && argc!=4) return 2;
    const double S=argc>1 ? std::atof(argv[3]):0.;
    if (!(S>=0. && S<=1.)) return 2;
    const auto Body=BuildStatic(),Moving=BuildMoving(S);
    assert(Body.Indices.size()<=3*65000 && Moving.Indices.size()<=3*1500);
    Save(Body,argc>1 ? argv[1]:nullptr);
    Save(Moving,argc>1 ? argv[2]:nullptr);
    Geometry(Body); Geometry(Moving); Workspace(Body); Travel(BuildMoving(0.));
    std::printf("static_vertices,static_triangles,moving_vertices,moving_triangles,slide,x_cm\n"
                "%zu,%zu,%zu,%zu,%.5f,%.5f\n",Body.Vertices.size(),Body.Indices.size()/3,
                Moving.Vertices.size(),Moving.Indices.size()/3,S,-6.*S);
}
