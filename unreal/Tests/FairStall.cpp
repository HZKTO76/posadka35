// №31. Монтаж ярмарочной кассы и габариты сумки на реальной сетке.
#include "../Source/Posadka35/PosadkaFair.h"
#include "../Source/Posadka35/PosadkaFairStall.h"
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


void Check(const Mesh& M,const char* Name,Point Limit)
{
    Inspect(M,Name);
    double DX=0.,DY=0.,Top=0.,Bottom=1.e9;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        DX=std::max(DX,std::abs(double(X))); DY=std::max(DY,std::abs(double(Y)));
        Top=std::max(Top,double(Z)); Bottom=std::min(Bottom,double(Z));
    }
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f\n",Name,M.Vertices.size(),M.Indices.size()/3,
        36*M.Vertices.size()+4*M.Indices.size(),DX,DY,Bottom,Top);
    std::fflush(stdout);
    assert(DX<=Limit.X && DY<=Limit.Y && Top<=Limit.Z && std::abs(Bottom)<.0001);
    assert(DX>.9*Limit.X && DY>.9*Limit.Y && Top>.9*Limit.Z);
}
}

int main(int argc,char** argv)
{
    const auto Stall=PosadkaFair::Set::Stall(),Cash=PosadkaFair::Set::Cash();
    std::puts("name,vertices,triangles,bytes,abs_x_cm,abs_y_cm,low_cm,top_cm");
    Check(Stall,"stall",{105.,160.,340.});
    Check(Cash,"cash",{15.,22.,31.});
    assert(Stall.Indices.size()<=3*45000);
    if (argc==2)
    {
        fs::create_directories(argv[1]);
        Export(Stall,fs::path(argv[1])/"stall.p35");
        Export(Cash,fs::path(argv[1])/"cash.p35");
        namespace F=PosadkaFair;
        std::ofstream View(fs::path(argv[1])/"fair-lens.csv");
        View.exceptions(std::ios::badbit | std::ios::failbit);
        View.precision(12);
        View<<"id,x_m,y_m,z_m,yaw_deg\n";
        const auto Add=[&](const char* Name,F::Mark P)
        {
            View<<Name<<','<<P.X<<','<<P.Y<<','<<P.Z<<','<<F::Yaw<<'\n';
        };
        Add("stall",F::Counter);Add("cash",F::Bag);Add("wide",F::Wide);
        Add("aim",F::Aim);Add("close",F::Close);Add("grip",F::Grip);
        View.close();
    }
}
