// Автономно из unreal/. Сетка высот P35M из Tests/BankYardRoad.py необязательна.
#include "../Source/Posadka35/PosadkaBankYardSet.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <memory>
#include <fstream>

namespace
{
using namespace PosadkaBankYard::Set;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Vertex;

struct Land
{
    bool P35M=false;
    double Z[481][151]{};
    void Load(const char* Path)
    {
        auto* F=std::fopen(Path,"r");
        char S[128];
        assert(F && std::fgets(S,sizeof(S),F));
        for (int I=0;I<=480;++I) for (int J=0;J<=150;++J)
        {
            double X,Y,H;
            assert(std::fscanf(F," %lf,%lf,%lf",&X,&Y,&H)==3);
            assert(std::abs(100.*X-5.*(I-240))<.0001 && std::abs(100.*Y-5.*(J-75))<.0001);
            Z[I][J]=H*100.;
        }
        std::fclose(F);
        P35M=true;
    }
    double operator()(double X,double Y) const
    {
        if (!P35M) return 84.-.035*X-.024*Y;
        const double A=X/5.+240.,B=Y/5.+75.;
        const auto I=int(A),J=std::min(149,int(B));
        assert(I>=0 && I<480 && J>=0 && B<=150);
        const auto Row=[&](int K){return std::lerp(Z[K][J],Z[K][J+1],B-J);};
        return std::lerp(Row(I),Row(I+1),A-I);
    }
};

Point Read(const float* V){return {V[0],V[1],V[2]};}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
void Check(const Land& H,const char* Export=nullptr)
{
    Ground G;
    int Rays=0;
    const auto Survey=[&](double X,double Y,double& Z){++Rays;Z=H(X,Y);return true;};
    assert(G.Survey(Survey) && Rays==91);
    double Error=0.;
    for (int X=-120;X<=120;X+=5) for (int Y=-220;Y<=220;Y+=5)
        Error=std::max(Error,std::abs(G.Level(X,Y)-H(X,Y)));
    assert(Error<.35);
    const auto M=Build(G);
    if (Export)
    {
        std::ofstream Out(Export,std::ios::binary);
        const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
        static_assert(sizeof(Vertex)==36);
        Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
        Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(Vertex));
        Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(Mesh::Index));
        Out.close();assert(Out.good());
    }
    const auto Bytes=M.Vertices.size()*sizeof(Vertex)+M.Indices.size()*sizeof(Mesh::Index);
    assert(Bytes<=1600000 && M.Indices.size()%3==0);
    double MaxRoad=0.,MinSide=1.e5,MaxSign=0.;
    int Feet[Sign+1]{},InkCount=0,Orange=0,FaceCount=0;
    for (const auto& V:M.Vertices)
    {
        const Point P=Read(V.Position),N=Read(V.Normal);
        assert(std::isfinite(P.X+P.Y+P.Z) && std::abs(Dot(N,N)-1.)<1.e-5);
        for (auto Value:V.UV) assert(Value>=-13.f && Value<=-12.f);
        const auto Z=P.Z-H(P.X,P.Y);
        const unsigned Colour=(V.Color[0]<<16)|(V.Color[1]<<8)|V.Color[2];
        if (std::abs(P.Y)<230.)
        {
            MaxRoad=std::max(MaxRoad,Z);
            assert(Z> -1. && Z<2.45);
            continue;
        }
        MinSide=std::min(MinSide,std::abs(P.Y));
        MaxSign=std::max(MaxSign,Z);
        if (P.X< -550. && N.X<-.99 && Z>90. && Z<146.)
        {
            FaceCount+=Colour==0xffc80d;
            InkCount+=Colour==Detail::Soot.RGB;
        }
        if (Colour==Detail::Safety.RGB) ++Orange;
        if (Z<.2)
            for (int I=0;I<=Sign;++I)
                if (std::hypot(P.X-Posts[I].X,P.Y-Posts[I].Y)<36.) ++Feet[I];
    }
    assert(InkCount>=24 && FaceCount>60 && Orange>200);
    assert(MinSide>305. && MaxSign>145. && MaxSign<151.);
    for (int Foot:Feet) assert(Foot>=16);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J)->const Vertex& {return M.Vertices.at(M.Indices[I+J]);};
        const Point A=Read(At(0).Position);
        const auto N=Cross(Minus(Read(At(1).Position),A),Minus(Read(At(2).Position),A));
        double D=0.;
        for (int J=0;J<3;++J) D+=Dot(N,Read(At(J).Normal));
        if (!(D<0. && Dot(N,N)>1.e-15))
            std::fprintf(stderr,"Triangle %zu at %.3f %.3f %.3f dot %.5f\n",I/3,A.X,A.Y,A.Z,D);
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    std::printf("%s,%d,%zu,%zu,%zu,%.4f,%.4f,%.3f,%.3f\n",H.P35M ? "P35M":"slope",
        Rays,M.Vertices.size(),M.Indices.size()/3,Bytes,Error,MaxRoad,MinSide,MaxSign);
}
}

int main(int Argc,char** Argv)
{
    using namespace PosadkaBankYard::Set;
    assert(Argc<=3);
    std::puts("source,rays,vertices,triangles,bytes,error_cm,plate_max_cm,post_min_cm,sign_top_cm");
    const auto G=std::make_unique<Land>();
    Check(*G);
    if (Argc>=2) {G->Load(Argv[1]);Check(*G,Argc==3 ? Argv[2]:nullptr);}
    for (int Fail=0;Fail<91;++Fail)
    {
        int Calls=0;
        Ground Broken;
        assert(!Broken.Survey([&](double,double,double& Z){Z=1.;return Calls++!=Fail;}));
        Calls=0;
        assert(!Broken.Survey([&](double,double,double& Z)
            {Z=Calls++==Fail ? std::numeric_limits<double>::quiet_NaN():1.;return true;}));
        Calls=0;
        assert(!Broken.Survey([&](double,double,double& Z)
            {Z=Calls++==Fail ? 24.:1.;return true;}));
    }
}
