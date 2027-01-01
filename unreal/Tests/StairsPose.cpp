// №93. Запуск StairsPose <PosadkaData> <UtugBake>. Прогон с настоящими P35H и P35G.
#include "StairsSight.h"
#include "PosadkaTermsProps.h"
#include "PosadkaDiscScene.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaStairs;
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
double Distance(Point A,Point B)
{
    const auto D=Minus(A,B);
    return std::hypot(D.X,D.Y,D.Z);
}

struct Review
{
    Span Arms,Legs,Speed,Lids[2],Floor,Join,Between,DiskGap,Handle,Slide,Wrist,Drop,Head[2],Shoulder[2],Knee[2],Rank[2];
    Span Skull[2];
    Span EyesX,EyesY,DriveX,DriveY,CameraGap[2],OldGap;
    // В проекции 2.39:1 следим за тем, что должно оставаться в кадре.
    // Во время падения крупный план друга допускает выход Царёва за край.
    void Frame(const Take& V,bool U,const PosadkaRig::Model& Model,const float* B)
    {
        const auto C=X::Camera(V);
        const auto View=[&](Point Q,Span& Across,Span& Vertical)
        {
            const Point D=Minus(C.Target,C.Eye),P=Minus(Q,C.Eye);
            const double R=std::hypot(D.X,D.Y),L=std::hypot(R,D.Z);
            const double Depth=(D.X*P.X+D.Y*P.Y+D.Z*P.Z)/L;
            assert(Depth>10.);
            const double W=Depth*std::tan(C.Fov*Pi/360.);
            Across.Add((D.X*P.Y-D.Y*P.X)/(R*W));
            Vertical.Add(2.39*(P.Z*R-D.Z*(D.X*P.X+D.Y*P.Y)/R)/(L*W));
        };
        if (!U && (C.Cut==1070 || C.Cut==1081))
            View(X::DiskPlace(V),DriveX,DriveY);
        if (C.Cut==1072 || C.Cut==1073 || C.Cut==1078 || C.Cut==1081 ||
            (U && ((C.Cut>=1075 && C.Cut<=1077) || C.Cut==1079)))
        {
            for (int Eye=0;Eye<2;++Eye)
                View(World(X::Where(V,U),Get(B,4).Point(Get(B,25+Eye).Point(Model.Centers[Eye]))),EyesX,EyesY);
        }
    }
    Point Previous[2][7]{};
    int Tick=0;
    double Inner=0.;
    void Read(const Take& V,bool U,const PosadkaGait::Library& Gait,const StairsSight::Actor& Actor,int Hz)
    {
        const auto& Rig=Actor.Rig;
        const double T=V.StairsTime(),Hit=T-(U ? 6.2:4.6);
        const auto M=X::Where(V,U);
        float B[27*12]{};
        const auto F=X::Face(V,U);
        const float Closed=X::Pose(V,U,Gait,Rig,B);
        Lids[U].Add(F.Lids(Closed));
        Frame(V,U,Rig,B);
        const auto Lens=X::Camera(V);
        CameraGap[U].Add(Actor.Gap(B,M,Lens.Eye));
        // Контроль прежней позиции. При падении плечо проходило ближе 10 см.
        if (!U && Lens.Cut==1075) OldGap.Add(Actor.Gap(B,M,{147.,21.,109.}));
        for (float Q:B) assert(std::isfinite(Q));
        if (!Tick)
        {
            auto Prior=V;
            Prior.Now=Phase::Answer;
            Prior.T=6.;
            float Was[27*12]{};
            assert(PosadkaCross::Pose(Prior,U,Gait,Rig,Was)==Closed);
            assert(PosadkaCross::Face(Prior,U)==F);
            assert(Distance(PosadkaCross::DiskPlace(Prior),X::DiskPlace(V))<1.e-6);
            for (const auto& J:Rig.Parts[PosadkaRig::Body].Rest)
                Join.Add(Distance(World(PosadkaCross::Where(Prior,U),PosadkaRig::Bone(Was,J).Point(J.P)),
                                  World(M,PosadkaRig::Bone(B,J).Point(J.P))));
        }
        const auto Track=[&](int K,Vec P)
        {
            const auto Q=World(M,P);
            auto& Last=Previous[U][K];
            if (Tick) Speed.Add(Distance(Q,Last)*Hz);
            Last=Q;
            return Q;
        };
        const auto Face=Track(0,Get(B,4).Point({0,1.65f,.01f}));
        if (T>8.) Head[U].Add(Face.Z);
        const auto G=X::Grip(V,U);
        const bool Held=X::Armed(V,U) && Hit<=.15;
        const double A=G.Yaw*Pi/180.,P=X::Tilt(V,U)*Pi/180.;
        const double C=std::cos(A),S=std::sin(A),D=std::cos(P),H=std::sin(P);
        for (int K:{5,9})
        {
            const float L=K==5 ? 1.f:-1.f;
            const auto Q=Get(B,2).Point({L*.1803f,1.383f,-.005f});
            const auto E=Get(B,K+1).Point({L*.1803f,1.093f,-.005f});
            const auto W=Get(B,K+2).Point({L*.1803f,.838f,-.005f});
            Arms.Add(std::sqrt((E+Q*(-1)).Size2())-.29);
            Arms.Add(std::sqrt((W+E*(-1)).Size2())-.255);
            const auto Hip=Get(B,K+8).Point({L*.095f,.94f,0});
            const auto Cap=Get(B,K+9).Point({L*.095f,.5f,0});
            const auto Ankle=Get(B,K+10).Point({L*.095f,.08f,0});
            Legs.Add(std::sqrt((Hip+Cap*(-1)).Size2())-.44);
            Legs.Add(std::sqrt((Ankle+Cap*(-1)).Size2())-.42);
            const int J=K==5 ? 1:4;
            Track(J,E);
            const auto Hand=Track(J+1,W);
            Track(J+2,Ankle);
            if (T>3.74 && T<4.56) Rank[U].Add(Hand.Z);
            if (Held && K==9)
            {
                const Point Goal{G.X-4.92*D*C-4.765*S-.7*H*C,
                                 G.Y-4.92*D*S+4.765*C-.7*H*S,G.Z-4.92*H+.7*D};
                Wrist.Add(Distance(Hand,Goal));
            }
        }
        if (T>7.9 && X::Armed(V,U))
        {
            // После скольжения рукоять опирается на боковую накладку.
            static const auto Pistol=PosadkaTerms::Props::Pistol();
            assert(std::abs(X::Roll(V,U))==90.f && X::Tilt(V,U)==0.f);
            double Low=1000.;
            for (const auto& J:Pistol.Vertices) Low=std::min(Low,G.Z+(U ? 1.:-1.)*J.Position[1]);
            assert(Low>=0. && Low<.003);
        }
        if (Tick%(Hz/30) && !Held && (T>.9 || U)) return;
        const auto Disk=X::DiskPlace(V);
        Span Edge,Ground,Upper,Off,Cap,Arm;
        for (int Part:{PosadkaRig::Body,PosadkaRig::Face,PosadkaRig::Hair})
        {
            if (Part!=PosadkaRig::Body && (T<4.6 || Tick%(Hz/10))) continue;
            double Bottom=1000.;
            for (const auto& J:Rig.Parts[Part].Rest)
            {
                const auto R=World(M,PosadkaRig::Bone(B,J).Point(J.P));
                Ground.Add(R.Z);
                Bottom=std::min(Bottom,R.Z);
                Edge.Add(R.Y);
                const int Joint=J.Joint[0];
                if (Joint==14 || Joint==18) Cap.Add(R.Z);
                if (Joint==5 || Joint==9) Arm.Add(R.Z);
                if (!U && T>.14 && T<.76 && std::abs(R.X-Disk.X)<4.9 && std::abs(R.Y-Disk.Y)<3.2)
                    DiskGap.Add(J.P.X<0.f ? Disk.Z-R.Z:R.Z-Disk.Z);
                if (T>1.21 && R.Z<3.)
                    Drop.Add(std::max(std::abs(R.X-Disk.X)-5.2,std::abs(R.Y-Disk.Y)-3.5));
                if (!Held || (Joint!=10 && Joint!=11 && Joint!=12 && Joint!=22 && Joint!=24)) continue;
                const double DX=(R.X-G.X)*C+(R.Y-G.Y)*S;
                const double Y=(R.Y-G.Y)*C-(R.X-G.X)*S;
                const double X0=DX*D+(R.Z-G.Z)*H;
                const double Z=(R.Z-G.Z)*D-DX*H;
                Off.Add(std::max({std::abs(X0-.16*Z)-2.36,std::abs(Y)-1.82,std::abs(Z+1.1)-5.18}));
                Upper.Add(std::max({std::abs(X0-5.85)-10.78,std::abs(Y)-1.51,std::abs(Z-5.73)-1.75}));
            }
            if (Part!=PosadkaRig::Body && T>8.) Skull[U].Add(Bottom);
        }
        if (Held) {Handle.Add(Off.Lo);Slide.Add(Upper.Lo);}
        if (Tick%(Hz/30)) return;
        if (!U) Inner=Edge.Lo;
        else Between.Add(Inner-Edge.Hi);
        Floor.Add(Ground.Lo);
        if (Hit>.72 && Hit<.97) Knee[U].Add(Cap.Lo);
        if (T>8.) Shoulder[U].Add(Arm.Lo);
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
    const StairsSight::Actor Hero(Rig[0]),Partner(Rig[1]);
    const auto Disk=PosadkaDisc::Part(PosadkaDisc::Drive);
    Span Base;
    for (const auto& J:Disk.Vertices) Base.Add(J.Position[2]);
    assert(Base.Lo==0.);
    std::puts("hz,pick,frames,join_cm,peak_cm_s,sole_lo_cm,sole_hi_cm,between_cm,disk_cm,drop_cm,wrist_cm,handle_cm,slide_cm,head0_cm,head1_cm,knee0_cm,knee1_cm,arm0_cm,arm1_cm,eyes_left,eyes_right,eyes_bottom,eyes_top,disk_left,disk_right,disk_bottom,disk_top,camera_hero_cm,camera_utug_cm,old_cut1075_cm,head_gap0_cm,head_gap1_cm");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3})
    {
        Take V;
        V.DealMade=true;
        V.Pick=Pick;
        V.Now=Phase::Answer;
        V.T=6.-1./Hz;
        V.Clock=42.+Pick*8.41+Hz*.39;
        assert(V.Advance(1./Hz,0,false,false) && V.Now==Phase::Stairs);
        Review R;
        for (;R.Tick<=9*Hz;++R.Tick)
        {
            if (R.Tick==9*Hz) break;
            R.Read(V,false,Gait,Hero,Hz);
            R.Read(V,true,Gait,Partner,Hz);
            const auto D=X::DiskPlace(V);
            assert(D.Z>=0.);
            if (V.StairsTime()>=1.01)
                assert(std::abs(D.Y-3.)<.2 && std::abs(D.X-43.6)<.1 && D.Z==0.);
            if (R.Tick!=9*Hz) V.Advance(1./Hz,0,false,false);
        }
        assert(V.Now==(Pick==1 ? Phase::Bog:Pick==2 ? Phase::Order:Phase::Tape));
        assert(R.CameraGap[0].Lo>20. && R.CameraGap[1].Lo>20.);
        if (Pick==2) assert(R.OldGap.Lo<10.);
        assert(R.EyesX.Within(-.85,.85) && R.EyesY.Within(-.75,.75));
        assert(R.DriveX.Within(-.14,.14) && R.DriveY.Within(-.93,.5));
        std::printf("%d,%d,%d,%.5f,%.2f,%.4f,%.4f,%.2f,%.3f,%.2f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
            Hz,Pick,R.Tick,R.Join.Hi,R.Speed.Hi,R.Floor.Lo,R.Floor.Hi,R.Between.Lo,R.DiskGap.Lo,R.Drop.Lo,
            Pick==1 ? 0.:R.Wrist.Hi,Pick==1 ? 0.:R.Handle.Lo,Pick==1 ? 0.:R.Slide.Lo,
            R.Head[0].Hi,R.Head[1].Hi,R.Knee[0].Lo,R.Knee[1].Lo,R.Shoulder[0].Hi,R.Shoulder[1].Hi,
            R.EyesX.Lo,R.EyesX.Hi,R.EyesY.Lo,R.EyesY.Hi,R.DriveX.Lo,R.DriveX.Hi,R.DriveY.Lo,R.DriveY.Hi,R.CameraGap[0].Lo,R.CameraGap[1].Lo,Pick==2 ? R.OldGap.Lo:0.,R.Skull[0].Lo,R.Skull[1].Lo);
        std::fflush(stdout);
        assert(R.Arms.Within(-.00001,.00001) && R.Legs.Within(-.00001,.00001));
        assert(R.Join.Within(0.,.0001) && R.Speed.Within(0.,360.));
        assert(R.Floor.Within(-.16,.02) && R.Between.Lo>1. && R.Drop.Lo>15.);
        assert(R.DiskGap.Lo>0.);
        if (Pick!=1)
            assert(R.Wrist.Within(0.,.001) && R.Handle.Within(0.,.4) && R.Slide.Within(0.,.4));
        for (int J=0;J<2;++J)
        {
            assert(R.Lids[J].Within(0.,1.) && R.Lids[J].Hi>.98);
            if (Pick==1) assert(R.Rank[J].Lo>130.);
            if (Pick==2 && J==1) assert(R.Head[J].Within(104.,136.));
            else
            {
                // Последний контакт измеряем по оболочке волос и лица.
                assert(R.Head[J].Within(6.,14.) && R.Skull[J].Lo>=-.16 && R.Skull[J].Lo<=1.);
                assert(R.Knee[J].Lo<1.6 && R.Shoulder[J].Hi<1.7);
            }
        }
    }
}
