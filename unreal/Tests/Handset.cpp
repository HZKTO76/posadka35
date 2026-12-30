// c++ -std=c++20 -O2 Tests/Handset.cpp -o handset && ./handset phone.p35
#include "../Source/Posadka35/PosadkaHandset.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>

using namespace PosadkaStory::Handset;

static void Check(const Mesh& M)
{
    using Node=std::array<int,3>;
    std::map<std::pair<Node,Node>,int> Edges;
    float Min[]={10,10,10},Max[]={-10,-10,-10};
    bool Main=false,Second=false,Flash=false,White=false,Display=false;
    bool Stamp[2]{};
    for (const auto& V:M.Vertices)
    {
        const auto& [X,Y,Z]=V.Position;
        const auto& [A,B,C]=V.Normal;
        assert(std::abs(std::hypot(A,B,C)-1.)<1.e-5);
        for (int I=0;I<3;++I)
        {
            Min[I]=std::min(Min[I],V.Position[I]);
            Max[I]=std::max(Max[I],V.Position[I]);
        }
        for (auto UV:V.UV) assert(UV>=-13.f && UV<=-12.f);
        const unsigned RGB=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
        if (RGB==Pupil.RGB && X==float(LensX) && Y==float(LensY) && A>.99f)
        {
            Main|=Z==float(LensZ);
            Second|=Z==float(SecondZ);
        }
        Flash|=RGB==Phosphor.RGB && A>.99f && Y==float(LensY) && Z>FlashZ && Z<SecondZ;
        White|=RGB==Reflector.RGB && A>.99f && Y==float(LensY) && Z<FlashZ;
        if (RGB==Enamel.RGB && A>.99f)
        {
            assert(X>.285f && X<.31f && Y< -1.f && Y> -2.6f && std::abs(Z)<1.);
            Stamp[Z>0.f]=true;
        }
        Display|=RGB==Screen.RGB && X<-.4f && A<-.99f && Y==0.f && Z==0.f;
    }
    assert(Main && Second && Flash && White && Display && Stamp[0] && Stamp[1]);
    static_assert(LensX==.412 && LensY==-6. && LensZ==2.19 && LensZ>SecondZ && SecondZ>FlashZ);
    constexpr float Size[]={.85f,15.f,7.30f};
    for (int I=0;I<3;++I) assert(Max[I]==Size[I]*.5f && Min[I]==-Max[I]);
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
            assert(L*NX+H*NY+D*NZ<-.15*Area2);
            for (int J=0;J<3;++J) T[K][J]=int(std::lround(P.Position[J]*1.e4));
        }
        for (int K=0;K<3;++K) ++Edges[{T[K],T[(K+1)%3]}];
    }
    for (const auto& [E,N]:Edges) assert(N==1 && Edges.at({E.second,E.first})==1);
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto M=Build();
    Check(M);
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
    if (argc==2)
    {
        std::ofstream Out(argv[1],std::ios::binary);
        Out.exceptions(std::ios::failbit|std::ios::badbit);
        Out.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Out.close();
    }
    std::printf("Handset OK: %zu vertices, %zu triangles, 0.85 x 15 x 7.3 cm, MI_1, lens %.3f %.2f %.2f\n",
        M.Vertices.size(),M.Indices.size()/3,LensX,LensY,LensZ);
}
