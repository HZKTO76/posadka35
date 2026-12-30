// c++ -std=c++20 -O2 -UNDEBUG Tests/StepsPose.cpp -o StepsPose
// ./StepsPose Content/PosadkaData UTUG [OUT] > steps-pose.csv
#include "../Source/Posadka35/PosadkaStepsStage.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "WardExport.h"
#include <cstdio>
#include <cstdlib>
#include <iterator>
namespace
{
using namespace PosadkaRig;
using namespace PosadkaReunion::Gesture;
namespace fs=std::filesystem;
namespace S=PosadkaSteps;
using Bones=std::array<float,27*12>;
struct Joint {int32_t Parent; Vec Rest;};
using Skeleton=std::array<Joint,25>;
std::vector<uint8_t> Read(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}
int JointOf(const Vertex& V)
{
    return V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
}
Vec Local(const Transform& C,Vec P)
{
    const Vec D=P+C.Point({})*(-1);
    const auto A=Axes::Read(C);
    return {A.X.Dot(D),A.Y.Dot(D),A.Z.Dot(D)};
}
struct Bound
{
    float Low=1.e6f,High=-1.e6f;
    void Add(float X){Low=std::min(Low,X);High=std::max(High,X);}
};
struct Contact
{
    float Palm=9,Fingers=9,Sleeve=9;
};
Contact Probe(const Model& Own,const Model& Other,const Bones& A,const Bones& B,bool Left,bool Rear=false)
{
    // На спине направление наружу -Z, на плече +Y.
    const auto C=Get(B.data(),2);
    const auto Project=[&](Vec V)
    {
        const auto P=Local(C,V);
        return Left || Rear ? Vec{P.X,P.Y,-P.Z}:Vec{P.X,P.Z,P.Y};
    };
    const Vec Delta{Left ? -.52f:.52f,0,0};
    constexpr int N=150;
    std::array<float,N*N> Field{};
    const auto Coord=[&](Vec P){return Vec{(P.X+.30f)*240,(P.Y+(Left ? -.86f:Rear ? -1.25f:.30f))*240,P.Z};};
    const auto& Part=Other.Parts[Body];
    std::vector<Vec> Cloud;
    Cloud.reserve(Part.Rest.size());
    for (const auto& V:Part.Rest) Cloud.push_back(Coord(Project(Bone(B.data(),V).Point(V.P))));
    for (size_t K=0;K<Part.Index.size();K+=3)
    {
        const auto O=Cloud[Part.Index[K]],P=Cloud[Part.Index[K+1]],Q=Cloud[Part.Index[K+2]];
        const auto J=JointOf(Part.Rest[Part.Index[K]]);
        if (J>2 && (Left || J!=9)) continue;
        if (O.Z<(Left || Rear ? .025f:1.35f)) continue;
        const auto U=P+O*(-1),V=Q+O*(-1);
        const float Det=U.X*V.Y-U.Y*V.X;
        if (std::abs(Det)<1.e-6f) continue;
        for (int X=std::max(0,int(std::min({O.X,P.X,Q.X})));X<N && X<=std::max({O.X,P.X,Q.X});++X)
            for (int Y=std::max(0,int(std::min({O.Y,P.Y,Q.Y})));Y<N && Y<=std::max({O.Y,P.Y,Q.Y});++Y)
            {
                const float F=((X-O.X)*V.Y-(Y-O.Y)*V.X)/Det,G=((Y-O.Y)*U.X-(X-O.X)*U.Y)/Det;
                if (F>=0 && G>=0 && F+G<=1) Field[Y*N+X]=std::max(Field[Y*N+X],O.Z+U.Z*F+V.Z*G);
            }
    }
    Contact Result;
    for (const auto& V:Own.Parts[Body].Rest)
    {
        const int J=JointOf(V);
        const int Palm=Left ? 7:11;
        if (!(J>=Palm-2 && J<=Palm+1) && J!=(Left ? 21:22) && J!=(Left ? 23:24)) continue;
        const Vec P=Project(Bone(A.data(),V).Point(V.P)+Delta);
        const auto Q=Coord(P);
        const int X=int(std::round(Q.X)),Y=int(std::round(Q.Y));
        if (X<0 || X>=N || Y<0 || Y>=N) continue;
        const float Depth=Field[Y*N+X];
        if (Depth==0) continue;
        // Измеряем рукав только в проекции на спину самого корпуса.
        if (J<Palm && (std::abs(P.X)>.18f || (Left && P.Y>1.3f))) continue;
        const float D=(Q.Z-Depth)*100;
        auto& Gap=J<Palm ? Result.Sleeve:J==Palm ? Result.Palm:Result.Fingers;
        Gap=std::min(Gap,D);
    }
    return Result;
}
}
int main(int argc,char** argv)
{
    if (argc<3 || argc>4) return 2;
    const fs::path Data=fs::path(argv[1])/"runtime";
    const auto Keys=Read(Data/"hero.gait");
    PosadkaGait::Library Gait;
    assert(Gait.Load(Keys.data(),Keys.size()));
    Model Cast[2];
    for (int U:{0,1})
    {
        const auto SkinData=Read(U ? fs::path(argv[2])/"runtime/utug.rig":Data/"hero.rig");
        auto& Hero=Cast[U];
        assert(Hero.Load(SkinData.data(),SkinData.size()) && PosadkaUtug::IsWitness(Hero)==bool(U));
        assert(U || (PosadkaPortrait::Fit(Hero) && PosadkaScalp::Fit(Hero)));
        assert(PosadkaOral::Fit(Hero,bool(U)));
    }
    Skeleton Bind{};
    std::memcpy(Bind.data(),Keys.data()+32,sizeof(Bind));
    // Ни при смене ведущей ноги, ни после шестого шага не допускаем
    // скачка любой матрицы. Часы и лицо на обоих замерах одинаковы.
    for (int U:{0,1}) for (int I=1;I<=6;++I)
    {
        Bones Before{},After{};
        S::Pose(U,Gait,Cast[U],Before.data(),{},8.3f,std::nextafter(float(I),0.f),1,0,0);
        S::Pose(U,Gait,Cast[U],After.data(),{},8.3f,float(I),1,0,0);
        for (size_t J=0;J<After.size();++J) assert(std::abs(After[J]-Before[J])<.00002f);
    }
    std::puts("hz,utug,frames,matched,joint_error_m,sole_min_cm,plant_error_cm,lift_cm,hand_min_cm,hand_max_cm,sleeve_cm,wrist_slip_cm,rail_clearance_cm,wrist_speed_m_s,head_inward");
    using Phase=S::Phase;
    struct Snapshot {Bones B[2]; float Blink[2];};
    std::vector<Snapshot> Baseline;
    for (int Hz:{30,60,120})
    {
        struct Measures
        {
            Bound Hands,Sleeves,Soles,Rail,Head;
            Vec Wrist{};
            float Error=0,Lift=0,Lock=0,Grip=0,Speed=0;
            unsigned Lead=0;
        } M[2];
        S::Take V;
        V.Cut(Phase::Start);
        int Frames=0,Matched=0;
        while (V.Now!=Phase::Review)
        {
            assert(Frames<Hz*40);
            Snapshot Sample{};
            for (int U:{0,1})
            {
                auto& B=Sample.B[U];
                auto& A=M[U];
                Sample.Blink[U]=S::Perform(V,U,Gait,Cast[U],B.data());
                const auto Mark=S::Where(V,U);
                assert(Sample.Blink[U]>=0 && Sample.Blink[U]<=1 && Mark.Y==(U ? 26:-26) && Mark.Yaw==0);
                for (int K=0;K<25;++K)
                {
                    const auto R=Get(B.data(),K);
                    const auto Ax=Axes::Read(R);
                    assert(std::abs(Ax.X.Size2()-1)<.00002f && std::abs(Ax.Y.Size2()-1)<.00002f &&
                           std::abs(Ax.Z.Size2()-1)<.00002f && Cross(Ax.X,Ax.Y).Dot(Ax.Z)>.99998f);
                    if (!K) continue;
                    const auto [Parent,Rest]=Bind[K];
                    const auto D=R.Point(Rest)+Get(B.data(),Parent).Point(Rest)*(-1);
                    A.Error=std::max(A.Error,std::sqrt(D.Size2()));
                }
                // Проверяем поворот к собеседнику при подъёме.
                if (V.Now==Phase::Rise && V.T>.60 && V.T<1.2)
                    A.Head.Add(Get(B.data(),4).Rotate({0,0,1}).X*(U ? 1.f:-1.f));
                const auto Wrist=Get(B.data(),U ? 7:11).Point(Bind[U ? 7:11].Rest)+Vec{0,0,Mark.X*.01f};
                if (Frames) A.Speed=std::max(A.Speed,Hz*std::sqrt((Wrist+A.Wrist*(-1)).Size2()));
                A.Wrist=Wrist;
                const bool Advance=V.Now==Phase::Stride;
                const bool First=V.Fraction()<.5;
                float Heel[2]{100,100};
                for (const auto& P:Cast[U].Parts[Body].Rest)
                {
                    if (P.P.Y>.125f && V.Done<5) continue;
                    const Vec Q=Bone(B.data(),P).Point(P.P).UE(100);
                    if (P.P.Y<=.125f)
                    {
                        auto& Foot=Heel[P.P.X<0];
                        Foot=std::min(Foot,Q.Z);
                    }
                    // Огибающая ограды и диктофона до Z=110.
                    if (V.Done>=5 && Q.Z<110) A.Rail.Add(125.f-Mark.X-Q.X);
                }
                for (int Side:{0,1})
                {
                    const int Foot=Side ? 19:15;
                    const auto Ankle=Get(B.data(),Foot).Point(Bind[Foot].Rest);
                    const bool Lead=Side==V.Done%2;
                    A.Lift=std::max(A.Lift,Heel[Side]);
                    if (Advance && Lead==First)
                    {
                        if (First && Heel[Side]>2.5f) A.Lead|=1u<<V.Done;
                        continue;
                    }
                    A.Soles.Add(Heel[Side]);
                    const float Anchor=-106+32*(V.Done+int(Advance && !First));
                    A.Lock=std::max(A.Lock,std::abs(Ankle.Z*100+Mark.X-Anchor));
                }
                if (argc==4 && Hz==30 && V.Now==Phase::Slip && std::abs(V.T-.4)<.001)
                {
                    fs::create_directories(argv[3]);
                    auto Copy=B;
                    const auto Cue=S::Face(V,U);
                    WardSkin(fs::path(argv[3])/(U ? "utug.bin":"hero.bin"),Cast[U],Copy,Cue,Cue.Lids(Sample.Blink[U]),U,false);
                }
            }
            for (int U:{0,1})
            {
                auto& A=M[U];
                const int W=U ? 7:11;
                const Vec Wrist=Get(Sample.B[U].data(),W).Point(Bind[W].Rest);
                const Vec Q=Local(Get(Sample.B[!U].data(),2),Wrist+Vec{U ? -.52f:.52f,0,0});
                const float Slip=float(V.Sway()),Lean=float(V.Lean());
                const Vec Target=U ? Vec{-.060f-.004f*Lean-.004f*Slip,1.17f+.042f*Slip,-.194f}:
                                     Vec{-.120f+.008f*Slip,1.578f+.009f*Slip,-.106f-.006f*Slip};
                A.Grip=std::max(A.Grip,100*std::sqrt((Q+Target*(-1)).Size2()));
                // По ткани на 10 Гц. Все остальные замеры на каждом кадре.
                if (Frames%(Hz/10)==0)
                {
                    const auto Contact=Probe(Cast[U],Cast[!U],Sample.B[U],Sample.B[!U],U);
                    A.Hands.Add(std::min(Contact.Palm,Contact.Fingers));
                    const auto Back=U ? Contact:Probe(Cast[U],Cast[!U],Sample.B[U],Sample.B[!U],false,true);
                    A.Sleeves.Add(Back.Sleeve);
                }
            }
            if (Frames%(Hz/30)==0)
            {
                if (Hz==30) Baseline.push_back(Sample);
                const auto& Expected=Baseline.at(Matched++);
                for (int U:{0,1}) assert(Expected.B[U]==Sample.B[U] && Expected.Blink[U]==Sample.Blink[U]);
            }
            S::Input K{};
            // Ввод в одинаковые моменты на всех трёх частотах.
            if (Frames%(Hz/30)==0)
            {
                if (V.Now==Phase::Wait && V.T>.6999)
                {
                    const bool Fail=V.Done==2 && !V.Misses;
                    K.Left=V.Left()!=Fail;
                    K.Right=!K.Left;
                }
                if (V.Now==Phase::Ready) K.Act=true;
                if (V.Now==Phase::Choose) K.Pick=1;
            }
            V.Advance(1./Hz,K);
            ++Frames;
        }
        assert(V.Done==6 && V.Help==1 && V.Misses==1 && V.Hits==5 && Matched==int(Baseline.size()));
        for (int U:{0,1})
        {
            const auto& A=M[U];
            std::printf("%d,%d,%d,%d,%.7f,%.5f,%.5f,%.3f,%.3f,%.3f,%.3f,%.5f,%.3f,%.3f,%.3f\n",Hz,U,
                Frames,Matched,A.Error,A.Soles.Low,A.Lock,A.Lift,A.Hands.Low,A.Hands.High,A.Sleeves.Low,
                A.Grip,A.Rail.Low,A.Speed,A.Head.Low);
            std::fflush(stdout);
            assert(A.Lead==63 && A.Lift<5 && A.Soles.Low>-.1f && A.Soles.High<.10f && A.Lock<.001f);
            assert(A.Grip<.001f && A.Hands.Low>-.65f && A.Hands.High<.65f && A.Sleeves.Low> -1.2f);
            assert(A.Error<.000005f && A.Head.Low>.25f && A.Head.High<1 && A.Speed<1 && A.Rail.Low>14);
        }
    }
}
