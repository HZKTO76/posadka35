// №82. Запуск GiftRig <PosadkaData> <UtugBake>. CSV направляется в stdout.
// Проверяется реальный P35H с тем же P35G и той же геометрией трубки, что в UE.
#include "../Source/Posadka35/PosadkaGiftPose.h"
#include "../Source/Posadka35/PosadkaHandset.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaGift;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
Point At(const Mesh& M,std::size_t I)
{
    const auto [X0,Y,Z]=M.Vertices[M.Indices[I]].Position;
    return {X0,Y,Z};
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
// Как в ReelSet, пересекаем полученные по сетке треугольники корпуса
// вдоль нормали к стеклу в локальной системе координат телефона.
struct Profile
{
    struct Facet{Point P,U,V;double Det;};
    std::vector<Facet> Faces;
    std::array<std::vector<std::size_t>,64*32> Grid;
    static int Row(double Y){return std::clamp(int((Y+8.)*4.),0,63);}
    static int Col(double Z){return std::clamp(int((Z+4.)*4.),0,31);}
    Profile()
    {
        const auto M=PosadkaStory::Handset::Build();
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
    double Distance(double LocalX,double Y,double Z) const
    {
        if (std::abs(LocalX)>2. || std::abs(Y)>=8. || std::abs(Z)>=4.) return 1.e4;
        double Best=1.e4;
        for (const auto I:Grid[Row(Y)*32+Col(Z)])
        {
            const auto& [P,U,V,Det]=Faces[I];
            const double A=((Y-P.Y)*V.Z-(Z-P.Z)*V.Y)/Det;
            const double B=((Z-P.Z)*U.Y-(Y-P.Y)*U.Z)/Det;
            if (A<0. || B<0. || A+B>1.) continue;
            const double Hit=P.X+A*U.X+B*V.X;
            Best=std::min(Best,LocalX>0. ? LocalX-Hit:Hit-LocalX);
        }
        return Best;
    }
};

struct Measurements
{
    Span Elbow,Wrist,Front,Back,Clearance,Lift,Stride,Pivot,Between,Speed,Turn;
    double Edge=0.;
    Point Prior[2][2]{};
    int Frames=0,Samples=0;
    // Скелет контролируется каждый кадр. Срезы сетки при 10 Гц,
    // а в интервале повторения звука при исходной частоте.

    void Read(const X::Take& V,bool Friend,const float* B,const std::vector<PosadkaRig::Vertex>& Skin,bool Inspect,int Hz)
    {
        const auto M=X::Where(V,Friend);
        // Положительное направление Y у Утюга, отрицательное у Царёва.
        // Проверяем ориентацию головы после поворота, включая yaw актёра.
        if (V.Now==X::Phase::After && V.T>=1.3 && V.T<=1.7)
        {
            const auto Head=World(M,Get(B,4).Rotate({0,0,1}));
            Turn.Add((Friend ? 1.:-1.)*(Head.Y-M.Y)*.01);
        }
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
            auto& Last=Prior[Friend][Side>0.f];
            const auto D=Minus(Palm,Last);
            if (Frames) Speed.Add(.01*Hz*std::hypot(D.X,D.Y,D.Z));
            Last=Palm;
            if (Friend && Side<0.f && V.Now==X::Phase::After && V.T>=1.24 && V.T<=2.38)
                {
                    const double Gap=std::hypot(Palm.X-28.,Palm.Y-6.,Palm.Z-134.);
                    assert(V.Matched ? Gap<.5:Gap>20.);
                }
            if (!Friend)
            {
                const int Leg=Side>0.f ? 13:17;
                const Vec Hip{Side*.095f,.94f,0};
                const auto P=Get(B,0).Point(Hip),K=Get(B,Leg+1).Point({Hip.X,.5f,0});
                const auto Foot=Get(B,Leg+2).Point({Hip.X,.08f,0});
                assert(std::abs((K+P*(-1)).Size2()-.44f*.44f)<.0001f);
                assert(std::abs((Foot+K*(-1)).Size2()-.42f*.42f)<.0001f);
                const auto Toe=World(M,Foot);
                if (Side<0.f) {Lift.Add(Toe.Z);Stride.Add(Toe.Y);}
                else Pivot.Add(Toe.Y);
            }
        }
        if (!Inspect) return;
        static const Profile Phone;
        const auto Cell=X::PhonePlace(V);
        const double Theta=X::PhonePitch(V)*Pi/180.,S=std::sin(Theta),C=std::cos(Theta);
        double Palm=1.e4,Thumb=1.e4,Inner=Friend ? -1.e4:1.e4;
        for (const auto& J:Skin)
        {
            const auto U=World(M,PosadkaRig::Bone(B,J).Point(J.P));
            Clearance.Add(65.-U.X);
            // Разделяющая плоскость между передней ладонью и дальним рукавом.
            const double K=(U.Y-.19*U.X)/std::hypot(1.,.19);
            Inner=Friend ? std::max(K,Inner):std::min(K,Inner);
            if (!Friend || J.P.X<.08f || J.P.Y>=.837f) continue;
            const auto R=Minus(U,{Cell.X,Cell.Y,Cell.Z});
            const double X0=C*R.X+S*R.Z;
            double& Nearest=X0>0. ? Palm:Thumb;
            const auto D=Phone.Distance(X0,R.Y,-S*R.X+C*R.Z);
            Nearest=std::min(Nearest,D);
        }
        if (Friend)
        {
            Front.Add(10.*Thumb);Back.Add(10.*Palm);Between.Add(Edge-Inner);++Samples;
        }
        else Edge=Inner;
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
            if (U.P.Y>.56f && U.P.Y<1.48f && std::abs(U.P.X)>.08f) Skin[J].push_back(U);
    std::puts("hz,pick,matched,frames,probes,elbow_min,elbow_max,wrist_max,screen_mm_min,screen_mm_max,back_mm_min,back_mm_max,counter_cm,ankle_lift_cm,step_cm,pivot_drift_mm,between_cm,palm_mps,turn_dot_min");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Match:{false,true})
    {
        X::Take V;V.Tape=true;V.Cut(X::Phase::Entry);
        Measurements R;
        for (int I=0;I<Hz*45;++I)
        {
            for (int J=0;J<2;++J)
            {
                float B[27*12]{};
                const auto Closed=X::Pose(V,J!=0,Gait,Rig[J],B);
                assert(Closed>=0.f && Closed<=1.f);
                for (float F:B) assert(std::isfinite(F));
                R.Read(V,J!=0,B,Skin[J],I%(Hz/10)==0 || V.Now==X::Phase::Listen,Hz);
            }
            ++R.Frames;
            const int Choice=V.Now==X::Phase::Choice && V.T+1.e-6>=3. ? Pick:0;
            V.Advance(1./Hz,Choice,Match && V.Now==X::Phase::Listen && V.T+1.e-6>=3.8 && !V.Matched);
        }
        assert(V.Ready() && V.Matched==Match && V.Pick==Pick);
        std::printf("%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.4f,%.2f,%.3f,%.3f\n",Hz,Pick,Match,
            R.Frames,R.Samples,R.Elbow.Lo,R.Elbow.Hi,R.Wrist.Hi,R.Front.Lo,R.Front.Hi,
            R.Back.Lo,R.Back.Hi,R.Clearance.Lo,R.Lift.Hi-R.Lift.Lo,R.Stride.Hi-R.Stride.Lo,10.*(R.Pivot.Hi-R.Pivot.Lo),
            R.Between.Lo,R.Speed.Hi,R.Turn.Lo);
        std::fflush(stdout);
        assert(R.Turn.Within(.35,1.));
        assert(R.Elbow.Within(6.,142.) && R.Wrist.Within(0.,65.) && R.Speed.Hi<3.);
        assert(R.Front.Within(0.,2.) && R.Back.Within(0.,.3));
        assert(R.Front.Hi>1.8 && (Match ? R.Front.Lo<.1:R.Front.Lo>.30));
        assert(R.Clearance.Lo>5. && R.Between.Lo>0. && R.Pivot.Hi-R.Pivot.Lo<.001);
        assert(std::abs(R.Stride.Hi-R.Stride.Lo-25.)<.01 && R.Lift.Hi-R.Lift.Lo>4.);
    }
}
