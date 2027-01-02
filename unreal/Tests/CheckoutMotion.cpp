// Из unreal/ — g++ -std=c++20 -Os -s -pipe Tests/CheckoutMotion.cpp -o /tmp/CheckoutMotion
// /tmp/CheckoutMotion Content/PosadkaData [checkout-motion.csv [каталог Утюга]]
#include "../Source/Posadka35/PosadkaCheckoutPose.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace X=PosadkaCheckout;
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
    Sight(const X::Take& V,bool Friend,const PosadkaRig::Model& Rig,const Bones& B)
    {
        const auto Mark=X::Where(V,Friend);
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

// Исходная поза только в Decide. Старое направление берём из матриц
// тех же P35G и P35H, включая дыхание, смещение подошв и саккады.
static void Before(const X::Take& V,bool Friend,const PosadkaGait::Library& Gait,
                   const PosadkaRig::Model& Rig,Bones& B)
{
    const float Clock=float(V.Clock),R=float(V.T)-(Friend ? .052f:0.f),Sign=Friend ? 1.f:-1.f;
    const float Duck=.2f-.16f*PosadkaFace::Ramp(R,0,.85f);
    const float Look=PosadkaFace::Beat(R,.17f,.65f,1.87f,2.35f);
    const float Bend=.07f+.42f*Duck;
    auto L=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    L.EyeYaw=Sign*(.08f+.30f*Look)+.035f*std::sin(Clock*2.6f);
    L.EyePitch=-.045f-.13f*Duck+.04f*Look;
    auto& P=L.Posture;
    P.Focus=1;
    P.Pitch=L.EyePitch+.34f*Bend;
    P.Turn=Sign*.43f*Look;
    P.Lean+=Sign*.020f*Look;
    P.Shoulders=Sign*.18f*Look;
    Gait.Sample(Clock,0,0,0,0,0,2.f,B.data(),&P);
    PosadkaCrouch::Lower(B.data(),Friend,Duck,.227f,.134f);
    PosadkaFooting::Align(Rig,B.data(),0,0,0);
    PosadkaFirst::Bow(B.data(),Bend);
    L.Gaze(Rig,B.data(),2.f);
}

static Sight Now(const X::Take& V,bool Friend,const PosadkaGait::Library& Gait,
                 const PosadkaRig::Model& Rig,const Bones& Old)
{
    Bones B{};
    const float Blink=X::Pose(V,Friend,Gait,Rig,B.data());
    const auto Face=X::Face(V,Friend);
    for (float F:B) assert(std::isfinite(F));
    if (V.T<=.08 || V.T>=2.54) assert(B==Old);
    for (int I=13*12;I<21*12;++I) assert(B[I]==Old[I]);
    assert(Blink==PosadkaDuoPose::State{}.Frame(float(V.Clock),Friend,false).Closed);
    assert(std::abs(Face.Brow)<=1.f && Face.Lids(Blink)>=0.f && Face.Lids(Blink)<=1.f);
    PosadkaFace::Cue Voice;
    if (Friend) PosadkaFace::Say(Voice,V.Line(),float(V.T)-.035f,1.92f);
    assert(Face.Jaw==Voice.Jaw && Face.Round==Voice.Round);
    return {V,Friend,Rig,B};
}

// Погрешность — угол от средней оси глаз до середины глаз партнёра.
// 0,8–1,8 с — встречный взгляд в плане 75, без подхода и отвода.
static void Run(int Hz,bool Retry,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Writer,
                const PosadkaRig::Model& Partner,FILE* Csv)
{
    X::Reading Book;
    Book.Page=33;
    X::Take V;
    V.Cut(X::Phase::Alarm);
    const auto Wait=[&](int Frames)
    {
        for (int I=0;I<Frames;++I) V.Advance(1./Hz,Book,0,false);
    };
    Wait(26*Hz/10);
    if (Retry)
    {
        Wait(9*Hz/10);
        V.Advance(1./Hz,Book,0,true);
        assert(V.Now==X::Phase::Impact);
        Wait(15*Hz/10);
        V.Advance(1./Hz,Book,0,true);
        assert(V.Now==X::Phase::Shutter && V.Jam);
    }
    Wait(4*Hz/3);
    assert(V.Now==X::Phase::Shutter && V.Lit());
    V.Advance(1./Hz,Book,0,true);
    assert(V.Now==X::Phase::Decide && V.T==0.);
    float OldW=0,OldF=0,NewW=0,NewF=0,Speed=0,LastW=0,LastF=0;
    float Ask=0,Answer=0;
    int Frames=0;
    for (int I=0;I<=3*Hz;++I)
    {
        if (I) V.Advance(1./Hz,Book,0,false);
        assert(V.Now==X::Phase::Decide && V.CanChoose()==(I>=3*Hz/10));
        Bones A{},B{};
        Before(V,false,Gait,Writer,A);
        Before(V,true,Gait,Partner,B);
        const Sight PrevW(V,false,Writer,A),PrevF(V,true,Partner,B);
        const auto W=Now(V,false,Gait,Writer,A),F=Now(V,true,Gait,Partner,B);
        const float EW=W.Error(F),EF=F.Error(W),PW=PrevW.Error(PrevF),PF=PrevF.Error(PrevW);
        assert(std::abs(W.Eye)<22.f && std::abs(F.Eye)<22.f);
        if (I) Speed=std::max({Speed,Hz*std::abs(W.Head-LastW),Hz*std::abs(F.Head-LastF)});
        LastW=W.Head;LastF=F.Head;
        if (I==Hz/5) assert(F.Eye>15.f && std::abs(F.Head)<2.f && std::abs(W.Head)<1.f);
        if (I==8*Hz/10) {Ask=F.Pitch;assert(X::Face(V,true).Brow>-.1f);}
        if (I==12*Hz/10) {Answer=W.Pitch;assert(Ask-F.Pitch>2.f);}
        if (I==14*Hz/10) assert(Answer-W.Pitch>2.5f && X::Face(V,false).Brow<-.63f);
        if (I>=8*Hz/10 && I<=18*Hz/10)
        {
            assert(X::Camera(V).Cut==75);
            OldW=std::max(OldW,PW);OldF=std::max(OldF,PF);
            NewW=std::max(NewW,EW);NewF=std::max(NewF,EF);
            ++Frames;
        }
        if (Csv) std::fprintf(Csv,"%d,%d,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            Hz,int(Retry),V.T,PW,EW,PF,EF,W.Head,F.Head,W.Pitch,F.Pitch);
    }
    assert(Frames==Hz+1 && Speed<260.f && OldW>12.f && OldF>40.f);
    assert(std::max(NewW,NewF)<(Retry ? 5.f:2.f));
    assert(std::abs(LastW)<1.f && std::abs(LastF)<1.f);
    std::printf("%d Hz %s max error (deg) Tsarev %.3f -> %.3f, Utug %.3f -> %.3f, peak head yaw %.2f deg/s\n",
        Hz,Retry ? "retry":"first",OldW,NewW,OldF,NewF,Speed);
}
int main(int argc,char** argv)
{
    if (argc<2) return 1;
    const fs::path Data=argv[1];
    PosadkaGait::Library Gait;
    PosadkaRig::Model Writer,Partner;
    Load(Gait,Data/"runtime/hero.gait");
    Load(Writer,Data/"runtime/hero.rig");
    Load(Partner,(argc>3 ? fs::path(argv[3]):Data)/"runtime/utug.rig");
    FILE* Csv=argc>2 ? std::fopen(argv[2],"w"):nullptr;
    if (argc>2 && !Csv) return 1;
    if (Csv) std::fputs("hz,retry,time_s,old_tsarev_err_deg,tsarev_err_deg,old_utug_err_deg,utug_err_deg,"
                        "tsarev_head_deg,utug_head_deg,tsarev_pitch_deg,utug_pitch_deg\n",Csv);
    for (int Hz:{30,60,120}) for (bool Retry:{false,true}) Run(Hz,Retry,Gait,Writer,Partner,Csv);
    return Csv && std::fclose(Csv) ? 1:0;
}
