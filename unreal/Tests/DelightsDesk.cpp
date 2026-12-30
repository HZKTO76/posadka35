// №30. Посадки на кассе. Проверяем упор под палец на обоих концах движения.
#include "../Source/Posadka35/PosadkaDelightsDesk.h"
#include "../Source/Posadka35/PosadkaDelightsStage.h"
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
    namespace D=PosadkaDelights;
    auto Desk=D::Set::Desk(),Packet=D::Set::Packet();
    if (argc==2) fs::create_directories(argv[1]);
    std::puts("name,vertices,triangles,bytes");
    for (const auto* M:{&Desk,&Packet})
    {
        const char* Name=M==&Desk ? "desk":"packet";
        Inspect(*M,Name);
        std::printf("%s,%zu,%zu,%zu\n",Name,M->Vertices.size(),M->Indices.size()/3,36*M->Vertices.size()+4*M->Indices.size());
    }
    Clear(Desk,{40.,-7.,103.99},{70.,38.,248.});
    for (const auto& V:Desk.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=40 && X<=108 && Y>=-41 && Y<=46 && Z>=104.-.0001);
    }
    for (const auto& V:Packet.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X-2.2)<6.0001 && std::abs(Y)<9.0001 && Z>=-.0001 && Z<=1.0001);
    }
    Clear(Packet,{-1.6,-1.6,1.001},{1.6,1.6,3.});
    for (double U:{-1.,0.,1.}) for (double V:{-1.,0.,1.})
        assert(std::abs(Below(Packet,U,V,2.)-1.)<.001);
    for (int Choice:{1,2,3}) for (const auto Phase:{D::Phase::Slide,D::Phase::Pay})
    {
        D::Take V;
        V.Now=Phase;V.Choice=Choice;
        for (int I=0;I<=int(V.Duration()*120.);++I)
        {
            V.T=I/120.;
            const auto P=D::Prop(V,D::Envelope).P;
            assert(P.X-3.81>=40. && P.X+8.21<=70. && P.Y-9.01>=-7. && P.Y+9.01<=38. && P.Z==104.);
        }
    }
    if (argc==2)
    {
        Export(Desk,fs::path(argv[1])/"desk.p35");
        Export(Packet,fs::path(argv[1])/"packet.p35");
    }
}
