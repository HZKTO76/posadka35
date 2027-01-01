// №93. Запуск CrossPose <PosadkaData> <UtugBake>. CSV направляется в stdout.
// Сравним с хватом из кабинета. Проверка самого контакта в DiscPose.cpp.
#include "../Source/Posadka35/PosadkaCrossStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaCross;
namespace fs=std::filesystem;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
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
Point Minus(Point A,Point B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
double Angle(Vec A,Vec B){return std::acos(std::clamp(double(A.Unit().Dot(B.Unit())),-1.,1.))*180./Pi;}
double Distance(Point A,Point B)
{
    const auto D=Minus(A,B);
    return std::hypot(D.X,D.Y,D.Z);
}

struct Review
{
    Span Across,Vertical;
    // Положение обоих глаз из заголовка P35H в реальном кадре камеры.
    // Ограничиваем кадр по вертикали до 2.39:1, как на листе Blender.
    void Frame(const Take& V,bool Friend,const PosadkaRig::Model& Model,const float* Bones)
    {
        const auto C=X::Camera(V);
        if ((C.Cut==1065 && !Friend) || (C.Cut==1067 && Friend)) return;
        const auto D=Minus(C.Target,C.Eye);
        const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
        for (int Eye=0;Eye<2;++Eye)
        {
            // Кости глаз заданы в локальных координатах головы.
            const auto Joint=Get(Bones,4).Point(Get(Bones,25+Eye).Point(Model.Centers[Eye]));
            const auto P=Minus(World(X::Where(V,Friend),Joint),C.Eye);
            const double Depth=(D.X*P.X+D.Y*P.Y+D.Z*P.Z)/L;
            assert(Depth>10.);
            const double Width=Depth*std::tan(C.Fov*Pi/360.);
            Across.Add((D.X*P.Y-D.Y*P.X)/(R*Width));
            Vertical.Add(2.39*(P.Z*R-D.Z*(D.X*P.X+D.Y*P.Y)/R)/(L*Width));
        }
    }
    Span Elbow,Wrist,Speed,HeadSpeed,Between,Talk[2],Blink[2],Look,Lead,Drift,Ground,Hands[2];
    Point Palm[2][2]{},Last[2]{};
    double Inner=0.;
    int Frames=0;
    void Read(const Take& V,int Hz,bool Friend,const float* Bones,float Closed,
              const std::vector<PosadkaRig::Vertex>& Skin,const std::vector<Point>& Grip)
    {
        const auto M=X::Where(V,Friend);
        const auto F=X::Face(V,Friend);
        assert(F.Smile>=0.f && F.Smile<=(Friend ? .025f:.065f));
        if (Friend) assert(F.Downturn>.64f && F.Downturn<=1.f);
        if (V.Split) assert(!F.Smile);
        assert(Closed>=0.f && Closed<=1.f && F.Lids(Closed)>=0.f && F.Lids(Closed)<=1.f);
        Blink[Friend].Add(Closed);
        if (V.Speak().Actor==int(Friend)) Talk[Friend].Add(F.Jaw);
        else assert(F.Jaw==0.f && F.Round==0.f);
        const auto Head=Minus(World(M,Get(Bones,4).Rotate({0,0,1})),{M.X,M.Y,M.Z});
        if (Frames) HeadSpeed.Add(2.*Hz*std::asin(std::clamp(.005*Distance(Head,Last[Friend]),0.,1.)));
        if (V.Now==Phase::Select && V.T>=1.87 && V.T<=2.45)
            Look.Add((Friend ? 1.:-1.)*Head.Y*.01);
        if (V.Now==Phase::Select && V.T>.29+(Friend ? 0.:.29) && V.T<.34+(Friend ? 0.:.29))
        {
            // Зрачок уже смещён, пока шея смотрит вперёд.
            const auto Iris=Get(Bones,25).Rotate({0,0,1});
            Lead.Add((Friend ? 1.:-1.)*(-Iris.X-.26*F.Glance));
        }
        Last[Friend]=Head;
        for (float Side:{1.f,-1.f})
        {
            const int Arm=Side>0 ? 5:9;
            const Vec S{.1803f*Side,1.383f,-.005f};
            const auto Q=Get(Bones,2).Point(S),E=Get(Bones,Arm+1).Point({S.X,1.093f,S.Z});
            const auto W=Get(Bones,Arm+2).Point({S.X,.838f,S.Z}),H=Get(Bones,Arm+2).Point({S.X,.723f,S.Z});
            const auto Upper=E+Q*(-1),Lower=W+E*(-1);
            assert(std::abs(Upper.Size2()-.29f*.29f)<.0001f && std::abs(Lower.Size2()-.255f*.255f)<.0001f);
            Elbow.Add(Angle(Upper,Lower));
            Wrist.Add(Angle(H+W*(-1),Lower));
            const auto P=World(M,(H+W)*.5f);
            auto& Prev=Palm[Friend][Side>0.f];
            if (Frames) Speed.Add(.01*Hz*Distance(P,Prev));
            Prev=P;
            if (Friend && V.Now==Phase::LastFrame) Hands[Side>0.f].Add(P.Z);
        }

        // Проверяем все вершины дистальных фаланг относительно диска,
        // а также подошвы и дистанцию между руками двух актёров.
        const auto D=X::DiskPlace(V);
        double Edge=Friend ? -1.e6:1.e6;
        double Low=1.e6;
        std::size_t Tip=0;
        for (const auto& J:Skin)
        {
            const auto P=World(M,PosadkaRig::Bone(Bones,J).Point(J.P));
            if (J.P.Y<.125f) {Low=std::min(Low,P.Z);continue;}
            Edge=Friend ? std::max(Edge,P.Y):std::min(Edge,P.Y);
            if (!Friend && J.P.Y<.70f) Drift.Add(10.*Distance(Minus(P,D),Grip.at(Tip++)));
        }
        Ground.Add(10.*Low);
        if (Friend) Between.Add(Inner-Edge);
        else {assert(Tip==Grip.size() && Tip>50);Inner=Edge;}
    }
};
}

int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    std::vector<PosadkaRig::Vertex> Skin[2];
    for (int J=0;J<2;++J)
        for (const auto& U:Rig[J].Parts[PosadkaRig::Body].Rest)
        {
            if (U.P.Y<.125f) {Skin[J].push_back(U);continue;}
            for (int K=0;K<4;++K)
            {
                const int Joint=U.Joint[K];
                if (U.Weight[K] && ((Joint>=5 && Joint<=12) || (Joint>=21 && Joint<=24)))
                {Skin[J].push_back(U);break;}
            }
        }
    Take End;
    End.Now=Phase::Grab;
    End.T=6.;
    float Ref[27*12]{};
    PosadkaDisc::Pose(End,false,Gait,Rig[0],Ref);
    std::vector<Point> Grip;
    for (const auto& U:Skin[0]) if (U.P.Y>=.125f && U.P.Y<.70f)
        Grip.push_back(Minus(World(PosadkaDisc::Where(End,false),PosadkaRig::Bone(Ref,U).Point(U.P)),PosadkaDisc::DiskPlace(End)));

    std::puts("hz,deal,split,pick,protocol,frames,tips,drift_mm,elbow_min,elbow_max,wrist_max,foot_min_mm,foot_max_mm,between_cm,palm_mps,head_rad_s,eye_line,jaw_0,jaw_1,left_cm,right_cm,left_ndc,right_ndc,bottom_ndc,top_ndc");
    for (int Hz:{30,60,120}) for (bool Deal:{false,true}) for (bool Split:{false,true})
    for (int Pick=1;Pick<=(Deal || Split ? 3:2);++Pick)
    {
        Take V;
        V.Clock=36.+.64*Hz+1.74*Deal+Pick+.65*Split;
        V.DealMade=Deal;
        V.Split=Split;
        V.Bond=Split ? PosadkaChapters::Trust::Split:PosadkaChapters::Trust::Partners;
        V.Now=Phase::Done;
        assert(V.Arrive());
        V.Protocol=(Pick+Hz/30)%2;
        Review R;
        const auto Watch=[&](Phase Now,int Count)
        {
            assert(V.Now==Now);
            for (int I=0;I<Count;++I)
            {
                for (int J=0;J<2;++J)
                {
                    float Bones[27*12]{};
                    const auto Closed=X::Pose(V,J!=0,Gait,Rig[J],Bones);
                    for (float F:Bones) assert(std::isfinite(F));
                    R.Frame(V,J!=0,Rig[J],Bones);
                    R.Read(V,Hz,J!=0,Bones,Closed,Skin[J],Grip);
                }
                ++R.Frames;
                V.Advance(1./Hz,0,false,false);
            }
        };
        Watch(Phase::Arrival,9*Hz);
        Watch(Phase::Select,6*Hz);
        Watch(Phase::Select,Pick*Hz/2);
        if (V.SwitchBack()) V.Pass=false;
        assert(V.Decide(Pick,false,false));
        Watch(Phase::Confirm,3*Hz);
        Watch(Phase::Confirm,Pick*Hz/3);
        assert(V.Decide(0,true,false));
        Watch(Phase::Answer,6*Hz);
        // Измеряем прежний хват в момент передачи следующему плану.
        if (!V.Split)
        {
            assert(V.Now==(Deal ? Phase::Stairs:Phase::Wave));
            V.Cut(Phase::LastFrame);
        }
        Watch(Phase::LastFrame,1);
        std::printf("%d,%d,%d,%d,%d,%d,%zu,%.5f,%.3f,%.3f,%.3f,%.5f,%.5f,%.2f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f\n",
            Hz,Deal,Split,Pick,V.Protocol,R.Frames,Grip.size(),R.Drift.Hi,R.Elbow.Lo,R.Elbow.Hi,
            R.Wrist.Hi,R.Ground.Lo,R.Ground.Hi,R.Between.Lo,R.Speed.Hi,R.HeadSpeed.Hi,R.Look.Lo,
            R.Talk[0].Hi,R.Talk[1].Hi,R.Hands[1].Lo,R.Hands[0].Lo,
            R.Across.Lo,R.Across.Hi,R.Vertical.Lo,R.Vertical.Hi);
        std::fflush(stdout);
        assert(R.Across.Within(-.9,.9) && R.Vertical.Within(-.7,.7));
        assert(R.Drift.Within(0.,.01) && R.Ground.Within(-.01,.01) && R.Between.Lo>5.);
        assert(R.HeadSpeed.Within(0.,4.) && R.Speed.Within(0.,3.));
        assert(R.Elbow.Within(6.,142.) && R.Wrist.Within(0.,65.));
        assert(R.Look.Within(.85,1.) && R.Lead.Lo>.012);
        for (int I=0;I<2;++I)
        {
            assert(R.Talk[I].Hi>.4 && R.Talk[I].Within(0.,.6));
            assert(R.Blink[I].Hi>.95);
            if (Deal && !Split && Pick==1) assert(R.Hands[I].Lo>135.);
            else assert(R.Hands[I].Hi<90.);
        }
    }
}
