// c++ -std=c++20 -O2 unreal/Tests/RoccoDog.cpp -o /tmp/rocco-dog && /tmp/rocco-dog
// Стойка, фазы шага и пригибание овчарки, без UE.
#include "../Source/Posadka35/PosadkaRoccoDog.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace D=PosadkaRocco::Dog;
using PosadkaStory::Handset::Mesh;
using PosadkaFirst::Point;
using D::Transform;

struct Bounds
{
    double Left=1.e4,Right=-1.e4,Width=0.,Floor=1.e4,Top=-1.e4;
    void Add(double X,double Y,double Z)
    {
        Left=std::min(Left,X);Right=std::max(Right,X);
        Width=std::max(Width,std::abs(Y));Floor=std::min(Floor,Z);Top=std::max(Top,Z);
    }
};

void Check(const Mesh& M)
{
    using namespace D::Coat;
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        for (float X:V.Position) assert(std::isfinite(X));
        for (float T:V.UV) assert(T>=-13.f && T<=-12.f);
        const auto [X,Y,Z]=V.Normal;
        assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-5);
        assert(V.Color[3]==255);
    }
    for (auto I:M.Indices) assert(I<M.Vertices.size());
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto I=M.Indices[K],J=M.Indices[K+1],L=M.Indices[K+2];
        const auto A=Position(M,I),B=Position(M,J),C=Position(M,L);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        const auto V=Plus(Plus(Normal(M,I),Normal(M,J)),Normal(M,L));
        assert(Dot(N,N)>1.e-15 && Dot(N,V)<0.);
    }
}

bool Pad(int I){return I==D::HandL || I==D::HandR || I==D::FootL || I==D::FootR;}

void Join(const Transform& Parent,const Transform& Child,int A,int B)
{
    const auto P=D::Motion::Attach(Parent,D::Motion::Joint[A],D::Motion::Joint[B]);
    assert(std::hypot(P.X-Child.At.X,P.Y-Child.At.Y,P.Z-Child.At.Z)<1.e-7);
}

void Fit(int I,const Mesh& M,Transform T,Bounds& B)
{
    const auto A=T.Yaw*D::Motion::Degree,P=T.Pitch*D::Motion::Degree;
    const double C=std::cos(A),S=std::sin(A),U=std::cos(P),V=std::sin(P);
    double Ground=1000.;
    for (const auto& W:M.Vertices)
    {
        const auto [X,Y,Z]=W.Position;
        const double R=X*U-Z*V,H=T.At.Z+X*V+Z*U;
        B.Add(T.At.X+R*C-Y*S,T.At.Y+Y*C+R*S,H);
        Ground=std::min(Ground,H);
    }
    if (Pad(I) && T.At.Z==5.) assert(std::abs(Ground)<1.e-5);
    if (I==D::Plume) assert(Ground>.5);
}

void Stride()
{
    // В фазе опоры локальное смещение нейтрализует пройденный путь.
    for (int I:{D::HandL,D::HandR,D::FootL,D::FootR})
    {
        const auto Side=D::Motion::Joint[I].Y;
        const double Start=52.-(Side>0. ? 26.:0.)-(I>=D::ThighL ? 13.:0.);
        const double X=D::Pose(I,0.,Start,1.,0.,0.).At.X;
        double Rise=0.;
        for (int K=0;K<=104;++K)
        {
            const double Distance=Start+K*.5;
            const auto T=D::Pose(I,K/120.,Distance,1.,0.,0.);
            Rise=std::max(Rise,T.At.Z-5.);
            if (K<=52) assert(T.At.Z==5. && std::abs(T.At.X+.5*K-X)<1.e-6);
            if (K==104) assert(T.At.Z==5. && std::abs(T.At.X-X)<1.e-6);
        }
        assert(Rise>5. && Rise<7.);
    }
}
}

int main()
{
    std::array<Mesh,D::Count> Model;
    std::size_t Vertices=0,Triangles=0,Bytes=0;
    for (int I=0;I<D::Count;++I)
    {
        auto& M=Model[I];
        M=D::Build(I);Check(M);
        Vertices+=M.Vertices.size();Triangles+=M.Indices.size()/3;
        Bytes+=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    }
    assert(Bytes<12*1024*1024 && D::Build(D::Count).Vertices.empty() && D::Build(-1).Vertices.empty());
    Bounds Rest,Range;
    Fit(D::Body,Model[D::Body],D::Pose(D::Body,0.,0.,0.,0.,0.),Rest);
    assert(Rest.Top>61.5 && Rest.Top<63. && Rest.Left< -32. && Rest.Right>32.);
    for (int J=0;J<=320;++J)
    {
        const double Clock=J*.223,Distance=J*3.45,Fear=(J%13)/12.,Walk=(J%9)/8.,Listen=(J%7)/6.;
        const auto At=[&](int I){return D::Pose(I,Clock,Distance,Walk,Fear,Listen,38.*std::cos(Clock));};
        int Support=0;
        for (int I=0;I<D::Count;++I)
        {
            const auto T=At(I);
            Fit(I,Model[I],T,Range);
            if (Pad(I) && T.At.Z==5.) ++Support;
            if (I>=D::ArmL && !Pad(I)) Join(T,At(I+1),I,I+1);
        }
        assert(Support>=2);
        Join(At(D::Body),At(D::Neck),D::Body,D::Neck);
        Join(At(D::Neck),At(D::Head),D::Neck,D::Head);
        for (int I:{D::EarL,D::EarR,D::Jaw}) Join(At(D::Head),At(I),D::Head,I);
        Join(At(D::Body),At(D::Tail),D::Body,D::Tail);
        Join(At(D::Tail),At(D::Plume),D::Tail,D::Plume);
    }
    assert(Range.Floor>=-1.e-5 && Range.Left>=-72. && Range.Right<72. && Range.Top<93. && Range.Width<26.);
    const auto Alert=[](int I){return D::Pose(I,0.,0.,0.,0.,1.);};
    const auto Low=[](int I){return D::Pose(I,0.,0.,0.,1.,0.);};
    assert(Low(D::Head).At.Z<Alert(D::Head).At.Z-9.);
    assert(Low(D::EarL).Pitch>Alert(D::EarL).Pitch+30.);
    assert(Low(D::Plume).At.X>Alert(D::Plume).At.X+8.);
    Stride();
    std::printf("Rocco %d parts, %zu vertices, %zu triangles, %zu bytes, 321 poses, "
                "X %.2f..%.2f Y +/-%.2f Z %.3f..%.2f cm\n",D::Count,Vertices,Triangles,Bytes,
                Range.Left,Range.Right,Range.Width,Range.Floor,Range.Top);
}
