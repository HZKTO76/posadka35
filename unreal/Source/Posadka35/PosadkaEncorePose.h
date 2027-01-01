// «На спор». Сцена в боксе, местные см UE от кассетника.
// Скелет P35H в метрах. Ободок наследует голову, бант с пелериной — грудь.
#pragma once
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaEncore.h"

namespace PosadkaEncore
{
using PosadkaFirst::Window;
using PosadkaFirst::Ramp;
using PosadkaFirst::Get;
inline PosadkaFirst::Shot Camera(double T)
{
    using Point=PosadkaFirst::Point;
    const auto Track=[T](int Cut,double A,double B,Point From,Point To,Point Aim,Point Last,double Fov)
    {
        const double U=std::clamp((T-A)/(B-A),0.,1.);
        const double S=U*U*(3.-2.*U);
        const auto Lerp=[S](Point P,Point Q)
        {
            return Point{P.X+S*(Q.X-P.X),P.Y+S*(Q.Y-P.Y),P.Z+S*(Q.Z-P.Z)};
        };
        return PosadkaFirst::Shot{Lerp(From,To),Lerp(Aim,Last),Fov,Cut};
    };
    if (T<3.2) return Track(0,0,3.2,{-93,49,145},{-62,41,151},{-5,-57,154},{-6,-62,159},43.);
    // Открываем ободок до банта, не пересекая ось между друзьями.
    if (T<6.4) return Track(1,3.2,6.4,{-25,-94,161},{-18,-86,163},{12,40,156.5},{12,39,159.5},49.);
    if (T<8.3) return Track(2,6.4,8.3,{-166,4,134},{-146,10,140},{8,-7,143},{8,-6,146},62.);
    if (T<9.4) return Track(3,8.3,9.4,{-9,-17,149},{-8,-12,148},{12,31,143},{12,31,143},46.);
    if (T<11.3) return Track(4,9.4,11.3,{-53,15,153},{-45,11,158},{-5,-64,162},{-3,-63,163},49.);
    if (T<14.) return Track(5,11.3,14.,{-41,-74,157},{-36,-69,161},{12,39,159},{12,38,161},54.);
    return Track(6,14.,16.,{-166,-4,159},{-197,-7,156},{7,-13,147},{7,-14,144},59.);
}

inline void FreeCuffs(float* Bones)
{
    // Стойка с широкими брюками. Развести предплечья от бёдер
    // до решения жеста, сохранив хват и длину сегментов.
    for (int Side:{0,1})
    {
        const float Sign=Side ? -1.f:1.f;
        const auto Pivot=Get(Bones,5+4*Side).Point({Sign*.1803f,1.093f,-.005f});
        const float Angle=Side ? -.104f:.04f,C=std::cos(Angle),S=std::sin(Angle);
        for (int I:{6+4*Side,7+4*Side,8+4*Side,21+Side,23+Side})
        {
            auto* M=Bones+12*I;
            for (int J=0;J<4;++J)
            {
                const float X=M[J],Y=M[J+4];
                M[J]=C*X-S*Y;
                M[J+4]=S*X+C*Y;
            }
            M[3]+=Pivot.X*(1-C)+Pivot.Y*S;
            M[7]+=Pivot.Y*(1-C)-Pivot.X*S;
        }
    }
}

// Вопрос Утюга. Ладонь поднимается сбоку, показывает на ободок,
// затем раскрывается в сторону Царёва. Цели в локальных метрах груди.
inline void Question(float T,float* Bones)
{
    using PosadkaReunion::Gesture::Reach;
    const float W=Window(T,3.36f,4.29f,6.03f,6.98f);
    if (W<=0) return;
    const float Point=Window(T,3.71f,4.58f,4.88f,5.71f);
    const float Ask=Window(T,4.94f,5.74f,6.09f,6.80f);
    const float Wrist=Window(T,3.87f,4.63f,4.95f,5.76f);
    const float Turn=Window(T,5.08f,5.78f,6.09f,6.78f);
    Reach(Bones,1.f,{.252f-.036f*Point+.033f*Ask,1.243f+.289f*Point+.267f*Ask,.295f-.123f*Point+.005f*Ask},
        {-.21f-.17f*Wrist+.05f*Turn,.36f+.55f*Wrist+.28f*Turn,.89f-.96f*Wrist-.16f*Turn},
        {.93f-.76f*Turn,-.24f+.61f*Wrist-.74f*Turn,.24f},W,-.28f);
}

inline float Pose(bool Utug,float T,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones,bool Solo=false)
{
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    const float Listen=Window(T,6.52f,7.34f,8.36f,9.32f);
    const float Answer=Window(T,11.11f,11.39f,13.5f,14.12f);
    const float Bounce=Window(T,9.34f,9.67f,13.6f,14.44f)*std::sin((T-9.54f)*8.63938f);
    const float Ring=Window(T,8.52f,8.86f,8.88f,9.24f);
    const float Smile=Window(T,3.14f,3.66f,5.68f,6.58f);
    P.Turn=Utug ? -.018f-.12f*Smile+.08f*Answer:-.167f+.057f*Listen;
    P.Pitch=Utug ? -.072f*Smile-.081f*Listen-.11f*Ring-.038f*Bounce:
        -.18f*Listen+.036f*Bounce-.08f*Window(T,14.12f,14.47f,14.68f,15.23f);
    P.Lean+=Utug ? .028f*Smile+.034f*Answer:.022f*Bounce;
    P.Shoulders=Utug ? -.024f*Answer+.014f*Bounce:-.10f+.054f*Bounce;
    Layer.EyePitch=-.125f*Listen;
    Layer.EyeYaw=Utug ? -.036f:.042f;
    if (Utug)
    {
        // Короткий взгляд к поднятой кисти предшествует наклону головы.
        // На вопросе ищем глаза Царёва, оставляя ему место для ответа.
        const float Ear=Window(T,4.27f,4.47f,4.69f,4.94f);
        Layer.EyeYaw-=.147f*Ear;
        Layer.EyePitch+=.073f*Ear;
        P.Turn-=.044f*Window(T,4.35f,4.64f,4.71f,5.18f);
        P.Pitch+=.092f*Window(T,5.22f,5.67f,6.07f,6.45f);
        P.Shoulders-=.044f*Window(T,3.72f,4.50f,4.85f,5.59f);
        P.Pitch-=.073f*Window(T,12.63f,12.97f,13.06f,13.42f);
    }
    // Смысл признания открывается на последней реплике. Не выдаём
    // выбор Царёва во время самого воспоминания.
    if (T>=14.f)
    {
        const float React=Window(T,14.61f,15.14f,15.57f,16.f);
        if (Solo)
        {
            Layer.EyePitch-=(Utug ? .07f:.16f)*Window(T,14.31f,14.49f,15.45f,15.91f);
            P.Pitch-=(Utug ? .068f:.21f)*React;
            P.Turn+=(Utug ? .045f:-.088f)*React;
            P.Shoulders+=(Utug ? -.079f:.052f)*React;
        }
        else if (Utug)
            P.Pitch-=.107f*Window(T,14.94f,15.21f,15.28f,15.68f);
    }
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,Utug ? .082f*Ring+.023f*Answer:.05f*Listen);
    if (Utug)
    {
        FreeCuffs(Bones);
        Question(T,Bones);
    }
    else
    {
        const auto Wave=Window(T,6.28f,7.3f,8.42f,9.18f)+Window(T,9.22f,9.7f,10.84f,11.54f);
        PosadkaReunion::Gesture::Reach(Bones,1,{.195f,1.226f+.045f*Bounce,.318f},
            {-.53f,.2f,.8f},{.04f,-1.f,.03f},Wave,-.21f);
    }
    return Layer.Closed;
}

namespace Dialogue
{
#include "PosadkaEncoreJaw.inl"

// Сглаженный уровень голоса. Значения между точками не выходят за
// диапазон ближайших отсчётов и зависят только от позиции в записи.
template<size_t N>
inline float Open(const unsigned char (&Keys)[N],float Seconds)
{
    const float X=Seconds*25.f;
    if (!(X>0 && X<N-1)) return 0.f;
    const int I=int(X);
    const auto At=[&](int J) {return float(Keys[std::clamp(J,0,int(N)-1)]);};
    const float U=X-I,V=1.f-U;
    const float Sum=At(I-1)*V*V*V+At(I)*(4.f-6.f*U*U+3.f*U*U*U)
                   +At(I+1)*(4.f-6.f*V*V+3.f*V*V*V)+At(I+2)*U*U*U;
    return Sum*(1.f/(6.f*255.f))*Ramp(X)*Ramp((N-1)-X);
}
}

inline PosadkaFirst::Diction Speech(bool Utug,float T,bool Solo=false)
{
    if (!(T>0.f && T<16.f)) return {};
    if (T>=9.4f && T<14.f)
    {
        // Вставка с мастер-записи. Не подмешиваем диалог поверх куплета.
        constexpr float A[]={9.62f,10.11f,10.36f,10.70f,10.96f};
        constexpr float B[]={11.43f,11.64f,11.90f,12.15f,12.4f,12.76f,13.13f,13.54f};
        auto Sing=[T](const auto& Keys,int Index)
        {
            PosadkaFirst::Diction D;
            for (const float At:Keys)
            {
                const float W=Ramp(1.f-std::abs(T-At)/.154f);
                D.Jaw+=W*(Index%3 ? .54f:.82f);
                D.Round+=W*(Index%4 ? -.27f:.75f);
                ++Index;
            }
            return D;
        };
        return Utug ? Sing(B,11):Sing(A,20);
    }

    // Раскрытие по чистой записи, форма губ по ударным гласным.
    const auto Vowel=[T](float At) {return Ramp(1.f-std::abs(T-At)/.128f);};
    if (Utug!=(T>=3.2f && T<6.4f)) return {};
    float Jaw,Round;
    if (T<3.2f)
    {
        Jaw=Dialogue::Open(Dialogue::Bet,T);
        Round=.73f*(Vowel(.19f)+Vowel(1.57f)+Vowel(1.98f)+Vowel(2.38f)+Vowel(2.86f))-.37f*Vowel(.82f);
    }
    else if (T<6.4f)
    {
        Jaw=Dialogue::Open(Dialogue::Reply,T-3.2f);
        Round=.82f*(Vowel(3.5f)+Vowel(4.04f)+Vowel(4.54f)+Vowel(4.78f)+Vowel(6.07f))-.26f*Vowel(5.62f);
    }
    else if (T<9.4f)
    {
        Jaw=Dialogue::Open(Dialogue::Ring,T-6.4f);
        Round=.68f*Vowel(8.17f)-.33f*(Vowel(7.48f)+Vowel(8.67f)+Vowel(9.24f));
    }
    else if (Solo)
    {
        Jaw=Dialogue::Open(Dialogue::Alone,T-14.f);
        Round=.71f*(Vowel(14.59f)+Vowel(15.02f)+Vowel(15.32f))-.32f*Vowel(15.55f);
    }
    else
    {
        Jaw=Dialogue::Open(Dialogue::Both,T-14.f);
        Round=.72f*(Vowel(14.11f)+Vowel(14.44f)+Vowel(15.07f));
    }
    return {Jaw,Round*std::min(1.f,Jaw*3.f)};
}
}
