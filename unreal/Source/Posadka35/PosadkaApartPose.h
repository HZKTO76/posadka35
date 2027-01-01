// №93. Расставание. На обеих площадках +X ведёт вдоль оцепления.
// Координаты мира в см UE, анатомические ориентиры в метрах P35H.
#pragma once
#include "PosadkaRushPose.h"
#include "PosadkaSurfPose.h"

namespace PosadkaApart
{
using PosadkaSummit::Take;
using PosadkaFirst::Mark;
inline constexpr double Shot=PosadkaRush::FirstHit;
namespace Motion
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Place;
using PosadkaTerms::Players::Mix;
using PosadkaTerms::Players::Rad;
using PosadkaClash::Acting::Pulse;
using PosadkaClash::Acting::Ease;

// В эпизоде прикрытия Царёв выбегает на свет. Сохраняем финальную
// позу на девятой секунде, хотя собственная сцена «Прорыва» длиннее.
inline Take CoverKey(const Take& V)
{
    auto Q=V;
    Q.T=V.ApartTime();
    Q.Now=PosadkaSummit::Phase::Wave;
    return Q;
}

struct Path
{
    bool Friend,Wait,Cover;
    double T,Start,Period,Steps,End;
    PosadkaStairs::Movement::Route First;
    Mark Begin;
    Path(const Take& V,bool U):Friend(U),Wait(U && V.Pick==1),Cover(V.Pick==2),
        T(V.ApartTime()),Start(!U ? 2.24:Cover ? 5.26:3.50),Period(!U ? .47:Cover ? .36:.54),
        Steps(Wait ? 0.:std::max(0.,(T-Start)/Period)),End((9.-Start)/Period),
        First(PosadkaRush::Movement::Run(V,U).Lead(1.62)),Begin(First.At(First.Step)) {}

    // Плавный разгон в долях шага, затем идём до обреза кадра.
    double Length(double N) const
    {
        const double Ramp=Friend ? 1.84:.62;
        N=std::max(0.,N-(Friend ? 2.11:0.));
        return N<Ramp ? N*N/(2.*Ramp):N-.5*Ramp;
    }
    Mark At(double N) const
    {
        const float D=float(Length(N)/Length(End));
        if (Friend)
        {
            const float A=Ease(N,0.,3.77);
            return {-245.f*D,-47.f-13.f*A-12.f*std::sin(3.14159265f*A),0.f,9.f-189.f*A};
        }
        const float Turn=Ease(N,0.,2.24);
        return {Begin.X+(807.f-Begin.X)*D,Begin.Y+(86.f-Begin.Y)*Ease(D,0.,.59),0.f,
            Begin.Yaw*(1.f-Turn)+7.f*Pulse(D,0.,.13,.44,.62)};
    }
    float Jump() const {return Cover ? Pulse(T-Shot,.042,.197,.24,.58):0.f;}
    float Walk() const {return Ease(Steps,0.,Friend ? 3.21:1.18);}
    float Swing() const
    {
        return (Friend ? -1.f:1.f)*Walk()*std::cos(float(Steps)*3.14159265f);
    }
    // Пятка и направление подошвы остаются в мире до начала переноса.
    // На развороте Утюг переставляет сначала левую ногу, затем правую.
    Vec Foot(float S,float& Toe,float& Yaw) const
    {
        const int Odd=(S>0.f)==Friend ? 1:0;
        const int Prev=2*int(std::floor(.5*(Steps-Odd)))+Odd;
        const float W=Ease(Steps,Prev+1.,Prev+2.);
        const float Lift=4.f*W*(1.f-W);
        const auto Plant=[&](int I,float& Heading)
        {
            if (I<=0)
            {
                float Pitch=0.f;
                Heading=Begin.Yaw;
                return Place(Begin,First.Ankle(S,Pitch));
            }
            // На девятом шаге носок остаётся перед водостоком,
            // на десятом пятка уже за решёткой. На повороте носки разведены.
            const double Offset=Friend ? .42:I==9 ? .49:I==10 ? .78:.55;
            const auto M=At(I+Offset);
            Heading=M.Yaw-(Friend && I<=2 ? 24.f*S:0.f);
            return Place(M,{S*(Friend && I<=3 ? .169f:.106f),Friend ? .0878f:.0914f,0.f});
        };
        float A=0.f,B=0.f;
        const auto From=Plant(Prev,A),To=Plant(Prev+2,B);
        Vec World=Mix(From,To,W);
        const auto M=At(Steps);
        World.Z+=Lift*(7.f+2.78f*Walk());
        Toe=Lift*(.42f-.61f*W);
        Yaw=(A+(B-A)*W-M.Yaw)*Rad;
        return PosadkaFirst::Local(M,World);
    }
};
}

inline Mark Where(const Take& V,bool Friend)
{
    const Motion::Path R(V,Friend);
    if (R.Cover && !Friend) return PosadkaRush::Where(Motion::CoverKey(V),false);
    if (R.T<=1.62) return PosadkaStairs::Where(V,Friend);
    return R.At(R.Steps);
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Motion;
    const Path R(V,Friend);
    if (R.T<=1.16) return PosadkaStairs::Face(V,Friend);
    if (R.Cover && !Friend) return PosadkaRush::Face(CoverKey(V),false);
    const float Look=Pulse(R.T,1.21,1.83,2.11,Friend ? 3.68:2.74);
    const float Nod=V.Pick==3 ? Pulse(R.T-(Friend ? .36:0.),1.96,2.18,2.22,2.57):0.f;
    const float After=R.Wait ? Ease(R.T,3.93,5.48):0.f;
    const float Shock=R.Jump();
    const float Search=R.Cover ? Pulse(R.T,3.3,4.36,5.38,6.02):0.f;
    const float Turn=Friend ? Pulse(R.Steps,-.2,.68,1.56,3.82):0.f;
    const float Back=Friend ? Pulse(R.Steps,4.83,5.88,6.31,8.39):0.f;
    const float Breath=std::sin(float(std::fmod(V.Clock,2512.)*1.86));
    PosadkaFace::Cue F;
    F.Glance=(Friend ? .88f:-.75f)*Look-.32f*After+.236f*Search-.92f*Turn-.84f*Back;
    F.Pitch=.021f-.165f*Nod-.14f*After+.09f*Search-.28f*Shock-.083f*Back;
    F.Brow=-.23f+.18f*Look+.39f*Search+.45f*Shock+.097f*Back;
    F.Tension=.53f+.27f*Search+.14f*Shock+.14f*R.Walk();
    F.Downturn=(Friend ? .74f:.24f)+.18f*After;
    F.Squint=.16f+.28f*Shock+.09f*R.Walk()-.06f*Search;
    F.Jaw=.034f+.019f*Breath+.071f*Search+.139f*Shock+.039f*R.Walk();
    if (R.T<1.73)
    {
        const auto A=PosadkaStairs::Face(PosadkaSurf::Motion::JoinKey(V),Friend);
        const float W=Ease(R.T,1.16,1.73);
        for (auto Field:{&PosadkaFace::Cue::Glance,&PosadkaFace::Cue::Pitch,&PosadkaFace::Cue::Brow,
             &PosadkaFace::Cue::Tension,&PosadkaFace::Cue::Squint,&PosadkaFace::Cue::Downturn,
             &PosadkaFace::Cue::Jaw,&PosadkaFace::Cue::Smile,&PosadkaFace::Cue::Round})
            F.*Field=A.*Field+(F.*Field-A.*Field)*W;
    }
    return F;
}

namespace Motion
{
inline void Leg(float* B,int J,Vec Foot,Axes Boot,Vec Pole)
{
    const int K=13+4*J;
    const float S=J ? -1.f:1.f;
    const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
    const auto Start=Get(B,0).Point(Base);
    const auto Delta=Foot+Start*(-1);
    const auto Axis=Delta.Unit();
    const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
    const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.859f);
    const float Length=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
    const auto Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.44f*.44f-Length*Length));
    const auto Lower=Axis*D+Upper*(-1);
    const auto Hinge=Cross(Upper,Lower).Unit();
    const auto H=Axes::Aim(Upper,Hinge).Put(B,K,Base,Start);
    const auto L=Axes::Aim(Lower,Hinge).Put(B,K+1,Knee,H.Point(Knee));
    Boot.Put(B,K+2,Ankle,L.Point(Ankle));
    std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
}

// Решение от таза до опорной лодыжки по длинам штатного скелета.
// При смене направления разворачиваем ботинки вместе с перестановкой ног.
inline void Legs(const Path& R,float* B)
{
    const float Wave=std::sin(float(R.Steps)*3.14159265f),W=R.Walk();
    const float Shock=R.Jump();
    const float Duck=R.Cover ? .19f*(1.f-Ease(R.T,1.43,2.34)):0.f;
    Vec Hip{(R.Friend ? -.021f:.021f)*Wave,.924f-.031f*W-.021f*Wave*Wave-.109f*Shock-Duck,-.06f*Shock-.24f*Duck};
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Foot(S,Toes[J],Yaw[J]);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,.851f*.851f-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[K*12+3]+=Shift.X;B[K*12+7]+=Shift.Y;B[K*12+11]+=Shift.Z;
    }
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        const float C=std::cos(Yaw[J]),A=std::sin(Yaw[J]);
        const float P=std::cos(Toes[J]),Q=std::sin(Toes[J]);
        const Axes Boot{{C,0,A},{-A*Q,P,C*Q},{-A*P,-Q,C*P}};
        Leg(B,J,Feet[J],Boot,{.14f*S-.55f*A,0,.45f+.55f*C});
    }
}

inline void Hands(const Path& R,float* B)
{
    const float Swing=R.Swing();
    for (float S:{1.f,-1.f})
    {
        Vec Wrist{S*.257f,.91f+.084f*Swing*Swing,.085f+.237f*Swing*S};
        Vec Fingers{-.13f*S,-.92f,.31f+.32f*S*Swing},Back{1.f,.17f*S,.095f*S};
        float Fold=.23f;
        if (R.Wait)
        {
            // Проводив друга взглядом, Утюг вновь показывает ладони.
            const float W=1.f-Pulse(R.T,1.28,2.47,3.62,5.62);
            const float ReachOut=S<0.f ? Pulse(R.T,1.36,1.91,2.29,3.23):0.f;
            Wrist=Mix(Wrist,{S*.298f,1.456f+.032f*S,.29f},W);
            Wrist=Mix(Wrist,{-.341f,1.24f,.406f},ReachOut);
            Fingers=Mix(Mix(Fingers,{.13f*S,.94f,.18f},W),{-.39f,.26f,.84f},ReachOut);
            Back=Mix(Back,{.12f,-.18f,-S},W);
            Fold*=1.f-W;
        }
        else if (R.Cover)
        {
            // Утюг тянется вслед, пригибается на звук выстрела.
            const float ReachOut=S<0.f ? Pulse(R.T,1.36,2.04,3.01,4.33):0.f;
            const float Flinch=Pulse(R.T-Shot,.05,.24,.35,.89);
            Wrist=Mix(Wrist,{-.177f,1.17f,.456f},ReachOut);
            Fingers=Mix(Fingers,{-.18f,.14f,.89f},ReachOut);
            Wrist=Mix(Wrist,{S*.219f,1.3f+.072f*S,.234f},Flinch);
            Fingers=Mix(Fingers,{-.46f*S,.71f,.56f},Flinch);
            Fold+=.33f*Flinch;
        }
        else
        {
            // Последний жест в сторону другой дороги.
            const float Out=(S>0.f)==R.Friend ? Pulse(R.T,R.Friend ? 1.76:1.22,
                R.Friend ? 2.24:1.85,R.Friend ? 2.76:2.13,R.Friend ? 3.48:2.74):0.f;
            Wrist=Mix(Wrist,{.376f*S,1.232f,.349f},Out);
            Fingers=Mix(Fingers,{.69f*S,.02f,.74f},Out);
            Back=Mix(Back,{.55f,.74f,-.26f*S},Out);
            Fold*=1.f-Out;
        }
        Arm(B,S,Wrist,Fingers,Back,Fold,-.67f);
    }
}

// После первого удара плечом вес переходит с локтя на бок.
inline void Settle(double Age,const PosadkaRig::Model& Rig,float* B)
{
    if (Age<=1.04) return;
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
        const auto Rot=[&](Vec P){return Vec{P.X,C*P.Y-S*P.Z,S*P.Y+C*P.Z};};
        Set(I,I-1,{0,I==1 ? 1.06f:1.22f,0},{Rot(A.X),Rot(A.Y),Rot(A.Z)});
    }
    for (int I:{3,4})
    {
        const auto A=Axes::Read(Get(B,I));
        const float Turn=I==3 ? .82f:.88f;
        const float C=std::cos(Turn),S=std::sin(Turn);
        const auto Rot=[&](Vec P){return Vec{C*P.X-S*P.Y,S*P.X+C*P.Y,P.Z};};
        Set(I,I-1,I==3 ? Vec{0,1.49f,-.005f}:Vec{0,1.57f,.007f},{Rot(A.X),Rot(A.Y),Rot(A.Z)});
    }
    for (float S:{1.f,-1.f})
    {
        const bool Top=S>0.f;
        const int K=Top ? 13:17;
        const float X=.095f*S;
        const Vec Side{0,1,0};
        Set(K,0,{X,.94f,0},Axes::Aim(Top ? Vec{.68f,-.29f,.75f}:Vec{1.f,-.109f,.25f},Side));
        Set(K+1,K,{X,.50f,0},Axes::Aim(Top ? Vec{.94f,-.343f,-.32f}:Vec{1.f,-.023f,-.19f},Side));
        Set(K+2,K+1,{X,.08f,0},Axes::Aim({1.f,0,-.26f},Side));
        std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
        const int A=Top ? 5:9;
        const float H=.1803f*S;
        Set(A,2,{H,1.383f,-.005f},Axes::Aim(Top ? Vec{.85f,-.38f,.69f}:Vec{.08f,.111f,1.f},Side));
        Set(A+1,A,{H,1.093f,-.005f},Axes::Aim(Top ? Vec{.16f,-.811f,.83f}:Vec{-.93f,-.15f,.40f},Side));
        const auto Palm=Axes::Aim(Top ? Vec{-.76f,-.14f,.71f}:Vec{-.98f,-.159f,.14f},Side);
        Set(A+2,A+1,{H,.838f,-.005f},Palm);
        Set(A+3,A+2,{S*.1783f,.723f,-.0027f},Palm);
        Set(Top ? 21:22,A+3,{S*.1673f,.6914f,-.0081f},Palm);
        Set(Top ? 23:24,A+2,{S*.1463f,.7826f,.0413f},Palm);
    }
    float Low=2.f;
    for (int Part:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
        for (const auto& J:Rig.Parts[Part].Rest)
            Low=std::min(Low,PosadkaRig::Bone(B,J).Point(J.P).Y);
    for (int K=0;K<25;++K) B[K*12+7]-=Low;
}

inline float CoverPose(const Take& V,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* B)
{
    const auto Q=CoverKey(V);
    const auto Lids=PosadkaRush::Pose(Q,false,Gait,Rig,B);
    // Перед решёткой седьмой беговой шаг короче на восемь см.
    // Переходим на новую точку только в полёте, на опоре она неподвижна.
    const PosadkaRush::Movement::Run Run(Q,false);
    const float Shorten=Pulse(Run.Step,5.73,6.84,7.73,8.3);
    if (Shorten>0.f)
    {
        const auto L=Get(B,15),R=Get(B,19);
        const float Low=.039f*Pulse(Run.Step,6.92,7.59,7.9,8.28);
        for (int K=0;K<25;++K) B[K*12+7]-=Low;
        Leg(B,0,L.Point({.095f,.08f,0}),Axes::Read(L),{.14f,0,1});
        Leg(B,1,R.Point({-.095f,.08f,0})+Vec{0,0,-.084f*Shorten},Axes::Read(R),{-.14f,0,1});
        PosadkaFooting::Align(Rig,B,Pulse(Run.Step-std::floor(Run.Step),.73,.81,.93,1.),0.f,0.f);
    }
    // Левая рука взмывает над головой. Привлечь внимание, затем
    // распрямить вторую руку и перейти к полному беговому размаху.
    for (float S:{1.f,-1.f})
    {
        const float W=S>0.f ? Pulse(Q.T,1.37,2.07,2.71,3.52):Pulse(Q.T,1.62,2.28,2.52,3.14);
        if (W<=0.f) continue;
        const float Wave=std::sin(float((Q.T-1.59)*7.69));
        Reach(B,S,{S*(.331f+.062f*Wave),S>0.f ? 1.733f:1.489f,.216f},
            {.17f*S,.94f,.24f},{.17f,-.16f,-S},W,-.59f);
    }
    Settle(Q.T-Shot,Rig,B);
    return Lids;
}
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Motion;
    const Path R(V,Friend);
    if (R.T<=1.16) return PosadkaStairs::Pose(V,Friend,Gait,Rig,Bones);
    float Lids;
    if (R.Cover && !Friend) Lids=CoverPose(V,Gait,Rig,Bones);
    else
    {
        const float Clock=float(std::fmod(V.Clock,2512.));
        auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
        const auto F=Face(V,Friend);
        auto& P=Layer.Posture;
        P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;
        P.Shoulders=.178f*F.Glance+.145f*R.Swing();
        Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
        Legs(R,Bones);
        PosadkaFirst::Bow(Bones,.051f+.072f*R.Walk()+.164f*R.Jump()+
            (R.Cover ? .19f*(1.f-Ease(R.T,1.43,2.34)):0.f));
        PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
        Hands(R,Bones);
        auto Next=V;
        Next.T+=.133;Next.Clock+=.133;
        const auto Eyes=Face(Next,Friend);
        Layer.Clock=0.f;
        Layer.EyeYaw=std::clamp(.28f*F.Glance+Eyes.Glance-F.Glance,-.29f,.29f);
        Layer.EyePitch=std::clamp(.38f*F.Pitch+Eyes.Pitch-F.Pitch,-.19f,.15f);
        Layer.Gaze(Rig,Bones,2.f);
        Lids=std::max(Layer.Closed,R.Cover ? Pulse(R.T-Shot,.041,.091,.16,.29):0.f);
    }
    if (R.T<1.73)
    {
        // Сохраняем вариант ответа, включая наклон Утюга и положение кистей.
        // Первый шаг доводим до опоры независимо от смены верхней позы.
        const PosadkaSurf::Motion::Route Key(V,Friend);
        Lids=PosadkaSurf::Motion::Join(V,Key,Gait,Rig,Bones,Lids);
        if (!Friend)
        {
            const PosadkaRush::Movement::Run Run(V,false);
            PosadkaStairs::Movement::Legs(Run.Lead(R.T),Bones);
        }
        PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    }
    return Lids;
}
}
