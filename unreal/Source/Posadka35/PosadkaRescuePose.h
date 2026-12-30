// Локальные кости melange. Решение плеча и предплечья в сантиметрах UE.
// Сохраняем длину обеих костей и приводим подушечку пальца к поверхности.
#pragma once
#include "PosadkaRescue.h"
#include "PosadkaKasperBlink.h"
#include "PosadkaSplitHair.h"

namespace PosadkaStory::Rescue
{
inline Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}

struct Motion
{
    Vec From,To,X,Y,Z;
    Vec Rotate(Vec P) const { return X*P.X+Y*P.Y+Z*P.Z; }
    Vec Apply(Vec P) const { return To+Rotate(P+From*(-1)); }
    void Write(float* Bones,int Joint) const
    {
        // P35H в метрах. Столбцы линейной части в базисе рига.
        const auto A=Y*(-1),B=Z,C=X,D=Apply({})*.01f;
        const float M[]={-A.Y,-B.Y,-C.Y,-D.Y,A.Z,B.Z,C.Z,D.Z,A.X,B.X,C.X,D.X};
        std::memcpy(Bones+12*Joint,M,sizeof(M));
    }
};

inline Motion Turn(Vec Rest,Vec Dest,float Pitch,float Yaw=0.f)
{
    const float S=std::sin(Pitch),C=std::cos(Pitch),V=std::sin(Yaw),U=std::cos(Yaw);
    return {Rest,Dest,{C*U,C*V,S},{-V,U,0},{-S*U,-S*V,C}};
}
inline Motion Limb(Vec A,Vec B,Vec Start,Vec End)
{
    const auto Rest=(B+A*(-1)).Unit(),Bent=(End+Start*(-1)).Unit();
    const auto K=Cross(Rest,Bent);
    const float Q=1.f/(1.f+Rest.Dot(Bent));
    const auto Tilt=[&](Vec P){auto D=Cross(K,P);return P+D+Cross(K,D)*Q;};
    return {A,Start,Tilt({1,0,0}),Tilt({0,1,0}),Tilt({0,0,1})};
}

inline constexpr Vec Shoulder{1,29,141},Elbow{1,36,110},Wrist{8,35,85};
// Самая низкая точка подушечки при наклоне кисти в 63 градуса.
inline constexpr Vec Pad{7.246129f,35.55956f,66.49286f};

struct Arm
{
    Motion Upper,Lower,Palm;
};

inline Arm Reach(double T,bool Called)
{
    const float Find=1-Ease(T,Called ? 12.1:12.56,13.1);
    const float Leave=Ease(T,13.76,14.58);
    const auto Contact=Knob(T)+Vec{-4*Find-5*Leave,(Called ? 0:8)*Find+3*Leave,10*Find+12*Leave};
    const auto Palm=Turn(Pad,Contact,1.09955743f+.24f*Find+.21f*Leave);
    const auto End=Palm.Apply(Wrist);
    const Vec D=End+Shoulder*(-1),Axis=D.Unit(),Out{0,.59f,-1};
    const float A2=(Elbow+Shoulder*(-1)).Size2(),B2=(Wrist+Elbow*(-1)).Size2();
    const float Along=(D.Size2()+A2-B2)*.5f/std::sqrt(D.Size2());
    const Vec Fold=(Out+Axis*(-Out.Dot(Axis))).Unit();
    const auto Bend=Shoulder+Axis*Along+Fold*std::sqrt(std::max(0.f,A2-Along*Along));
    return {Limb(Shoulder,Elbow,Shoulder,Bend),Limb(Elbow,Wrist,Bend,End),Palm};
}

inline float Pose(const PosadkaRig::Model& Rig,float* Bones,double T,bool Called)
{
    for (int J=0;J<25;++J) std::memcpy(Bones+12*J,PosadkaRig::Identity.M,12*sizeof(float));
    const auto ArmPose=Reach(T,Called);
    ArmPose.Upper.Write(Bones,9);
    ArmPose.Lower.Write(Bones,10);
    for (int J:{11,12,22,24}) ArmPose.Palm.Write(Bones,J);
    // Сначала взгляд на красную клавишу, потом кивок. После выключения
    // возвращаемся к Царёву в толпе на несколько кадров раньше головы.
    const double Cue=Called ? 12.06:12.28;
    const float Eyes=Ease(T,Cue,Cue+.1)-Ease(T,13.89,14.05);
    const float Look=Ease(T,Cue+.12,Cue+.58)-Ease(T,14.06,14.64);
    const float Nod=Ease(T,14.77,15.01)-Ease(T,15.02,15.37);
    const Vec Pivot{5,0,155};
    // При наклоне к пульту Каспер вытягивает шею. Иначе подбородок
    // проваливается в складку над воротом при повороте к микшеру.
    const Vec Lift{0,0,2.9f*Look+.4f*Nod};
    const auto Head=Turn(Pivot,Pivot+Lift,-.325f*Look-.079f*Nod,.21f+.19f*Look);
    Head.Write(Bones,4);
    const Vec Neck{.5f*Look,0,.8f*Look+.05f*Nod};
    Turn(Pivot,Pivot+Neck,-.208f*Look-.0556f*Nod,.12f+.142f*Look).Write(Bones,3);
    for (int I=0;I<2;++I)
    {
        const auto P=Rig.Centers[I].UE(100);
        const auto Local=Turn(P,P,-.135f*Eyes,.115f*Eyes+.08f);
        Motion Eye{P,Head.Apply(P),Head.Rotate(Local.X),Head.Rotate(Local.Y),Head.Rotate(Local.Z)};
        Eye.Write(Bones,25+I);
    }
    const float Shut=PosadkaKasper::Blink(float(T-11.));
    return Shut+(1-Shut)*(.12f*Look+.08f*Nod);
}

// Реплика без голоса. Открытие челюсти и губ по слогам, в локальном
// пространстве головы. Цепочка тоже в секции Teeth, её не трогаем.
inline float Speech(double T,bool Called)
{
    float Open=0;
    const auto Beat=[&](double At)
    {
        Open=std::max(Open,Ease(T,At-.082,At)-Ease(T,At,At+.126));
    };
    if (Called)
        for (double S:{12.16,12.38,12.64,12.88,13.12,13.35,13.88,14.12,14.37,14.82,15.1,15.37}) Beat(S);
    else
        for (double S:{12.46,12.68,12.98,13.23,13.44,13.81,14.02,14.29,14.56,14.97,15.24,15.52}) Beat(S);
    return Open;
}
// Смещения в сантиметрах местной оси головы. Борода и щетина следуют
// подбородку, но ориентированный по нормали разрез нужен только коже губ.
struct Expression
{
    float Open,Relief;
    static Expression At(double T,bool Called)
    {
        const float Find=Ease(T,12.,12.29)-Ease(T,13.28,13.74);
        const float Reply=Ease(T,13.98,14.49)-Ease(T,15.31,15.96);
        return {Speech(T,Called),(Called ? .11f:.065f)*Reply-.07f*Find};
    }
    float Lift(const PosadkaRig::Vertex& V,bool Skin) const
    {
        const Vec P=V.P*100.f;
        const float X=std::abs(P.X);
        if (P.Y<152 || P.Y>163 || P.Z<10 || X>5.7f) return 0;
        const float Cheek=Ease(X,1.1,2.52)*(1-Ease(X,2.52,4.85))*
            Ease(P.Y,158.1,160.2)*(1-Ease(P.Y,160.2,163))*Ease(P.Z,13.,15.);
        const float Edge=Skin ? V.N.Y*.08f*Ease(P.Z,14.9,15.93):0.f;
        const float Jaw=Ease(P.Z,10,13)*Ease(P.Y,152,155)*(1-Ease(P.Y-Edge,160.04,160.36))*
                        (1-Ease(X,1.14,4.86));
        return Relief*Cheek-.47f*Jaw*Open;
    }
    void Apply(const PosadkaRig::Vertex& V,Vec& P,bool Skin,const PosadkaRig::Transform& Head) const
    {
        const float Y=Lift(V,Skin);
        if (Y!=0) P=P+Head.Rotate({0,Y,0}).UE();
    }
};
inline PosadkaRig::Section SplitBeard(PosadkaRig::Section& Hair)
{
    return PosadkaFace::SplitHair(Hair,[](const auto& V){return Expression{1,-1}.Lift(V,false)!=0;});
}
}
