// №54. Точки опоры, нормали и кинематика школьного автобуса.
#include "../Source/Posadka35/PosadkaBusStopSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaBusStop;
namespace Set=X::Set;
struct Extent {double X0,X1,Y0,Y1,Z0,Z1;};
Extent Bounds[Set::Count];

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name,int Index)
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
    Bounds[Index]={X0,X1,Y0,Y1,Z0,Z1};
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Луч от регистратора или опорной точки до первого треугольника.
// Только для статического положения на остановке (первые 120 мс).
double First(const Mesh& M,int Item,Point From,Point To)
{
    const auto P=X::BusPlace(0.,Item);
    const double Angle=X::BusTurn(0.,Item).Z*Pi/180.;
    const auto Inverse=[&](Point V)
    {
        const double C=std::cos(Angle),S=std::sin(Angle);
        return Point{C*(V.X-P.X)+S*(V.Y-P.Y),C*(V.Y-P.Y)-S*(V.X-P.X),V.Z-P.Z};
    };
    const auto Eye=Inverse(From),Ray=Minus(Inverse(To),Eye);
    double Best=1.e4;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto W=Minus(Eye,A),H=Cross(Ray,V),Q=Cross(W,U);
        const double Det=Dot(U,H);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(W,H)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::min(Best,D);
    }
    return Best;
}

using Parts=std::array<Mesh,Set::Count>;
void Contact(const Parts& A)
{
    using namespace X::Street;
    const auto& Stop=A[Pavement];
    for (double Y:{-38.,38.})
        assert(std::abs(1.-First(Stop,Pavement,{0.,Y,36.},{0.,Y,0.}))<1.e-6);
    for (int Item:{FrontAxle,BackAxle})
    {
        const auto P=X::BusPlace(0.,Item);
        const auto B=Bounds[Item];
        assert(std::abs(B.Z0+Hub)<1.e-5 && std::abs(B.Z1-Hub)<1.e-5);
        for (double S:{-1.,1.})
        {
            const double X0=P.X+106.*S;
            const double Depth=First(Stop,Pavement,{X0,P.Y,P.Z},{X0,P.Y,RoadZ});
            assert(std::abs(Depth-1.)<.006);
        }
    }
    // За дверями никого нет. Стойка павильона, открытые створки, корпус и
    // тяги зеркал не должны закрывать номер при наведении регистратора.
    for (double Y:{-24.,-4.,16.}) for (double Z:{152.,165.,178.})
    {
        const Point Eye{79.,-41.,116.},Mark{275.51,Y,Z};
        for (int I=0;I<Set::Count;++I)
        {
            const double Hit=First(A[I],I,Eye,Mark);
            if (I==Hull) assert(Hit>.9998 && Hit<1.001);
            else assert(Hit>1.);
        }
    }
    // Внешние углы обоих крупных планов (42°, 2,39:1) выходят за стену
    // остановки. Во время наезда там должна оставаться обжитая улица.
    const double H=std::tan(21.*Pi/180.);
    for (double S:{-1.,1.}) for (double T:{0.,.5,1.})
    {
        const Point Eye{98.-8.*T,-13.*S,158.+6.*T};
        const auto Gaze=Unit(Minus({9.,37.*S,158.},Eye));
        const auto Right=Unit(Cross({0.,0.,1.},Gaze)),Up=Cross(Gaze,Right);
        for (double Edge:{.8,1.}) for (double Z:{-1.,0.,1.})
        {
            const auto Ray=Plus(Gaze,Plus(Scale(Right,-S*H*Edge),Scale(Up,Z*H/2.39)));
            const double End=First(Stop,Pavement,Eye,Plus(Eye,Scale(Ray,1500.)));
            assert(End>.08 && End<1.);
        }
    }
    // Старые неподвижные шины и стёкла передней двери действительно сняты.
    for (const auto& V:A[Hull].Vertices)
    {
        const auto [U,W,Z]=V.Position;
        assert(!(std::abs(W)>94.9 && std::pow(std::abs(U)-207.,2.)+std::pow(Z-46.,2.)<46.1*46.1));
        if (W>124.6 && U>287. && U<353. && Z>96. && Z<216.)
            assert(V.UV[0]!=-12.f-PosadkaStranded::Coach::Pane.Rough);
    }
}

void Motion(const Parts& A,int Hz,std::FILE* Out)
{
    using namespace X::Street;
    double Last=0.,Speed=0.,MaxA=0.,Closest=1000.,Gap=1000.,Lift=0.;
    for (int J=0;J<=8*Hz;++J)
    {
        const double T=double(J)/Hz;
        const double S=X::Travel(T),V=(S-Last)*Hz,Acc=Hz*(V-Speed);
        assert(V>=0. && V<=30./.036+1.e-6 && Acc>=-1.e-6 && Acc<146.);
        assert((S==0.)==(T<=MoveAt));
        Speed=V;Last=S;MaxA=std::max(MaxA,Acc);
        const auto Body=X::BusPlace(T,Hull);
        double Front=1.e4,Rear=-1.e4;
        for (int I:{FrontLeaf,BackLeaf})
        {
            const auto P=X::BusPlace(T,I);
            const double Turn=X::BusTurn(T,I).Z;
            assert(T<ShutAt || std::abs(Turn-90.)<1.e-8);
            if (T>ShutAt) continue;
            const double C=std::cos(Turn*Pi/180.),Sin=std::sin(Turn*Pi/180.);
            for (const auto& B:A[I].Vertices)
            {
                const auto [L,D,H]=B.Position;
                const double DX=P.X+L*C-D*Sin;
                const double DY=P.Y+L*Sin+D*C;
                Closest=std::min(Closest,DX-175.);
                if (I==FrontLeaf) Front=std::min(Front,DY);
                else Rear=std::max(Rear,DY);
                assert(H+P.Z>18. && DX<276.);
            }
        }
        Gap=std::min(Gap,Front-Rear);
        for (int I:{FrontAxle,BackAxle})
        {
            const auto P=X::BusPlace(T,I);
            const auto Turn=X::BusTurn(T,I);
            assert(std::abs(P.Y-Body.Y-(I==FrontAxle ? 207.:-207.))<1.e-6);
            const double Angle=Turn.Y*Pi/180.;
            assert(std::abs(Angle*Hub+S)<1.e-6);
            const double C=std::cos(Angle),Sin=std::sin(Angle);
            double Floor=1.e3;
            for (const auto& B:A[I].Vertices)
            {
                const auto [L,D,H]=B.Position;
                Floor=std::min(Floor,P.Z+L*Sin+H*C-RoadZ);
            }
            assert(Floor>-.001 && Floor<.09);
            Lift=std::max(Lift,Floor);
        }
    }
    assert(Gap>.35 && Gap<.51 && Closest>55.);
    assert(X::Travel(10.)==Last && X::Travel(-1.)==0.);
    assert(X::BusPlace(8.,Hull).Y+Bounds[Hull].X0>1900.);
    if (Out) std::fprintf(Out,"%d,%d,%.4f,%.5f,%.5f,%.4f,%.4f,%.4f\n",
        Hz,8*Hz+1,Last,Speed*.036,MaxA*.01,Closest,Gap,Lift*10.);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_roughness,max_metal");
    constexpr const char* Names[]{"street","hull","rear_axle","front_axle","rear_leaf","front_leaf"};
    static_assert(std::size(Names)==Set::Count);
    Parts A;
    std::size_t Bytes=0;
    for (int I=0;I<Set::Count;++I)
    {
        A[I]=Set::Piece(I);
        Bytes+=Check(A[I],Names[I],I);
    }
    assert(Bytes<6'500'000);
    Contact(A);
    auto* Trace=argc==2 ? std::fopen(argv[1],"w"):nullptr;
    if (argc==2 && !Trace) return 3;
    if (Trace) std::fputs("hz,frames,distance_cm,last_kph,peak_accel_mps2,kerb_gap_cm,door_gap_cm,tyre_lift_mm\n",Trace);
    for (int Hz:{30,60,120}) Motion(A,Hz,Trace);
    return Trace ? std::fclose(Trace):0;
}
