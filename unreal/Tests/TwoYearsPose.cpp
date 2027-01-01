// №93. TwoYearsPose <PosadkaData> <UtugBake> > two-years-pose.csv.
#include "PosadkaTwoYearsPose.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaTwoYears;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};

double Distance(Point A,Point B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
}
struct Space
{
    PosadkaFirst::Mark M;
    double C,S;
    explicit Space(PosadkaFirst::Mark At):M(At),C(std::cos(At.Yaw*Pi/180.)),S(std::sin(At.Yaw*Pi/180.)){}
    Point World(Vec P) const
    {
        return {M.X+100.*(C*P.Z+S*P.X),M.Y+100.*(S*P.Z-C*P.X),M.Z+100.*P.Y};
    }
};
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
struct Report
{
    Point Previous[2][25]{},Finger;
    Span Contact,Seam,Hands,Gap,Car,Gate,Boot,Ground,Blink,Smile[2],BonesError,Speed,Slide,Height,Across;
    Span LookAtFriend,LookAtCar,Motion,Through,Push;
    double Front=0.,Torso=0.;
    std::vector<Point> Skin[2];
    Span TipToPalm,Knuckle,Thumb;
    void Inspect(int Tick,int Hz,bool U,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,
                 const Joint* Skeleton)
    {
        const double T=double(Tick)/Hz;
        const Space M(X::Where(T,U));
        const X::Greeting::Walk R(T,U);
        Bones Frame{};
        auto* B=Frame.data();
        const auto Closed=X::Pose(T,U,Gait,Rig,B);
        for (float A:Frame) assert(std::isfinite(A));
        const auto F=X::Face(T,U);
        Blink.Add(F.Lids(Closed));Smile[U].Add(F.Smile);
        // Проекция линии взгляда после поворота головы и местного
        // поворота зрачка. Угол в градусах от прямой к собеседнику или машине.
        const auto Eyes=Get(B,4).Rotate(Get(B,25).Rotate({0,0,1}));
        const double Yaw=M.M.Yaw-std::atan2(Eyes.X,Eyes.Z)*180./Pi;
        if (T>=4.5 && T<=6.27)
        {
            const auto Other=X::Where(T,!U);
            const double Aim=std::atan2(Other.Y-M.M.Y,Other.X-M.M.X)*180./Pi;
            LookAtFriend.Add(std::abs(std::remainder(Yaw-Aim,360.)));
        }
        if (T>=10.66)
        {
            const double Aim=std::atan2(-70.-M.M.Y,640.-M.M.X)*180./Pi;
            LookAtCar.Add(std::abs(std::remainder(Yaw-Aim,360.)));
        }
        if (U && T>=9.83 && T<=10.50)
        {
            const auto XAxis=Get(B,7).Rotate({1,0,0});
            const auto Axis=Get(B,23).Rotate({0,0,1});
            const double Press=std::asin(XAxis.Dot(Axis));
            if (T>=10.18 && T<=10.21) assert(Press>.599);
            if (T<=10.08 || T>=10.36) assert(std::abs(Press-.23)<.001);
            Push.Add(Press);
        }
        const double Phase=R.N-std::floor(R.N);
        for (int K=0;K<25;++K)
        {
            const auto A=Get(B,K);
            const auto V=PosadkaReunion::Gesture::Axes::Read(A);
            assert(std::abs(V.X.Size2()-1)<.00003 && std::abs(V.Y.Size2()-1)<.00003 &&
                std::abs(V.Z.Size2()-1)<.00003 && PosadkaReunion::Gesture::Cross(V.X,V.Y).Dot(V.Z)>.99997);
            const auto P=M.World(A.Point(Skeleton[K].Rest));
            if (K) BonesError.Add(Distance(P,M.World(Get(B,Skeleton[K].Parent).Point(Skeleton[K].Rest))));
            auto& Last=Previous[U][K];
            if (Tick)
            {
                Speed.Add(Distance(P,Last)*Hz);
                if ((K==15 || K==19) && (int(R.N)%2==(K==15 ? 1:0)) && Phase>.11 && Phase<.92)
                    Slide.Add(std::hypot(P.X-Last.X,P.Y-Last.Y)*Hz);
            }
            Last=P;
        }
        const auto Line=(Get(B,15).Point({.095f,.07f,.064f})+
            Get(B,19).Point({-.095f,.07f,.064f})*(-1)).Unit();
        Span Foot[2],Low,Body,Envelope;
        Point Tip{U ? 1.e6:-1.e6,0,0};
        auto& BodyPoints=Skin[U];
        if (!Tick) BodyPoints.resize(Rig.Parts[PosadkaRig::Body].Rest.size());
        size_t Index=0;
        for (int Part:{PosadkaRig::Body,PosadkaRig::Face,PosadkaRig::Hair})
        {
            if (Part!=PosadkaRig::Body && Tick%(Hz/10)!=0) continue;
            for (const auto& J:Rig.Parts[Part].Rest)
            {
                const auto Bone=PosadkaRig::Bone(B,J);
                auto UE=Bone.Point(J.P).UE(100);
                if (Part==PosadkaRig::Body && J.P.X<=-.09f && J.P.Y<=.81f && J.P.Y>=.60f)
                {
                    auto Normal=Bone.Rotate(J.N).UE().Unit(),Tangent=Bone.Rotate(J.T).UE().Unit();
                    const auto Before=Normal.Dot(Tangent);
                    const auto LengthN=Normal.Size2(),LengthT=Tangent.Size2();
                    X::Grip(T,U,B,J,UE,&Normal,&Tangent);
                    assert(std::abs(Normal.Size2()-LengthN)<.00002f);
                    assert(std::abs(Tangent.Size2()-LengthT)<.00002f);
                    assert(std::abs(Normal.Dot(Tangent)-Before)<.00002f);
                    if (T>=X::Touch && T<=X::Release)
                    {
                        const auto Palm=Get(B,11);
                        const auto Relative=UE+Palm.Point({-.1803f,.838f,-.005f}).UE(100)*(-1);
                        const float Forward=Relative.Dot(Palm.Rotate({0,-1,0}).UE());
                        if (J.Joint[0]==22 && J.P.Y<.658f) TipToPalm.Add(Forward);
                        if (J.Joint[0]==12 && J.P.Y>.705f) Knuckle.Add(Forward);
                        if (J.Joint[0]==24 && J.P.Y<.736f) Thumb.Add(Relative.Dot(Palm.Rotate({0,0,1}).UE()));
                    }
                }
                const Vec Local{-.01f*UE.Y,.01f*UE.Z,.01f*UE.X};
                const auto P=M.World(Local);
                if (Part==PosadkaRig::Body)
                {
                    auto& Old=BodyPoints[Index++];
                    if (Tick) Motion.Add(Distance(P,Old)*Hz);
                    Old=P;
                }
                Low.Add(P.Z);
                Envelope.Add(P.X);
                Car.Add(535.-P.X);
                if (!U && T<=2.) Gate.Add(-P.X);
                if (!U && std::abs(P.X)<8.) Through.Add(std::abs(P.Y));
                const int K=J.Joint[0];
                if (K==15 || K==16) Foot[0].Add(Local.Dot(Line)*100.);
                if (K==19 || K==20) Foot[1].Add(Local.Dot(Line)*100.);
                if (Part==PosadkaRig::Body && (K==11 || K==12 || K==22 || K==24))
                {
                    if (U ? P.X<Tip.X:P.X>Tip.X) Tip=P;
                }
                else Body.Add(P.X);
            }
        }
        Ground.Add(Low.Lo);
        Boot.Add(Foot[0].Lo-Foot[1].Hi);
        if (!U) {Finger=Tip;Front=Envelope.Hi;Torso=Body.Hi;}
        else
        {
            Gap.Add(Envelope.Lo-Front);
            Hands.Add(std::min(Body.Lo-Front,Envelope.Lo-Torso));
            if (T>=X::Touch && T<=X::Release)
            {
                Contact.Add(Distance(Tip,Finger));
                Seam.Add(Tip.X-Finger.X);
                Height.Add(Tip.Z);Height.Add(Finger.Z);
                Across.Add(Tip.Y);Across.Add(Finger.Y);
            }
        }
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    const auto Steps=fs::path(argv[1])/"runtime/hero.gait";
    Load(Gait,Steps);
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    Joint Skeleton[25]{};
    std::ifstream File(Steps,std::ios::binary);
    assert(File.seekg(32).read(reinterpret_cast<char*>(Skeleton),sizeof(Skeleton)));
    std::puts("hz,poses,peak_cm_s,join_cm,foot_lo_cm,foot_hi_cm,slide_cm_s,boot_cm,gate_cm,car_cm,arm_cm,space_cm,seam_cm,tap_cm,contact_y_min,contact_y_max,contact_z,smile0,smile1,look_friend_deg,look_car_deg,skin_cm_s,passage_half_cm,tip_cm,knuckle_cm,thumb_cm");
    for (int Hz:{30,60,120})
    {
        Report A;
        for (int Tick=0;Tick<=12*Hz;++Tick)
            for (bool U:{false,true}) A.Inspect(Tick,Hz,U,Gait,Rig[U],Skeleton);
        std::printf("%d,%d,%.3f,%.6f,%.3f,%.3f,%.4f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,2*(12*Hz+1),
            A.Speed.Hi,A.BonesError.Hi,A.Ground.Lo,A.Ground.Hi,A.Slide.Hi,A.Boot.Lo,A.Gate.Lo,A.Car.Lo,A.Hands.Lo,
            A.Gap.Lo,A.Seam.Hi,A.Contact.Hi,A.Across.Lo,A.Across.Hi,A.Height.Hi,A.Smile[0].Hi,A.Smile[1].Hi,
            A.LookAtFriend.Hi,A.LookAtCar.Hi,A.Motion.Hi,A.Through.Hi,A.TipToPalm.Hi,A.Knuckle.Hi,A.Thumb.Lo);
        std::fflush(stdout);
        // Кончики загнуты внутрь, большой палец поперёк остальных.
        assert(A.TipToPalm.Hi+1.4<A.Knuckle.Hi && A.Thumb.Lo<.75);
        assert(A.Push.Hi>.599 && A.Push.Within(.229,.601));
        assert(A.Through.Hi<60. && A.Motion.Hi<440. && A.Speed.Hi<340.);
        assert(A.LookAtFriend.Hi<4. && A.LookAtCar.Hi<2.);
        assert(A.Blink.Within(0.,1.) && A.BonesError.Within(0.,.0001));
        assert(A.Ground.Within(-.015,.025) && A.Slide.Within(0.,.01));
        assert(A.Gate.Lo>20. && A.Car.Lo>20. && A.Boot.Lo>2.);
        assert(A.Gap.Lo>0. && A.Hands.Lo>5. && A.Contact.Within(0.,.1));
        assert(A.Across.Within(-.1,.1) && A.Height.Within(127.9,128.1));
        for (bool U:{false,true}) assert(A.Smile[U].Hi>.7 && A.Smile[U].Within(0.,1.));
    }
}
