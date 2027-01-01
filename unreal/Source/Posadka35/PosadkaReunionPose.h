// Жесты «Двух ключей». Координаты P35G в метрах: +X влево от героя, +Y вверх, +Z вперёд.
#pragma once
#include "PosadkaDuoPose.h"

namespace PosadkaReunion
{
namespace Gesture
{
using PosadkaRig::Vec;
using PosadkaRig::Transform;
inline float Ramp(float T)
{
    T=std::clamp(T,0.f,1.f);
    return T*T*T*(10.f+T*(6.f*T-15.f));
}
inline float Window(float T,float In,float Up,float Down,float Out)
{
    return Ramp((T-In)/(Up-In))*Ramp((Out-T)/(Out-Down));
}
inline float Weight(int Beat,float T,float Blend)
{
    return Beat>=0 && Beat<4 && T>0 && T<6 && std::isfinite(Blend) ? std::clamp(Blend,0.f,1.f) : 0.f;
}
inline Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}
inline Transform Get(const float* Bones,int I)
{
    Transform B;
    std::memcpy(B.M,Bones+12*I,sizeof(B.M));
    return B;
}

// Y направлена от кисти к локтю. Положение плеча задаёт исходный грудной сустав.
// Собираем только повороты, а начало каждой кости вычисляем от нового родителя.
struct Axes
{
    Vec X,Y,Z;
    static Axes Read(const Transform& B)
    {
        return {B.Rotate({1,0,0}),B.Rotate({0,1,0}),B.Rotate({0,0,1})};
    }
    static Axes Aim(Vec Forward,Vec Outside)
    {
        const Vec Y=Forward.Unit()*(-1),Z=Cross(Outside,Y).Unit();
        return {Cross(Y,Z),Y,Z};
    }
    Axes InChest(const Transform& Chest) const
    {
        return {Chest.Rotate(X),Chest.Rotate(Y),Chest.Rotate(Z)};
    }
    Axes BlendFrom(const Axes& Start,float W) const
    {
        if (W>=1.f) return *this;
        // Относительный поворот между двумя ориентациями, по короткой дуге.
        const Vec Axis=Cross(Start.X,X)+Cross(Start.Y,Y)+Cross(Start.Z,Z);
        const float C=std::clamp((Start.X.Dot(X)+Start.Y.Dot(Y)+Start.Z.Dot(Z)-1.f)*.5f,-1.f,1.f);
        const float A=W*std::atan2(.5f*std::sqrt(Axis.Size2()),C);
        const float S=std::sin(A),K=std::cos(A);
        Vec U=Axis.Unit();
        if (C<-.999f)
        {
            // При полуобороте сумма векторных произведений (2 sin A) обнуляется.
            // Убираем из R кососимметричную часть и C*I. Остаток (1-C) uuᵀ
            // проецирует каждую исходную ось на ось поворота. Берём самую длинную
            // проекцию, знак для кратчайшей дуги подсказывает sin A.
            const auto Project=[&](Vec From,Vec To)
            {
                return To+From*(-C)+Cross(Axis,From)*(-.5f);
            };
            Vec Pole=Project(Start.X,X);
            for (Vec P:{Project(Start.Y,Y),Project(Start.Z,Z)})
                if (P.Size2()>Pole.Size2()) Pole=P;
            U=Pole.Unit();
            // При точном полуобороте обе дуги равны. Выбираем знак по мировой
            // оси, чтобы шум округления на подвижной исходной позе не менял дугу.
            const float Direction=U.Dot(Axis);
            const float Component=std::abs(U.X)>.5f ? U.X:std::abs(U.Y)>.5f ? U.Y:U.Z;
            if ((std::abs(Direction)<1.e-6f ? Component:Direction)<0.f) U=U*(-1.f);
        }
        const auto Rotate=[&](Vec V){return V*K+Cross(U,V)*S+U*((1.f-K)*U.Dot(V));};
        return {Rotate(Start.X),Rotate(Start.Y),Rotate(Start.Z)};
    }
    Transform Put(float* Bones,int I,Vec Bind,Vec Anchor) const
    {
        const Vec D=Anchor+X*(-Bind.X)+Y*(-Bind.Y)+Z*(-Bind.Z);
        Transform B{{X.X,Y.X,Z.X,D.X, X.Y,Y.Y,Z.Y,D.Y, X.Z,Y.Z,Z.Z,D.Z}};
        std::memcpy(Bones+12*I,B.M,sizeof(B.M));
        return B;
    }
};

// Две последние матрицы локальны относительно головы. Не применяем к ним
// мировой поворот корня при выходе из машины или при смене площадки.
inline void BlendEyes(const PosadkaRig::Model& Rig,const float* Previous,float* Bones,float Weight)
{
    if (Weight<=0.f)
    {
        std::memcpy(Bones+25*12,Previous+25*12,24*sizeof(float));
        return;
    }
    if (Weight>=1.f) return;
    for (int K=25;K<27;++K)
    {
        const auto Centre=Rig.Centers[K-25];
        Axes::Read(Get(Bones,K)).BlendFrom(Axes::Read(Get(Previous,K)),Weight).Put(Bones,K,Centre,Centre);
    }
}

inline void Reach(float* Bones,float Side,Vec Target,Vec Fingers,Vec Back,float W,float PoleZ,bool Rub=false)
{
    const bool Left=Side>0;
    const int Arm=Left ? 5 : 9;
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec To=Target+Shoulder*(-1);
    const float D=std::sqrt(To.Size2());
    const Vec Axis=To.Unit(),Pole{Side*.76f,-1.4f,PoleZ};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    // Пересечение сфер радиусов 29 и 25,5 см для штатных рук hero.gait.
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.29f*.29f-Along*Along));
    const Vec Lower=To+Upper*(-1);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const auto Palm=Axes::Aim(Fingers,Back);
    const auto Set=[&](int I,Vec Bind,const Transform& Parent,Axes Desired)
    {
        const auto Rot=Desired.InChest(Chest).BlendFrom(Axes::Read(Get(Bones,I)),W);
        return Rot.Put(Bones,I,Bind,Parent.Point(Bind));
    };
    const auto A=Set(Arm,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto B=Set(Arm+1,Elbow,A,Axes::Aim(Lower,Hinge*.46f+Palm.X*.54f));
    const auto Hand=Set(Arm+2,Wrist,B,Palm);
    // Сохраняем отдельные точки сгиба пальцев P35G, чуть разгибая их при подъёме ладони.
    const auto Curl=[&](float K){return Axes::Aim(Palm.Y*(-1)+Palm.X*(-K*Side),Palm.X);};
    // При растирании распрямляем исходный хват P35G от пясти, отводим большие
    // пальцы наружу. Иначе соприкасаются лишь кончики, а ладони остаются врозь.
    const auto Knuckle=Set(Arm+3,{Side*.1783f,.723f,-.0027f},Hand,Curl(Rub ? -.7f:.09f));
    Set(Left ? 21:22,{Side*.1673f,.6914f,-.0081f},Knuckle,Curl(Rub ? -.7f:.22f));
    const float Spread=Rub ? Side*.90f:0.f;
    const float C=std::cos(Spread),S=std::sin(Spread);
    const Axes Thumb{Palm.X*C+Palm.Z*(-S),Palm.Y,Palm.X*S+Palm.Z*C};
    Set(Left ? 23:24,{Side*.1463f,.7826f,.0413f},Hand,Thumb);
}
}

inline void Perform(int Beat,bool NewLead,bool Utug,float Seconds,float Blend,PosadkaDuoPose::Layer& Layer)
{
    using namespace Gesture;
    const float W=Weight(Beat,Seconds,Blend);
    if (W<=0) return;
    const float T=Seconds-(NewLead ? 0.f:3.f);
    const float Side=(Beat==0 || Beat==2) ? 1.f:-1.f;
    const float Sign=NewLead ? Side:-Side;
    const float Head=W*Window(T,.14f,.84f,1.94f,2.88f);
    const float Chest=W*Window(T,.09f,1.03f,1.79f,2.98f);
    const float Eyes=W*Window(T,.025f,.31f,1.84f,2.47f);
    const float Reply=W*Window(Seconds-(NewLead ? 4.32f:1.43f),0.f,.24f,.26f,.66f);
    const float Style=Utug ? 1.06f:.96f;
    auto& P=Layer.Posture;
    P.Focus+=(1.f-P.Focus)*Head;
    P.Shoulders+=(Sign*(Beat==2 ? .22f:.072f)*Style-P.Shoulders)*Chest;
    P.Lean+=Sign*(Beat==2 ? .052f:.023f)*Chest;
    const float Turn=Beat==1 ? 0.f : Beat==3 ? -.06f*Sign : -.16f*Sign;
    const float Pitch=Beat==0 ? (NewLead ? -.445f:-.08f) : Beat==1 ? -.145f : Beat==2 ? .08f:-.33f;
    P.Turn+=(Turn-P.Turn)*Head;
    P.Pitch+=(Pitch*Style-P.Pitch)*Head-.074f*Style*Reply;
    Layer.EyeYaw+=(Turn*.48f-Layer.EyeYaw)*Eyes;
    Layer.EyePitch+=(Pitch*.39f-Layer.EyePitch)*Eyes+.025f*Reply;
}

inline void Hands(int Beat,bool NewLead,bool Utug,float Seconds,float Blend,float* Bones)
{
    using namespace Gesture;
    const float T=Seconds-(NewLead ? 0.f:3.f);
    const float W=Weight(Beat,Seconds,Blend)*Window(T,.08f,.94f,2.02f,2.97f);
    if (!Bones || !(W>0)) return;
    const float K=Utug ? 1.08f:.95f;
    const float Side=NewLead ? 1.f:-1.f;
    const float U=std::clamp((T-.85f)/1.26f,0.f,1.f);
    const float Arc=std::sin(3.14159265f*U);
    if (Beat==0)
    {
        // Первый смотрит на левое запястье, второй отвечает раскрытой ладонью.
        if (NewLead)
            Reach(Bones,1,{.069f,1.212f+.032f*Arc,.345f},{-.87f,.26f,.42f},{.25f,.97f,.12f},W,.69f);
        else
            Reach(Bones,-1,{-.243f,1.065f+.075f*Arc,.335f},{-.16f,.41f,.93f},{.36f,.94f,0},W,-.27f);
    }
    else if (Beat==1)
    {
        for (float S:{1.f,-1.f})
        {
            // Кисти скользят вдоль общей плоскости. Угол компенсирует наклон
            // пясти в покое, а между широкими манжетами остаётся зазор.
            const float Slide=S*Side*.023f*std::sin(K*15.2f*(T-.86f));
            Reach(Bones,S,{S*.0512f,1.199f+.53f*Slide,.328f+.85f*Slide},
                  {-.26f*S,.53f,.85f},{1,-.068f*S,.0424f*S},W,.63f,true);
        }
    }
    else if (Beat==2)
    {
        Reach(Bones,Side,{-Side*(.076f+.039f*K*Arc),1.332f+.044f*Arc,.259f},
              {-Side,.13f,-.12f},{0,0,Side},W,5.7f);
    }
    else
    {
        const float Stroke=.5f-.5f*std::cos(12.f*U);
        // У куртки Царёва полочка выступает на четыре сантиметра больше.
        const float Depth=(Utug ? .255f:.295f)-.018f*(1.f-Stroke);
        Reach(Bones,-Side,{Side*(.024f-.084f*Stroke),1.345f-K*.175f*Stroke,Depth},
              {Side*.96f,.12f,-.04f},{0,0,-Side},W,1.85f);
    }
}
}
