// №36. Из unreal/ запустить SpotMotion Content/PosadkaData [spot-motion.csv [каталог Утюга]]
#include "../Source/Posadka35/PosadkaSpotStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace X=PosadkaSpot;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaFirst::Get;
using Bones=std::array<float,27*12>;
constexpr float Degrees=180.f/std::numbers::pi_v<float>;

template<class T> static void Load(T& M,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}

static Vec Rotate(PosadkaFirst::Mark Stage,Vec P)
{
    const float R=Stage.Yaw/Degrees,C=std::cos(R),S=std::sin(R);
    const auto Q=P.UE();
    return {C*Q.X-S*Q.Y,S*Q.X+C*Q.Y,Q.Z};
}

struct Sight
{
    Vec At,Aim;
    float Head,Eye,Pitch;
    Sight(bool Friend,const PosadkaRig::Model& Rig,const Bones& B)
    {
        const auto Mark=X::Where(Friend);
        const auto Neck=Get(B.data(),4);
        const Vec Forward{0,0,1};
        const Vec Eyes=(Get(B.data(),25).Rotate(Forward)+Get(B.data(),26).Rotate(Forward))*.5f;
        const Vec Direction=Neck.Rotate(Forward);
        Head=Degrees*std::atan2(-Direction.X,Direction.Z);
        Eye=Degrees*std::atan2(-Eyes.X,Eyes.Z);
        Pitch=Degrees*std::asin(Direction.Y);
        At=Vec{Mark.X,Mark.Y,Mark.Z}*.01f+Rotate(Mark,Neck.Point((Rig.Centers[0]+Rig.Centers[1])*.5f));
        Aim=Rotate(Mark,Neck.Rotate(Eyes));
    }
    float Error(const Sight& Other) const
    {
        return Degrees*std::acos(std::clamp(Aim.Unit().Dot((Other.At+At*(-1)).Unit()),-1.f,1.f));
    }
};

// Исходный жест в плане 103 из b168f0b. Направление глаз измеряем по
// обеим матрицам в системе головы. Учитываем высоту глаз второго актёра.
static Bones Before(const X::Take& V,bool Friend,const PosadkaGait::Library& G,const PosadkaRig::Model& Model)
{
    Bones B{};
    const float T=float(V.T),Clock=float(V.Clock),S=Friend ? 1.f:-1.f;
    const float Shift=PosadkaFace::Beat(T,.06f,.19f,.84f,1.28f);
    const float Glance=S*(.22f+.14f*Shift)+.024f*std::sin(Clock*3.f),Pitch=-.03f+.061f*Shift;
    const float Signal=PosadkaFace::Beat(T,.1f,.54f,1.14f,1.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=Pitch-.084f*PosadkaFace::Beat(T,.16f,.47f,.54f,.88f);P.Turn=Glance*.88f;
    P.Lean+=S*.044f*Signal;P.Shoulders+=S*.1f*Signal;
    Layer.ShotEyes(Glance,Pitch);
    G.Sample(Clock,0,0,0,0,0,2.f,B.data(),&P);
    PosadkaFooting::Align(Model,B.data(),0,0,0);
    PosadkaFirst::Bow(B.data(),.05f+.08f*std::max(0.f,-Pitch));
    if (Friend) PosadkaReunion::Gesture::Reach(B.data(),1,{.33f,1.21f,.35f},{.77f,.28f,.32f},{0,.82f,-.23f},Signal,.24f);
    Layer.Gaze(Model,B.data(),2.f);
    return B;
}

static Bones Sample(const X::Take& V,bool Friend,const PosadkaGait::Library& G,const PosadkaRig::Model& M,const Bones& Old)
{
    Bones B{};
    const auto Face=X::Face(V,Friend);
    const float Blink=X::Pose(V,Friend,G,M,B.data());
    assert(Blink==PosadkaDuoPose::State{}.Frame(float(V.Clock),Friend,false).Closed);
    for (float C:B) assert(std::isfinite(C));
    for (int I=12*13;I<12*21;++I) assert(B[I]==Old[I]);
    if (V.T<.06 || V.T>2.8)
        for (size_t J=0;J<B.size();++J) assert(std::abs(B[J]-Old[J])<.00001f);
    PosadkaFace::Cue Speech;
    if (Friend) PosadkaFace::Say(Speech,V.Line(),float(V.T)-.06f,2.03f);
    assert(Face.Jaw==Speech.Jaw && Face.Round==Speech.Round && Face.Smile==0.f);
    return B;
}

static Vec Joint(const Bones& B,int Index,Vec Bind)
{
    const auto M=X::Where(true);
    return Vec{M.X,M.Y,M.Z}*.01f+Rotate(M,Get(B.data(),Index).Point(Bind));
}

static void Check(int Hz,bool Retry,const PosadkaGait::Library& G,const PosadkaRig::Model& W,
                  const PosadkaRig::Model& F,FILE* Csv)
{
    using X::Phase;
    X::Reading Book;Book.Page=36;Book.Choice[35]=1;
    X::Take V;V.Begin(Book,{});
    const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) V.Advance(1./Hz,0,false);};
    Wait(56*Hz/10);
    assert(V.Now==Phase::Choose && V.T==0.);
    if (Retry)
    {
        Wait(24*Hz/10);
        V.Advance(1./Hz,2,false);
        V.Advance(1./Hz,0,true);
        assert(V.Now==Phase::Miss);
        Wait(2*Hz);
        V.Advance(1./Hz,1,false);
    }
    int Seen=0;
    float OldW=0,OldF=0,NewW=0,NewF=0,Peak=0,Flex=0,Ask=0,Pause=0;
    Vec Last{};
    for (int I=0;I<=3*Hz;++I)
    {
        assert(V.Now==Phase::Choose && !V.Hits && !V.Pick && X::Camera(V).Cut==103);
        const auto A=Before(V,false,G,W),B=Before(V,true,G,F);
        const auto C=Sample(V,false,G,W,A),D=Sample(V,true,G,F,B);
        const Sight U(false,W,A),R(true,F,B),P(false,W,C),Q(true,F,D);
        const float BW=U.Error(R),BF=R.Error(U),EW=P.Error(Q),EF=Q.Error(P);
        assert(std::max(std::abs(P.Eye),std::abs(Q.Eye))<21.f);
        if (I>=8*Hz/10 && I<=18*Hz/10)
        {
            OldW=std::max(OldW,BW);OldF=std::max(OldF,BF);
            NewW=std::max(NewW,EW);NewF=std::max(NewF,EF);
            ++Seen;
        }
        const Vec Shoulder=Joint(D,9,{-.1803f,1.383f,-.005f});
        const Vec Elbow=Joint(D,10,{-.1803f,1.093f,-.005f});
        const Vec Wrist=Joint(D,11,{-.1803f,.838f,-.005f});
        const Vec Palm=Joint(D,12,{-.1783f,.723f,-.0027f});
        const Vec Fore=Wrist+Elbow*(-1),Hand=Palm+Wrist*(-1);
        assert(std::abs(std::sqrt((Shoulder+Elbow*(-1)).Size2())-.29f)<.002f);
        assert(std::abs(std::sqrt(Fore.Size2())-.255f)<.002f);
        Flex=std::max(Flex,Degrees*std::acos(std::clamp(Fore.Unit().Dot(Hand.Unit()),-1.f,1.f)));
        if (I) Peak=std::max(Peak,Hz*std::sqrt((Wrist+Last*(-1)).Size2()));
        Last=Wrist;
        const auto Prior=Joint(B,11,{-.1803f,.838f,-.005f});
        if (I==8*Hz/10) {Ask=Q.Pitch;assert(Palm.Z>1.46f);}
        if (I==12*Hz/10) {Pause=P.Pitch;assert(Ask-Q.Pitch>3.f);}
        if (I==13*Hz/10) assert(Wrist.Y<.18f && Wrist.Z>1.27f && Prior.Z<.90f);
        if (I==15*Hz/10) assert(Pause-P.Pitch>4.f);
        if (Csv) std::fprintf(Csv,"%d,%d,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            Hz,int(Retry),V.T,BW,EW,BF,EF,P.Pitch,Q.Pitch,Prior.Z,Wrist.Z,Wrist.Y);
        Wait(1);
    }
    std::printf("%d Hz retry=%d gaze Tsarev %.3f -> %.3f Utug %.3f -> %.3f deg, wrist %.3f m/s %.3f deg\n",
        Hz,int(Retry),OldW,NewW,OldF,NewF,Peak,Flex);
    assert(Seen==Hz+1 && OldW>20 && OldF>20 && NewW<6 && NewF<6);
    assert(Peak<2.4f && Flex<27.f);
    V.Advance(1./Hz,Retry ? 2:1,false);
    assert(V.Now==Phase::Run && V.Guest()!=Retry);
}

int main(int argc,char** argv)
{
    if (argc<2) return 2;
    const fs::path Data=argv[1];
    PosadkaGait::Library G;
    PosadkaRig::Model W,F;
    Load(G,Data/"runtime/hero.gait");
    Load(W,Data/"runtime/hero.rig");
    Load(F,(argc>3 ? fs::path(argv[3]):Data)/"runtime/utug.rig");
    FILE* Csv=argc>2 ? std::fopen(argv[2],"w"):nullptr;
    if (argc>2 && !Csv) return 1;
    if (Csv) std::fputs("hz,retry,time_s,tsarev_old_deg,tsarev_deg,utug_old_deg,utug_deg,"
        "tsarev_pitch_deg,utug_pitch_deg,old_wrist_z_m,wrist_z_m,wrist_y_m\n",Csv);
    for (int Hz:{30,60,120}) for (bool Retry:{false,true}) Check(Hz,Retry,G,W,F,Csv);
    return Csv && std::fclose(Csv) ? 1:0;
}
