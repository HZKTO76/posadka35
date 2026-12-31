// №50 «Рубеж». Улика на столе, затем та же надпись за окном.
// Вика слышна только в телефоне. Между репликами остаёмся на слушателе.
#pragma once
#include "PosadkaWindowRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaWindow
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    const auto Ease=[](double K){K=std::clamp(K,0.,1.);return K*K*(3.-2.*K);};
    const double U=Ease(LocalTime(V)*.5);
    const int I=V.Part();
    // Снимаем с одной стороны оси. При уточнении подписи друг
    // появляется на краю кадра со стороны, куда смотрит говорящий.
    const auto Close=[](bool Friend,double K,bool Across)
    {
        const double S=Friend ? 1.:-1.;
        if (Across) return Shot{{68.-9.*K,-59.*S,161.},{7.,39.*S,161.},43.,Friend ? 284:283};
        return Shot{{114.-15.*K,-9.*S,160.+5.*K},{9.,43.*S,158.},43.,Friend ? 275:274};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (V.T<1.3) return {{37.,28.,143.},{60.,28.,101.},49.,273};
        if (V.T<2.85)
        {
            const double K=Ease((V.T-1.3)/1.55);
            return {{226.-22.*K,-32.+21.*K,150.},{3.,0.,131.},56.,272};
        }
        if (I==1) return Close(false,Ease((V.T-2.85)/1.15),false);
        return Close(I==2,U,false);
    case Phase::Ticket:
    {
        const double K=Ease((V.T-.8)/2.3);
        return {{44.+5.*K,-28.,141.},{61.-3.*K,-28.,100.1},58.,276};
    }
    case Phase::Scan:
        // Рамка перемещается, проекция листа не меняется. Нижняя строка
        // и номер первой видны одновременно, без рывка между нажатиями.
        return {{38.,0.,163.},{60.5,0.,100.15},50.,277};
    case Phase::Wrong:
        if (!I) return {{113.-6.*U,40.,145.+5.*U},{7.,-43.,153.},50.,278};
        return Close(true,U,true);
    case Phase::Proof:
        if (!I)
        {
            const double X=67.-4.*V.Row;
            return {{X-12.,0.,146.-4.*U},{X,0.,100.16},46.,279};
        }
        if (I==1) return Close(true,U,true);
        if (I==2) return {{119.,-92.+19.*U,177.},{4.,27.,149.},57.,280};
        return {{127.-12.*U,1.,150.},{7.,-47.,159.},39.,281};
    case Phase::Choose:
        return {{187.,-7.,152.},{8.,0.,149.},58.,282};
    case Phase::Answer:
        if (I<2) return Close(I==1,U,true);
        if (I==2) return {{175.-13.*U,46.,141.},{5.,-6.,153.},63.,285};
        return Close(false,U,false);
    case Phase::Review:
        if (V.T<2.98)
        {
            const double K=Ease(V.T/3.);
            return {{201.-33.*K,-17.+17.*K,148.+5.*K},{0.,0.,150.},63.,286};
        }
        // Отъезд друзей ещё не подтверждён. Подержим вывеску в центре
        // и после остановки на выборе, между плечами обоих героев.
        {
            const double K=Ease((V.T-2.98)/1.02);
            return {{140.-39.*K,0.,159.+7.*K},{-390.,0.,211.+7.*K},48.,287};
        }
    default:return {{226.,-32.,150.},{3.,0.,131.},56.,272};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float D=float(V.T),T=LocalTime(V),S=Friend ? -1.f:1.f;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const int I=V.Part();
    const float W=Beat(T,.025f,.39f,1.32f,1.95f);
    const float Nod=Beat(T,.43f,.68f,.74f,1.13f);
    switch (V.Now)
    {
    case Phase::Entry:
    {
        const float Phone=Beat(D,.02f,.48f,1.97f,2.62f);
        const float Eyes=Beat(D,Friend ? 2.72f:2.29f,Friend ? 3.31f:2.88f,5.87f,6.72f);
        const float Drop=V.Deal==2 && Friend ? Beat(D,4.83f,5.27f,5.98f,6.62f):0.f;
        const float End=Beat(D,6.48f,6.94f,7.31f,7.99f);
        F.Glance=S*((Friend ? .26f:.76f)*Phone+.98f*Eyes*(1.f-.56f*Drop)+.53f*End);
        F.Pitch=-.48f*Phone-.42f*Drop-.56f*End-.08f*Nod;
        F.Brow=(V.Deal==2 ? (Friend ? .39f:-.62f):V.Deal==3 ? .28f:-.27f)*W;
        F.Squint=(V.Deal==2 && !Friend ? .31f:.12f)*W;
        F.Tension=(I==3 ? (V.Stamped ? .20f:.69f):V.Deal==2 ? .82f:.36f)*W;
        break;
    }
    case Phase::Ticket:
    case Phase::Scan:
    {
        const float Look=V.Now==Phase::Scan ? 1.f:Beat(D,.01f,.46f,3.59f,4.f);
        F.Glance=S*(V.Now==Phase::Scan ? .57f:Friend ? .76f:.25f)*Look;
        F.Pitch=-.53f*Look;
        F.Tension=.36f*Look;F.Squint=.18f*Look;F.Brow=-.28f*Look;
        break;
    }
    case Phase::Wrong:
        F.Glance=S*(.5f*W+.49f*Beat(D,1.72f,2.42f,3.13f,3.86f));
        F.Pitch=(!I ? -.52f:.06f)*W-.14f*Nod;
        F.Brow=(!I ? -.58f:.46f)*W;F.Tension=(Friend ? .45f:.69f)*W;
        F.Squint=(!I ? .19f:.06f)*W;
        break;
    case Phase::Proof:
    {
        const float Read=Beat(D,.01f,.42f,1.17f,2.08f);
        const float Look=Beat(D,Friend ? 1.89f:1.55f,Friend ? 2.48f:2.16f,3.42f,4.22f);
        const float Vika=Beat(D,4.17f,4.67f,5.36f,6.19f);
        F.Glance=S*(.55f*Read+.97f*Look+(Friend ? .23f:.77f)*Vika+.79f*Beat(D,6.09f,6.68f,7.31f,7.96f));
        F.Pitch=-.49f*(Read+Vika)+.13f*Beat(D,6.27f,6.69f,7.31f,7.87f);
        F.Brow=(I==2 ? .68f:I==1 ? .28f:-.53f)*W;
        F.Tension=(I>=2 ? .81f:V.Assisted ? .23f:.48f)*W;
        F.Squint=(I==3 ? .36f:.12f)*W;
        break;
    }
    case Phase::Answer:
    {
        const float Hold=Beat(D,.08f,.64f,3.57f,4.44f);
        const float Listen=Beat(D,4.2f,4.79f,5.65f,6.27f);
        const float Last=Beat(D,6.18f,6.72f,7.51f,7.98f);
        F.Glance=S*(.98f*Hold+(Friend ? .24f:.73f)*Listen+.90f*Last);
        F.Pitch=-.49f*Listen-(Talk ? .084f:.047f)*Nod;
        F.Brow=(V.Pick==1 ? -.53f:V.Pick==2 ? (Friend ? .49f:-.36f):.22f)*W;
        F.Tension=(V.Pick==3 ? .23f:Friend ? .75f:.61f)*W;
        F.Squint=(V.Pick==3 ? .08f:.21f)*W;
        break;
    }
    case Phase::Review:
        F.Glance=S*(Friend ? .23f:.71f)*Beat(D,.03f,.53f,.85f,1.56f);
        F.Pitch=-.44f*Beat(D,.04f,.49f,.89f,1.61f);
        F.Brow=(Friend ? .36f:-.51f)*W;F.Squint=(Friend ? .11f:.24f)*W;F.Tension=.53f*W;
        break;
    default:break;
    }
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.05f,1.82f);
    return F;
}

// У окна сначала разворачивается Царёв, после него Утюг. Каждый
// переступает ногой со стороны друга, затем подставляет вторую.
// Все 25 костей остаются в системе персонажа, обе радужки — в голове.
inline void Pivot(float* B,float T,float Sign)
{
    if (T<=0.f) return;
    using namespace PosadkaReunion::Gesture;
    using PosadkaFace::Beat;
    const float K=PosadkaFace::Ramp(T,.03f,1.16f);
    const float Yaw=Sign*1.47f*K;
    const auto Turn=[](float Angle)
    {
        const float C=std::cos(Angle),S=std::sin(Angle);
        return Axes{{C,0,S},{0,1,0},{-S,0,C}};
    };
    const auto Torso=Turn(Yaw);
    const float Bend=Beat(T,.0f,.26f,.97f,1.32f);
    const Vec Shift{Sign*.021f*std::sin(6.2831853f*K),-.021f*Bend-.007f*K,-.04f*K};
    for (int I=0;I<25;++I)
    {
        if (I>=13 && I<=20) continue;
        float* M=B+I*12;
        for (int J=0;J<4;++J)
        {
            const Vec R=Torso.X*M[J]+Torso.Z*M[J+8];
            M[J]=R.X;M[J+8]=R.Z;
        }
        M[3]+=Shift.X;M[7]+=Shift.Y;M[11]+=Shift.Z;
    }
    for (float Side:{1.f,-1.f})
    {
        const int I=Side>0 ? 13:17;
        const bool First=Sign*Side<0.f;
        const float U=PosadkaFace::Ramp(T,First ? .04f:.64f,First ? .62f:1.23f);
        const float Arc=4.f*U*(1.f-U);
        const Vec Hip{.095f*Side,.94f,0},Knee{Hip.X,.50f,0},Ankle{Hip.X,.08f,0};
        const auto Flat=Turn(Sign*1.47f);
        const auto Old=Get(B,I+2);
        const Vec To=Old.Point(Ankle)*(1.f-U)+(Flat.X*Hip.X+Vec{0,.08f,-.04f})*U+
            Vec{Side*.023f*Arc,.047f*Arc,0};
        const Vec Base=Get(B,0).Point(Hip),Axis=(To+Base*(-1)).Unit();
        const float D=std::min(.85999f,std::sqrt((To+Base*(-1)).Size2()));
        const float Along=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
        const Vec Forward=Turn(.5f*(Yaw+Sign*1.47f*U)).Z;
        const Vec Upper=Axis*Along+(Forward+Axis*(-Axis.Dot(Forward))).Unit()*
            std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Upper,Lower).Unit();
        const float Ease=PosadkaFace::Ramp(T,0.f,.14f);
        const auto A=Axes::Aim(Upper,Hinge).BlendFrom(Axes::Read(Get(B,I)),Ease).Put(B,I,Hip,Base);
        const auto L=Axes::Aim(Lower,Hinge).BlendFrom(Axes::Read(Get(B,I+1)),Ease).Put(B,I+1,Knee,A.Point(Knee));
        const auto Foot=Flat.BlendFrom(Axes::Read(Old),U);
        Foot.Put(B,I+2,Ankle,L.Point(Ankle));
        std::memcpy(B+12*(I+3),B+12*(I+2),12*sizeof(float));
    }
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const auto F=Face(V,Friend);
    const float T=LocalTime(V),Clock=float(std::fmod(V.Clock,1100.));
    const float S=Friend ? -1.f:1.f;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float Step=V.Now==Phase::Review ? float(V.T)-(Friend ? 1.73f:1.18f):-1.f;
    const float Look=PosadkaFace::Ramp(Step,-.34f,.35f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Pitch=F.Pitch*(1.f-Look)+.13f*Look;
    P.Turn=F.Glance*(1.f-Look)+S*.97f*Look;
    P.Shoulders=.35f*F.Glance*(1.f-Look)+S*.40f*Look;
    P.Lean+=S*(Talk ? .027f:-.013f)*Beat(T,.13f,.64f,.83f,1.78f);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.43f*F.Glance,-.237f,.237f)*(1.f-Look)+S*.185f*Look;
    Layer.EyePitch=std::clamp(.32f*F.Pitch,-.22f,.08f)*(1.f-Look)+.044f*Look;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,(.024f-.20f*F.Pitch+.019f*F.Tension)*(1.f-Look));
    if (Talk && (V.Now==Phase::Entry || V.Now==Phase::Answer || V.Now==Phase::Wrong ||
        (V.Now==Phase::Proof && V.Part()==1)))
    {
        // На возражении ладонь поднимается ребром. При общем решении
        // Царёв вместо этого раскрывает её к напарнику.
        const bool Open=V.Now==Phase::Answer ? V.Pick==3:V.Now==Phase::Entry && V.Deal!=2;
        const float W=Beat(T,.05f,.74f,1.06f,1.93f);
        // Запястье сперва уходит вверх к груди. Прямое смешивание
        // вращений от бедра к груди дало бы дугу сквозь край столика.
        if (W>0.f)
        {
            using namespace PosadkaReunion::Gesture;
            const auto Chest=Get(Bones,2);
            const auto A=Axes::Read(Chest);
            const auto Local=[&](Vec Q)->Vec{return {Q.Dot(A.X),Q.Dot(A.Y),Q.Dot(A.Z)};};
            const Vec Start=Get(Bones,S>0 ? 7:11).Point({S*.1803f,.838f,-.005f});
            const Vec Peak{S*.237f,1.302f,.104f};
            const Vec End{S*.083f,Open ? 1.238f:1.34f,Open ? .31f:.285f};
            const float K=1.f-W;
            const Vec Wrist=Start*(K*K)+Peak*(2.f*K*W)+End*(W*W);
            const Vec Tilt{-S*.39f,Open ? .13f:.84f,Open ? .91f:.43f};
            const Vec Tips=Vec{0,-1,0}*(K*K)+Vec{0,-.36f,1.f}*(2.f*K*W)+Tilt*(W*W);
            Reach(Bones,S,Local(Wrist+Chest.Point({})*(-1)),Local(Tips),Local({1,0,0}),
                PosadkaFace::Ramp(W,0.f,.16f),-.61f+.34f*W);
        }
    }
    Pivot(Bones,Step,S);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
