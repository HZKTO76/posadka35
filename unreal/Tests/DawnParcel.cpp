// №28. Проверка комплектов на реальной столешнице мотеля.
// c++ -std=c++20 -O2 -UNDEBUG Tests/DawnParcel.cpp -o DawnParcel
// ./DawnParcel [OUT]
#include "../Source/Posadka35/PosadkaDawnParcel.h"
#include "../Source/Posadka35/PosadkaStarletRoom.h"
#include "../Source/Posadka35/PosadkaBronze.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
namespace fs=std::filesystem;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::FirstDeck::Detail::Cross;
using PosadkaStory::FirstDeck::Detail::Minus;

void Export(const Mesh& M,const fs::path& File,unsigned Slot=1)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,Slot,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

void Inspect(const Mesh& M,const char* Label)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
    }
    int Failed=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        if (N.X*N.X+N.Y*N.Y+N.Z*N.Z<=1.e-12 || Dot>=0.)
        {
            if (Failed<8) std::fprintf(stderr,"%s #%zu at %.3f %.3f %.3f dot %.6g\n",Label,I,Read(0).X,Read(0).Y,Read(0).Z,Dot);
            ++Failed;
        }
    }
    assert(!Failed);
}

// Первая поверхность под точкой. Проверяем фактическую высоту сетки
// и боковые зазоры, чтобы пустой компонент не считался опорой.
double Below(const Mesh& M,double X,double Y,double From)
{
    double Best=-1.e6;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto* A=M.Vertices[M.Indices[K]].Position;
        const auto* B=M.Vertices[M.Indices[K+1]].Position;
        const auto* C=M.Vertices[M.Indices[K+2]].Position;
        const double U=B[0]-A[0],V=B[1]-A[1],R=C[0]-A[0],S=C[1]-A[1];
        const double Det=U*S-R*V;
        if (std::abs(Det)<1.e-7) continue;
        const double P=((X-A[0])*S-(Y-A[1])*R)/Det;
        const double Q=((Y-A[1])*U-(X-A[0])*V)/Det;
        if (P<-.00001 || Q<-.00001 || P+Q>1.00001) continue;
        const double H=A[2]+P*(B[2]-A[2])+Q*(C[2]-A[2]);
        if (H<=From) Best=std::max(Best,H);
    }
    return Best;
}

void Clear(const Mesh& M,Point Lo,Point Hi)
{
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto* A=M.Vertices[M.Indices[K]].Position;
        const auto* B=M.Vertices[M.Indices[K+1]].Position;
        const auto* C=M.Vertices[M.Indices[K+2]].Position;
        const auto Outside=[&](int I,double L,double R)
        {
            return std::max({A[I],B[I],C[I]})<=L || std::min({A[I],B[I],C[I]})>=R;
        };
        assert(Outside(0,Lo.X,Hi.X) || Outside(1,Lo.Y,Hi.Y) || Outside(2,Lo.Z,Hi.Z));
    }
}



}
int main(int argc,char** argv)
{
    namespace S=PosadkaStarlet;
    namespace Parcel=PosadkaDawn::Parcel;
    const auto Room=S::Room::Bedroom();
    auto Bird=S::Find::Statuette();
    S::Room::Craft::Yaw(Bird,0,{104.,14.,76.},-21.);
    const Point L{96.,30.,76.019},R{128.,68.,94.};
    Clear(Room,L,R);
    Clear(Bird,L,R);
    assert(Parcel::Pack(0).Vertices.empty() && Parcel::Pack(5).Vertices.empty());
    if (argc==2) fs::create_directories(argv[1]);
    std::puts("name,vertices,triangles,bytes,width_cm,depth_cm,height_cm,note_z_cm");
    for (int Route=1;Route<=4;++Route)
    {
        const auto Name="dawn-pack"+std::to_string(Route);
        const auto M=Parcel::Pack(Route);
        Inspect(M,Name.c_str());
        float Lo[]{100,100,100},Hi[]{-100,-100,-100};
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            assert(X>=-16 && X<=16 && Y>=-19 && Y<=19 && Z>=0 && Z<17.98);
            for (int I=0;I<3;++I)
            {
                Lo[I]=std::min(Lo[I],V.Position[I]);
                Hi[I]=std::max(Hi[I],V.Position[I]);
            }
        }
        assert(Lo[2]==0. && Hi[0]-Lo[0]>22 && Hi[1]-Lo[1]>30);
        for (double X:{Lo[0],0.f,Hi[0]}) for (double Y:{Lo[1],0.f,Hi[1]})
            assert(std::abs(76.-Below(Room,112.+X,49.+Y,76.019))<.012);
        // Три отдельных основания, зазоры от боковой аптечной упаковки и флакона.
        Clear(M,{-16.,8.35,-1.},{16.,8.9,18.});
        Clear(M,{1.,9.,-1.},{3.,19.,18.});
        const double Z=Below(M,-.25,-4.96,18.);
        constexpr double Top[]{0.,6.68,8.98,10.66,13.02};
        assert(Z>=Top[Route]+.04 && Z<=Top[Route]+.11);
        std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f\n",Name.c_str(),M.Vertices.size(),M.Indices.size()/3,
            36*M.Vertices.size()+4*M.Indices.size(),Hi[1]-Lo[1],Hi[0]-Lo[0],Hi[2],Z);
        if (argc==2) Export(M,fs::path(argv[1])/(Name+".p35"));
    }
}
