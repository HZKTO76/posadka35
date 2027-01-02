// №51. Контакт ладоней, полость амбушюров, радиус оголовья и бюджет P35M.
#include "../Source/Posadka35/PosadkaStudioPhones.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace Set=PosadkaStudio::Set;
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}
std::size_t Bytes(const Mesh& M)
{
    return M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
}

// Первый слой, включая накладные детали и края швов.
double Trace(const Mesh& M,Point From,Point Ray)
{
    double Best=1.e4;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto Delta=Minus(From,A),P=Cross(Ray,V),Q=Cross(Delta,U);
        const double Det=Dot(U,P);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(Delta,P)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S>=-.00001 && T>=-.00001 && S+T<=1.00001 && D>=0.) Best=std::min(Best,D);
    }
    return Best;
}
void Geometry(const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double Top=0.,Metal=0.,Cloth=0.;
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<.0001);
        assert(std::abs(X)<=4.5f && std::abs(Y)<=10.f && Z>=-5.30f);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        if (Z<5.30f) assert(std::abs(Y)>=5.f);
        Metal=std::max(Metal,-12.-V.UV[1]);
        Cloth=std::max(Cloth,-12.-V.UV[0]);
        Top=std::max(Top,double(Z));
    }
    assert(Top>15. && Top<16. && Metal>.8 && Cloth>.90);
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
}
void Fit(const Mesh& M,double S)
{
    // Диаметр непрерывной опоры не менее 54 мм, разброс до 0,2 мм.
    for (int X=-9;X<=9;++X) for (int Z=-9;Z<=9;++Z)
    {
        if (X*X+Z*Z>81) continue;
        const double D=Trace(M,{.3*X,11.*S,.3*Z},{0.,-S,0.});
        assert(D>.99999 && D<1.02001);
    }
    // Прилегание мягких валиков, с просветом до защитной ткани динамика.
    for (int I=0;I<32;++I)
    {
        const double T=2.*Pi*I/32.;
        const double D=Trace(M,{3.34*std::cos(T),0.,4.19*std::sin(T)},{0.,S,0.});
        assert(D>4.999 && D<5.02);
    }
    const double Recess=Trace(M,{},{0.,S,0.});
    assert(Recess>6.67 && Recess<6.76);
    for (double D:{-1.,1.})
        assert(std::abs(Trace(M,{D*5.,S*6.04,0.},{-D,0.,0.})-.5)<.0001);
    assert(std::abs(Trace(M,{0.,S*6.04,-6.},{0.,0.,1.})-.70)<.0001);
    for (int I=1;I<=24;++I)
    {
        const double T=Pi*I/48.;
        const double R=Trace(M,{0.,0.,6.86},{0.,S*std::cos(T),std::sin(T)});
        assert(R>7.25 && R<7.8);
    }
}
}

int main()
{
    const auto M=Set::Headphones();
    Geometry(M);
    for (double S:{-1.,1.}) Fit(M,S);
    const auto Scene=Bytes(Set::Room())+Bytes(Set::Desk())+Bytes(Set::Credits(true))+
        Bytes(Set::Credits(false))+2*Bytes(Set::Slider());
    std::puts("vertices,triangles,phones_bytes,studio_bytes,studio_two_pairs_bytes");
    std::printf("%zu,%zu,%zu,%zu,%zu\n",M.Vertices.size(),M.Indices.size()/3,Bytes(M),
        Scene+Bytes(M),Scene+2*Bytes(M));
    assert(Bytes(M)<=880*1024 && Scene+2*Bytes(M)<=4*1024*1024);
}
