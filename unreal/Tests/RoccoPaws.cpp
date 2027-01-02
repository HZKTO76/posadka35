// №87. Скольжение за непрерывную опору в см и невязка суставов.
// c++ -std=c++20 -O2 Tests/RoccoPaws.cpp -o /tmp/paws && /tmp/paws
#include "../Source/Posadka35/PosadkaRoccoDog.h"
#include "../Source/Posadka35/PosadkaRoccoStage.h"
#include <array>
#include <cassert>
#include <cstdio>

namespace
{
namespace X=PosadkaRocco;
namespace D=X::Dog;
namespace M=D::Motion;
using M::Point;
double Gap(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);}

struct Contact
{
    bool Down=false;
    Point First{};
    double Drift=0.;
    void Add(const D::Transform& T,Point Vertex)
    {
        const bool Here=T.At.Z==5.;
        const auto Spot=M::Attach(T,{},Vertex);
        if (Here && !Down) First=Spot;
        if (Here) Drift=std::max(Drift,Gap(First,Spot));
        Down=Here;
        if (Here) assert(std::abs(Spot.Z)<1.e-5);
    }
};
// Одна и та же нижняя вершина подушечки в течение всей опоры.
struct Sole
{
    Point Vertex{};
    explicit Sole(int I)
    {
        const auto Mesh=D::Build(I);
        for (const auto& V:Mesh.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            if (Z<Vertex.Z || (Z==Vertex.Z && X>Vertex.X)) Vertex={X,Y,Z};
        }
        assert(std::abs(Vertex.Z+5.)<1.e-5);
    }
};

// Угол наклона при переносе опускает когти. У всех вершин проверяем
// реальную высоту над горизонтальной плоскостью площадки.
void CheckFloor(int Hz,int Plan)
{
    X::Take V;
    V.Now=X::Phase::After;V.Matched=Plan!=0;V.Pick=Plan==2 ? 3:1;
    for (int I:{D::HandL,D::HandR,D::FootL,D::FootR})
    {
        const auto Mesh=D::Build(I);
        for (int K=0;K<=4*Hz;++K)
        {
            V.T=double(K)/Hz;
            V.Clock=29.+V.T;
            const auto A=X::Motion<D::Transform>(V,X::DogBase+I);
            const double C=std::cos(A.Pitch*M::Degree),S=std::sin(A.Pitch*M::Degree);
            double Low=100.;
            for (const auto& P:Mesh.Vertices)
                Low=std::min(Low,A.At.Z+P.Position[0]*S+P.Position[2]*C);
            assert(Low>=-1.e-5 && (A.At.Z!=5. || Low<1.e-5));
        }
    }
}
void Check(int Hz,int Plan,double Start,const std::array<Point,D::Count>& Pads)
{
    X::Take V;
    V.Now=X::Phase::After;
    V.Matched=Plan!=0;
    V.Pick=Plan==2 ? 3:1;
    std::array<Contact,D::Count> Before{},After{};
    std::array<D::Transform,D::Count> Old{};
    double Joint=0.,Speed=0.,Angle=0.,Rise=0.;
    for (int K=0;K<=4*Hz;++K)
    {
        V.T=double(K)/Hz;
        V.Clock=Start+V.T;
        const auto P=X::Path(V);
        const auto Fear=X::Fear(V);
        std::array<D::Transform,D::Count> Pose{};
        int Support=0;
        for (int I=D::ArmL;I<D::Count;++I)
        {
            const auto Local=D::Pose(I,V.Clock,P.Distance,P.Walk,Fear,P.Focus,P.Look);
            const D::Transform Ref{M::Attach({{P.X,P.Y,0.},P.Turn,0.},{},Local.At),
                                   P.Turn+Local.Yaw,Local.Pitch};
            auto& A=Pose[I];
            A=X::Motion<D::Transform>(V,X::DogBase+I);
            assert(std::isfinite(A.At.X+A.At.Y+A.At.Z+A.Yaw+A.Pitch));
            if (!K || K==4*Hz)
            {
                assert(Gap(A.At,Ref.At)<1.e-7);
                assert(std::abs(A.Yaw-Ref.Yaw)+std::abs(A.Pitch-Ref.Pitch)<1.e-7);
            }
            if (I==D::HandL || I==D::HandR || I==D::FootL || I==D::FootR)
            {
                Before[I].Add(Ref,Pads[I]);After[I].Add(A,Pads[I]);
                Rise=std::max(Rise,A.At.Z-5.);
                assert(M::Attach(A,{},Pads[I]).Z>=-1.e-5);
                if (A.At.Z==5.) ++Support;
            }
            if (I!=D::ArmL && I!=D::ArmR && I!=D::ThighL && I!=D::ThighR)
            {
                const auto End=M::Attach(Pose[I-1],M::Joint[I-1],M::Joint[I]);
                Joint=std::max(Joint,Gap(End,A.At));
            }
            if (K)
            {
                Speed=std::max(Speed,Hz*Gap(Old[I].At,A.At));
                const double Turn=std::remainder(A.Yaw-Old[I].Yaw,360.);
                Angle=std::max(Angle,Hz*std::hypot(Turn,A.Pitch-Old[I].Pitch));
            }
        }
        assert(Support>=2);
        Old=Pose;
    }
    double Was=0.,Now=0.;
    for (int I:{D::HandL,D::HandR,D::FootL,D::FootR})
    {
        Was=std::max(Was,Before[I].Drift);
        Now=std::max(Now,After[I].Drift);
    }
    if (Start==29.) std::printf("%d,%d,%.4f,%.8g,%.8g,%.2f,%.2f\n",Hz,Plan,Was,Now,Joint,Speed,Angle);
    assert(Was>10. && Now<1.e-6 && Joint<1.e-6);
    assert(Rise>5. && Rise<7. && Speed<640. && Angle<1250.);
}
}
int main()
{
    std::array<Point,D::Count> Pads{};
    for (int I:{D::HandL,D::HandR,D::FootL,D::FootR}) Pads[I]=Sole(I).Vertex;
    std::puts("hz,plan,before_cm,after_cm,joint_cm,limb_cm_s,turn_deg_s");
    for (int Hz:{30,60,120}) for (int Plan:{0,1,2})
    {
        CheckFloor(Hz,Plan);
        for (int J=0;J<8;++J) Check(Hz,Plan,29.+J*.33,Pads);
    }
}
