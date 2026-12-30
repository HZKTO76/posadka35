// Из unreal/ — c++ -std=c++20 -O2 Tests/FirstDeck.cpp -o deck
// ./deck static.p35 moving.p35 5.5 [78 -46 [0.72]]
#include "../Source/Posadka35/PosadkaFirstDeck.h"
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
using namespace PosadkaStory::FirstDeck;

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
        assert(V.Position[2]>=0. && V.Color[3]==255);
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

void Placement(const Mesh& Body,double X,double Y)
{
    int Floor[2]{},Feet=0;
    float Rear=-100.f,Front=200.f;
    bool Seats[2]{};
    for (const auto& V:Body.Vertices)
    {
        const auto& [U,R,H]=V.Position;
        for (int I:{0,1})
        {
            const double LocalX=U-I*X,LocalY=R-I*Y;
            if (H==0. && std::abs(std::abs(LocalY)-16.55)<1.e-4 &&
                (std::abs(LocalX+19.27)<1.e-4 || std::abs(LocalX-19.62)<1.e-4)) ++Floor[I];
        }
        if (U<40.f) Rear=std::max(Rear,U);
        else Front=std::min(Front,U);
        if (H==46. && std::abs(std::abs(U)-4.45)<1.e-4 && std::abs(std::abs(R)-14.12)<1.e-4) ++Feet;
        if (H==46. && V.Normal[2]>.999f)
        {
            Seats[0]|=U==0.f && R==0.f;
            Seats[1]|=U==float(X) && R==float(Y);
        }
        if (std::abs(U+4.)<1.83 && std::abs(R-12.)<1.12) assert(H<74.);
    }
    assert(Floor[0]==4 && Floor[1]==4 && Feet==4 && Seats[0] && Seats[1]);
    if (X==ChairX && Y==ChairY) assert(Front-Rear>33.f);
}

void Transport()
{
    const auto Start=BuildMoving(0.);
    for (int Hz:{30,60,120})
    {
        double Previous=75.;
        for (int I=0;I<=12*Hz;++I)
        {
            const double T=double(I)/Hz;
            assert(KeyZ(T)<=Previous && KeyZ(T)>=74.4);
            if (T<=5.4) assert(KeyZ(T)==75.);
            if (T>=5.6) assert(KeyZ(T)==74.4);
            Previous=KeyZ(T);
        }
    }
    for (double Delay:{0.,.72}) for (double T:{0.,5.4,5.5,5.6,6.319,6.32,7.12,12.})
    {
        const auto Moving=BuildMoving(T,Delay);
        Geometry(Moving);
        assert(Moving.Indices==Start.Indices && Moving.Vertices.size()==Start.Vertices.size());
        bool Contact=false,Left=false,Right=false,Lamp=false,Level=false;
        for (std::size_t I=0;I<Moving.Vertices.size();++I)
        {
            const auto& P=Moving.Vertices[I];
            const auto& Q=Start.Vertices[I];
            const auto& [X,Y,Z]=P.Position;
            assert(Z<=float(KeyZ(T)));
            Contact|=X==-4 && Y==12 && Z==float(KeyZ(T)) && P.Normal[2]>.99f;
            if (Z<64 && std::abs(Y-Q.Position[1])>.001)
            {
                Left|=Y<0.;
                Right|=Y>0.;
            }
            Lamp|=P.Color[0]==255 && Z>64 && Z<66;
            Level|=Z>68 && Z<71 && P.Color[1]>200;
        }
        assert(Contact && Lamp==(T>=5.6+Delay) && Level==Lamp);
        assert(Left==(T>5.6) && Right==(T>5.6));
    }
}

}
int main(int argc,char** argv)
{
    if (argc!=1 && argc!=4 && argc!=6 && argc!=7) return 2;
    const double Time=argc>3 ? std::atof(argv[3]):5.5;
    const double X=argc>=6 ? std::atof(argv[4]):ChairX,Y=argc>=6 ? std::atof(argv[5]):ChairY;
    const auto Body=BuildStatic(X,Y),Moving=BuildMoving(Time,argc==7 ? std::atof(argv[6]):0.);
    assert(Body.Indices.size()<=3*65000 && Moving.Indices.size()<=3*3000);
    Geometry(Body); Geometry(Moving); Placement(Body,X,Y); Transport();
    Save(Body,argc>1 ? argv[1]:nullptr); Save(Moving,argc>1 ? argv[2]:nullptr);
    std::printf("static_vertices,static_triangles,moving_vertices,moving_triangles,seconds,REC_z_cm\n"
                "%zu,%zu,%zu,%zu,%.4f,%.4f\n",Body.Vertices.size(),Body.Indices.size()/3,
                Moving.Vertices.size(),Moving.Indices.size()/3,Time,KeyZ(Time));
}
