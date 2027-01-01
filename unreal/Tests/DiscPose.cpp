// №93. Запуск DiscPose <PosadkaData> <UtugBake>. CSV направляется в stdout.
// Проверяется реальный P35H с тем же P35G и той же геометрией диска, что в UE.
#include "../Source/Posadka35/PosadkaDiscPose.h"
#include "../Source/Posadka35/PosadkaDiscScene.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaDisc;
namespace fs=std::filesystem;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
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
    double Height(double Y,double Z,double Side) const
    {
        if (std::abs(Y)>5.2 || std::abs(Z)>3.5) return -1.e4;
        double Best=-1.e4;
        for (const auto I:Grid[Row(Y)*32+Col(Z)])
        {
            const auto& [P,U,V,Det]=Faces[I];
            const double A=((Y-P.Y)*V.Z-(Z-P.Z)*V.Y)/Det;
            const double B=((Z-P.Z)*U.Y-(Y-P.Y)*U.Z)/Det;
            if (A<0. || B<0. || A+B>1.) continue;
            const double Hit=P.X+A*U.X+B*V.X;
            Best=std::max(Best,Side*Hit);
        }
        return Best;
    }
};

double Distance(Point A,Point B)
{
    const auto D=Minus(A,B);
    return std::hypot(D.X,D.Y,D.Z);
}

struct Review
{
    Span Elbow,Wrist,Desk,Gap,Touch[3],Drift,Speed,HeadSpeed,Between,Talk[2],Look,Signal;
    Point Palm[2][2]{},Last[2]{},Origin[3]{};
    int Frames=0,Locked[3]{};
    double Inner=0.,High=0.,Blink[2]{};
    void Read(const Take& V,int Hz,bool Friend,const float* Bones,float Closed,const std::vector<PosadkaRig::Vertex>& Skin)
    {
        const auto M=X::Where(V,Friend);
        const auto F=X::Face(V,Friend);
        assert(Closed>=0.f && Closed<=1.f && F.Lids(Closed)>=0.f && F.Lids(Closed)<=1.f);
        if (V.Speak().Actor==int(Friend)) Talk[Friend].Add(F.Jaw);
        else assert(F.Jaw==0.f && F.Round==0.f);
        if (V.Now==Phase::Leave && V.T>=1.08 && V.T<1.21)
            Blink[Friend]=std::max(Blink[Friend],double(Closed));
        const auto Head=Minus(World(M,Get(Bones,4).Rotate({0,0,1})),{M.X,M.Y,M.Z});
        if (Frames)
            HeadSpeed.Add(2.*Hz*std::asin(std::clamp(.005*Distance(Head,Last[Friend]),0.,1.)));
        if (V.Now==Phase::Chime && V.T>=1.43 && V.T<=1.87)
            Look.Add((Friend ? 1.:-1.)*Head.Y*.01);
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
            if (V.Now==Phase::Chime && Friend && Side<0.f)
            {
                if (V.T>=1.27 && V.T<1.36) High=P.Z;
                if (!V.Signal) assert(X::Motion::Signal(V)==0.f);
                if (V.Signal && V.T-V.SignalAt>=.23 && V.T-V.SignalAt<.31) Signal.Add(High-P.Z);
            }
        }

        static const Profile Disk;
        const auto D=X::DiskPlace(V);
        const bool Drawn=V.Now==Phase::Leave || V.Now==Phase::Done;
        double Tips[]={1.e4,1.e4,1.e4};
        Point Contact[3]{};
        double InnerY=Friend ? -1.e6:1.e6;
        for (const auto& J:Skin)
        {
            const auto P=World(M,PosadkaRig::Bone(Bones,J).Point(J.P));
            Desk.Add(std::max(35.-P.X,P.Z-95.));
            InnerY=Friend ? std::max(InnerY,P.Y):std::min(InnerY,P.Y);
            if (Friend) continue;
            const auto R=Minus(P,D);
            if (std::abs(R.X)>5.2 || std::abs(R.Y)>3.5) continue;
            const bool Under=J.P.X<0.f;
            const int I=Under ? 2:int(R.Y>0.);
            const double Side=Under ? -1.:1.;
            const double Height=Disk.Height(R.X,R.Y,Side);
            if (Height<-1.e3) continue;
            const double Clearance=10.*(Side*R.Z-Height);
            Gap.Add(Clearance);
            if (J.P.Y<.70f && Clearance<Tips[I]) {Tips[I]=Clearance;Contact[I]=R;}
        }
        if (Friend) {Between.Add(Inner-InnerY);return;}
        Inner=InnerY;
        for (int I=0;I<3;++I)
        {
            if (!Drawn && !(V.Now==Phase::Grab && V.T+1.e-6>=(I==2 ? 3.35:2.4))) continue;
            Touch[I].Add(Tips[I]);
            if (!Locked[I]++) Origin[I]=Contact[I];
            Drift.Add(10.*Distance(Contact[I],Origin[I]));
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
            for (int K=0;K<4;++K)
            {
                const int Joint=U.Joint[K];
                if (U.Weight[K] && ((Joint>=5 && Joint<=12) || (Joint>=21 && Joint<=24)))
                {Skin[J].push_back(U);break;}
            }
    std::puts("hz,deal,distract,frames,grip,elbow_min,elbow_max,wrist_max,tip_a_mm,tip_b_mm,support_mm,drift_mm,gap_mm,desk_mm,between_cm,palm_mps,head_rad_s,jaw_0,jaw_1,signal_cm");
    for (int Hz:{30,60,120}) for (bool Deal:{false,true}) for (bool Distract:{false,true})
    {
        Take V;
        V.Now=Phase::Office;
        V.Clock=36.+.64*Hz+1.74*Deal;
        V.DealMade=Deal;
        V.Protocol=Distract && !Deal;
        V.Phone=Deal;
        Review R;
        for (;;)
        {
            for (int J=0;J<2;++J)
            {
                float Bones[27*12]{};
                const auto Closed=X::Pose(V,J!=0,Gait,Rig[J],Bones);
                for (float F:Bones) assert(std::isfinite(F));
                R.Read(V,Hz,J!=0,Bones,Closed,Skin[J]);
            }
            ++R.Frames;
            if (V.Now==Phase::Done) break;
            assert(R.Frames<42*Hz);
            const int Axis=V.Now==Phase::Choice && V.T>=.35 ? (Distract ? 1:-1):0;
            const bool Hit=V.Now==Phase::Chime && V.T>=(V.Tries ? 1.65:.56);
            V.Advance(1./Hz,Axis,Hit,false);
        }
        std::printf("%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.2f,%.3f,%.3f,%.2f,%.2f,%.2f\n",
            Hz,Deal,Distract,R.Frames,R.Locked[2],R.Elbow.Lo,R.Elbow.Hi,R.Wrist.Hi,
            R.Touch[0].Hi,R.Touch[1].Hi,R.Touch[2].Hi,R.Drift.Hi,R.Gap.Lo,R.Desk.Lo*10.,
            R.Between.Lo,R.Speed.Hi,R.HeadSpeed.Hi,R.Talk[0].Hi,R.Talk[1].Hi,Distract ? 0.:R.Signal.Lo);
        std::fflush(stdout);
        assert(V.Distract==Distract && V.Signal!=Distract);
        assert(R.Locked[2]>11*Hz && R.Locked[0]==R.Locked[1] && R.Locked[0]>R.Locked[2]);
        assert(R.Origin[1].Y-R.Origin[0].Y>4.8 && R.Origin[2].X<-3.);
        for (const auto& Tip:R.Touch) assert(Tip.Within(0.,.45));
        assert(R.Gap.Lo>0. && R.Drift.Hi<.01 && R.Desk.Lo>.2 && R.Between.Lo>4.);
        assert(R.HeadSpeed.Within(0.,4.) && R.Speed.Hi<3.);
        assert(R.Elbow.Within(6.,142.) && R.Wrist.Within(0.,65.));
        if (!Distract) assert(R.Look.Within(.35,1.) && R.Signal.Within(9.,16.));
        for (int I=0;I<2;++I)
        {
            assert(R.Talk[I].Hi>.4 && R.Talk[I].Within(0.,.6));
            if (!Deal) assert(R.Blink[I]>.99);
        }
    }
}
