// «На спор». У четырёх пальцев в P35G общие кости 8 и 21.
// Уточняем сгиб левой кисти после Skin в локальных сантиметрах UE.
#pragma once
#include "PosadkaEncorePose.h"

namespace PosadkaEncore
{
struct Fingers
{
    using Vec=PosadkaRig::Vec;
    // Поворот вокруг сустава. На границе полосы интерполируем угол
    // по единичной окружности, сохраняя толщину подушечки и базис.
    struct Turn
    {
        Vec Origin{};
        float C=1.f,S=0.f;
        Turn()=default;
        Turn(Vec P,float Angle):Origin(P),C(std::cos(Angle)),S(std::sin(Angle)) {}
        void Apply(Vec Forward,Vec Into,float W,Vec& P,Vec* N,Vec* Tangent) const
        {
            if (W<=0.f) return;
            float X=C,Y=S;
            if (W<1.f)
            {
                X=1.f+W*(C-1.f);
                Y*=W;
                const float Inv=1.f/std::sqrt(X*X+Y*Y);
                X*=Inv;
                Y*=Inv;
            }
            const auto Shift=[&](Vec V)
            {
                const float A=V.Dot(Forward),B=V.Dot(Into);
                return Forward*((X-1.f)*A-Y*B)+Into*(Y*A+(X-1.f)*B);
            };
            P=P+Shift(P+Origin*(-1.f));
            if (N) *N=*N+Shift(*N);
            if (Tangent) *Tangent=*Tangent+Shift(*Tangent);
        }
    };
    struct Chain
    {
        Turn Base,Middle,Tip,Spread;
    };
    Chain Digits[4]{};
    Turn Thumb{};
    Vec Forward{},Inward{},Across{};
    float WebEnd=0.f;
    bool Active=false;

    Fingers(bool Utug,float T,const float* Bones)
    {
        if (!Bones || !std::isfinite(T)) return;
        const float Lift=Utug ? Window(T,3.45f,4.18f,6.04f,6.74f):
            Window(T,6.42f,7.14f,8.36f,9.12f)+Window(T,9.35f,9.74f,10.8f,11.42f);
        if (Lift<=0.f) return;
        Active=true;
        // Складка между мизинцем и безымянным на каждой из двух кистей.
        WebEnd=Utug ? 74.f:73.6f;
        const auto Hand=Get(Bones,7),Proximal=Get(Bones,8),Distal=Get(Bones,21);
        Forward=Hand.Rotate({0,-1,0}).UE();
        Inward=Hand.Rotate({-1,0,0}).UE();
        Across=Hand.Rotate({0,0,1}).UE();

        // Центры сгибов четырёх лучей на привязанных сетках P35H и P35W.
        // В каждом ряду пястно-фаланговый, средний и концевой суставы.
        struct Pivots {Vec Root,Bend,End;};
        constexpr Pivots Joints[]={
            {{.166f,.714f,.043f},{.158f,.690f,.045f},{.146f,.668f,.047f}},
            {{.171f,.714f,.015f},{.164f,.689f,.009f},{.152f,.661f,.004f}},
            {{.175f,.714f,-.012f},{.169f,.690f,-.021f},{.160f,.667f,-.030f}},
            {{.175f,.731f,-.035f},{.167f,.713f,-.044f},{.161f,.698f,-.050f}}
        };
        for (int I=0;I<4;++I)
        {
            const float Time=T-.044f*I;
            // Утюг указывает на ободок. К вопросу пальцы распускаются
            // по очереди. Царёв подхватывает ритм двумя короткими акцентами.
            const float Signal=Utug ? Window(Time,3.66f,4.31f,4.87f,5.52f):
                Window(Time,6.69f,7.15f,7.40f,7.91f)+Window(Time,9.52f,9.97f,10.12f,10.63f);
            const float Relax=Utug ? Window(Time,5.16f,5.62f,5.91f,6.38f):
                Window(Time,7.48f,7.93f,8.19f,8.74f)+Window(Time,10.28f,10.58f,10.79f,11.25f);
            constexpr float Curl[]={-.54f,.84f,.98f,.96f};
            constexpr float Idle[]={.21f,.31f,.38f,.42f};
            const float Angle=Lift*(Idle[I]+(.129f*I-.152f)*Relax+Curl[I]*Signal*(Utug ? 1.f:.36f));
            const auto& J=Joints[I];
            const auto Root=Proximal.Point(J.Root).UE(100);
            const float Fan=Lift*(1.5f-I)*(-.074f*Relax-.031f*Signal);
            // У мизинца короче средняя фаланга. Часть сгиба переносим
            // к основанию и ногтю, чтобы не тянуть кожу над суставом.
            const float BaseAngle=(I==3 ? .39f:.33f)*Angle;
            const float MidAngle=(I==3 ? .38f:.46f)*Angle;
            Digits[I]={{Root,BaseAngle},{Proximal.Point(J.Bend).UE(100),MidAngle},
                {Distal.Point(J.End).UE(100),(I==3 ? .23f:.21f)*Angle},{Root,Fan}};
        }
        const float Open=Utug ? Window(T,5.14f,5.6f,5.97f,6.52f):Window(T,7.55f,7.93f,8.37f,8.96f);
        Thumb={Hand.Point({.1463f,.7826f,.0413f}).UE(100),Lift*(.125f*Open-.06f)};
    }

    void Apply(const PosadkaRig::Vertex& V,Vec& P,Vec* N=nullptr,Vec* Tangent=nullptr) const
    {
        if (!Active || V.P.Y>.786f || V.P.Y<.60f || V.P.X<.09f || V.P.X>.22f) return;
        int Pad=0,Other=0;
        for (int I=0;I<4;++I)
        {
            const int K=V.Joint[I];
            if (K==23) Pad+=V.Weight[I];
            if (K==7 || K==8 || K==21) Other+=V.Weight[I];
        }
        const float H=100.f*V.P.Y,Z=100.f*V.P.Z;
        if (Pad) Thumb.Apply(Forward,Across,Pad/255.f*Ramp((78.6f-H)/2.5f),P,N,Tangent);
        if (!Other || H>=74.4f) return;
        // Межпальцевые промежутки сужаются к ладони. Используем исходную
        // форму кисти, чтобы вершины не меняли палец при движении.
        const float D=73.f-H;
        const int I=Z>2.45f+.12f*D ? 0:Z>.25f-.16f*D ? 1:Z>-2.425f-.27f*D ? 2:3;
        const auto& C=Digits[I];
        const float Web=I==3 ? Ramp((WebEnd-H)/1.42f):I==0 ? Ramp((72.56f-H)/1.44f):1.f;
        const float Base=Web*Ramp(((I==3 ? 73.96f:72.91f)-H)*.35f);
        const float Mid=Ramp(((I==3 ? 72.3f:71.4f)-H)*(I==3 ? .31f:.21f));
        const float End=Ramp(((I==3 ? 70.35f:67.93f)-H)*.43f);
        C.Tip.Apply(Forward,Inward,End,P,N,Tangent);
        C.Middle.Apply(Forward,Inward,Mid,P,N,Tangent);
        C.Base.Apply(Forward,Inward,Base,P,N,Tangent);
        C.Spread.Apply(Forward,Across,Base,P,N,Tangent);
    }
};
}
