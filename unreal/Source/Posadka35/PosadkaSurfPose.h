// №93. Правая сторона моста. Поручень Y=195, Z=115, радиус 3,16 см.
// Положение в см UE, локальные цели рук и стоп в метрах P35H.
#pragma once
#include "PosadkaStairsPose.h"
#include "PosadkaBridgeWrist.h"

namespace PosadkaSurf
{
using PosadkaSummit::Take;
using PosadkaFirst::Mark;
namespace Motion
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Place;
using PosadkaTerms::Players::Mix;
using PosadkaClash::Acting::Pulse;
using PosadkaClash::Acting::Ease;

inline Take JoinKey(const Take& V)
{
    auto Q=V;
    Q.Clock-=V.WaveTime()-1.16;
    Q.T=1.16;
    Q.Now=PosadkaSummit::Phase::Wave;
    return Q;
}

struct Route
{
    bool Friend,Lost,Pair;
    double T,Air,Wet,N;
    float X;
    int Count;
    Mark Begin;
    Route(const Take& V,bool U):Friend(U),Lost(V.WaveEnding==5),Pair(V.WaveEnding==7),
        T(V.WaveTime()),Air(T-(U ? 5.11:4.34)),Wet(Air-1.42),N(0.),X(U ? -88.f:90.f),
        Count(U ? 6:4),Begin(PosadkaStairs::Where(JoinKey(V),U))
    {
        // Утюг может ускорить только средние шаги. Момент опоры неизменен.
        const float Early=U && V.Rhythm ? .13f*Pulse(T,2.26,2.97,3.79,4.33):0.f;
        N=std::clamp((T+Early-(U ? 1.84:1.42))/(U ? .42:.53),0.,double(Count));
    }
    Mark At(double Step) const
    {
        const float D=PosadkaTerms::Players::Distance(Step,Count);
        const float End=Ease(Step,Count-2.,Count);
        const float Heading=Friend ? 119.f:39.f;
        const float Turn=Ease(Step,0.,Friend ? 2.18:1.51);
        return {Begin.X+(X-Begin.X)*D,Begin.Y+(132.f-Begin.Y)*D,0.f,
            Begin.Yaw+(Heading-Begin.Yaw)*Turn+(90.f-Heading)*End};
    }
    float Swim() const {return !Lost && Friend ? Ease(T,8.93,9.98):0.f;}
    float Stroke() const {return float((T-9.54)*(6.28318530718/.89));}
    float SwimPitch() const {return Swim()*(1.11f-.122f*std::cos(Stroke()));}
    Mark Position() const
    {
        auto M=At(N);
        if (Air<0.)
        {
            // Перед отрывом согласуем скорость подъёма и выноса с дугой.
            const double A=std::max(0.,1.+Air/.55),B=std::max(0.,1.+Air/(84./246.));
            M.Y+=float(28.*B*B*B);
            M.Z=float(58.*A*A);
            return M;
        }
        const double Lift=(490.5*1.42*1.42-693.)/1.42;
        if (Wet<0.)
            return {X,float(160.+246.*Air),float(58.+Lift*Air-490.5*Air*Air),90.f};
        // Сопротивление воды гасит обе компоненты скорости. Когда голова
        // появляется над водой, течение уносит героев от настила.
        const float A=Ease(Wet,.66,1.72);
        const float Bob=A*std::sin(float(4.2*Wet));
        const float Under=float(1.-std::exp(-6.*Wet));
        const float Out=float(1.-std::exp(-8.*Wet));
        const float Y=509.32f+30.75f*Out;
        if (Lost)
        {
            // Первые производные совпадают со скоростью входа по дуге.
            // Течение и оседание остаются, сопротивление гасит бросок.
            const double Drag=(981.*1.42-Lift-17.)/207.;
            return {X,509.32f+29.25f*Out+float(12.*Wet),
                float(-635.-207.*(1.-std::exp(-Drag*Wet))-17.*Wet),90.f};
        }
        const float Bank=Ease(T,Pair ? 8.87:7.62,Pair ? 10.21:9.61);
        const float See=Pair ? Pulse(T,7.53,8.48,8.89,9.77):0.f;
        const float Heading=Friend ? 90.f-29.f*See:90.f+35.f*See-89.f*Bank;
        const float SwimY=Swim()*float(std::max(0.,T-9.12)*98.+3.*std::sin(Stroke()));
        return {X,Y+SwimY+11.f*A,-635.f-196.f*Under+54.f*A+3.05f*Bob+
            71.f*(1.f-std::cos(SwimPitch())),Heading};
    }
    float Search() const {return Lost && Friend ? Pulse(Air,.46,.795,1.015,1.36):0.f;}
    float Reach() const {return Lost && Friend ? Pulse(Air,.63,.92,1.,1.37):0.f;}
    float Effort() const {return Lost ? 1.f-Ease(Wet,.24,1.22):1.f;}
    float Tuck() const {return Pulse(Air,-.45,-.066,.30,.64);}
    // Утюг открывает разворот правой ногой. Иначе при смене курса
    // на 110 градусов левая голень проходит сквозь правую.
    float Lead() const {return Friend ? -1.f:1.f;}
    Vec Foot(float S,float& Toe,float& Yaw) const
    {
        using PosadkaTerms::Players::Rad;
        const auto Plant=[&](int I,float& Heading)
        {
            const auto M=At(I<=0 ? 0.:I>=Count-1 ? Count:I+.5);
            Heading=M.Yaw*Rad;
            if (I<=0)
            {
                Take Q;
                Q.T=1.16;Q.Pick=2;
                const PosadkaStairs::Movement::Route Start(Q,Friend);
                float Pitch,Turn;
                const auto FootAtJoin=Start.Ankle(S,Pitch,&Turn,true);
                Heading-=Turn;
                return Place(Begin,FootAtJoin);
            }
            return Place(M,{S*.126f,Friend ? .0878f:.0914f,0.f});
        };
        const int Odd=S*Lead()<0.f ? 0:1;
        const int Prev=2*int(std::floor(.5*(N-Odd)))+Odd;
        const float A=Ease(N,Prev+1,Prev+2);
        const float Lift=4.f*A*(1.f-A);
        // Отделяем подъём пятки от продвижения стопы. Поворот подошвы
        // в мире и перенос веса заканчиваются до контакта с настилом.
        const float Edge=std::min(A,1.f-A);
        const float Delay=std::max(0.f,1.f-Edge/.36f);
        const float Carry=Edge*(1.f-Delay*Delay*Delay*Delay);
        const float Shift=Carry*Ease(Edge,.011,.074);
        const float W=A<.5f ? Shift:1.f-Shift;
        float From,To;
        Vec World=Mix(Plant(Prev,From),Plant(Prev+2,To),W);
        World.Z+=Lift*(13.f-3.f*A+4.f*(1.f-Ease(Edge,0.,.11)));
        const auto Current=At(N);
        auto P=PosadkaFirst::Local(Current,World);
        const float Fold=Tuck();
        Yaw=(Current.Yaw*Rad-(From+(To-From)*W))*(1.f-Fold);
        P=Mix(P,{.157f*S,.662f+.033f*S,-.076f-.041f*S},Fold);
        const float Kick=Effort()*Ease(Wet,.25,1.13)*std::sin(float(7.05*Wet)+S*1.57f);
        P.Y+=.058f*(Kick+1.f)*Ease(Wet,.31,1.2);
        P.Z+=.16f*Kick;
        Toe=Lift*(.41f-.69f*A)+.22f*Fold-.29f*Ease(Wet,.11,.63);
        // Подошва поворачивается вокруг носка при отрыве и пятки при посадке.
        const float Roll=PosadkaStairs::Movement::RollDistance(Toe,A<.5f)*
            (1.f-Ease(Edge,.028,.155))*(1.f-Ease(Air,-.55,-.45));
        P.X+=Roll*std::sin(Yaw);
        P.Z+=Roll*std::cos(Yaw);
        return P;
    }
};
}

inline Mark Where(const Take& V,bool Friend)
{
    if (V.WaveTime()<=1.16) return PosadkaStairs::Where(V,Friend);
    return Motion::Route(V,Friend).Position();
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    if (V.WaveTime()<=1.16) return PosadkaStairs::Face(V,Friend);
    using namespace Motion;
    const Route R(V,Friend);
    const float Check=Pulse(R.T,1.21,1.91,2.28,2.88);
    const float Answer=Friend && V.Rhythm ? Pulse(R.T,2.02,2.22,2.28,2.54):0.f;
    const float Down=Pulse(R.Air,-1.65,-.96,-.75,-.21);
    const float Push=Pulse(R.Air,-.78,-.34,.17,.49);
    const float Hold=Pulse(R.Wet,-.54,-.12,.64,1.54);
    const float Breathe=R.Lost ? 0.f:Pulse(R.Wet,1.12,1.54,1.82,2.51);
    const float Look=R.Pair ? Pulse(R.T,7.51,8.35,8.98,9.68):0.f;
    const float Nod=R.Pair ? Pulse(R.T-(Friend ? .25:0.),8.45,8.65,8.71,9.05):0.f;
    PosadkaFace::Cue F;
    F.Glance=(Friend ? .84f:-.88f)*Check+(Friend ? -.79f:.76f)*Look;
    F.Pitch=-.24f*Down+.51f*Push-.33f*Hold+.22f*Breathe-.135f*Nod-.12f*Answer+.67f*R.Swim();
    F.Glance-=.61f*R.Search();
    F.Pitch-=.661f*R.Search();
    F.Squint=.09f+.23f*Push+.36f*Hold+.12f*R.Swim();
    F.Brow=-.32f+.23f*Check+.57f*Breathe+.38f*Look;
    F.Tension=.43f+.19f*Push+.33f*Hold-.18f*Look;
    F.Downturn=(Friend ? .74f:.24f)-.138f*Look;
    F.Jaw=.03f+.11f*Push+.17f*Check+.32f*Breathe+.07f*R.Swim();
    F.Smile=.041f*Look;
    F.Brow+=.42f*R.Search();
    F.Jaw+=.17f*R.Search();
    if (R.T<1.73)
    {
        const auto Start=PosadkaStairs::Face(JoinKey(V),Friend);
        const float W=Ease(R.T,1.16,1.73);
        for (auto Field:{&PosadkaFace::Cue::Glance,&PosadkaFace::Cue::Pitch,&PosadkaFace::Cue::Brow,
             &PosadkaFace::Cue::Tension,&PosadkaFace::Cue::Squint,&PosadkaFace::Cue::Downturn,
             &PosadkaFace::Cue::Jaw,&PosadkaFace::Cue::Smile,&PosadkaFace::Cue::Round})
            F.*Field=Start.*Field+(F.*Field-Start.*Field)*W;
    }
    return F;
}

namespace Motion
{
inline void PlaceShins(const Route& R,float* B,const Vec* Feet,const float* Toes,const float* Yaw);

inline void Legs(const Route& R,float* B)
{
    const float Phase=R.Lead()*std::sin(float(R.N)*3.14159265f);
    const float Duck=Pulse(R.Air,-.89,-.61,-.53,-.16);
    Vec Hip{-.02f*Phase,.913f-.017f*Phase*Phase-.112f*Duck-.043f*R.Tuck(),-.027f*Duck};
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Foot(S,Toes[J],Yaw[J]);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        // В первый разворот входить с запасом сгиба. При почти прямой
        // ноге несколько мм хода таза превращались в рывок колена.
        const float Reach=.855f-.002f*Pulse(R.N,.6,.9,1.35,1.7);
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,Reach*Reach-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[K*12+3]+=Shift.X;B[K*12+7]+=Shift.Y;B[K*12+11]+=Shift.Z;
    }
    PlaceShins(R,B,Feet,Toes,Yaw);
}

inline void PlaceShins(const Route& R,float* B,const Vec* Feet,const float* Toes,const float* Yaw)
{
    for (int J:{0,1})
    {
        const int K=13+4*J;
        const float S=J ? -1.f:1.f;
        const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
        const auto Start=Get(B,0).Point(Base);
        const auto Delta=Feet[J]+Start*(-1);
        const auto Axis=Delta.Unit();
        const Vec Pole{(.14f+.26f*R.Tuck())*S+.65f*std::sin(Yaw[J]),0,1};
        const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.859f);
        const float Length=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
        const Vec Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.44f*.44f-Length*Length));
        const auto Lower=Axis*D+Upper*(-1);
        const auto Hinge=Cross(Upper,Lower).Unit();
        const auto A=Axes::Aim(Upper,Hinge).Put(B,K,Base,Start);
        const auto L=Axes::Aim(Lower,Hinge).Put(B,K+1,Knee,A.Point(Knee));
        const float Toe=Toes[J];
        const float C=std::cos(Toe),Sin=std::sin(Toe);
        const float X=std::sin(Yaw[J]),Z=std::cos(Yaw[J]);
        const Axes Boot{{Z,0,-X},{X*Sin,C,Z*Sin},{X*C,-Sin,Z*C}};
        Boot.Put(B,K+2,Ankle,L.Point(Ankle));
        std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
    }
}

inline void Arms(const Route& R,float* B)
{
    const auto M=R.Position();
    const double T=R.Air;
    const float Walk=R.Lead()*Pulse(R.N,0.,1.,R.Count-1.,R.Count)*std::cos(float(R.N)*3.14159265f);
    const float ReachUp=Pulse(T,-1.64,-1.11,-.76,-.29);
    const float Press=Pulse(T,-1.12,-.77,-.062,.178);
    const float Clear=Pulse(T,-.15,.172,.34,.87);
    const float Tread=Ease(R.Wet,.17,.87);
    for (float S:{1.f,-1.f})
    {
        Vec Wrist{.259f*S,.887f+.112f*Walk*Walk,.047f+.19f*Walk*S};
        Vec Fingers{-.17f*S,-.93f,.23f+.29f*S*Walk};
        Vec Back{1.f,.13f*S,.06f*S};
        Wrist=Mix(Wrist,{.284f*S,1.38f,.282f},ReachUp);
        Wrist=Mix(Wrist,{.385f*S,1.32f,.351f},Clear);
        Wrist=Mix(Wrist,{.297f*S,(120.85f-M.Z)*.01f,(185.f-M.Y)*.01f},Press);
        Wrist.Y+=.009f*Pulse(T,-1.01,-.847,-.81,-.77)+.011f*Pulse(T,-.065,-.039,.010,.132);
        const float Palm=std::max({ReachUp,Press,Clear});
        Fingers=Mix(Fingers,{0,0,1},Palm);
        Back=Mix(Back,{.47f,.88f*S,0},Palm);
        const float Scull=R.Effort()*std::sin(float(R.Wet*4.23)+S*.47f);
        Wrist=Mix(Wrist,{S*(.391f+.082f*Scull),1.204f+.055f*Scull,.291f-.127f*Scull},Tread);
        Fingers=Mix(Fingers,{S*.49f,-.32f,.86f},Tread);
        // Между двумя всплесками Утюг успевает потянуться влево,
        // к месту входа Царёва. Перед собственным входом убирает руку.
        const float Reach=S>0.f ? R.Reach():0.f;
        Wrist=Mix(Wrist,{.55f,.956f,.17f},Reach);
        Fingers=Mix(Fingers,{.56f,-.74f,.34f},Reach);
        Back=Mix(Back,{.78f,.62f,.06f},Reach);
        if (!R.Friend && !R.Lost)
        {
            const float Up=Ease(R.T,R.Pair ? 9.23:8.71,10.54);
            Wrist=Mix(Wrist,{S*.36f,1.626f+.03f*S+.019f*Scull,.218f},Up);
            Fingers=Mix(Fingers,{S*.167f,.96f,.13f},Up);
            Back=Mix(Back,{.15f,-.18f,-S},Up);
        }
        // Гребок брассом. Ладони расходятся от оси, затем локти
        // прижимаются к бокам и предплечья возвращаются вперёд.
        const float Out=.5f+.5f*std::sin(R.Stroke());
        const float Extend=.5f+.5f*std::cos(R.Stroke());
        Wrist=Mix(Wrist,{S*(.132f+.31f*Out),1.177f+.561f*Extend,.25f+.064f*Out},R.Swim());
        Fingers=Mix(Fingers,{S*(.66f*Out-.24f),.13f+.78f*Extend,.58f},R.Swim());
        Back=Mix(Back,{.72f,.16f*S,.26f*S},R.Swim());
        Arm(B,S,Wrist,Fingers,Back,.15f*(1.f-Palm)*(1.f-Reach),-.61f);
        // Не влияем на хват и момент отрыва от поручня.
        const float Loose=Ease(R.T,1.16,1.65)*(1.f-Ease(T,-1.55,-1.14));
        PosadkaBridgeWrist::GuideWrist(B,S,.58f*(Loose+Reach));
    }
}

inline void Swim(float* B,float Pitch)
{
    if (Pitch<=0.f) return;
    const auto H=Get(B,0).Point({0,.94f,0});
    const float C=std::cos(Pitch),S=std::sin(Pitch);
    for (int K=0;K<25;++K)
    {
        float* M=B+12*K;
        for (int I=0;I<4;++I)
        {
            const float Y=M[I+4],Z=M[I+8];
            M[I+4]=Y*C-Z*S;M[I+8]=Y*S+Z*C;
        }
        M[7]+=H.Y*(1.f-C)+H.Z*S;
        M[11]+=H.Z*(1.f-C)-H.Y*S;
    }
}

inline float Join(const Take& V,const Route& R,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* B,float Lids)
{
    if (R.T>=1.73) return Lids;
    float Old[27*12]{};
    const float Before=PosadkaStairs::Pose(JoinKey(V),R.Friend,Gait,Rig,Old);
    const float W=Ease(R.T,1.16,1.73);
    // Таз поднимается из приседа. Смешивание углов колена само по
    // себе перемещало пятку, поэтому после смешивания решаем ноги
    // к тем же целям в мире, интерполируя лишь высоту подошвы.
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        const Vec Ankle{.095f*S,.08f,0};
        Feet[J]=R.Foot(S,Toes[J],Yaw[J]);
        const auto Was=Get(Old,15+J*4);
        Feet[J].Y=Mix(Was.Point(Ankle),Get(B,15+J*4).Point(Ankle),W).Y;
        const auto Dir=Was.Rotate({0,0,1});
        Toes[J]=Toes[J]*W-(1.f-W)*std::asin(std::clamp(Dir.Y,-1.f,1.f));
    }
    constexpr int Parent[]={-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19,8,12,7,11};
    constexpr Vec Bind[]={
        {0,.94f,0},{0,1.06f,0},{0,1.22f,0},{0,1.49f,-.005f},{0,1.57f,.007f},
        {.1803f,1.383f,-.005f},{.1803f,1.093f,-.005f},{.1803f,.838f,-.005f},{.1783f,.723f,-.0027f},
        {-.1803f,1.383f,-.005f},{-.1803f,1.093f,-.005f},{-.1803f,.838f,-.005f},{-.1783f,.723f,-.0027f},
        {.095f,.94f,0},{.095f,.50f,0},{.095f,.08f,0},{.095f,.035f,.12f},
        {-.095f,.94f,0},{-.095f,.50f,0},{-.095f,.08f,0},{-.095f,.035f,.12f},
        {.1673f,.6914f,-.0081f},{-.1673f,.6914f,-.0081f},{.1463f,.7826f,.0413f},{-.1463f,.7826f,.0413f}
    };
    for (int I=0;I<25;++I)
    {
        const auto Now=Get(B,I),Was=Get(Old,I);
        const Vec Origin=I ? Get(B,Parent[I]).Point(Bind[I]):Mix(Was.Point(Bind[I]),Now.Point(Bind[I]),W);
        Axes::Read(Now).BlendFrom(Axes::Read(Was),W).Put(B,I,Bind[I],Origin);
    }
    PlaceShins(R,B,Feet,Toes,Yaw);
    BlendEyes(Rig,Old,B,W);
    return Before+(Lids-Before)*W;
}
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    if (V.WaveTime()<=1.16) return PosadkaStairs::Pose(V,Friend,Gait,Rig,Bones);
    using namespace Motion;
    const Route R(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=.89f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.174f*F.Glance;
    const float Bow=.054f+.33f*R.Search()+.79f*Pulse(R.Air,-1.04,-.48,.06,.61)+.224f*Pulse(R.Air,-.43,-.1,.024,.33);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(R,Bones);
    PosadkaFirst::Bow(Bones,Bow);
    const float Airborne=Ease(R.Air,-.55,-.39);
    if (Airborne<1.f)
    {
        const float Offset=PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
        for (int K=0;K<25;++K) Bones[12*K+7]-=Airborne*Offset;
    }
    Arms(R,Bones);
    Swim(Bones,R.SwimPitch());
    auto Next=V;
    Next.T+=.132;
    Next.Clock+=.132;
    const auto Eyes=Face(Next,Friend);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.28f*F.Glance+Eyes.Glance-F.Glance,-.29f,.29f);
    Layer.EyePitch=std::clamp(.36f*F.Pitch+Eyes.Pitch-F.Pitch,-.21f,.17f);
    const float Watch=R.Search();
    if (Watch>0.f)
    {
        // Обе сферы в системе головы. На последних метрах падения
        // угол до места входа быстро меняется, удерживаем точку на воде.
        const auto Head=Get(Bones,4);
        const auto Focus=PosadkaFirst::Local(R.Position(),{90.f,509.32f,-635.f})+
            Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f)*(-1);
        const auto Ax=Axes::Read(Head);
        const float X=Focus.Dot(Ax.X),Y=Focus.Dot(Ax.Y),Z=Focus.Dot(Ax.Z);
        const float Yaw=std::clamp(std::atan2(-X,Z),-.39f,.39f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.32f,.24f);
        Layer.EyeYaw+=Watch*(Yaw-Layer.EyeYaw);
        Layer.EyePitch+=Watch*(Pitch-Layer.EyePitch);
        Layer.Closed*=1.f-Watch;
    }
    Layer.Gaze(Rig,Bones,2.f);
    const float Blink=std::max(Layer.Closed,Pulse(R.Wet,-.173,-.02,R.Lost ? 7.:1.39,R.Lost ? 8.:1.67));
    const auto Lids=Join(V,R,Gait,Rig,Bones,Blink);
    if (R.T<1.73) PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    return Lids;
}
}
