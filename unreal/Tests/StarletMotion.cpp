// Из unreal/ — g++ -std=c++20 -Os -s -pipe Tests/StarletMotion.cpp -o /tmp/StarletMotion
// Необязательный первый аргумент — CSV при 60 Гц. Измеряем цели IK
// и сигналы мимики и поворота до скиннинга, без UE и P35H.
#include "../Source/Posadka35/PosadkaStarletStage.h"
#include <cassert>
#include <cstdio>
#include <numbers>

namespace S=PosadkaStarlet;
constexpr float Degrees=180.f/std::numbers::pi_v<float>;

static void Switch(int Hz,FILE* Csv)
{
    S::Night N;
    N.Number=23;
    N.Cut(S::Step::Wire);
    // В Pose сдвиг по X составляет 0,6 вертикального зазора в см.
    const float Mm=10.f*std::hypot(1.f,.6f);
    float Last=0.f,Peak=0.f;
    for (int I=0;I<Hz*3/2;++I)
    {
        if (I) N.Advance(1./Hz,{0,I==Hz,I>=Hz && I<6*Hz/5});
        assert(N.Now==S::Step::Wire);
        const float Before=N.Held>0. ? 0.f:1.65f*Mm,After=S::TorchGap(N)*Mm;
        if (N.Held>0.) assert(After==0.f);
        if (N.InWindow()) Peak=std::max(Peak,std::abs(After-Last));
        if (Csv) std::fprintf(Csv,"23,%.5f,0,%.4f,%.4f,,,,,,,,,,,\n",N.T,Before,After);
        Last=After;
    }
    assert(Peak>.8f && Peak<1.f && !N.Held);
    std::printf("%d Hz: switch IK step %.3f -> %.3f mm\n",Hz,1.65f*Mm,Peak);
}

static void Reply(int Hz,int First,int Pick,FILE* Csv,bool Matched=false)
{
    S::Night N;
    N.Number=24;
    N.Voice=true;
    N.First=First;
    N.Compared=Matched ? 3:0;
    N.Cut(S::Step::Decide);
    if (Csv && Pick==1)
    {
        // Последний кадр перед выбором. В старой постановке весь поворот
        // Утюга происходил на склейке от этого значения к следующему.
        const auto C=S::MotelFace(N,false);
        const float Angle=S::PartnerTurn(N)*Degrees;
        std::fprintf(Csv,"24,%.5f,%d,,,%.4f,%.4f,0,0,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,0\n",
            -1./Hz,First,Angle,Angle,C.Brow,C.Brow,C.Glance,C.Glance,C.Tension,C.Tension);
    }
    N.Input({Pick});
    float Last=-.165f,Peak=0.f,Look=0.f,Accent=0.f;
    bool Spoke=false,Asked=false;
    for (int I=0;I<44*Hz/10;++I)
    {
        if (I) N.Advance(1./Hz,{});
        assert(N.Now==S::Step::Word);
        const auto A=S::MotelFace(N,true),B=S::MotelFace(N,false);
        const float Yaw=S::PartnerTurn(N),Turn=S::AnswerTurn(N),T=float(N.T);
        Peak=std::max(Peak,std::abs(Yaw-Last)*Degrees);
        Look=std::max(Look,Turn*Degrees);
        Last=Yaw;
        assert(!A.Jaw || !B.Jaw);
        if (A.Jaw>0.f) {assert(N.T<2.15);Asked=true;}
        assert(B.Tension>=0.f && B.Tension<=1.f && B.Squint>=0.f && B.Squint<=1.f);
        if (B.Jaw>0.f) {assert(N.T>=2.15 && B.Squint<.8f);Spoke=true;}
        if (Pick!=1) assert(!B.Jaw && !Turn && B.Squint==1.f);
        if (Pick==3) assert(Yaw==-.165f && A.Glance==-.10f);
        if (Pick!=3 && I==Hz/15) assert(A.Glance<-.18f && Yaw==-.165f);
        if (I==34*Hz/10) Accent=B.Brow;
        if (!Csv || Pick!=1) continue;
        const float Listen=PosadkaFace::Beat(T,.06f,.36f,1.65f,2.1f);
        const float Eye=-.08f-.125f*Listen+.05f*PosadkaFace::Beat(T,.39f,.47f,.8f,.89f);
        std::fprintf(Csv,"24,%.5f,%d,,,%.4f,%.4f,0,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
            N.T,First,-.49f*Degrees,Yaw*Degrees,Turn*Degrees,-.23f+.19f*Listen,B.Brow,
            Eye,B.Glance,.22f+.24f*Listen,B.Tension,B.Jaw);
    }
    assert(Asked && Spoke==(Pick==1) && Peak<2.3f && Last==-.165f);
    if (Pick==1)
    {
        assert(Look>5.4f && Look<5.5f && (First==2 ? Accent<-.29f:Accent>.12f));
        if (!Matched) std::printf("%d Hz item %d: Utug max step %.3f -> %.3f deg, Tsarev 0 -> %.3f deg, brow at 3.4 s -0.23 -> %.2f\n",
            Hz,First,.325f*Degrees,Peak,Look,Accent);
    }
}

int main(int argc,char** argv)
{
    FILE* Out=argc>1 ? std::fopen(argv[1],"w"):nullptr;
    if (argc>1 && !Out) return 1;
    if (Out) std::fputs("page,time_s,first,old_button_mm,button_mm,old_utug_deg,utug_deg,old_tsarev_deg,tsarev_deg,old_brow,brow,old_glance,glance,old_tension,tension,jaw\n",Out);
    for (int Hz:{30,60,120})
    {
        FILE* Csv=Hz==60 ? Out:nullptr;
        Switch(Hz,Csv);
        for (int First:{1,2}) for (int Pick:{1,2,3})
        {
            Reply(Hz,First,Pick,Csv);
            Reply(Hz,First,Pick,nullptr,true);
        }
    }
    return Out && std::fclose(Out) ? 1:0;
}
