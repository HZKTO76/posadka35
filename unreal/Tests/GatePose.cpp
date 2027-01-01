// c++ -std=c++20 -O2 -UNDEBUG Tests/GatePose.cpp -o GatePose
// ./GatePose DATA UTUG WEAR > GatePose.csv
#include "../Source/Posadka35/PosadkaGatePose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
namespace Gate=PosadkaGate;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;

std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}
struct Actor
{
    Model Rig;
    std::vector<Vertex> Hand,Chest,Sleeve,Front;
    void Load(const fs::path& Path,const fs::path& Wear,bool Utug)
    {
        const auto Data=Read(Path/"runtime"/(Utug ? "utug.rig":"hero.rig"));
        assert(Rig.Load(Data.data(),Data.size()) && PosadkaUtug::IsWitness(Rig)==Utug);
        assert(Utug || (PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig)));
        assert(PosadkaOral::Fit(Rig,Utug));
        const int Slot=PosadkaFirst::Costume(Utug);
        const auto Cloth=Read(Wear/"runtime/wardrobe"/(std::string(Utug ? "utug_":"hero_")+std::to_string(Slot)+".wear"));
        auto& BodyPart=Rig.Parts[Body];
        assert(PosadkaWardrobe::Read(BodyPart,Utug,Slot,Cloth.data(),Cloth.size()));
        for (const auto& V:BodyPart.Rest)
        {
            const auto J=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
            if ((J==9 || J==10) && V.P.Y>.86f && V.P.Y<1.155f) Sleeve.push_back(V);
            if (J<=2 && V.P.Y>.88f && V.P.Y<1.42f && V.P.Z>-.02f) Front.push_back(V);
            if (J==11 || J==12 || J==22 || J==24) Hand.push_back(V);
            if ((J==1 || J==2) && V.P.Y>1.15f && V.P.Z>.05f) Chest.push_back(V);
        }
        assert(Hand.size()>100 && Chest.size()>10 && !Sleeve.empty() && !Front.empty());
    }
};
float Length(Vec D) {return std::sqrt(D.Size2());}
Vec World(bool Utug,Vec P)
{
    const auto M=Gate::Stage(Utug);
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    return {M.X+P.X*C-P.Y*S,M.Y+P.X*S+P.Y*C,M.Z+P.Z};
}
// В 2,39:1 контролируем линию глаз говорящего. На общем плане
// должны поместиться оба лица, а в паузе для ответа ещё и обе кисти.
void Visible(const PosadkaFirst::Shot& Shot,Vec P)
{
    const Vec Eye{float(Shot.Eye.X),float(Shot.Eye.Y),float(Shot.Eye.Z)};
    const Vec Aim{float(Shot.Target.X),float(Shot.Target.Y),float(Shot.Target.Z)};
    const Vec F=(Aim+Eye*(-1)).Unit(),R=Cross(F,{0,0,1}).Unit(),U=Cross(R,F);
    const auto V=P+Eye*(-1);
    const double Width=V.Dot(F)*std::tan(Shot.Fov*3.14159265359/360);
    assert(Width>0 && std::abs(V.Dot(R))<.96*Width && std::abs(V.Dot(U))<.96*Width/2.39);
}
// Расстояние между ближайшими вершинами рукава и переда куртки.
// Сортировка по глубине нужна только для отсечения далёких пар.
float SleeveGap(const Actor& Star,const Bones& B)
{
    std::vector<Vec> Points;
    Points.reserve(Star.Front.size());
    for (const auto& V:Star.Front) Points.push_back(Bone(B.data(),V).Point(V.P));
    std::sort(Points.begin(),Points.end(),[](Vec A,Vec C){return A.Z<C.Z;});
    float Gap=1.f;
    for (const auto& V:Star.Sleeve)
    {
        const Vec P=Bone(B.data(),V).Point(V.P);
        auto It=std::lower_bound(Points.begin(),Points.end(),P.Z-Gap,[](Vec A,float Z){return A.Z<Z;});
        for (;It!=Points.end() && It->Z<=P.Z+Gap;++It)
        {
            const float Distance2=(*It+P*(-1)).Size2();
            if (Distance2<Gap*Gap) Gap=std::sqrt(Distance2);
        }
    }
    return 1000.f*Gap;
}
void Run(const Actor* Cast,const PosadkaGait::Library& Gait,const Skeleton& Joints,Gate::Take Shot)
{
    std::vector<std::array<Bones,2>> Shared(601);
    for (int Hz:{30,60,120})
    {
        float MaxSpeed=0,JointError=0,Separation=1000,Meet=1000,MaxArm=0;
        float Narrow=0,TouchTime=0;
        std::vector<Vec> Old[2],Hand[2];
        Vec Last[2]{},OldElbow[2]{};
        float WristSpeed[2]{},ElbowSpeed[2]{},Flex[2]{},Gap[2]{1000.f,1000.f};
        int Cuts=0;
        float ChestGap[3]{40,40,40},Spoken[3]{};
        for (int I=0;I<=10*Hz;++I)
        {
            Shot.T=double(I)/Hz;
            const auto Camera=Gate::Camera(Shot);
            assert(Camera.Cut==Cuts || Camera.Cut==Cuts+1);
            Cuts=Camera.Cut;
            for (bool Utug:{false,true})
            {
                const auto& Star=Cast[Utug];
                Bones B{};
                const auto Blink=Gate::Pose(Shot,Utug,Gait,Star.Rig,B.data());
                const auto Cue=Gate::Face(Shot,Utug);
                assert(Cue.Lids(Blink)>=0 && Cue.Lids(Blink)<=1 && std::abs(Cue.Brow)<=1);
                if (!(Utug ? Camera.Cut==3:Camera.Cut==1 || Camera.Cut==4))
                {
                    const Vec Eyes=Get(B.data(),4).Point((Star.Rig.Centers[0]+Star.Rig.Centers[1])*.5f);
                    Visible(Camera,World(Utug,Eyes.UE(100)));
                }
                const int Line=Utug ? (Shot.T<3 ? 0:2):1;
                Spoken[Line]=std::max(Spoken[Line],Cue.Jaw);
                if (Shot.T<=4)
                {
                    auto Other=Shot;
                    Other.Hit=!Shot.Hit;
                    Bones Check{};
                    Gate::Pose(Other,Utug,Gait,Star.Rig,Check.data());
                    assert(B==Check && Gate::Face(Other,Utug)==Cue);
                }
                if ((I*60)%Hz==0)
                {
                    auto& Expected=Shared[I*60/Hz][Utug];
                    if (Hz==30 || (Hz==60 && I%2)) Expected=B;
                    else assert(Expected==B);
                }
                for (int J=1;J<25;++J)
                {
                    const auto M=Get(B.data(),J);
                    const auto A=Axes::Read(M);
                    assert(std::abs(A.X.Size2()-1)<.00002f && std::abs(A.Y.Size2()-1)<.00002f &&
                           std::abs(A.Z.Size2()-1)<.00002f && Cross(A.X,A.Y).Dot(A.Z)>.99998f);
                    const auto Rest=Joints[J].Rest;
                    const Vec Tip=M.Point(Rest),Root=Get(B.data(),Joints[J].Parent).Point(Rest);
                    JointError=std::max(JointError,Length(Tip+Root*(-1)));
                }
                const auto Wrist=Get(B.data(),11).Point(Joints[11].Rest);
                const auto Elbow=Get(B.data(),10).Point(Joints[10].Rest);
                if (I>0)
                {
                    WristSpeed[Utug]=std::max(WristSpeed[Utug],Hz*Length(Wrist+Last[Utug]*(-1)));
                    ElbowSpeed[Utug]=std::max(ElbowSpeed[Utug],Hz*Length(Elbow+OldElbow[Utug]*(-1)));
                    MaxArm=std::max(MaxArm,WristSpeed[Utug]);
                }
                OldElbow[Utug]=Elbow;
                if (Shot.T>=4. && Shot.T<=5.44)
                {
                    const auto Knuckle=Get(B.data(),12).Point(Joints[12].Rest);
                    const Vec Forearm=(Wrist+Elbow*(-1)).Unit(),Palm=(Knuckle+Wrist*(-1)).Unit();
                    const float Angle=std::acos(std::clamp(Forearm.Dot(Palm),-1.f,1.f))*57.29577951f;
                    Flex[Utug]=std::max(Flex[Utug],Angle);
                    Gap[Utug]=std::min(Gap[Utug],SleeveGap(Star,B));
                }
                Last[Utug]=Wrist;
                auto& Now=Hand[Utug];
                Now.clear();
                for (const auto& V:Star.Hand)
                {
                    auto Skin=Bone(B.data(),V).Point(V.P).UE(100);
                    Vec N{1,0,0},Tangent{0,1,0};
                    Gate::Grip(Shot,Utug,B.data(),V,Skin,&N,&Tangent);
                    assert(std::abs(N.Size2()-1)<1.e-5f && std::abs(Tangent.Size2()-1)<1.e-5f &&
                           std::abs(N.Dot(Tangent))<1.e-5f);
                    if (I>0)
                    {
                        const auto Speed=.01f*Hz*Length(Skin+Old[Utug][Now.size()]*(-1));
                        if (Speed>MaxSpeed) {MaxSpeed=Speed; TouchTime=float(Shot.T);}
                    }
                    Now.push_back(Skin);
                }
                Old[Utug]=Now;
                if (Utug)
                {
                    int K=-1;
                    if (I==11*Hz/5) K=0;
                    if (I==12*Hz/5) K=1;
                    if (I==(258*Hz+50)/100) K=2;
                    if (K>=0)
                    {
                        for (const auto& V:Star.Chest)
                        {
                            const auto Skin=Bone(B.data(),V).Point(V.P).UE(100);
                            for (const auto& H:Now)
                                ChestGap[K]=std::min(ChestGap[K],Length(H+Skin*(-1)));
                        }
                    }
                }
                for (auto& H:Now)
                {
                    H=World(Utug,H);
                    if (Shot.T>=4.60 && Shot.T<=4.72 && Shot.Hit) Visible(Camera,H);
                }
            }
            const auto Along=[](Vec A,Vec B){return A.X<B.X;};
            const Vec A=*std::max_element(Hand[0].begin(),Hand[0].end(),Along);
            const Vec B=*std::min_element(Hand[1].begin(),Hand[1].end(),Along);
            if (Shot.Hit && Shot.T>=4.6 && Shot.T<=4.72)
            {
                // Ближайшие точки у средних костяшек, в стороне от мизинцев.
                // На всех отсчётах обе руки по разные стороны плоскости встречи.
                assert(A.X<0 && B.X>0 && Length(A+B*(-1))<.1f);
                assert(A.Z>134 && A.Z<136 && B.Z>134 && B.Z<136);
            }
            if (B.X-A.X<Separation) {Separation=B.X-A.X;Narrow=float(Shot.T);}
            if (I*5==23*Hz)
            {
                for (auto P:Hand[0]) for (auto Q:Hand[1])
                    Meet=std::min(Meet,Length(P+Q*(-1)));
            }
        }
        std::printf("%d,%d,%d,%d,%.3f,%.3f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
            Hz,Shot.Hit,Shot.Late,Shot.Lie,MaxArm,MaxSpeed,JointError*1000,Separation,Meet,Narrow,TouchTime,
            ChestGap[0],ChestGap[1],ChestGap[2],WristSpeed[0],WristSpeed[1],ElbowSpeed[0],ElbowSpeed[1],
            Flex[0],Flex[1],Gap[0],Gap[1]);
        assert(ElbowSpeed[0]<1.3f && ElbowSpeed[1]<.8f);
        assert(Gap[0]>12.f && Gap[1]>30.f);
#ifdef P35_BEFORE_ELBOW
        if (Shot.Hit) assert(Flex[0]>45.f && Flex[1]>60.f);
#else
        assert(Flex[0]<40.f && Flex[1]<49.f);
#endif
        for (float Jaw:Spoken) assert(Jaw>.35f);
        assert(Cuts==5 && JointError<.00001f && MaxArm<2.f && MaxSpeed<2.5f);
        assert(ChestGap[0]<.31f && ChestGap[1]>3.5f && ChestGap[2]<.31f);
        assert(Separation>0);
        if (Shot.Hit) assert(Meet<.1f && Narrow>=4.59f && Narrow<=4.73f);
        else assert(Separation>28.f && Meet>38.f);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=4) return 2;
    Actor Cast[2];
    Cast[0].Load(argv[1],argv[3],false);
    Cast[1].Load(argv[2],argv[3],true);
    const auto Data=Read(fs::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    Skeleton Joints;
    assert(Gait.Load(Data.data(),Data.size()));
    std::memcpy(Joints.data(),Data.data()+32,sizeof(Joints));
    std::puts("hz,hit,late,lie,wrist_mps,skin_mps,joint_error_mm,gap_x_cm,meet_cm,nearest_s,fastest_s,knock1_cm,recoil_cm,knock2_cm,"
              "wrist_ts_mps,wrist_ut_mps,elbow_ts_mps,elbow_ut_mps,bend_ts_deg,bend_ut_deg,sleeve_ts_mm,sleeve_ut_mm");
    for (bool Hit:{false,true}) for (bool Late:{false,true}) for (bool Lie:{false,true})
        Run(Cast,Gait,Joints,{true,Late,Lie,Hit,0.});
}
