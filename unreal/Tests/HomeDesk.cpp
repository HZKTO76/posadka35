// №34. Тест сеток P35M подоконника, связок и читаемости улик.
// Из unreal/ запустить собранный Tests/HomeDesk.cpp без аргументов.
#include "../Source/Posadka35/PosadkaHomeDesk.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

void Check(const char* Name,const Mesh& M,bool Key)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double MinX=100.,MaxX=-100.,MinY=100.,MaxY=-100.,MinZ=100.,MaxZ=-100.;
    double Rough=0.,Mirror=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Mirror=std::max(Mirror,-12.-V.UV[1]);
        MinX=std::min(MinX,double(X));MaxX=std::max(MaxX,double(X));
        MinY=std::min(MinY,double(Y));MaxY=std::max(MaxY,double(Y));
        MinZ=std::min(MinZ,double(Z));MaxZ=std::max(MaxZ,double(Z));
    }
    int Invalid=0;
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto P=At(M,I),N=Cross(Minus(At(M,I+1),P),Minus(At(M,I+2),P));
        double Total=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Total+=Dot(N,{X,Y,Z});
        }
        if (Total>=0. || Dot(N,N)<1.e-15)
        {
            if (++Invalid<=6)
                std::fprintf(stderr,"%s at %.3f %.3f %.3f, triangle %zu, dot %.6g, area^2 %.9g\n",
                             Name,P.X,P.Y,P.Z,I/3,Total,Dot(N,N));
        }
    }
    if (Invalid) std::fprintf(stderr,"%s invalid triangles %d\n",Name,Invalid);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                Name,M.Vertices.size(),M.Indices.size()/3,M.Vertices.size()*36+M.Indices.size()*4,
                MinX,MaxX,MinY,MaxY,MinZ,MaxZ,Rough,Mirror);
    std::fflush(stdout);
    assert(!Invalid && Mirror>.78 && Rough>.54);
    if (Key)
    {
        assert(MinZ>=-.0001 && MinZ<.0001 && MaxZ<1.);
        assert(MinX>-3. && MaxX<4. && MinY>=-5.51 && MaxY<=5.51);
    }
    else assert(MinX<=-265. && MaxX<=37. && MinZ<0. && MaxZ>=250.);
}

// Доля пути до первой поверхности, обе стороны. Проверка фиксированных
// ракурсов без персонажей и без привязки к материалу движка.
double First(const Mesh& M,Point Eye,Point Target)
{
    const auto Ray=Minus(Target,Eye);
    double Best=1.e4;
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto To=Minus(Eye,A),P=Cross(Ray,V),Q=Cross(To,U);
        const double Det=Dot(U,P);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(To,P)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::min(Best,D);
    }
    return Best;
}

void View(const Mesh& S)
{
    for (double Sign:{-1.,1.})
    {
        const Point Place{-15.,Sign*10.,105.};
        for (int Pitch:{-12,0,12})
        {
            auto K=PosadkaHome::Desk::Keys(Sign<0.);
            Yaw(K,0,Place,Pitch);
            for (const auto& V:K.Vertices)
            {
                const auto [X,Y,Z]=V.Position;
                assert(Z>=105. && X>-21. && X<-9. && std::abs(Y)>3. && std::abs(Y)<17.);
            }
            const Point Eye{-41.,-3.,135.};
            const Point Tag{-16.59,Place.Y-1.61,105.82};
            const double Grip=First(K,Eye,Tag);
            assert(Grip>.985 && Grip<1.01 && Grip<First(S,Eye,Tag));
        }
        const Point High{-15.,Sign*10.,115.};
        assert(std::abs(First(S,High,Place)-1.)<.0001);
    }
    for (double Y:{35.35,37.,38.65})
        assert(std::abs(First(S,{-35.,30.,132.},{-11.,Y,105.1})-1.)<.005);
    assert(std::abs(First(S,{-35.,30.,132.},{-10.,26.,106.2})-1.)<.006);
    assert(std::abs(First(S,{-54.,-11.,126.},{4.,0.,115.})-1.)<.01);
}
}

int main()
{
    namespace D=PosadkaHome::Desk;
    const auto S=D::Set(),K=D::Keys(false),L=D::Keys(true);
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    Check("set",S,false);
    Check("own",K,true);
    Check("loan",L,true);
    assert(S.Indices.size()+K.Indices.size()+L.Indices.size()<3*150000);
    View(S);
}
