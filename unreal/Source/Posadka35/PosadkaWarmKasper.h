// №37. Стойка Каспера в серой футболке. Матрицы до Skin в метрах P35H,
// Shape получает точку после Skin в локальных сантиметрах UE.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaExpression.h"
#include "PosadkaKasperBlink.h"
#include "PosadkaKasperFocus.h"
#include "PosadkaKasperTongue.h"

namespace PosadkaWarm
{
namespace Acting
{
using PosadkaRig::Transform;
using PosadkaRig::Vec;
using PosadkaFace::Ramp;
using PosadkaFace::Beat;

// Сгиб вокруг локальной X и поворот вокруг Y в системе P35H.
// Смещение вычисляется относительно уже перемещённого сустава.
inline Transform Turn(Transform Parent,Vec Pivot,float Pitch,float Yaw)
{
    const float C=std::cos(Pitch),S=std::sin(Pitch),L=std::cos(Yaw),R=std::sin(Yaw);
    const Vec X=Parent.Rotate({L,0,-R}),Y=Parent.Rotate({R*S,C,L*S}),Z=Parent.Rotate({R*C,-S,L*C});
    Transform M{{X.X,Y.X,Z.X,0,X.Y,Y.Y,Z.Y,0,X.Z,Y.Z,Z.Z,0}};
    const Vec D=Parent.Point(Pivot)+M.Rotate(Pivot)*(-1);
    M.M[3]=D.X;M.M[7]=D.Y;M.M[11]=D.Z;
    return M;
}

struct Performance
{
    PosadkaFace::Cue Face;
    float Closed=0;
    Transform Chest=PosadkaRig::Identity,Head=PosadkaRig::Identity;
    bool Focused=false;

    void Shape(int L,const PosadkaRig::Vertex& V,Vec& P) const
    {
        if (L!=PosadkaRig::Face && L!=PosadkaRig::Teeth && L!=PosadkaRig::Hair) return;
        const auto& A=V.P;
        if (L==PosadkaRig::Teeth)
        {
            // В секцию рта KasperBake добавляет цепочку. Оставляем
            // её на горловине, не на оси челюсти.
            if (V.Color[3]!=89) {P=Chest.Point(A).UE(100);return;}
            const float Lower=1-Ramp(A.Y,1.600f,1.603f);
            P=P+Head.Rotate({0,-.54f,-.066f}).UE()*(Face.Jaw*Lower);
            return;
        }

        // У затылка на высоте 159 см вес головы в P35H всего 3–5%.
        // Жёсткий переход от полного веса выворачивал ряд полигонов
        // при наклоне. Спереди борода следует за подбородком, сзади
        // сохраняем запечённую растяжку шеи до основания черепа.
        if (A.Y<1.63f)
        {
            float Skin=0.f;
            for (int I=0;I<4;++I)
                if (V.Joint[I]==4) Skin+=float(V.Weight[I])/255.f;
            const float Chin=Ramp(A.Z,.045f,.125f)*(1.f-Ramp(A.Y,1.59f,1.63f));
            const float Weight=Ramp(A.Y,1.528f,1.59f)*(Skin+(1.f-Skin)*Chin);
            P=(Chest.Point(A)*(1-Weight)+Head.Point(A)*Weight).UE(100);
        }
        if (A.Z<.085f || A.Y>1.70f || std::abs(A.X)>.073f) return;
        Vec Shift{};
        if (A.Y>1.65f)
        {
            const float Brow=Beat(A.Y,1.664f,1.672f,1.68f,1.695f)*Beat(std::abs(A.X),.003f,.017f,.045f,.057f);
            Shift.Y=.235f*Face.Brow*Brow;
        }
        else
        {
            const float Width=std::abs(A.X);
            const float Front=Ramp(A.Z,.096f,.149f);
            const float Lip=Front*(1-Ramp(Width,.012f,.032f));
            const float Seal=A.Y-1.6021f-2.f*A.X*A.X;
            // У совпадающих по высоте кромок губ противоположны нормали.
            const float Lower=1-Ramp(Seal-.0012f*V.N.Y,-.00086f,.00086f);
            const float Chin=Front*Beat(A.Y,1.537f,1.564f,1.588f,1.601f)*(1-Ramp(Width,.023f,.058f));
            const float Jaw=Face.Jaw*std::max(Chin,Lip*Lower);
            const float Corner=Front*Beat(Width,.004f,.023f,.029f,.054f)*Beat(A.Y,1.581f,1.6f,1.605f,1.636f);
            const float Round=Face.Round*Lip*Beat(A.Y,1.586f,1.598f,1.608f,1.619f);
            Shift.Y=-.56f*Jaw+Corner*(.136f*Face.Smile-.108f*Face.Downturn);
            Shift.X=-6.6f*A.X*Round;
            Shift.Z=.147f*Round-.059f*Jaw;
        }
        P=P+Head.Rotate(Shift).UE();
    }
};

inline float Down(const Take& V,float T)
{
    if (V.Now==Phase::Wait || V.Now==Phase::Sketch) return Ramp(T,.035f,.54f);
    if (V.Now==Phase::Miss || V.Now==Phase::Read) return 1.f;
    if (V.Now==Phase::Reply || V.Now==Phase::Review) return 1.f-Ramp(T,.06f,.61f);
    return 0.f;
}
}

inline Acting::Performance Kasper(const PosadkaRig::Model& Rig,const Take& V,float* Bones)
{
    using namespace Acting;
    Performance Result;
    if (!Bones) return Result;
    const auto Put=[Bones](int I,const Transform& M){std::memcpy(Bones+12*I,M.M,sizeof(M.M));};
    for (int I=0;I<27;++I) Put(I,PosadkaRig::Identity);
    if (!V.Active()) return Result;

    const float T=float(std::min(V.T,12.)),Clock=float(std::fmod(V.Clock,2512.));
    const bool Reply=V.Now==Phase::Reply,Debt=V.Now==Phase::Debt,Sketch=V.Now==Phase::Sketch;
    const float Table=Down(V,T),Lift=Beat(T,.1f,.51f,1.54f,2.56f);
    const float Concern=Debt || V.Now==Phase::Miss ? Lift:0.f;
    const float Agree=Reply || V.Now==Phase::Review ? Lift:0.f;
    // На словах о долге не выдерживает взгляда. Вначале переводит
    // глаза на сумму, наклоняет голову и снова смотрит на друга.
    const float Read=Debt ? Beat(T,.43f,1.08f,1.76f,2.49f):0.f;
    const float Drop=Debt ? Beat(T,.33f,.55f,1.68f,2.03f):0.f;
    auto& F=Result.Face;
    F.Tension=.04f+.54f*Concern;
    F.Brow=(Sketch ? .72f:.31f)*Lift-.68f*Concern-.38f*Drop;
    F.Downturn=.78f*Read;
    F.Smile=(V.Pick==3 ? .74f:.37f)*Agree;
    F.Squint=.105f*Table+.08f*F.Tension+.12f*F.Smile+.14f*Read;
    if (V.KasperSpeaks()) PosadkaFace::Say(F,V.Line(),T-.08f,Debt ? 3.19f:2.97f);
    Result.Closed=F.Lids(PosadkaKasper::Blink(Clock));

    // Взгляд опережает наклон над чеком. Поворот к Царёву учитывает
    // угол актёра −109° относительно площадки. Вдох поднимает и плечи.
    const float Nod=Beat(T,.39f,.54f,.61f,.81f)*(.024f+.047f*Agree);
    const float Breath=.0052f*std::sin(Clock*1.87f);
    Result.Chest=Turn(PosadkaRig::Identity,{0,1.11f,.052f},.044f*Table+Breath,0);
    Put(2,Result.Chest);Put(3,Result.Chest);
    Result.Head=Turn(Result.Chest,{0,1.592f,.072f},Nod+.254f*Table+.021f*Concern+.398f*Read,
                     -.266f+.012f*std::sin(Clock*2.31f)+.026f*Concern);
    Put(4,Result.Head);
    const float Aim=Down(V,T+.124f);
    F.Glance=.063f+.009f*std::sin(Clock*4.5f);
    F.Pitch=.155f*Aim-.012f*std::sin(Clock*2.5f)+.092f*Drop;
    Rig.Gaze(Bones,0.f,2.f,true);
    Vec Target{173.f,160.f*F.Glance,166.f-160.f*F.Pitch};
    if (Read>0.f)
    {
        // Чек на стойке (-5,21,103.02) см. Сначала в локальные оси
        // Каспера, затем в систему головы, где работает Focus.
        const Vec Bill{-.3596843f,1.0302f,1.1981766f};
        const Vec VBill=Bill+Result.Head.Point({})*(-1.f);
        const Vec Local{VBill.Dot(Result.Head.Rotate({1,0,0})),VBill.Dot(Result.Head.Rotate({0,1,0})),
                         VBill.Dot(Result.Head.Rotate({0,0,1}))};
        const float Lock=Ramp(Read,.91f,1.f);
        Target=Target*(1.f-Lock)+Local.UE(100)*Lock;
    }
    Result.Focused=PosadkaKasper::Focus(Rig,Bones,Target);
    for (int I:{25,26})
    {
        Transform Eye;
        std::memcpy(Eye.M,Bones+12*I,sizeof(Eye.M));
        for (int J=0;J<4;++J)
        {
            const Vec Column{Eye.M[J],Eye.M[J+4],Eye.M[J+8]};
            const Vec Q=J==3 ? Result.Head.Point(Column):Result.Head.Rotate(Column);
            Eye.M[J]=Q.X;Eye.M[J+4]=Q.Y;Eye.M[J+8]=Q.Z;
        }
        Put(I,Eye);
    }

    // При признании разводит руки, при ответе ведёт ладонью вверх.
    // Обозначает рисунок в воздухе над своим краем стойки. Большой
    // палец и две фаланги сохраняют привязку к своей кисти.
    for (int Side=0;Side<2;++Side)
    {
        const float S=Side ? -1.f:1.f;
        const int Arm=5+4*Side;
        const float Draw=Sketch && Side ? Beat(T,.07f,.57f,2.22f,3.08f):0.f;
        const float Offer=Reply && Side==(V.Pick==2 ? 0:1) ? Beat(T,.21f,.77f,1.3f,2.65f):0.f;
        const float Shrug=Debt ? Beat(T,.62f,.94f,1.38f,2.25f):0.f;
        const float Gesture=Offer+.61f*Shrug+Draw;
        const float Flick=Draw*std::sin(11.f*T);
        const Transform Upper=Turn(Result.Chest,{.304f*S,1.39f,.023f},
            -.035f-.192f*Gesture+S*.011f*std::sin(Clock*2.1f),S*.023f*Gesture);
        const Transform Fore=Turn(Upper,{.358f*S,1.10f,.025f},-.088f-.963f*Gesture-.053f*Flick,
                                 -S*(.043f*Gesture+.104f*Draw));
        const Transform Hand=Turn(Fore,{.35f*S,.856f,Side ? .074f:.102f},
                                 .085f*Draw-.124f*Offer+.092f*Flick,-S*.145f*Gesture);
        Put(Arm,Upper);Put(Arm+1,Fore);Put(Arm+2,Hand);Put(Arm+3,Hand);
        Put(21+Side,Hand);Put(23+Side,Hand);
    }
    return Result;
}
}
