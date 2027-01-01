// №82. Статическая геометрия окна, зазоры и формат вершин MI_1.
#include "../Source/Posadka35/PosadkaGiftCraft.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace G=PosadkaGift;
using namespace G::Set::Detail;
using PosadkaStory::Handset::Mesh;
Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

std::size_t Review(const Mesh& M,int I)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double Low[3]{1.e4,1.e4,1.e4},High[3]{-1.e4,-1.e4,-1.e4};
    double Rough=0.,Metal=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Normal;
        assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-4);
        for (int J=0;J<3;++J)
        {
            const double P=V.Position[J];
            assert(std::isfinite(P));
            Low[J]=std::min(P,Low[J]);High[J]=std::max(P,High[J]);
        }
        for (float A:V.UV) assert(A>=-13.f && A<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
    }
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),N=Cross(Minus(At(M,K+1),A),Minus(At(M,K+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K+J]).Normal;
            D+=Dot(N,{X,Y,Z});
        }
        if (!(D<0. && Dot(N,N)>1.e-15)) std::fprintf(stderr,"part %d at %g %g %g dot %g area %g\n",I,A.X,A.Y,A.Z,D,Dot(N,N));
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const char* Names[]{"facade","apron","window","hardware","service","board","shadow"};
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Names[I],M.Vertices.size(),M.Indices.size()/3,Bytes,
        Low[0],High[0],Low[1],High[1],Low[2],High[2],Rough,Metal);
    std::fflush(stdout);
    return Bytes;
}
using Props=std::array<Mesh,G::Shadow+1>;

// Лучи от указанных точек по настоящим треугольникам. Учитывается
// отдельный сдвиг стекла под прижимами. Расстояние в сантиметрах.
int FirstHit(const Props& P,Point Eye,Point Target,double Shift)
{
    const auto D=Unit(Minus(Target,Eye));
    int Item=-1;
    double Near=1.e6;
    for (int Part=0;Part<=G::Shadow;++Part)
    {
        const Point From=Minus(Eye,{0.,Part==G::Shadow ? Shift:0.,0.});
        const auto& M=P[Part];
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
            const auto H=Cross(D,V);
            const double F=Dot(H,U);
            if (std::abs(F)<1.e-10) continue;
            const auto R=Minus(From,A);
            const double S=Dot(R,H)/F;
            if (S<0. || S>1.) continue;
            const auto K=Cross(R,U);
            const double T=Dot(D,K)/F;
            if (T<0. || T+S>1.) continue;
            const double L=Dot(V,K)/F;
            if (L>0. && L<Near) {Near=L;Item=Part;}
        }
    }
    return Item;
}

void Contacts(const Props& P)
{
    // Высота бука в центре и опор шести предметов.
    bool Plane=false;
    for (const auto& V:P[G::Window].Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        if (X>85.f && X<100.f && std::abs(Y)<10.f && Z==104.f) Plane=true;
    }
    assert(Plane);
    for (Point Q: {Point{76.,-2.72,0.},{76.,2.72,0.},{88.,43.,0.},{88.,-43.,0.},
                   {96.,76.,0.},{88.5,2.,0.}})
    {
        double Floor=1.e4;
        for (const auto& V:P[G::Service].Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            if (std::hypot(X-Q.X,Y-Q.Y)<1.) Floor=std::min(Floor,double(Z));
        }
        assert(Floor>=104. && Floor<104.03);
    }
    for (const auto& M:P)
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            // Оба героя и пространство между их лицами и окном.
            if (Z>.5 && Z<197. && std::abs(Y)<95. && X>-90.) assert(X>60.);
        }
    double Dark=255.,Bright=0.;
    for (const auto& V:P[G::Shadow].Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>118.6 && X<118.8);
        if (std::hypot(Y-20.,Z-165.)<5.) Dark=std::min(Dark,double(V.Color[0]));
        if (std::hypot(Y-54.,Z-165.)<5.) Bright=std::max(Bright,double(V.Color[0]));
    }
    assert(Bright>4.*Dark);
    for (double Side:{-1.,1.})
    {
        assert(FirstHit(P,{36.,-17.,148.},{75.7,2.72*Side,104.6},0.)==G::Service);
        assert(FirstHit(P,{0.,0.,156.},{88.,43.*Side,109.},0.)==G::Service);
        // На планах вдоль улицы фон заполнен на обеих сторонах.
        for (double X:{-557.,-115.,0.,82.})
            assert(FirstHit(P,{0.,0.,160.},{X,Side*1600.,170.},0.)==G::Apron);
    }
    assert(FirstHit(P,{0.,-51.,146.},{114.,-51.,146.},0.)==G::Board);
    assert(FirstHit(P,{47.,91.,151.},{108.,185.,100.},0.)==G::Hardware);
    for (double Shift:{-7.,0.,7.})
        assert(FirstHit(P,{-65.,7.,161.},{119.,20.+Shift,165.},Shift)==G::Shadow);
}
}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,roughness,metallic");
    std::size_t Budget=0;
    Props P;
    for (int I=0;I<=G::Shadow;++I)
    {
        P[I]=G::SetPiece(I);
        Budget+=Review(P[I],I);
    }
    Contacts(P);
    assert(Budget<14*1024*1024);
    assert(G::SetPiece(G::Phone).Vertices.empty());
}
