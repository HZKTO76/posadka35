// Real P35G chains on the two sides of the camera cut. No actor or scene mocks.
// Compile from unreal/ with -ISource/Posadka35 and pass runtime/hero.gait.
#include "PosadkaSillSeat.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace
{
using namespace PosadkaSill;
using Bones=std::array<float,27*12>;
using Action=PosadkaDoorway::Action;

float Length(Vec V) {return std::sqrt(V.Size2());}
Vec Point(const Bones& B,int I,Vec P) {return Get(B.data(),I).Point(P);}
void Check(const PosadkaGait::Library& Gait,bool Passenger,bool Utug,int Hz,double Angle,bool Baseline)
{
    const float Side=Passenger ? 1.f:-1.f;
    const auto Sample=[&](float T)
    {
        Bones B{};
        Gait.Sample(T+1.f,0,0,0,0,0,2.f,B.data());
        Frame Path{T,Passenger,{Side*1.485f,-.02f,-.08f}};
        Path.Steer=Angle;
        Settle(Path).Apply(Gait,B.data(),Utug);
        for (int I=1;I<25;++I)
        {
            const auto V=Gait.BindPoint<Vec>(I);
            assert(Length(Point(B,I,V)+Point(B,Gait.ParentOf(I),V)*(-1.f))<.00001f);
        }
        return B;
    };
    const int Cut=int(std::lround(Hz*Action::Interior));
    const int End=int(std::lround(Hz*Action::Crossing));
    const int Leg=Passenger ? 17:13;
    const auto Knee=Gait.BindPoint<Vec>(Leg+1);
    float Speed=0,Nearest=1,Step=0;
    Vec Last{};
    for (int I=Hz*18/10;I<Cut;++I)
    {
        const auto B=Sample(float(I)/Hz);
        const Vec P=Point(B,Leg+1,Knee);
        if (I>Hz*18/10) Speed=std::max(Speed,Length(P+Last*(-1.f))*Hz);
        const Vec Hip=Point(B,Leg,Gait.BindPoint<Vec>(Leg));
        const Vec Foot=Point(B,Leg+2,Gait.BindPoint<Vec>(Leg+2));
        Nearest=std::min(Nearest,Length(Foot+Hip*(-1.f)));
        Last=P;
    }
    constexpr Vec Origin{0,.94f,0};
    const auto Rest=Sample(float(End)/Hz);
    // A stationary foot alone would not catch a rolled shin or a popping
    // knee when IK gives way to the driving key. Compare across the
    // release, since regripping the wheel still moves the driver's knees.
    const auto Release=Sample(float(Action::Interior)+.61999f);
    const auto Driven=Sample(float(Action::Interior)+.62001f);
    for (int I:{0,13,14,15,16,17,18,19,20})
    {
        const auto Bind=Gait.BindPoint<Vec>(I);
        assert(Length(Point(Release,I,Bind)+Point(Driven,I,Bind)*(-1.f))<.00001f);
        for (Vec V:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})
            assert(Length(Get(Release.data(),I).Rotate(V)+Get(Driven.data(),I).Rotate(V)*(-1.f))<.0001f);
    }
    const auto Target=Point(Rest,0,Origin);
    float Raised=0,Compression=0,Slide=0,Roll=0;
    float Planted=0;
    for (int I=Cut;I<=End;++I)
    {
        const auto B=Sample(float(I)/Hz);
        const auto P=Point(B,0,Origin);
        const auto D=P+Target*(-1.f);
        if (I>Cut) Step=std::max(Step,Length(P+Last*(-1.f))*Hz);
        Raised=std::max(Raised,D.Y);
        Compression=std::max(Compression,-D.Y);
        Slide=std::max(Slide,std::hypot(D.X,D.Z));
        for (int K:{15,16,19,20})
        {
            const auto Bind=Gait.BindPoint<Vec>(K);
            Planted=std::max(Planted,Length(Point(B,K,Bind)+Point(Rest,K,Bind)*(-1.f)));
            for (Vec V:{Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})
                Roll=std::max(Roll,Length(Get(B.data(),K).Rotate(V)+Get(Rest.data(),K).Rotate(V)*(-1.f)));
        }
        if (I>=Cut+int(std::ceil(.63*Hz))) assert(Length(D)<.00001f);
        Last=P;
    }
    std::printf("%s,%s,%d,%.2f,%.4f,%.2f,%.3f,%.3f,%.3f,%.5f,%.6f,%.7f\n",
        Utug ? "utug":"tsarev",Passenger ? "right":"left",Hz,Angle,Speed,1000*Nearest,
        1000*Raised,1000*Compression,1000*Slide,Step,1000*Planted,Roll);
    assert(Planted<.00001f && Roll<.00001f);
    if (Baseline) return;
    assert(Speed<2.6f && Nearest>.25f);
    assert(Raised>.011f && Raised<.014f && Compression>.004f && Compression<.007f);
    assert(Slide>.019f && Slide<.022f && Step<.15f);
}
}
int main(int argc,char** argv)
{
    const bool Old=argc==3 && std::string_view(argv[2])=="--baseline";
    if (!Old && argc!=2) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<unsigned char> Bytes(std::istreambuf_iterator<char>(File),{});
    PosadkaGait::Library Gait;
    if (!File || !Gait.Load(Bytes.data(),Bytes.size()) || !Gait.SupportsFootIK()) return 1;
    std::puts("actor,side,hz,steer_rad,knee_m_s,min_hip_ankle_mm,raised_mm,sink_mm,slide_mm,hip_m_s,foot_drift_mm,foot_axis_gap");
    for (bool U:{false,true}) for (int Hz:{30,60,120})
    {
        for (double A:{-.74,-.62,-.47,-.36,-.15,0.,.15,.36,.47,.52,.62,.74}) Check(Gait,false,U,Hz,A,Old);
        Check(Gait,true,U,Hz,0.,Old);
    }
}
