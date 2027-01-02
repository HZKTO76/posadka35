// c++ -std=c++20 -O2 Tests/SmokeGate.cpp -o /tmp/SmokeGate
// /tmp/SmokeGate [OUT] пишет posts.p35, leaf.p35, shut.p35 и open.p35 для сравнения вне UE.
#include "../Source/Posadka35/PosadkaSmokeGate.h"
#include "../Source/Posadka35/PosadkaSmoke.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
using PosadkaStory::Handset::Mesh;
namespace fs=std::filesystem;

void Export(const Mesh& M,const fs::path& Path)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

using namespace PosadkaStory::FirstDeck::Detail;

void Inspect(const Mesh& M,const char* Label,bool Leaf)
{
    using PosadkaStory::Handset::Point;
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        assert(std::abs(X)<=20.f && std::abs(Y-(Leaf ? 56.f:0.f))<=170.f && Z>=0.f && Z<=200.f);
        if (Leaf) assert(Z>5.f);
        else assert(std::abs(Y)>=53.f);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-12);
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        assert(Dot<0.);
    }
    std::printf("%s,%zu,%zu,%zu\n",Label,M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4);
}

// Поворот вокруг оси петель в локальной системе UE, с проверкой движения.
void Rotate(Mesh& Leaf,double Yaw)
{
    const double A=Yaw*Pi/180.,C=std::cos(A),S=std::sin(A);
    for (auto& V:Leaf.Vertices)
    {
        for (auto P:{V.Position,V.Normal})
        {
            const double X=P[0],Y=P[1];
            P[0]=float(C*X-S*Y);
            P[1]=float(S*X+C*Y);
        }
        V.Position[1]-=56.f;
    }
}

void Sweep(const Mesh& Leaf)
{
    for (int Hz:{30,60,120})
    {
        for (int I=0;I<=Hz;++I)
        {
            auto M=Leaf;
            Rotate(M,-98.*I/Hz);
            for (const auto& V:M.Vertices)
            {
                const auto [X,Y,Z]=V.Position;
                // Проверяем габариты стоек и ответную планку, исключаем щель
                // у оси петель из прямого коридора, свободного для прохода.
                assert(X>.23f || Y>-57.5f || X<-11.52f);
                assert(Y<57.5f);
                if (Y>=53.59f && Z>85.49f && Z<106.51f) assert(X>-9.14f);
                for (float H:{32.f,149.f})
                {
                    const float Delta=std::abs(Z-H);
                    if (Delta>=3.73f && Delta<9.28f)
                        assert(X>1.82f || Y>-54.53f || X<-1.55f);
                }
                if (I==Hz) assert(Y<-47.f);
                if (I==0 && Z<20.f) assert(Z>=6.f);
            }
        }
    }
}

void Assembly(Mesh Fixed,Mesh Leaf,double Yaw,const fs::path& File)
{
    Rotate(Leaf,Yaw);
    const auto Offset=Mesh::Index(Fixed.Vertices.size());
    Fixed.Vertices.insert(Fixed.Vertices.end(),Leaf.Vertices.begin(),Leaf.Vertices.end());
    for (const auto K:Leaf.Indices) Fixed.Indices.push_back(K+Offset);
    Export(Fixed,File);
}
}

void Shoot(const fs::path& Out)
{
    using namespace PosadkaSmoke;
    std::ofstream Csv;
    if (!Out.empty())
    {
        Csv.exceptions(std::ios::badbit | std::ios::failbit);
        Csv.open(Out/"smoke-shot.csv");
        Csv<<"t,step,angle,roll,x,y,z,fx,fy,fz,fov\n";
    }
    for (int Hz:{30,60,120})
    {
        Yard V;
        for (int I=0;I<=31*Hz/10;++I)
        {
            if (I<12*Hz/10) {V.Now=Step::Listen; V.T=double(I)/Hz;}
            else if (I<23*Hz/10) {V.Now=Step::Hold;V.T=double(I-12*Hz/10)/Hz;}
            else
            {
                if (V.Now!=Step::Swing) V.Start(Step::Swing);
                V.T=double(I-23*Hz/10)/Hz;
                V.Outcome=3;
                if (V.T<=.12) assert(V.Roll()==-26.);
            }
            const auto C=V.Frame();
            assert(V.Insert() && C.X>=58. && C.Z>=115. && C.Fov>40. && C.Fov<80.);
            assert(V.Roll()>=-26. && V.Roll()<=0. && V.Angle()>=-98. && V.Angle()<=0.);
            if (Hz==30 && Csv.is_open())
                Csv<<double(I)/Hz<<','<<(V.Now==Step::Listen ? "listen":V.Now==Step::Hold ? "hold":"swing")
                   <<','<<V.Angle()<<','<<V.Roll()<<','<<C.X<<','<<C.Y<<','<<C.Z<<','<<C.A<<','<<C.B<<','<<C.C<<','<<C.Fov<<'\n';
        }
        assert(V.Angle()==-98. && V.Roll()==0.);
    }
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto Fixed=PosadkaSmoke::Posts();
    const auto Leaf=PosadkaSmoke::Leaf();
    std::puts("section,vertices,triangles,bytes");
    Inspect(Fixed,"posts",false);
    Inspect(Leaf,"leaf",true);
    Sweep(Leaf);
    if (argc==1) Shoot({});
    if (argc==2)
    {
        const fs::path Folder(argv[1]);
        fs::create_directories(Folder);
        Shoot(Folder);
        Export(PosadkaSmoke::Grip(),Folder/"grip.p35");
        Export(PosadkaSmoke::Leaf(false),Folder/"bare.p35");
        Export(Fixed,Folder/"posts.p35");
        Export(Leaf,Folder/"leaf.p35");
        Assembly(Fixed,Leaf,0.,Folder/"shut.p35");
        Assembly(Fixed,Leaf,-98.,Folder/"open.p35");
    }
}
