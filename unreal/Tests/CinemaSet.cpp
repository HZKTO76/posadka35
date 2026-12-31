// №64. Геометрия UE в сантиметрах до загрузки в движок. Проверяем и съёмные детали.
#include "../Source/Posadka35/PosadkaCinemaSet.h"
#include "../Source/Posadka35/PosadkaCinemaStage.h"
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

namespace X=PosadkaCinema;
Point Convert(PosadkaFirst::Point P){return {P.X,P.Y,P.Z};}
using Room=std::array<Mesh,X::Total>;


// Сетка из Hand. На палец приходятся две стороны кисти, окружность
// пальца и ноготь. У самой складки нормали расходятся от параллельных
// до противоположных, но кромки не должны размыкаться.
void Seams(const Mesh& M)
{
    constexpr int W=21,H=49,Patch=W*H,Stride=2*Patch+41*62+18*15;
    int Pairs=0;
    const auto Compare=[&](int A,int B)
    {
        const auto& U=M.Vertices.at(A);
        const auto& V=M.Vertices.at(B);
        double Gap=0.,Delta=0.;
        for (int K=0;K<3;++K)
        {
            const double D=U.Position[K]-V.Position[K],N=U.Normal[K]-V.Normal[K];
            Gap+=D*D;Delta+=N*N;
        }
        ++Pairs;
        assert(Gap<1.e-6);
        return std::sqrt(Delta);
    };
    for (int I=0;I<4;++I) for (int S=0;S<2;++S)
    {
        const int Start=Stride*I+Patch*S,Base=Stride*I+2*Patch;
        for (int K=0;K<W;++K)
            assert(Compare(Start+W*(H-1)+K,Base+(10+20*S+K)%40)<.001);
        if (I==3) continue;
        double Last=0.;
        for (int J=0;J<H;++J)
        {
            const int Row=Start+J*W;
            const double D=Compare(Row+(S ? 0:W-1),Row+Stride+(S ? W-1:0));
            if (J<33) assert(D<.001);
            assert(D>=Last-.001 && D<Last+.41);
            Last=D;
        }
        assert(Last>1.999);
    }
    assert(Pairs==462);
}

// Зона хвата в системе координат конверта. Лицо, наклейка и банкноты
// проверяются раздельно, включая одновременный контакт обоих участников.
void Hands(const Room& M)
{
    X::Take V;
    V.Now=X::Phase::Play;
    double Gap[2]={1.e4,1.e4};
    for (int I=0;I<=144;++I)
    {
        V.T=I/30.;
        const auto Paper=Convert(X::Place(V,X::Packet));
        for (auto Item:{X::Signer,X::Giver})
        {
            const auto Offset=Minus(Convert(X::Place(V,Item)),Paper);
            for (const auto& A:M[Item].Vertices)
            {
                const auto [X0,Y0,Z0]=A.Position;
                const auto [X1,Y1,Z1]=Plus(Offset,{X0,Y0,Z0});
                const double Side=std::max({std::abs(X1+1.955)-1.955,std::abs(Y1)-83.5,std::abs(Z1)-34.5});
                const double Cash=std::max({std::abs(X1+1.99)-.99,std::abs(Y1+9.)-55.,std::abs(Z1-34.)-12.3});
                const double Label=std::max({std::abs(X1+4.2)-.27,std::abs(Y1+6.)-60.,std::abs(Z1+3.)-15.});
                assert(Side>0. && Cash>0. && Label>0.);
                if (I==48) Gap[Item==X::Signer]=std::min(Gap[Item==X::Signer],Label);
            }
        }
    }
    assert(Gap[0]<.3 && Gap[1]<.3);
}

// Кольцо, бирка, циферблат и эмблема на бумаге должны оставаться
// перед объективом. Пробуем лучи к деталям, а не только к центру объекта.
void Views(const Room& M)
{
    X::Take V;
    V.Now=X::Phase::Play;
    for (int I=0;I<24;++I)
    {
        V.Friend=I>=12;
        V.T=V.Friend ? 2.4+.18*(I-12):1.91+.23*I;
        V.Hit=V.T>=V.Beat();
        const auto C=X::Camera(V);
        const Point Eye=Convert(C.Eye),Axis=Unit(Minus(Convert(C.Target),Eye));
        const auto Across=Unit(Cross({0.,0.,1.},Axis)),Up=Cross(Axis,Across);
        const auto Paper=Convert(X::Place(V,X::Packet));
        const auto Ring=Convert(X::Emblem(V));
        for (double U:{-1.,0.,1.}) for (double D:{-1.,0.,1.})
        {
            const Point Target=V.Friend ? Plus(Ring,{0.,4.*U,4.*D}):Plus(Paper,{-4.39,-6.+46.*U,-3.+5.*D});
            const auto Ray=Minus(Target,Eye);
            const double W=Dot(Ray,Axis)*std::tan(C.Fov*Pi/360.);
            assert(std::abs(Dot(Ray,Across))<W && 2.39*std::abs(Dot(Ray,Up))<W);
            assert(First(M[X::Screen],Eye,Target)>1.);
            for (auto Item:{X::Giver,X::Signer})
            {
                const auto P=Convert(X::Place(V,Item));
                const double Range=First(M[Item],Minus(Eye,P),Minus(Target,P));
                if (V.Friend && Item==X::Signer) assert(std::abs(1.-Range)<.015);
                else assert(Range>1.);
            }
        }
    }
    V.Now=X::Phase::Entry;
    V.T=5.73;
    for (double Y:{-161.,0.,181.})
        assert(First(M[X::Hall],Convert(X::Camera(V).Eye),{737.,Y,47.})>1.);
    V.Now=X::Phase::Found;
    V.T=3.66;
    const auto Eye=Convert(X::Camera(V).Eye);
    const double D=First(M[X::Table],Eye,{55.,65.,75.});
    assert(std::abs(1.-D)<.01);
}
}

int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    constexpr const char* Names[]={"hall","machine","table","disk","screen","packet","giver","signer",
        "glint","music","mirror","cursor","stop","unit0","unit1","unit2","unit3","unit4",
        "decimal0","decimal1","decimal2","decimal3","decimal4","decimal5","decimal6","decimal7","decimal8","decimal9"};
    static_assert(std::size(Names)==X::Total);
    Room M;
    std::size_t Bytes=0;
    for (int I=0;I<X::Total;++I)
    {
        M[I]=X::Set::Piece({},I);
        Bytes+=Check(M[I],Names[I]);
    }
    assert(Bytes<=12*1024*1024);
    constexpr int Segments[]={6,2,5,5,4,5,6,3,7,6};
    for (int I=0;I<10;++I)
    {
        const auto Count=std::size_t(Segments[I]*8);
        if (I<5) assert(M[X::Unit+I].Vertices.size()==Count);
        assert(M[X::Decimal+I].Vertices.size()==Count+4);
    }
    Views(M);
    for (auto Item:{X::Giver,X::Signer}) Seams(M[Item]);
    Hands(M);
}
