// №83. Запуск WharfRig <PosadkaData> <UtugBake>. CSV направляется в stdout.
// Проверяется реальный P35H с тем же P35G и той же геометрией диска, что в UE.
#include "../Source/Posadka35/PosadkaWharfPose.h"
#include "../Source/Posadka35/PosadkaWharfScene.h"
#include "WharfReview.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaWharf;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaFirst::Point;
using PosadkaStory::Handset::Mesh;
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
// Смотрим вдоль вертикали на фактические треугольники P35. Циклическая
// перестановка координат оставляет высоту первой, затем идут X и Y.
Point At(const Mesh& M,std::size_t I)
{
    const auto [X0,Y,Z]=M.Vertices[M.Indices[I]].Position;
    return {Z,X0,Y};
}
struct Profile
{
    struct Facet{Point P,U,V;double Det;};
    std::vector<Facet> Faces;
    std::array<std::vector<std::size_t>,64*32> Grid;
    static int Row(double Y){return std::clamp(int((Y+8.)*4.),0,63);}
    static int Col(double Z){return std::clamp(int((Z+4.)*4.),0,31);}
    Profile()
    {
        const auto M=X::Part(X::Drive);
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto P=At(M,I),B=At(M,I+1),C=At(M,I+2);
            const auto U=Minus(B,P),V=Minus(C,P);
            const double Det=U.Y*V.Z-U.Z*V.Y;
            if (std::abs(Det)<1.e-9) continue;
            const auto Ix=Faces.size();
            Faces.push_back({P,U,V,Det});
            const auto [Y0,Y1]=std::minmax({P.Y,B.Y,C.Y});
            const auto [Z0,Z1]=std::minmax({P.Z,B.Z,C.Z});
            for (int Y=Row(Y0);Y<=Row(Y1);++Y)
                for (int Z=Col(Z0);Z<=Col(Z1);++Z) Grid[Y*32+Z].push_back(Ix);
        }
    }
    double Height(double Y,double Z) const
    {
        if (std::abs(Y)>5. || std::abs(Z)>3.5) return -1.e4;
        double Best=-1.e4;
        for (const auto I:Grid[Row(Y)*32+Col(Z)])
        {
            const auto& [P,U,V,Det]=Faces[I];
            const double A=((Y-P.Y)*V.Z-(Z-P.Z)*V.Y)/Det;
            const double B=((Z-P.Z)*U.Y-(Y-P.Y)*U.Z)/Det;
            if (A<0. || B<0. || A+B>1.) continue;
            const double Hit=P.X+A*U.X+B*V.X;
            Best=std::max(Best,Hit);
        }
        return Best;
    }
};

struct Measurements
{
    Span Elbow,Wrist,Left,Right,Rail,Between,Speed,Turn,HeadSpeed,Drift,Top;
    Point Prior[2][2]{},Last[2]{},Origin[2]{};
    int Frames=0,Samples=0,Locks=0;
    double Inner=0.;
    // Ориентацию головы и длину сегментов проверяем на каждом кадре.
    void Read(const X::Take& V,bool Friend,const float* B,const std::vector<PosadkaRig::Vertex>& Skin,int Hz)
    {
        const auto M=X::Where(V,Friend);
        const auto Head=Minus(World(M,Get(B,4).Rotate({0,0,1})),{M.X,M.Y,M.Z});
        if (Frames)
        {
            const auto D=Minus(Head,Last[Friend]);
            HeadSpeed.Add(2.*Hz*std::asin(std::clamp(.005*std::hypot(D.X,D.Y,D.Z),0.,1.)));
        }
        Last[Friend]=Head;
        if (V.Now==X::Phase::Listen && V.T>=1.46 && V.T<=1.65)
            Turn.Add((Friend ? 1.:-1.)*Head.Y*.01);
        for (float Side:{1.f,-1.f})
        {
            const int Arm=Side>0 ? 5:9;
            const Vec S{.1803f*Side,1.383f,-.005f};
            const auto Q=Get(B,2).Point(S),E=Get(B,Arm+1).Point({S.X,1.093f,S.Z});
            const auto W=Get(B,Arm+2).Point({S.X,.838f,S.Z}),H=Get(B,Arm+2).Point({S.X,.723f,S.Z});
            const auto Upper=E+Q*(-1),Lower=W+E*(-1);
            assert(std::abs(Upper.Size2()-.29f*.29f)<.0001f && std::abs(Lower.Size2()-.255f*.255f)<.0001f);
            Elbow.Add(Angle(Upper,Lower));
            Wrist.Add(Angle(H+W*(-1),Lower));
            const auto Palm=World(M,(H+W)*.5f);
            auto& Prev=Prior[Friend][Side>0.f];
            const auto D=Minus(Palm,Prev);
            if (Frames) Speed.Add(.01*Hz*std::hypot(D.X,D.Y,D.Z));
            Prev=Palm;
        }
        static const Profile Disk;
        const auto Drive=X::DiskPlace(V);
        double Gaps[]={1.e4,1.e4};
        Point Tips[2]{};
        double InnerY=Friend ? -1.e6:1.e6;
        for (const auto& J:Skin)
        {
            const auto U=World(M,PosadkaRig::Bone(B,J).Point(J.P));
            // Верх стойки от X=31 см, ближняя грань вертикальная.
            Rail.Add(std::max(31.-U.X,U.Z-95.));
            InnerY=Friend ? std::max(U.Y,InnerY):std::min(U.Y,InnerY);
            if (Friend) continue;
            const auto R=Minus(U,Drive);
            if (std::abs(R.X)>5. || std::abs(R.Y)>3.5) continue;
            const double Height=Disk.Height(R.X,R.Y);
            if (Height<0.) continue;
            Top.Add(10.*(R.Z-Height));
            if (J.P.X<0.f || J.P.Y>=.70f) continue;
            const int I=R.Y>0.;
            if (Gaps[I]>R.Z-Height) {Gaps[I]=R.Z-Height;Tips[I]=R;}
        }
        if (Friend) {Between.Add(Inner-InnerY);++Samples;}
        else
        {
            Inner=InnerY;
            if ((V.Now==X::Phase::Listen && V.T+1.e-6>=2.25) || (V.Now==X::Phase::After && V.T<=.12))
            {
                assert(Tips[1].Y-Tips[0].Y>4.85);
                Left.Add(Gaps[0]*10.);Right.Add(Gaps[1]*10.);
                for (int I=0;I<2;++I)
                {
                    if (!Locks) Origin[I]=Tips[I];
                    const auto D=Minus(Tips[I],Origin[I]);
                    Drift.Add(10.*std::hypot(D.X,D.Y,D.Z));
                }
                ++Locks;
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
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    std::vector<PosadkaRig::Vertex> Skin[2];
    for (int J=0;J<2;++J)
        for (const auto& U:Rig[J].Parts[PosadkaRig::Body].Rest)
        {
            for (int K=0;K<4;++K)
            {
                const int Joint=U.Joint[K];
                if (U.Weight[K] && ((Joint>=5 && Joint<=12) || (Joint>=21 && Joint<=24)))
                { Skin[J].push_back(U);break; }
            }
        }
    std::puts("hz,plan,pick,signal,frames,probes,locked,elbow_min,elbow_max,wrist_max,tip_a_min_mm,tip_a_max_mm,tip_b_min_mm,tip_b_max_mm,slip_mm,drive_min_mm,counter_mm,between_cm,palm_mps,turn_dot_min,head_rad_s");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=WharfReview::Plans;++Plan)
    {
        auto N=WharfReview::Start(Plan);
        auto& V=N.Wharf;
        Measurements R;
        for (int I=0;I<WharfReview::Ticks;I+=120/Hz)
        {
            for (int J=0;J<2;++J)
            {
                float B[27*12]{};
                const auto Closed=X::Pose(V,J!=0,Gait,Rig[J],B);
                assert(Closed>=0.f && Closed<=1.f);
                for (float F:B) assert(std::isfinite(F));
                R.Read(V,J!=0,B,Skin[J],Hz);
            }
            ++R.Frames;
            WharfReview::Next(N,Plan,I,Hz);
        }
        assert(V.Ready() && V.Matched==WharfReview::Hit(Plan) && V.Passed==WharfReview::Pass(Plan));
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.2f,%.3f,%.3f,%.3f\n",
            Hz,Plan,V.Pick,int(V.Passed)+int(V.Matched),R.Frames,R.Samples,R.Locks,
            R.Elbow.Lo,R.Elbow.Hi,R.Wrist.Hi,R.Left.Lo,R.Left.Hi,R.Right.Lo,R.Right.Hi,
            R.Drift.Hi,R.Top.Lo,10.*R.Rail.Lo,R.Between.Lo,R.Speed.Hi,R.Turn.Lo,R.HeadSpeed.Hi);
        std::fflush(stdout);
        assert(R.Frames==R.Samples && R.Locks>=3*Hz);
        assert(R.Turn.Within(.35,1.) && R.HeadSpeed.Within(0.,4.));
        assert(R.Elbow.Within(6.,142.) && R.Wrist.Within(0.,65.) && R.Speed.Hi<3.);
        assert(R.Left.Within(0.,.45) && R.Right.Within(0.,.45));
        assert(R.Top.Lo>0. && R.Drift.Hi<.01 && R.Rail.Lo>.5 && R.Between.Lo>0.);
    }
}
