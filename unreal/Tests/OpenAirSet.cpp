// №48. Геометрия UE в сантиметрах до загрузки в движок. Проверяем и съёмные детали.
#include "../Source/Posadka35/PosadkaOpenAirSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
        X0=std::min(X0,double(X));X1=std::max(X1,double(X));
        Y0=std::min(Y0,double(Y));Y1=std::max(Y1,double(Y));
        Z0=std::min(Z0,double(Z));Z1=std::max(Z1,double(Z));
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),N=Cross(Minus(At(M,I+1),A),Minus(At(M,I+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            D+=Dot(N,{X,Y,Z});
        }
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    assert(Rough>.37 && Metal>.73);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Отношение дистанции первого пересечения к длине отрезка, с обеих сторон.
double First(const Mesh& M,Point Eye,Point Target)
{
    const auto Ray=Minus(Target,Eye);
    double Best=1.e4;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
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

void Views(const Mesh& Stage,const Mesh& Stand,double S)
{
    const Point Eye{0.,S*66.,164.},Head{31.,S*73.,154.};
    assert(std::abs(First(Stage,Eye,{0.,Eye.Y,0.})-1.)<1.e-6);
    for (Point Camera:{Point{95.,S*110.,175.},Point{370.,0.,122.},Point{555.,-S*169.,205.}})
        for (auto M:{&Stage,&Stand}) assert(First(*M,Camera,Eye)>1.);
    // Стойки отличимы и не входят в тело. До центра капсюля точно 31 см по X.
    for (double Side:{-1.,1.})
    {
        const auto P=Plus(Head,{12.*Side,0.,0.});
        const auto T=First(Stand,P,Head);
        assert(T>.75 && T<.8 && First(Stage,P,Head)>1.);
    }
    for (const auto& V:Stand.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(Y*S>68. && Y*S<200. && Z>=0. && Z<157.);
        if (Z>12.) assert(X>28. && X<57.);
    }
    for (auto Lamp:{Point{145.,125.*S,300.},Point{-145.,160.*S,245.}})
        assert(First(Stage,Plus(Lamp,Scale(Unit(Minus(Eye,Lamp)),2.)),Eye)>1.);
}
}

int main()
{
    namespace Set=PosadkaOpenAir::Set;
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    const auto Stage=Set::Stage(),Lead=Set::Stand(false),Guest=Set::Stand(true);
    const auto Coin=Set::Coin(),Tow=Set::Strap();
    auto Bytes=Check(Stage,"stage");
    Bytes+=Check(Lead,"tsarev");
    Bytes+=Check(Guest,"utyug");
    Bytes+=Check(Coin,"coin");
    Bytes+=Check(Tow,"strap");
    assert(Bytes<=4*1024*1024);
    Views(Stage,Lead,-1.);
    Views(Stage,Guest,1.);
    for (double Y:{-105.,0.,105.}) for (double Z:{220.,268.})
        assert(std::abs(First(Stage,{392.,0.,124.},{-210.,Y,Z})-1.)<.003);
    // Общий план входа (240) и отъезд в финале куплета (249).
    // Проверь экран ноутбука в пределах 16:9, включая края двух дорожек.
    const auto Screen=[&](Point Eye,Point Focus,double Fov)
    {
        const auto Forward=Unit(Minus(Focus,Eye)),Right=Unit(Cross({0.,0.,1.},Forward));
        const auto Up=Cross(Forward,Right);
        for (double Y:{-243.,-217.}) for (double Z:{87.,101.})
        {
            const Point Pixel{-129.1-.14*(Y+229.7)-.23*(Z-94.),Y,Z};
            const auto Ray=Minus(Pixel,Eye);
            const double Half=Dot(Forward,Ray)*std::tan(Fov*Pi/360.);
            assert(std::abs(Dot(Ray,Right))<Half && std::abs(Dot(Ray,Up))<Half*9./16.);
            assert(std::abs(First(Stage,Eye,Pixel)-1.)<.001);
            assert(First(Lead,Eye,Pixel)>1. && First(Guest,Eye,Pixel)>1.);
        }
    };
    Screen({385.,-122.,132.},{-39.,6.,148.},64.);
    Screen({372.,108.,162.},{-22.,0.,154.},65.);
    // Лоток только у Царёва. Пятак и трос лежат на своих опорах, без зазора.
    const Point Tray{47.,-97.,108.8},Crate{-95.,169.,72.};
    assert(std::abs(First(Lead,Plus(Tray,{0.,0.,1.}),Tray)-1.)<1.e-5);
    assert(First(Guest,{47.,97.,115.},{47.,97.,108.8})>1.);
    assert(std::abs(First(Coin,Minus(Tray,{0.,0.,1.}),Tray)-1.)<1.e-5);
    assert(std::abs(First(Stage,Plus(Crate,{0.,0.,1.}),Crate)-1.)<1.e-5);
    assert(std::abs(First(Tow,Minus(Crate,{0.,0.,1.}),Crate)-1.)<1.e-5);
}
