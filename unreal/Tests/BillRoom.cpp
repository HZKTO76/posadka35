// №27. Внешние габариты и пустые проходы по треугольникам, см UE.
// c++ -std=c++20 -O2 -UNDEBUG Tests/BillRoom.cpp -o BillRoom
// ./BillRoom [OUT] — статическое помещение, без динамической створки.
#include "../Source/Posadka35/PosadkaBillRoom.h"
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
        if (Outside(0,Lo.X,Hi.X) || Outside(1,Lo.Y,Hi.Y) || Outside(2,Lo.Z,Hi.Z)) continue;
        std::fprintf(stderr,"Blocked #%zu at %.3f %.3f %.3f\n",K,A[0],A[1],A[2]);
        assert(false);
    }
}



}

int main(int argc,char** argv)
{
    const auto M=PosadkaBill::Props::Room();
    float Lo[]{345,1120,325},Hi[]{-345,-410,0};
    Inspect(M,"bill-room");
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        for (int I=0;I<3;++I)
        {
            Lo[I]=std::min(Lo[I],V.Position[I]);
            Hi[I]=std::max(Hi[I],V.Position[I]);
        }
        assert(std::abs(X)<=345.001f && Y>=-410.001f && Y<=1120.001f && Z>=-.001f && Z<=325.001f);
    }
    Clear(M,{-238.,-397.,0.},{238.,596.,232.});
    Clear(M,{-238.,624.,0.},{238.,1103.,232.});
    for (double X:{-125.,125.})
    {
        Clear(M,{X-92.,596.,0.},{X+92.,624.,232.});
        for (double U:{X-91.99,X,X+91.99})
        {
            assert(Below(M,U,610.,231.99)==0.);
            for (double Y:{601.,619.}) assert(Below(M,U,Y,232.1)==232.);
            if (X>0.) assert(Below(M,U,610.,314.99)==0. && Below(M,U,610.,315.1)==315.);
            for (double Y:{-123.,0.,453.,735.,883.,1005.}) assert(Below(M,U,Y,231.99)==0.);
        }
        for (double U:{X-92.1,X+92.1}) assert(Below(M,U,610.,232.1)==232.);
    }
    Clear(M,{33.,603.,232.},{217.,617.,315.});
    for (double Y:{-230.,107.,445.,867.}) assert(Below(M,0.,Y,324.99)>310.);
    std::puts("mesh,vertices,triangles,bytes,width_cm,length_cm,height_cm,door_width_cm,door_height_cm");
    std::printf("bill-room,%zu,%zu,%zu,%.2f,%.2f,%.2f,184,232\n",M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4,Hi[0]-Lo[0],Hi[1]-Lo[1],Hi[2]-Lo[2]);
    if (argc==2)
    {
        const fs::path Out=argv[1];
        fs::create_directories(Out);
        Export(M,Out/"bill-room.p35");
    }
}
