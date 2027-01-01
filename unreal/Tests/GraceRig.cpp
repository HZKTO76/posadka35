// №85. Запуск GraceRig <PosadkaData> <UtugBake>. CSV направляется в stdout.
// Проверяется реальный P35H с тем же P35G и той же геометрией магнитофона, что в UE.
#include "../Source/Posadka35/PosadkaGraceStage.h"
#include "../Source/Posadka35/PosadkaGraceScene.h"
#include "GraceReview.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace X=PosadkaGrace;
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
    std::array<std::vector<std::size_t>,64*64> Grid;
    Span Xb,Yb,Zb;
    int Row(double Y) const{return std::clamp(int(64.*(Y-Xb.Lo)/(Xb.Hi-Xb.Lo)),0,63);}
    int Col(double Z) const{return std::clamp(int(64.*(Z-Yb.Lo)/(Yb.Hi-Yb.Lo)),0,63);}
    explicit Profile(int Part)
    {
        auto M=X::Part(Part);
        for (const auto& V:M.Vertices)
        {
            const auto [Y,Z,H]=V.Position;
            Xb.Add(Y);Yb.Add(Z);Zb.Add(H);
        }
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
                for (int Z=Col(Z0);Z<=Col(Z1);++Z) Grid[Y*64+Z].push_back(Ix);
        }
    }
    double Bounds(Point P) const
    {
        return std::max({Xb.Lo-P.X,P.X-Xb.Hi,Yb.Lo-P.Y,P.Y-Yb.Hi,P.Z-Zb.Hi});
    }
    double Height(double Y,double Z) const
    {
        if (Y<Xb.Lo || Y>Xb.Hi || Z<Yb.Lo || Z>Yb.Hi) return -1.e4;
        double Best=-1.e4;
        for (const auto I:Grid[Row(Y)*64+Col(Z)])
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
    Span Elbow,Wrist,Left,Right,Rail,Between,Speed,Turn,HeadSpeed,Drift,Top,OnDeck,OnReel,OnBoxes,Rest,Press,HoverA,HoverB;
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
        static const Profile Key(X::Keycap),Deck(X::Deck),Boxes(X::Table);
        const auto Target=X::Touch(V);
        const double Shift=X::Place(V,X::Keycap).Z;
        double Gaps[]={1.e4,1.e4};
        Point Tips[2]{};
        double InnerY=Friend ? -1.e6:1.e6;
        for (const auto& J:Skin)
        {
            const auto U=World(M,PosadkaRig::Bone(B,J).Point(J.P));
            // Верх стола от X=35 см, ближняя грань вертикальная.
            Rail.Add(std::max(35.-U.X,U.Z-95.));
            InnerY=Friend ? std::max(U.Y,InnerY):std::min(U.Y,InnerY);
            // Катушки целиком вписаны в окружность 13,30 см при любом угле.
            // Две коробки с плёнкой занимают отрицательную половину столешницы.
            if (Friend)
            {
                if (U.Y<0.) OnBoxes.Add(10.*std::max(Boxes.Xb.Lo-U.X,U.Z-Boxes.Zb.Hi));
                continue;
            }
            if (U.X<=32.) continue;
            for (auto H:{X::SupplyHub,X::TakeupHub})
                OnReel.Add(10.*std::max(std::hypot(U.X-H.X,U.Y-H.Y)-13.30,U.Z-H.Z-4.33));
            if (U.X<35. || U.Y<7. || U.Y>83.) continue;
            if (U.Z-Deck.Zb.Hi<.1*OnDeck.Lo)
            {
                const double DeckH=Deck.Height(U.X,U.Y);
                if (DeckH>0.) OnDeck.Add((U.Z-DeckH)*10.);
            }
            const double Height=Key.Height(U.X,U.Y)+Shift;
            if (Height<0.) continue;
            Top.Add(10.*(U.Z-Height));
            if (J.P.X<0.f || J.P.Y>=.70f) continue;
            const int I=U.Y>X::KeyTop.Y;
            if (Gaps[I]>U.Z-Height) {Gaps[I]=U.Z-Height;Tips[I]=Minus(U,Target);}
        }
        if (Friend) {Between.Add(Inner-InnerY);++Samples;}
        else
        {
            Inner=InnerY;
            if (X::Grip(V)>.999999f)
            {
                assert(Tips[1].Y-Tips[0].Y>4.85);
                for (int I=0;I<2;++I)
                {
                    if (!Locks) Origin[I]=Tips[I];
                    const auto D=Minus(Tips[I],Origin[I]);
                    Drift.Add(10.*std::hypot(D.X,D.Y,D.Z));
                }
                if (V.Matched && V.T-V.Hit>=.045 && V.T-V.Hit<=.46)
                {
                    Left.Add(Gaps[0]*10.);Right.Add(Gaps[1]*10.);
                    Press.Add(-10.*Shift);
                }
                else if (!V.Matched || V.T-V.Hit>=.62)
                {
                    HoverA.Add(10.*Gaps[0]);HoverB.Add(10.*Gaps[1]);
                    for (double Gap:Gaps) Rest.Add(10.*Gap);
                }
                ++Locks;
            }
        }
    }
};
}
int main(int argc,char** argv)
{
    assert(argc==3 || argc==4);
    const int Only=argc==4 ? std::atoi(argv[3]):0;
    assert(argc==3 || (Only>=1 && Only<=GraceReview::Plans));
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
    std::puts("hz,plan,pick,signal,frames,probes,locked,elbow_min,elbow_max,wrist_max,tip_a_min_mm,tip_a_max_mm,tip_b_min_mm,tip_b_max_mm,slip_mm,key_min_mm,counter_mm,between_cm,palm_mps,turn_dot_min,head_rad_s,deck_mm,reel_box_mm,boxes_mm,hover_min_mm,hover_max_mm,stroke_mm");
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=GraceReview::Plans;++Plan)
    {
        if (Only && Plan!=Only) continue;
        auto N=GraceReview::Start(Plan);
        auto& V=N.Grace;
        Measurements R;
        for (int I=0;I<GraceReview::Ticks;I+=120/Hz)
        {
            if (V.Now==X::Phase::After && V.Matched && V.T<6.)
            {
                const auto F=X::Face(V,true);
                assert(!X::Speaking(V,true) && F.Jaw==0.f && F.Smile==0.f);
                if (V.T>=1.19 && V.T<=1.40) assert(F.Brow>.4f && F.Pitch<-.12f);
                if (V.T>=2.98 && V.T<=3.45) assert(F.Glance>.74f && F.Tension>.76f);
                if (V.T>=5.98) assert(F.Glance<.46f && F.Tension<.61f);
            }
            for (int J=0;J<2;++J)
            {
                float B[27*12]{};
                const auto Closed=X::Pose(V,J!=0,Gait,Rig[J],B);
                assert(Closed>=0.f && Closed<=1.f);
                for (float F:B) assert(std::isfinite(F));
                R.Read(V,J!=0,B,Skin[J],Hz);
            }
            ++R.Frames;
            GraceReview::Next(N,Plan,I,Hz);
        }
        assert(V.Ready() && V.Matched==GraceReview::Hit(Plan));
        // При пропуске обе подушечки остаются над клавишей.
        // При нулевом ходе выводим зазор в ожидании.
        if (!V.Matched) {R.Left=R.HoverA;R.Right=R.HoverB;R.Press.Add(0.);}
        std::printf("%d,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
            Hz,Plan,V.Pick,V.Signal,R.Frames,R.Samples,R.Locks,
            R.Elbow.Lo,R.Elbow.Hi,R.Wrist.Hi,R.Left.Lo,R.Left.Hi,R.Right.Lo,R.Right.Hi,
            R.Drift.Hi,R.Top.Lo,10.*R.Rail.Lo,R.Between.Lo,R.Speed.Hi,R.Turn.Lo,R.HeadSpeed.Hi,R.OnDeck.Lo,R.OnReel.Lo,R.OnBoxes.Lo,R.Rest.Lo,R.Rest.Hi,R.Press.Hi);
        std::fflush(stdout);
        assert(R.Frames==R.Samples && R.Locks>=2*Hz);
        assert(R.Turn.Within(.35,1.) && R.HeadSpeed.Within(0.,4.));
        assert(R.Elbow.Within(6.,142.) && R.Wrist.Within(0.,65.) && R.Speed.Hi<3.);
        assert(R.Top.Lo>0. && R.Drift.Hi<.01 && R.Rail.Lo>.5 && R.Between.Lo>0.);
        assert(R.Rest.Within(6.8,7.25) && R.OnReel.Lo>0. && R.OnBoxes.Lo>0. && R.OnDeck.Lo>0.);
        if (V.Matched)
        {
            assert(R.Press.Hi==3. && R.Left.Within(0.,.45) && R.Right.Within(0.,.45));
        }
        else assert(R.Top.Lo>=6.8);
    }
}
