// c++ -std=c++20 -O2 -Wall -Wextra -Werror unreal/Tests/RotorCraft.cpp -o /tmp/craft && /tmp/craft
// №88. Габариты, посадочная плоскость, обзор пилота и ометаемые винтами зоны.
#include "../Source/Posadka35/PosadkaRotorCraft.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
namespace C=PosadkaRotor::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::FirstDeck::Detail::Minus;
using PosadkaStory::FirstDeck::Detail::Plus;
using PosadkaStory::FirstDeck::Detail::Cross;
struct Prop
{
    PosadkaFirst::Point P;
    double Yaw,Pitch;
};
using Assembly=std::array<Mesh,C::Total>;

double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
Point Read(const float* P){return {P[0],P[1],P[2]};}
Point At(const Mesh& M,std::size_t J){return Read(M.Vertices.at(M.Indices.at(J)).Position);}

void Quality(int I,const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5 && V.Color[3]==255);
        for (float F:V.Position) assert(std::isfinite(F));
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
    }
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K);
        const auto N=Cross(Minus(At(M,K+1),A),Minus(At(M,K+2),A));
        Point Axis{};
        for (int J=0;J<3;++J) Axis=Plus(Axis,Read(M.Vertices[M.Indices[K+J]].Normal));
        if (!(Dot(N,N)>1.e-15 && Dot(N,Axis)<0.))
            std::fprintf(stderr,"part %d triangle %zu at %.2f %.2f %.2f\n",I,K/3,A.X,A.Y,A.Z);
        assert(Dot(N,N)>1.e-15 && Dot(N,Axis)<0.);
    }
}

void Sightline(const Assembly& Parts,Point Start,Point End)
{
    const auto D=Minus(End,Start);
    for (int I:{C::Hull,C::Interior,C::Engine})
    {
        const auto& M=Parts[I];
        for (std::size_t K=0;K<M.Indices.size();K+=3)
        {
            const auto A=At(M,K),E=Minus(At(M,K+1),A),F=Minus(At(M,K+2),A);
            const auto H=Cross(D,F),Q=Minus(Start,A),R=Cross(Q,E);
            const double Det=Dot(E,H);
            if (std::abs(Det)<1.e-9) continue;
            const double U=Dot(Q,H)/Det,V=Dot(D,R)/Det,T=Dot(F,R)/Det;
            if (U<0. || V<0. || U+V>1. || T<0. || T>1.) continue;
            std::fprintf(stderr,"ray blocked by part %d triangle %zu near %.2f %.2f %.2f\n",I,K/3,A.X,A.Y,A.Z);
            assert(false);
        }
    }
}

void Clearance(const Assembly& Parts)
{
    // Допуск учитывает ширину хорды за радиусом конца передней кромки.
    for (int I:{C::Main,C::Tail})
    {
        double Reach=0.;
        for (const auto& V:Parts[I].Vertices)
        {
            const auto P=Read(V.Position);
            const double R=std::hypot(P.X,I==C::Main ? P.Y:P.Z);
            Reach=std::max(Reach,R);
            if (I==C::Main && R>52.) assert(P.Z>-8. && P.Z<13.);
            if (I==C::Tail && R>12.) assert(std::abs(P.Y)<3.);
        }
        const double Span=I==C::Main ? C::Radius:C::TailRadius;
        assert(Reach>=Span-.05 && Reach<Span+.56);
        for (int J=0;J<=720;++J)
        {
            const auto T=C::Motion<Prop>(I,J/144.);
            const double Y=I==C::Main ? T.Yaw:T.Pitch;
            const double Expected=J/144.*360.*(I==C::Main ? 1.:-C::Ratio);
            assert(std::abs(std::remainder(Y-Expected,360.))<1.e-8);
            assert(I==C::Main ? T.Pitch==0.:T.Yaw==0.);
        }
    }
    for (int I:{C::Hull,C::Interior,C::Engine})
    {
        const auto T=C::Motion<Prop>(I,18.51);
        assert(T.P.X==0. && T.P.Y==0. && T.P.Z==0. && T.Yaw==0. && T.Pitch==0.);
        for (const auto& V:Parts[I].Vertices)
        {
            const auto P=Read(V.Position);
            const double R=std::hypot(P.X-C::Mast.X,P.Y-C::Mast.Y);
            if (R>52. && R<C::Radius+1.) assert(P.Z<C::Mast.Z-14.);
            const double D=std::hypot(P.X-C::Gearbox.X,P.Z-C::Gearbox.Z);
            if (D>12. && D<C::TailRadius+1.) assert(P.Y>C::Gearbox.Y+4.);
            // Свободный объём для овчарки поперёк задней площадки.
            if (std::abs(P.X-C::DogSpot.X)<24. && std::abs(P.Y-C::DogSpot.Y)<65.)
                assert(P.Z<=.001 || P.Z>96.);
        }
    }
}

void Contact(const Mesh& Body)
{
    int Front[2]{},Back[2]{};
    double Fore=-1.e3;
    for (const auto& V:Body.Vertices)
    {
        const auto P=Read(V.Position);
        Fore=std::max(Fore,P.X);
        assert(P.Z>=C::Ground-.001);
        if (P.Z>C::Ground+.001) continue;
        const int S=P.Y>31.;
        assert(std::abs(P.Y-(S ? 134.:-72.))<.1);
        if (P.X>91.9) ++Front[S];
        if (P.X< -201.9) ++Back[S];
    }
    assert(Front[0] && Back[0] && Front[1] && Back[1]);
    assert(std::abs(Fore-C::Nose.X)<.001);
}
}

int main()
{
    Assembly Parts;
    std::size_t Vertices=0,Triangles=0,Bytes=0;
    for (int I=0;I<C::Total;++I)
    {
        auto& M=Parts[I];M=C::Part(I);Quality(I,M);
        Vertices+=M.Vertices.size();Triangles+=M.Indices.size()/3;
        Bytes+=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    }
    assert(C::Part(-1).Vertices.empty() && C::Part(C::Total).Vertices.empty());
    assert(Bytes<12*1024*1024);
    Contact(Parts[C::Hull]);Clearance(Parts);
    for (double Y:{0.,62.})
    {
        for (double Z:{115.,124.,135.})
            Sightline(Parts,{53.,31.,131.},{9.,Y,Z});
        Sightline(Parts,{19.,Y,128.},{510.,Y,91.});
    }
    Sightline(Parts,{53.,31.,131.},{477.,31.,101.});
    std::printf("Rotorcraft %d parts, %zu vertices, %zu triangles, %zu bytes. Skids, cabin and rotors OK\n",
                C::Total,Vertices,Triangles,Bytes);
}
