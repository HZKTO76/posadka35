// №93. Статичная техника, свободное окно экрана и ход левой мембраны в см.
#include "../Source/Posadka35/PosadkaBogDesk.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaBog::Hardware;
using PosadkaBog::Mesh;

Point Read(const float* V) {return {V[0],V[1],V[2]};}
double Dot(Point A,Point B) {return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
double Radius(Point A) {return std::hypot(A.Y+56.,A.Z-104.);}

void Check(const Mesh& M,bool Moving)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double MinX=50.,MaxX=-50.,MaxR=0.,Area=0.;
    unsigned Feet=0;
    std::set<unsigned> Paint;
    for (const auto& V:M.Vertices)
    {
        const auto P=Read(V.Position),N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
        Paint.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        MinX=std::min(MinX,P.X);
        MaxX=std::max(MaxX,P.X);
        MaxR=std::max(MaxR,Radius(P));
        assert(P.X>=-31. && P.X<=48. && std::abs(P.Y)<=76. && P.Z>=90. && P.Z<=132.);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (!(Dot(N,N)>1.e-15 && Dot(N,D)<0.))
        {
            std::fprintf(stderr,"triangle %zu at %.3f %.3f %.3f dot %.9g\n",I/3,U.X,U.Y,U.Z,Dot(N,D));
            assert(false);
        }
        const double X0=std::min({U.X,V.X,W.X}),X1=std::max({U.X,V.X,W.X});
        const double Y0=std::min({U.Y,V.Y,W.Y}),Y1=std::max({U.Y,V.Y,W.Y});
        const double Z0=std::min({U.Z,V.Z,W.Z}),Z1=std::max({U.Z,V.Z,W.Z});
        assert(X0>-14. || Y1<-60. || Y0>30.);
        if (Z1==90.) {assert(N.Z>0.);++Feet;}
        if (Y0<26.65 && Y1>-26.65 && Z0<130. && Z1>100.)
        {
            assert(X0>=26.);
            if (X0==26. && X1==26.)
            {
                assert(Y0>=-26.65 && Y1<=26.65 && Z0>=100. && Z1<=130.);
                assert(N.X>0.);
                Area+=.5*N.X;
            }
        }
        // Для полного хода ±1,8 мм достаточно двух соосных цилиндров.
        // Перед прижимным кольцом диаметр подвеса меньше, чем в глубине.
        if (Moving)
        {
            for (const auto& P:{U,V,W})
                assert(Radius(P)<(X0-.18<8.215 ? 10.52:10.801));
        }
        else if (X1>7. && X0<12.655)
        {
            const double Limit=X1>8.215 ? 10.801:10.52;
            const double Bounds=std::hypot(std::clamp(-56.,Y0,Y1)+56.,std::clamp(104.,Z0,Z1)-104.);
            if (Bounds>Limit) continue;
            // У наклонных граней обода проверяем общую отделяющую плоскость.
            const auto R=Unit({0.,U.Y+V.Y+W.Y+168.,U.Z+V.Z+W.Z-312.});
            for (const auto& P:{U,V,W}) assert(Dot(R,Minus(P,{0.,-56.,104.}))>Limit);
        }
    }
    if (Moving)
    {
        assert(MaxR>10.799 && MaxR<10.801);
        assert(MinX-.18>7. && MaxX+.18<12.655);
    }
    else assert(std::abs(Area-53.3*30.)<.001 && Feet>100);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%u,%.3f\n",Moving ? "cone":"desk",
        M.Vertices.size(),M.Indices.size()/3,Paint.size(),MinX,MaxX,Feet,Area);
}
}

int main()
{
    const auto Desk=PosadkaBog::Desk(),Cone=PosadkaBog::Cone();
    std::fprintf(stderr,"triangles %zu + %zu\n",Desk.Indices.size()/3,Cone.Indices.size()/3);
    std::puts("part,vertices,triangles,colours,min_x_cm,max_x_cm,contact_triangles,screen_cm2");
    Check(Desk,false);
    Check(Cone,true);
    assert((Desk.Indices.size()+Cone.Indices.size())/3<=100000);
}
