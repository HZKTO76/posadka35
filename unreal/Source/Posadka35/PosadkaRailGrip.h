// №93. Опорный прыжок. Деформация в локальных сантиметрах UE после
// взвешивания P35H. Ладони ложатся на трубу Y=195, Z=115, радиус 3,16.
#pragma once
#include "PosadkaSurfPose.h"

namespace PosadkaRailGrip
{
using PosadkaRig::Vec;
struct Contact
{
    struct Frame {Vec Origin,Forward,Back,Across;};
    Frame Hands[2]{};
    double Air=0.;
    bool Active=false;
    Contact(const PosadkaSummit::Take& V,bool Friend,const float* Bones)
    {
        if (!Bones || !V.AtWave() || V.Pick!=2) return;
        const PosadkaSurf::Motion::Route R(V,Friend);
        Air=R.Air;
        if (Air<=-.80 || Air>=-.032) return;
        Active=true;
        for (int I:{0,1})
        {
            const float Side=I ? -1.f:1.f;
            const auto M=PosadkaSurf::Motion::Get(Bones,I ? 11:7);
            Hands[I]={M.Point({Side*.1803f,.838f,-.005f}).UE(100),
                M.Rotate({0,-1,0}).UE(),M.Rotate({Side,0,0}).UE(),M.Rotate({0,0,1}).UE()};
        }
    }

    void Apply(const PosadkaRig::Vertex& V,Vec& P,Vec* Normal=nullptr,Vec* Tangent=nullptr) const
    {
        using PosadkaClash::Acting::Ease;
        using PosadkaClash::Acting::Pulse;
        if (!Active || V.P.Y>=.799f || V.P.Y<.60f || std::abs(V.P.X)<.09f ||
            std::abs(V.P.X)>.25f || std::abs(V.P.Z)>.1f) return;
        float Hand=0.f,Thumb=0.f;
        for (int I=0;I<4;++I)
        {
            const int K=V.Joint[I];
            if (K==7 || K==8 || K==11 || K==12 || K==21 || K==22) Hand+=V.Weight[I]/255.f;
            if (K==23 || K==24) Thumb+=V.Weight[I]/255.f;
        }
        if (Hand+Thumb<=0.f) return;
        const auto& F=Hands[V.P.X<0];
        const float H=100.f*V.P.Y,Z=100.f*V.P.Z;
        // Расстояние от вершины поручня вдоль распрямлённой кисти.
        const float S=73.8f-H;
        const float D=std::max(0.f,S);
        const float Little=Ease(-Z-.35f*D,1.95,2.98);
        const float Index=Ease(Z-.055f*D,2.1,3.24);
        const float Delay=.023f*Little+.012f*Index+.006f*Ease(-Z,.2,1.4);
        const float W=Pulse(Air,-.80+Delay,-.606+Delay,-.215-Delay,-.032-Delay);
        const float Fold=W*std::min(1.f,Hand+Thumb)*Ease(-H,-79.9,-73.9)*
            (1.f-Ease(Z+.75f*(H-73.f),1.,7.5));
        if (Fold<=0.f) return;

        // У безымянного и среднего пальцев общая пара костей. Длина до
        // сустава и толщина подушечки зависят от полосы на исходной кисти.
        const float X=std::abs(V.P.X)*100.f;
        const float Flex=Ease(D,1.,6.);
        const float Radius=4.59f+.94f*(X-17.35f)+(.16f-.14f*Flex)*Z+.026f*D*D+
            .77f*Index*Flex+.62f*Little*Ease(D,0.,3.8)-
            .33f*Ease(-Z,.1,1.9)*(1.f-Little)*Flex;
        const float R=std::max(3.205f,Radius);
        const float Angle=D/(4.65f-1.12f*Little+.10f*Index);
        const float Sin=std::sin(Angle),Cos=std::cos(Angle);
        const float Y=S>0.f ? R*Sin:S;
        const float Height=R*Cos;
        // В фазе нажима обе кисти ориентированы поперёк поручня. Перевод
        // от запястья к оси трубы совпадает с целью Press в Motion::Arms.
        const float Side=V.P.X<0 ? -1.f:1.f;
        const Vec Target=F.Origin+Vec{10.f+Y,Side*(Z+.5f+.49f*Little*Flex),Height-5.85f};
        P=P+(Target+P*(-1))*Fold;
        // При неполном сгибе сохраняем толщину подушечки. Интерполяция
        // одной лишь позиции сжимала кончик почти вдвое на отпускании.
        const Vec Axis=F.Back*(1.f-Fold)+Vec{Sin,0,Cos}*Fold;
        P=P+(Axis.Unit()+Axis*(-1))*((R-4.28f)*Flex);
        if (!Normal && !Tangent) return;
        // Нормаль и касательная проходят оба поворота вместе с фалангой.
        const float Tilt=.49f*Fold;
        const Vec Up=F.Back*std::cos(Tilt)+F.Across*std::sin(Tilt);
        const Vec Across=F.Across*std::cos(Tilt)+F.Back*(-std::sin(Tilt));
        const float Curl=(Angle-.214f*Ease(D,.5,5.)-std::atan(.052f*D))*Fold;
        const float C=std::cos(Curl),Sn=std::sin(Curl);
        const auto Roll=[&](Vec A)
        {
            const float L=A.Dot(F.Forward),B=A.Dot(F.Back);
            return F.Forward*(C*L+Sn*B)+Up*(C*B-Sn*L)+Across*A.Dot(F.Across);
        };
        if (Normal) *Normal=Roll(*Normal);
        if (Tangent) *Tangent=Roll(*Tangent);
    }
};
}
