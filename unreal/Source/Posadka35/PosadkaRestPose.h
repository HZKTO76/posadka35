// №93. После падения Царёв опускается на правый бок, Утюг на левый.
// Локальные ориентиры в метрах P35H, время от попадания в секундах.
#pragma once
#include "PosadkaStairsPose.h"

namespace PosadkaRest
{
// После первого удара плечом вес переходит с локтя на бок.
inline void Settle(double Age,bool Friend,const PosadkaRig::Model& Rig,float* B,
                   PosadkaRig::Vec UpperShin)
{
    if (Age<=1.04) return;
    using namespace PosadkaReunion::Gesture;
    using PosadkaClash::Acting::Ease;
    const float Side=Friend ? -1.f:1.f;
    const float Neck=Get(B,2).Point({0,1.49f,-.005f}).Y-Get(B,0).Point({0,.94f,0}).Y;
    const float W=Ease(Age,1.04,1.91);
    const auto Set=[&](int I,int Parent,Vec Bind,Axes Goal)
    {
        const auto A=Goal.BlendFrom(Axes::Read(Get(B,I)),W);
        return A.Put(B,I,Bind,Get(B,Parent).Point(Bind));
    };
    for (int I:{1,2})
    {
        const auto A=Axes::Read(Get(B,I));
        const float Turn=I==1 ? -.31f:-.57f;
        const float C=std::cos(Turn),S=std::sin(Turn);
        // На более узком плече Утюга корпус опускается ещё на три градуса.
        // Компенсируем остаточный наклон шеи от дыхания в момент падения.
        const float Tilt=Friend ? -.056f-3.f*Neck:0.f;
        const float Ct=std::cos(Tilt),St=std::sin(Tilt);
        const auto Rot=[&](Vec P)
        {
            const float Y=C*P.Y-S*P.Z;
            return Vec{Ct*P.X-St*Y,St*P.X+Ct*Y,S*P.Y+C*P.Z};
        };
        Set(I,I-1,{0,I==1 ? 1.06f:1.22f,0},{Rot(A.X),Rot(A.Y),Rot(A.Z)});
    }
    for (int I:{3,4})
    {
        const auto A=Axes::Read(Get(B,I));
        const float Turn=Side*(I==3 ? .82f:.88f);
        const float C=std::cos(Turn),S=std::sin(Turn);
        const auto Rot=[&](Vec P){return Vec{C*P.X-S*P.Y,S*P.X+C*P.Y,P.Z};};
        Set(I,I-1,I==3 ? Vec{0,1.49f,-.005f}:Vec{0,1.57f,.007f},{Rot(A.X),Rot(A.Y),Rot(A.Z)});
    }
    // При отражении меняем знак поперечной координаты и оси
    // сгиба, чтобы сохранить правую тройку осей у обеих сторон.
    const auto Guide=[&](Vec D)
    {
        D.X*=Side;
        return Axes::Aim(D,{0,Side,0});
    };
    for (float S:{1.f,-1.f})
    {
        const bool Left=S>0.f,Top=S*Side>0.f;
        const int K=Left ? 13:17;
        const float X=.095f*S;
        Set(K,0,{X,.94f,0},Guide(Top ? Vec{.68f,-.29f,.75f}:Vec{1.f,-.109f,.25f}));
        Set(K+1,K,{X,.50f,0},Guide(Top ? UpperShin:Vec{1.f,-.023f,-.19f}));
        Set(K+2,K+1,{X,.08f,0},Guide({1.f,0,-.26f}));
        std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
        const int A=Left ? 5:9;
        const float H=.1803f*S;
        Set(A,2,{H,1.383f,-.005f},Guide(Top ? Vec{.85f,-.38f,.69f}:Vec{.08f,.111f,1.f}));
        Set(A+1,A,{H,1.093f,-.005f},Guide(Top ? Vec{.16f,-.811f,.83f}:Vec{-.93f,Friend ? -.225f:-.15f,.40f}));
        const auto Palm=Guide(Top ? Vec{-.76f,Friend ? -.214f:-.14f,.71f}:Vec{-.98f,-.159f,.14f});
        Set(A+2,A+1,{H,.838f,-.005f},Palm);
        Set(A+3,A+2,{S*.1783f,.723f,-.0027f},Palm);
        Set(Left ? 21:22,A+3,{S*.1673f,.6914f,-.0081f},Palm);
        Set(Left ? 23:24,A+2,{S*.1463f,.7826f,.0413f},Palm);
    }
    float Low=2.f;
    for (int Part:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
        for (const auto& J:Rig.Parts[Part].Rest)
            Low=std::min(Low,PosadkaRig::Bone(B,J).Point(J.P).Y);
    for (int K=0;K<25;++K) B[K*12+7]-=Low;
}
}
