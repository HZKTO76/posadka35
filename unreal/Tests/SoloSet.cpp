// №63. Геометрия UE в сантиметрах до загрузки в движок. Проверяем и съёмные детали.
#include "../Source/Posadka35/PosadkaSoloSet.h"
#include "../Source/Posadka35/PosadkaSoloStage.h"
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

namespace X=PosadkaSolo;
Point Convert(PosadkaFirst::Point P){return {P.X,P.Y,P.Z};}
using Room=std::array<Mesh,X::Total>;


// Крупность из партера. На возврате виден корешок над рукой.
// В конце куплета поднятые руки оставляют открытыми лица обоих.
void Reaction(const Room& M)
{
    X::Take V;
    V.Pick=3;
    for (auto P:{X::Phase::Till,X::Phase::Verse})
    {
        V.Now=P;
        for (int J=0;J<=12;++J)
        {
            V.T=(P==X::Phase::Till ? 2.42:7.22)+.195*J;
            const auto C=X::Camera(V);
            const auto Eye=Convert(C.Eye),Axis=Unit(Minus(Convert(C.Target),Eye));
            const auto Across=Unit(Cross({0.,0.,1.},Axis)),Up=Cross(Axis,Across);
            for (auto Item:{X::Left,X::Right})
            {
                const double Angle=X::Pitch(V,Item)*Pi/180.;
                const Point Pivot=Convert(X::Place(V,Item));
                const auto Turn=[](Point Q,double A)
                {
                    return Point{Q.X*std::cos(A)-Q.Z*std::sin(A),Q.Y,Q.X*std::sin(A)+Q.Z*std::cos(A)};
                };
                const auto Local=[&](Point Q){return Turn(Minus(Q,Pivot),-Angle);};
                for (double S:{-1.,1.})
                    assert(First(M[Item],Local(Eye),Local({6.,S*66.,163.}))>1.);
                if (Item==X::Right || J<3 || J>6) continue;
                const Point Stub=Plus(Pivot,Turn({-19.4,4.,75.43},Angle));
                const Point Ray=Minus(Stub,Eye);
                const double Width=Dot(Ray,Axis)*std::tan(C.Fov*Pi/360.);
                assert(std::abs(Dot(Ray,Across))<Width && 2.39*std::abs(Dot(Ray,Up))<Width);
                assert(First(M[X::Front],Eye,Stub)>1.);
            }
        }
    }
    for (const auto& Vertex:M[X::Front].Vertices)
    {
        const auto [A,B,C]=Vertex.Position;
        assert(A>256. && A<305. && std::abs(B)<190. && C>=-78.);
    }
}

void Views(const Room& M)
{
    for (double S:{-1.,1.})
    {
        const Point Eye{4.,S*66.,164.},Head{31.,S*73.,154.};
        const auto& Stand=M[S>0. ? X::Guest:X::Lead];
        assert(std::abs(First(M[X::Hall],Eye,{4.,Eye.Y,0.})-1.)<1.e-6);
        for (double Side:{-1.,1.})
        {
            const auto P=Plus(Head,{12.*Side,0.,0.});
            const auto T=First(Stand,P,Head);
            assert(T>.75 && T<.8 && First(M[X::Marquee],P,Head)>1.);
        }
        for (const auto& V:Stand.Vertices)
        {
            const auto [A,B,C]=V.Position;
            assert(B*S>68. && B*S<200. && C>=0. && C<157.);
            if (C>12.) assert(A>28. && A<57.);
        }
        for (auto Lamp:{Point{139.,123.*S,294.},Point{-138.,156.*S,241.}})
            assert(First(M[X::Marquee],Lamp,Eye)>1.);
    }
    X::Take V;
    V.Pick=3;
    for (auto P:{X::Phase::Entry,X::Phase::Till,X::Phase::Verse,X::Phase::Call})
    {
        V.Now=P;
        for (int K:{0,1,2})
        {
            V.T=X::Seconds*K*.49999;
            const auto C=X::Camera(V);
            const auto From=Convert(C.Eye);
            if (P==X::Phase::Till)
            {
                const auto Offset=Convert(X::Display);
                const auto Key=Convert(X::Key);
                assert(std::abs(First(M[X::Refund],Minus(From,Offset),Minus(Key,Offset))-1.)<.00001);
                for (double D:{-1.,1.}) for (double S:{-1.,1.})
                {
                    const auto To=Plus(Offset,{3.91*D,7.3*S,1.051});
                    for (int J:{X::Lead,X::Ticket}) assert(First(M[J],From,To)>1.);
                    assert(First(M[X::Phone],Minus(From,Offset),Minus(To,Offset))>1.);
                }
            }
            else
            {
                for (int I:{X::Hall,X::Marquee,X::Front,X::Guest,X::Lead})
                    assert(First(M[I],From,{5.,-66.,164.})>1.);
            }
        }
    }
}
}

int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    constexpr const char* Names[]={"hall","marquee","lead","guest","front","phone","counter",
        "paid","free","refund","call","ticket","channel","left","right"};
    static_assert(std::size(Names)==X::Total);
    Room M;
    std::size_t Bytes=0;
    for (int I=0;I<X::Total;++I)
    {
        M[I]=X::Set::Piece({},I);
        Bytes+=Check(M[I],Names[I]);
    }
    assert(Bytes<=12*1024*1024);
    Views(M);
    Reaction(M);
}
