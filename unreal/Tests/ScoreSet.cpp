// №66. Геометрия UE в сантиметрах до загрузки в движок. Проверяем и съёмные детали.
#include "../Source/Posadka35/PosadkaScoreSet.h"
#include "../Source/Posadka35/PosadkaScoreStage.h"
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

namespace X=PosadkaScore;
using Set=std::array<Mesh,X::Total>;
void Contact(const Set& M)
{
    for (int I=X::Arm;I<=X::Mobile;++I)
    {
        if (I==X::Fracture) continue;
        const auto P=X::Place({},I);
        const double D=First(M[X::DeskTop],{P.X,P.Y,145.},{P.X,P.Y,96.});
        assert(std::abs(D-1.)<.001);
        double Floor=1000.;
        for (const auto& Q:M[I].Vertices)
            Floor=std::min(Floor,P.Z+Q.Position[2]*(I==X::Mobile ? -1.:1.));
        assert(std::abs(Floor-96.)<.001);
    }
    // Проверяем сквозное отверстие обеих втулок и посадку на
    // металлические гильзы. Визуально такой же чёрный круг не прошёл бы.
    for (double Y:{-21.,21.})
    {
        const double A=X::Set::Detail::Bend(Y);
        assert(First(M[X::Arm],{A,Y,20.},{A,Y,-1.})>1.);
        assert(std::abs(First(M[X::Arm],{A+1.,Y,-20.},{A+1.,Y,0.})-1.)<.001);
    }
}
void Sweep(const Set& M)
{
    X::Take V;
    const double T=X::Yaw(V,X::Cage)*Pi/180.,C=std::cos(T),S=std::sin(T);
    const auto Local=[&](X::Site P)
    {
        const auto A=X::Handle(V);
        return Point{C*(P.X-A.X)+S*(P.Y-A.Y),-S*(P.X-A.X)+C*(P.Y-A.Y),P.Z-A.Z};
    };
    const auto Centre=[](Point P)
    {
        return X::Site{P.X+X::Joint.X,P.Y+X::Joint.Y,P.Z+X::Joint.Z};
    };
    // Оба края допустимого окна, удар в центр и полный промах.
    // На всех макропланах проверяем луч до трещины в координатах
    // самой переноски. Поворот и положение UE применены в обратном порядке.
    for (double Lock:{-1.,2.15,2.4,2.65})
    {
        V={};V.Cut(X::Phase::Sweep);
        int Count=0;
        for (int K=0;K<864;++K)
        {
            const auto Shot=X::Camera(V);
            if (Shot.Cut==489 || Shot.Cut==490 || Shot.Cut==492)
            {
                const auto Light=Local(X::Bulb(V));
                assert(std::abs(Light.X-19.)<.001 && std::abs(Light.Y)<.001 && std::abs(Light.Z+4.65)<.001);
                if (V.Hit && V.Now==X::Phase::Sweep && V.T>=V.Lock+.34)
                    assert(std::abs(X::Bulb(V).Y-X::Joint.Y)<.01);
                assert(X::Visible(V,X::Fracture)==V.Hit);
                for (int J:{73,159,256})
                {
                    const auto [A,B,H]=M[X::Fracture].Vertices.at(7*J+3).Position;
                    const auto P=Centre({A,B,H});
                    assert(First(M[X::Cage],Local(Shot.Eye),Local(P))>1.);
                }
                ++Count;
            }
            V.Advance(1./120.,0,Lock>0. && K+1==int(std::round(Lock*120.)));
        }
        assert(V.Hit==(Lock>0.) && Count>400);
    }
}
}
int main()
{
    constexpr const char* Names[]={"garage","table","arm","pass","crack","lamp","phone","call"};
    Set M;
    std::size_t Bytes=0;
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,rough,metal");
    for (int I=0;I<X::Total;++I)
    {
        M[I]=X::Set::Piece({},I);
        Bytes+=Check(M[I],Names[I]);
        std::fflush(stdout);
    }
    assert(Bytes<8*1024*1024);
    Contact(M);
    Sweep(M);
}
