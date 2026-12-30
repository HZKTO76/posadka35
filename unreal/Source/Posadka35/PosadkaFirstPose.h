// Пролог «Первый ряд». P35G и P35H в метрах, площадка и реквизит в см UE.
#pragma once
#include "PosadkaFooting.h"
#include "PosadkaReunionPose.h"

namespace PosadkaFirst
{
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Ramp;
using PosadkaReunion::Gesture::Window;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Cross;

struct Mark { float X,Y,Z,Yaw; };
inline constexpr Mark Stage(bool Utug)
{
    return Utug ? Mark{15,47,0,-100}:Mark{0,-73,0,102};
}

inline float Press(float Seconds)
{
    // Механическая клавиша остаётся внизу после отпускания.
    return Ramp((Seconds-5.4f)/.2f);
}

inline Vec Local(Mark M,Vec Point)
{
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    const float X=Point.X-M.X,Y=Point.Y-M.Y;
    return Vec{X*S-Y*C,Point.Z-M.Z,X*C+Y*S}*.01f;
}

// Наклон от поясницы. Оставляем таз и подошвы на местах, не растягивая
// позвоночник. Шея и плечи унаследуют тот же поворот.
inline void Bow(float* Bones,float Angle)
{
    const Vec Base=Get(Bones,1).Point({0,1.06f,0});
    const float C=std::cos(Angle),S=std::sin(Angle);
    for (int I=1;I<25;++I)
    {
        if (I>=13 && I<21) continue;
        float* M=Bones+I*12;
        for (int J=0;J<4;++J)
        {
            const float Y=M[J+4],Z=M[J+8];
            M[J+4]=Y*C-Z*S;
            M[J+8]=Y*S+Z*C;
        }
        M[7]+=Base.Y*(1-C)+Base.Z*S;
        M[11]+=Base.Z*(1-C)-Base.Y*S;
    }
}

inline void Record(float* Bones,float Time)
{
    const float W=Window(Time,4.31f,5.2f,6.18f,6.94f);
    if (W<=0) return;
    const float Hover=1.f-Window(Time,5.08f,5.4f,5.9f,6.23f);
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Start=Chest.Point(Shoulder);
    // Наклон вдоль мизинца оставляет ниже всего подушечку указательного
    // пальца. Ориентир в нейтральной сетке Утюга, без зависимости от номера вершины.
    const Vec Tip{.13525f,.645f,.051375f};
    const Vec Up=Vec{.525f,.77f,-.37f}.Unit();
    const Vec Side=Cross(Up,{.855f,-.50f,.17f}).Unit(),Front=Cross(Side,Up);
    const Vec Pad=Tip+Wrist*(-1);
    const float Arc=4.f*W*(1.f-W);
    const Vec Button=Local(Stage(true),{-4.f-8.f*Arc,12,75.f-.6f*Press(Time)+4.3f*Hover+3.1f*Arc});
    const Vec D=Button+Vec{Side.Dot(Pad),Up.Dot(Pad),Front.Dot(Pad)}*(-1)+Start*(-1);
    const float Length=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const Vec Axis=D.Unit(),Pole{1.f,-.2f,-.62f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Along=(Length*Length+.29f*.29f-.255f*.255f)/(2*Length);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*Length+Upper*(-1);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const auto Set=[&](int I,Vec Bind,const PosadkaRig::Transform& Parent,const Axes& Goal)
    {
        return Goal.BlendFrom(Axes::Read(Get(Bones,I)),W).Put(Bones,I,Bind,Parent.Point(Bind));
    };
    const Axes Palm{{Side.X,Up.X,Front.X},{Side.Y,Up.Y,Front.Y},{Side.Z,Up.Z,Front.Z}};
    const auto A=Set(5,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto B=Set(6,Elbow,A,Axes::Aim(Lower,Hinge*.48f+Palm.X*.52f));
    const auto Hand=Set(7,Wrist,B,Palm);
    const auto Knuckle=Set(8,{.1783f,.723f,-.0027f},Hand,Palm);
    Set(21,{.1673f,.6914f,-.0081f},Knuckle,Palm);
    Set(23,{.1463f,.7826f,.0413f},Hand,Palm);
}

// Противоход кистей. Короткий замах перед кивком отличается от двух
// строк куплета. Последний акцент уходит от магнитофона к Утюгу.
inline void Verse(float* Bones,float T)
{
    using PosadkaReunion::Gesture::Reach;
    const float Cue=Window(T,3.77f,4.42f,4.84f,5.47f);
    const float Drop=Window(T,4.42f,4.82f,4.93f,5.65f);
    const float Rhyme=Window(T,5.54f,6.21f,11.43f,12.34f);
    const float Strike=Window(T,6.05f,6.34f,6.4f,6.82f)+Window(T,7.38f,7.56f,7.74f,8.02f)+
                       Window(T,8.34f,8.57f,8.66f,8.97f)+Window(T,10.85f,11.21f,11.33f,11.84f);
    const float Give=Window(T,8.92f,9.64f,10.19f,10.85f);
    const float Sway=std::sin(5.4f*(T-6.2f));
    if (Cue>0)
        Reach(Bones,-1,{-.202f,1.465f-.251f*Drop,.285f+.074f*Drop},
              {.46f,.84f-1.34f*Drop,.46f+.32f*Drop},{.75f,-.2f,-.52f},Cue,-.41f);
    if (Rhyme>0)
        Reach(Bones,-1,{-.179f+.041f*Sway+.067f*Give,1.242f+.061f*Sway-.083f*Strike,.29f+.1f*Strike},
              {.58f,.32f-.81f*Strike,.73f},{.78f,-.48f,-.46f},Rhyme,-.46f);
    const float Answer=Window(T,.27f,.93f,1.65f,2.4f);
    const float Other=Window(T,6.56f,7.24f,10.19f,11.36f);
    if (Other>0 || Answer>0)
        Reach(Bones,1,{.167f-.065f*Give,1.126f+.089f*Give+.046f*Strike,.296f+.142f*Give},
              {-.41f,.17f+.21f*Give,.86f},{.03f,-1.f,.04f},Other+Answer,-.23f);
}

// Поза для UpdatePose. Возвращает закрытие век; сферы глаз остаются
// в пространстве головы, как у пешеходов и пассажира.
inline float Pose(bool Utug,float Seconds,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones)
{
    if (!Bones) return 0;
    const float T=std::isfinite(Seconds) ? std::clamp(Seconds,0.f,12.f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0; // В этой сцене герой ловит взгляд друга, не оглядывается на улицу.
    auto& P=Layer.Posture;
    P.Focus=1;
    const float Start=Window(T,4.06f,4.82f,5.13f,5.7f);
    const float Rap=Window(T,5.81f,6.6f,10.39f,11.5f);
    const float Beat=std::sin((T-6.08f)*9.37f);
    const float Bowing=Window(T,4.17f,5.21f,5.97f,6.92f);
    const float Check=Window(T,4.12f,4.83f,5.68f,6.45f);
    if (Utug)
    {
        P.Shoulders=-.115f*Bowing+.035f*Beat*Rap;
        P.Turn=.05f-.215f*Check;
        P.Pitch=-.635f*Check-.1f*Window(T,2.41f,2.7f,2.76f,3.12f)-.071f*Beat*Rap;
        Layer.EyeYaw=-.05f*Check;
        Layer.EyePitch=-.28f*Check;
    }
    else
    {
        P.Shoulders=-.112f+.058f*Rap*std::sin(T*3.8f);
        P.Turn=-.209f+.19f*Rap+.086f*Start;
        P.Pitch=-.364f*Start-.052f*Rap*(1.f+Beat)+.067f*Window(T,.37f,1.1f,1.4f,1.9f);
        P.Lean+=.044f*Rap*std::sin(4.8f*T);
        Layer.EyeYaw=-.04f+.044f*Rap;
        Layer.EyePitch=-.222f*Start;
    }
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    if (Utug)
    {
        Bow(Bones,.445f*Bowing);
        Record(Bones,T);
    }
    else Verse(Bones,T);
    return Layer.Closed;
}


// Огибающие слогов привязаны к фразам на экране. Округление губ и
// амплитуда челюсти независимы. Это немой актёрский дубль без фонограммы.
struct Diction { float Jaw=0,Round=0; };
inline Diction Speech(bool Utug,float T)
{
    struct Syllable { float At,Half,Open,Round; };
    // «А на БПАН меня кто услышит?» / «Я. Весь первый ряд выкупил».
    static constexpr Syllable Question[]={
        {.19f,.16f,.78f,0},{.42f,.12f,.56f,0},{.68f,.15f,.83f,0},{.94f,.12f,.45f,-.3f},
        {1.1f,.13f,.63f,0},{1.31f,.125f,.6f,.57f},{1.48f,.10f,.38f,.95f},
        {1.65f,.13f,.5f,-.44f},{1.83f,.10f,.38f,-.3f}};
    static constexpr Syllable Reply[]={
        {2.2f,.16f,.93f,0},{2.63f,.14f,.56f,-.42f},{2.84f,.13f,.64f,-.2f},
        {3.f,.09f,.32f,0},{3.21f,.17f,.86f,-.32f},{3.48f,.14f,.46f,0},
        {3.67f,.11f,.41f,1},{3.82f,.115f,.52f,-.64f}};
    // «Утюгу. Первому ряду». Дальше две строки с разными паузами.
    static constexpr Syllable Bars[]={
        {4.15f,.13f,.46f,.95f},{4.36f,.15f,.63f,1},{4.56f,.11f,.33f,.94f},
        {4.88f,.18f,.68f,-.22f},{5.09f,.13f,.55f,.54f},{5.26f,.1f,.32f,1},
        {5.51f,.17f,.75f,-.23f},{5.73f,.16f,.46f,1},
        {6.16f,.135f,.41f,1},{6.47f,.18f,.89f,.58f},{6.81f,.15f,.49f,.34f},
        {7.02f,.16f,.49f,.6f},{7.27f,.17f,.72f,.48f},{7.53f,.16f,.84f,0},
        {7.81f,.16f,.5f,.47f},{8.f,.115f,.46f,.91f},{8.23f,.13f,.72f,-.25f},
        {8.48f,.13f,.53f,1},{8.72f,.16f,.58f,-.52f},
        {9.12f,.15f,.63f,-.32f},{9.38f,.17f,.44f,-.58f},{9.66f,.14f,.51f,.38f},
        {9.91f,.18f,.68f,.52f},{10.21f,.16f,.64f,.83f},{10.61f,.12f,.46f,-.58f},
        {10.87f,.18f,.7f,.49f},{11.23f,.14f,.47f,-.4f},{11.46f,.12f,.4f,1},
        {11.68f,.18f,.68f,-.74f}};
    const auto Sample=[T](const auto& Keys)
    {
        Diction D;
        for (const auto& K:Keys)
        {
            if (T<K.At-K.Half) break;
            if (T>K.At+K.Half) continue;
            const float W=Ramp(1.f-std::abs(T-K.At)/K.Half);
            D.Jaw+=W*K.Open;
            D.Round+=W*K.Round;
        }
        return D;
    };
    if (Utug) return T>=2 && T<4 ? Sample(Reply):Diction{};
    return T<2 ? Sample(Question):T>=4 ? Sample(Bars):Diction{};
}

inline void Mouth(bool Utug,Diction D,const float* Bones,const PosadkaRig::Vertex& V,Vec& P)
{
    if (!Bones || V.P.Y<1.52f || V.P.Y>1.613f || V.P.Z<.079f || std::abs(V.P.X)>.064f) return;
    if (D.Jaw==0 && D.Round==0) return;
    const float X=V.P.X*100.f,Y=V.P.Y*100.f,Z=V.P.Z*100.f;
    const float Front=Ramp((Z-7.9f)/6.f)*Ramp((Y-152.f)/2.2f);
    // В P35H верх и низ почти смыкаются. Уточняем линию по нормали
    // внутренней кромки, чтобы нижняя губа уходила вместе с подбородком.
    const float Split=(Utug ? 159.765f:159.31f)+.048f*X*X;
    const float Lower=Ramp(.5f+(Split-Y+.105f*V.N.Y)*4.2f);
    const float Lips=Ramp((3.4f-std::abs(X))/2.48f)*Ramp((1.3f-std::abs(Y-Split))/.76f);
    const float Jaw=Lower*Ramp((6.4f-std::abs(X))/5.5f);
    const float Open=D.Jaw*(Utug ? .74f:.81f);
    const Vec Shift{-.084f*X*Lips*D.Round,
                    Open*(.085f*Lips*(1.f-Lower)-Jaw),
                    .166f*Lips*D.Round-.194f*Jaw*Open};
    P=P+Get(Bones,4).Rotate(Shift*Front).UE();
}

}
