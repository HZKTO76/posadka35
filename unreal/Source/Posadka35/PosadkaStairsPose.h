// №93. Перед портиком башни. +X от дверей к капитану, координаты в см.
// На входе тот же хват диска, что за столом. Оружие и кисть взяты из №92.
#pragma once
#include "PosadkaCrossPose.h"
#include "PosadkaTermsPose.h"

namespace PosadkaStairs
{
using PosadkaSummit::Take;
using PosadkaFirst::Mark;
using PosadkaFirst::Point;

namespace Movement
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Place;
using PosadkaTerms::Players::Mix;
using PosadkaTerms::Players::Rad;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;
inline Take Previous(const Take& V)
{
    auto Q=V;
    Q.Now=PosadkaSummit::Phase::Answer;
    Q.T=6.;
    return Q;
}

// Отрезок от центра лодыжки до края подошвы. При перекате смещаем
// лодыжку вдоль оси обуви, оставляя на месте точку опоры. Размеры в м.
inline float RollDistance(float Pitch,bool PushOff)
{
    const float Edge=PushOff ? .135f:-.06f;
    return .08f*std::sin(Pitch)+Edge*(1.f-std::cos(Pitch));
}

struct Route
{
    double T,Hit,Step;
    bool Friend,Hide;
    int Count;
    Route(const Take& V,bool U):T(V.StairsTime()),Hit(T-(U ? 6.2:4.6)),
        Step(0.),Friend(U),Hide(U && V.Pick==2),Count(U ? 3:4)
    {
        if (Hide) Hit=-4.;
        else Step=std::clamp((T-(U ? 1.66:.94))/(U ? .67:.68),0.,double(Count));
    }
    Mark At(double N) const
    {
        const float D=PosadkaTerms::Players::Distance(N,Count);
        return Friend ? Mark{91.f*D,-47.f-13.f*D,0.f,9.f+2.3f*D}:
            Mark{136.f*D,47.f+11.f*D,0.f,-11.f*D};
    }
    float Jolt() const {return Pulse(Hit,.018,.14,.18,.46);}
    float Rest() const {return Ease(Hit,.68,1.47);}
    float Flinch() const {return Friend ? Pulse(T,4.66,4.83,4.93,5.17):0.f;}
    float Duck() const {return Hide ? Ease(T,.49,1.49)*(.94f+.15f*Flinch()-.15f*Ease(T,5.6,8.2)):0.f;}
    Vec Ankle(float S,float& Toe,float* Yaw=nullptr,bool RollSole=false) const
    {
        // Опорная пятка стоит в координатах двора до второго касания другой ноги.
        const auto Contact=[&](int I){return At(I<=0 ? 0.:I>=Count-1 ? Count:I+.5);};
        const auto Plant=[&](int I)
        {
            const auto M=Contact(I);
            return Place(M,{.137f*S,Friend ? .0878f:.0914f,0.f});
        };
        const int Parity=S<0.f ? 0:1;
        const int Prev=2*int(std::floor((Step-Parity)*.5))+Parity;
        const float A=Ease(Step,Prev+1,Prev+2);
        const float Lift=A*(1.f-A)*4.f;
        // У пятки и носка ещё есть контакт, сначала снимаем вес.
        const float Edge=std::min(A,1.f-A);
        const float Shift=Edge*Ease(Edge,.018,.09);
        const float Swing=RollSole ? (A<.5f ? Shift:1.f-Shift):A;
        Vec P=Mix(Plant(Prev),Plant(Prev+2),Swing);
        P.Z+=9.4f*Lift;
        Vec Foot=PosadkaFirst::Local(At(Step),P);
        const float Kneel=Ease(Hit,.11,.63);
        // При развороте таза на опоре сохраняем направление всей подошвы.
        // Меняем курс обуви в воздухе, до касания следующей пяткой.
        const float From=Contact(Prev).Yaw,To=Contact(Prev+2).Yaw;
        const float Angle=(At(Step).Yaw-(From+Swing*(To-From)))*Rad*(1.f-Kneel);
        if (Yaw) *Yaw=Angle;
        Toe=Lift*(.42f-.61f*A)+Kneel*(1.037f-.165f*S);
        const float Roll=RollSole ? RollDistance(Toe,A<.5f)*
            (1.f-Ease(Edge,.026,.1))*(1.f-Kneel):0.f;
        Foot.X+=Roll*std::sin(Angle);
        Foot.Z+=Roll*std::cos(Angle);
        return Mix(Foot,{.127f*S,.09f,-.14f+S*.059f},Kneel);
    }
};

inline float Raise(double T,bool Friend)
{
    return Friend ? Ease(T,3.83,5.19):Ease(T,1.83,3.85);
}
inline float Kick(double T,bool Friend)
{
    return Friend ? Pulse(T,5.35,5.42,5.44,5.73):0.f;
}
inline Mark Hold(const Take& V,bool Friend,double T)
{
    const Route R(V,Friend);
    const auto M=R.At(R.Step);
    const float A=Raise(T,Friend),K=Kick(T,Friend);
    const float Draw=Pulse(T,Friend ? 3.83:1.83,Friend ? 4.18:2.29,Friend ? 4.29:2.52,Friend ? 4.71:3.11);
    const float Recoil=Ease(T-(Friend ? 6.2:4.6),.018,.139);
    const Vec Hand{-.232f+.123f*A-.029f*Draw,.89f+.534f*A+.032f*Draw+.044f*K,
        .067f+.491f*A+.122f*Draw-.046f*K-.128f*Recoil};
    const auto P=Place(M,Hand);
    const float Aim=std::atan2(-P.Y,391.f-P.X)/Rad;
    return {P.X,P.Y,P.Z,M.Yaw+A*(Aim-M.Yaw)};
}
inline double SinceRelease(const Take& V,bool Friend){return V.StairsTime()-(Friend ? 6.35:4.75);}
}

inline Mark Where(const Take& V,bool Friend)
{
    const Movement::Route R(V,Friend);
    return R.At(R.Step);
}

inline Point DiskPlace(const Take& V)
{
    const double S=V.StairsTime()-.40;
    if (S<=0.) return PosadkaCross::DiskPlace(V);
    auto Q=V;
    Q.Clock-=S;
    const auto Start=PosadkaCross::DiskPlace(Q);
    // Соскальзывает с подставленной руки, удар задними винтами о плиту,
    // один низкий отскок и короткое скольжение по мокрому граниту.
    const double First=std::sqrt(Start.Z/490.5);
    const double After=std::max(0.,S-First);
    const double Drag=std::max(0.,1.-After/.114);
    const double D=std::min(S/First,1.)+.117*(1.-Drag*Drag);
    return {Start.X+2.83*D,Start.Y+(7.-Start.Y)*D,
        std::max(0.,Start.Z-490.5*S*S)+490.5*After*std::max(0.,.114-After)};
}

inline bool Armed(const Take& V,bool Friend)
{
    return V.StairsTime()>=1.22 && (Friend ? V.Pick==3:V.Pick!=1);
}
inline float Tilt(const Take& V,bool Friend)
{
    using namespace Movement;
    return (-71.f+67.f*Raise(V.StairsTime(),Friend)+14.f*Kick(V.StairsTime(),Friend))*
        (1.f-Ease(SinceRelease(V,Friend),0.,.52));
}
inline float Roll(const Take& V,bool Friend)
{
    return (Friend ? -90.f:90.f)*Movement::Ease(Movement::SinceRelease(V,Friend),0.,.526);
}
inline Mark Grip(const Take& V,bool Friend)
{
    using namespace Movement;
    const double S=SinceRelease(V,Friend);
    auto G=Hold(V,Friend,V.StairsTime()-std::max(0.,S));
    if (S<=0.) return G;
    const double Impact=std::sqrt((G.Z-1.82)/490.5);
    const double After=std::max(0.,S-Impact);
    const double Drag=std::max(0.,1.-After/.28);
    const float D=float(std::min(S,Impact)+.14*(1.-Drag*Drag));
    const float Side=Friend ? -1.f:1.f;
    G.X+=127.f*D;
    G.Y+=Side*46.f*D;
    G.Yaw+=Side*78.f*D;
    G.Z=float(std::max(1.82,G.Z-490.5*S*S)+490.5*After*std::max(0.,.089-After));
    return G;
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Movement;
    const Route R(V,Friend);
    const auto Open=PosadkaCross::Face(Previous(V),Friend);
    const float A=Ease(R.T,0.,.71);
    const float Breath=std::sin(float(std::fmod(V.Clock,2512.)*1.64)+(Friend ? .86f:0.f));
    const float SeeDisk=Pulse(R.T,.03,.42,.67,1.26);
    const float Check=Friend ? Pulse(R.T,1.23,1.98,2.51,3.57):Pulse(R.T,1.32,1.91,2.26,3.13);
    const float Watch=R.Hide ? Ease(R.T,4.66,5.22):Friend ? Pulse(R.T,4.64,4.82,4.91,5.24):0.f;
    const float Jolt=R.Jolt(),Fear=R.Flinch(),Rest=R.Rest();
    const float Brace=Friend && V.Pick==3 ? Pulse(R.T,4.88,5.25,5.48,6.14):0.f;
    PosadkaFace::Cue F;
    F.Glance=(.019f*Breath+(Friend ? .86f:-.71f)*Check+(Friend ? .72f:-.12f)*SeeDisk+
        (R.Hide ? .38f:.67f)*Watch)*(1.f-Rest);
    F.Pitch=.028f-.132f*Brace+.34f*R.Duck()-.27f*Watch-(Friend ? .24f:.52f)*SeeDisk+.137f*Jolt-.21f*Rest;
    F.Brow=(-.25f-.27f*Brace+.19f*Check+.58f*Watch+.43f*Jolt+.15f*Fear)*(1.f-Rest);
    F.Tension=(.54f+.22f*Brace+.24f*Jolt+.28f*Watch+.14f*R.Duck())*(1.f-Rest);
    F.Squint=.161f+.24f*Brace+.25f*Fear+.19f*Jolt-.09f*Watch;
    F.Downturn=(Friend ? .74f:.24f)+.15f*Watch;
    F.Jaw=.035f+.019f*Breath*(1.f-Rest)+.26f*Jolt+.29f*Watch+.11f*Rest;
    if (V.Speak().Actor==int(Friend))
        PosadkaFace::Say(F,V.Speak().Text,float(std::fmod(V.T,3.)),PosadkaSummit::LimitMs*.001f);
    for (auto Field:{&PosadkaFace::Cue::Glance,&PosadkaFace::Cue::Pitch,&PosadkaFace::Cue::Brow,
         &PosadkaFace::Cue::Tension,&PosadkaFace::Cue::Squint,&PosadkaFace::Cue::Downturn,
         &PosadkaFace::Cue::Jaw,&PosadkaFace::Cue::Smile,&PosadkaFace::Cue::Round})
        F.*Field=Open.*Field+(F.*Field-Open.*Field)*A;
    return F;
}

namespace Movement
{
// Подбор высоты таза по текущей опоре, затем решение двух звеньев
// от бедра до лодыжки, как в проходе по крыше.
inline void Legs(const Route& R,float* B)
{
    const float Wave=std::sin(float(R.Step)*3.14159265f);
    const float Fall=Ease(R.Hit,.084,.56),Duck=R.Duck();
    Vec Hip{-.026f*Wave,.924f-.017f*Wave*Wave-.47f*Fall-.365f*Duck-.073f*R.Flinch(),
        -.115f*Duck-.047f*R.Jolt()};
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Ankle(S,Toes[J],&Yaw[J]);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        // Сохраняем сантиметр сгиба на длинном шаге. Иначе колено
        // распрямляется рывком и утягивает взвешенные вершины пятки.
        constexpr float Reach=.85f;
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,Reach*Reach-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[K*12+3]+=Shift.X;B[K*12+7]+=Shift.Y;B[K*12+11]+=Shift.Z;
    }
    for (int J:{0,1})
    {
        const int K=13+4*J;
        const float S=J ? -1.f:1.f;
        const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
        const auto Start=Get(B,0).Point(Base);
        const auto Delta=Feet[J]+Start*(-1);
        const auto Axis=Delta.Unit();
        const Vec Pole{(.14f+.125f*Fall)*S,0,1};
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

inline void Hands(const Take& V,const Route& R,float* B)
{
    const bool U=R.Friend;
    const auto M=R.At(R.Step);
    const double T=R.T;
    const float Swing=std::cos(float(R.Step)*3.14159265f)*Pulse(R.Step,0.,.9,R.Count-.9,R.Count);
    const float Bow=R.Duck();
    const float Release=Ease(R.Hit,.15,.69);
    const float Fall=Ease(R.Hit,.081,.56);
    // Правая ведущая рука задаёт положение левой.
    for (float S:{-1.f,1.f})
    {
        Vec Wrist{S*.26f,.88f+.11f*Swing*Swing,.083f+.212f*Swing*S};
        Vec Fingers{-.17f*S,-.92f,.29f+.32f*S*Swing},Back{1.f,.17f*S,.095f*S};
        float Fold=.18f,Elbow=-.67f;
        if (V.Pick==1)
        {
            Wrist={S*.295f,1.452f+.028f*S+.017f*Swing,.274f+.026f*S*Swing};
            Fingers={.15f*S,.96f,.15f};
            Back={.16f,-.22f,-S};
            Fold=0.f;
        }
        else if (R.Hide)
        {
            const float Cover=Pulse(T,4.63,4.96,5.43,6.83);
            Wrist=Mix(Wrist,{.241f*S,.78f+.213f*Cover,.39f-.18f*Cover},Bow);
            Fingers=Mix(Fingers,{-.37f*S,.20f+.54f*Cover,.71f},Bow);
            Back=Mix(Back,{.69f,.43f*S,.18f*S},Bow);
        }
        else if (S<0.f)
        {
            // Система координат рукояти и изгиб пальцев, как у отбойника в №92.
            const auto G=Hold(V,U,std::min(T,U ? 6.35:4.75));
            const float Pitch=(-71.f+67.f*Raise(T,U)+14.f*Kick(T,U))*Rad;
            const float A=(G.Yaw-M.Yaw)*Rad;
            const Vec F{-std::sin(A)*std::cos(Pitch),std::sin(Pitch),std::cos(A)*std::cos(Pitch)};
            const Vec Side{std::cos(A),0,std::sin(A)};
            Wrist=PosadkaFirst::Local(M,{G.X,G.Y,G.Z})+F*(-.0492f)+Side*(-.04765f)+Cross(F,Side)*.007f;
            Fingers=F*.96377f+Side*(-.26673f);
            Back=Side;
            Fold=Ease(T,.94,1.22);
        }
        else
        {
            const float Ready=Raise(T,U);
            Wrist=Mix(Wrist,{.138f,1.17f,.331f},Ready);
            Fingers=Mix(Fingers,{-.53f,.39f,.87f},Ready);
            if (U)
            {
                // Сначала поворот головы к Царёву. Затем левая ладонь подходит
                // под правое предплечье и принимает отдачу вместе с ним.
                const float Brace=Ease(T,4.34,5.17)*(1.f-Ease(R.Hit,.01,.26));
                const auto Right=Get(B,10);
                const Vec Cuff=Right.Point({-.1803f,.941f,-.005f});
                const Vec Along=Right.Rotate({0,-1,0});
                const Vec Up=Cross(Along,{1,0,0}).Unit(),Across=Cross(Up,Along);
                Wrist=Mix(Wrist,Cuff+Across*.136f+Up*(-.132f),Brace);
                Wrist.Y-=.194f*Brace*(1.f-Brace);
                Fingers=Mix(Fingers,Across*(-1.f)+Up*(-.055f),Brace);
                Back=Mix(Back,Up*(-1.f),Brace);
                Fold+=.09f*Brace;
                Elbow-=.17f*Brace;
            }
        }
        const float Land=R.Friend ? -1.f:1.f;
        const float Drop=S<0.f && V.Pick!=1 ? Release:Ease(R.Hit,.061,.69);
        Wrist=Mix(Wrist,{-Land*.141f+.083f*S,.725f+.109f*S*Land,.356f+.099f*S*Land},Drop);
        Fingers=Mix(Fingers,{-.25f*S,-.61f,.71f},Drop);
        Back=Mix(Back,{1,0,0},Drop);
        Elbow+=(S*Land>0.f ? 1.68f:.71f)*Fall;
        Fold+=Drop*(.46f-.29f*R.Rest()-Fold);
        Arm(B,S,Wrist,Fingers,Back,Fold,Elbow);
        if (S<0.f && V.Pick!=1 && !R.Hide)
        {
            const auto Forearm=Get(B,10);
            const auto Axis=Axes::Read(Forearm);
            const float Turn=(U ? 1.33f:1.09f-.20f*Pulse(T,1.825,2.055,3.54,3.87))*(1.f-Drop);
            const Vec Bind{-.1803f,1.093f,-.005f};
            const Vec Across=Axis.X*std::cos(Turn)+Axis.Z*std::sin(Turn);
            Axes::Aim(Axis.Y*(-1),Across).Put(B,10,Bind,Forearm.Point(Bind));
        }
    }
}

// После первого контакта разворачиваем грудную клетку кверху.
// Каждое звено поворачивается на своём суставе вместе с потомками.
inline void Settle(const Route& R,float* B,float Sign)
{
    if (R.Hit<.70) return;
    const float Roll=Ease(R.Hit,.70,1.22),ArmOut=Ease(R.Hit,.79,1.31);
    const float Slack=Ease(R.Hit,.87,1.52);
    const auto Turn=[&](Vec Centre,int I,int J,float A,auto Member)
    {
        const float C=std::cos(A),S=std::sin(A);
        const float O[]{Centre.X,Centre.Y,Centre.Z};
        for (int K=1;K<25;++K) if (Member(K))
        {
            float* M=B+K*12;
            for (int L=0;L<4;++L)
            {
                const float DX=L==3 ? O[I]:0.f,DY=L==3 ? O[J]:0.f;
                const float X=M[I*4+L]-DX,Y=M[J*4+L]-DY;
                M[I*4+L]=DX+C*X-S*Y;M[J*4+L]=DY+S*X+C*Y;
            }
        }
    };
    const auto Chest=[](int K){return K<13 || K>=21;};
    Turn(Get(B,1).Point({0,1.06f,0}),2,0,Sign*(R.Friend ? .96f:1.03f)*Roll,Chest);
    Turn(Get(B,1).Point({0,1.06f,0}),0,1,Sign*(R.Friend ? .169f:.174f)*Roll,Chest);
    // Нижний локоть выходит из-под корпуса, верхняя рука догоняет грудь.
    const int High=R.Friend ? 9:5;
    const int Thumb=R.Friend ? 24:23;
    Turn(Get(B,High).Point({Sign*.1803f,1.383f,-.005f}),2,0,-Sign*.79f*Slack,
        [=](int K){return (K>=High && K<=High+3) || K==Thumb-2 || K==Thumb;});
    const int ArmId=R.Friend ? 5:9;
    const int LowerThumb=R.Friend ? 23:24;
    const auto Lower=[=](int K){return (K>=ArmId && K<=ArmId+3) || K==LowerThumb-2 || K==LowerThumb;};
    Turn(Get(B,ArmId).Point({-Sign*.1803f,1.383f,-.005f}),0,1,Sign*(R.Friend ? .17f:.18f)*ArmOut,Lower);
    Turn(Get(B,ArmId+1).Point({-Sign*.1803f,1.093f,-.005f}),2,0,-Sign*1.48f*ArmOut,
        [=](int K){return K>ArmId && Lower(K);});
    Turn(Get(B,3).Point({0,1.49f,-.005f}),0,1,Sign*(R.Friend ? .82f:.797f)*Slack,[](int K){return K==3 || K==4;});
    // Дальняя нога остаётся согнутой, ближняя распрямляется в колене.
    for (int K:{13,17})
    {
        const float Side=K==13 ? 1.f:-1.f;
        const bool Down=Side*Sign<0.f;
        const auto Thigh=[=](int I){return I>=K && I<=K+3;};
        const auto Shin=[=](int I){return I>K && I<=K+3;};
        const auto Hip=Get(B,K).Point({Side*.095f,.94f,0});
        Turn(Hip,1,2,(Down ? .56f:-.09f)*Slack,Thigh);
        Turn(Get(B,K+1).Point({Side*.095f,.5f,0}),1,2,(Down ? -.90f:-.51f)*Slack,Shin);
        Turn(Hip,0,1,Sign*(Down ? (R.Friend ? .28f:.252f):(R.Friend ? -.46f:-.52f))*Slack,Thigh);
        Turn(Get(B,K+1).Point({Side*.095f,.5f,0}),0,1,-Sign*(Down ? (R.Friend ? .55f:.56f):-.13f)*Slack,Shin);
        // Стопы уходят назад в разные стороны и не попадают на диск.
        if (Down) Turn(Hip,1,2,(R.Friend ? .53f:.27f)*Slack,Thigh);
    }
}

// После контакта коленей вес переходит на наружное плечо, ботинки
// разворачиваются вслед за тазом. Друзья падают в разные стороны.
inline void Fall(const Route& R,float* B,const PosadkaRig::Model& Rig)
{
    const float U=Ease(R.Hit,.21,1.20);
    if (U<=0.f) return;
    const float Sign=R.Friend ? -1.f:1.f;
    const float Angle=Sign*(U*1.58f-.052f*Pulse(R.Hit,1.16,1.26,1.29,1.48));
    const auto H=Get(B,0).Point({0,.94f,0});
    const float C=std::cos(Angle),S=std::sin(Angle);
    for (int K=0;K<25;++K)
    {
        auto* M=B+12*K;
        for (int I=0;I<4;++I)
        {
            const float X=M[I],Y=M[I+4];
            M[I]=X*C-Y*S;
            M[I+4]=X*S+Y*C;
        }
        M[3]+=H.X*(1.f-C)+H.Y*S-.138f*Sign*U;
        M[7]+=H.Y*(1.f-C)-H.X*S;
        M[11]-=.084f*U;
    }
    float Low=2.f;
    for (const auto& J:Rig.Parts[PosadkaRig::Body].Rest)
        Low=std::min(Low,PosadkaRig::Bone(B,J).Point(J.P).Y);
    for (int K=0;K<25;++K) B[K*12+7]-=Low;
}

// При отпускании кисти расходятся по вертикали. Сохраняем направление
// ладони и текущий сгиб фаланг, смещаем локоть по дуге плеча.
inline void FreeHand(float* B,float S,float Lift)
{
    if (Lift==0.f) return;
    const int K=S>0.f ? 5:9;
    const Vec Base{S*.1803f,1.383f,-.005f},Elbow{Base.X,1.093f,Base.Z},Wrist{Base.X,.838f,Base.Z};
    const auto Start=Get(B,2).Point(Base);
    const auto Old=Get(B,K+2).Point(Wrist);
    const auto Delta=Old+Vec{0,Lift,0}+Start*(-1);
    const auto Axis=Delta.Unit(),Pole=Get(B,K+1).Point(Elbow)+Start*(-1);
    const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
    const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.5449f);
    const float Length=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const auto Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.29f*.29f-Length*Length));
    const auto Lower=Axis*D+Upper*(-1);
    const auto A=Axes::Aim(Upper,Axes::Read(Get(B,K)).X).Put(B,K,Base,Start);
    const auto L=Axes::Aim(Lower,Axes::Read(Get(B,K+1)).X).Put(B,K+1,Elbow,A.Point(Elbow));
    const auto Shift=L.Point(Wrist)+Old*(-1);
    for (int I:{K+2,K+3,S>0.f ? 21:22,S>0.f ? 23:24})
    {
        B[I*12+3]+=Shift.X;
        B[I*12+7]+=Shift.Y;
        B[I*12+11]+=Shift.Z;
    }
}

// Сведение с последней позой выбора по поворотам, без растяжки костей.
// Сначала освобождаем ладонь под диском, затем отпускаем верхнюю кромку.
inline float Join(const Take& V,const Route& R,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* B,float Lids)
{
    if (R.T>=1.16) return Lids;
    float Old[27*12]{};
    const float Before=PosadkaCross::Pose(Previous(V),R.Friend,Gait,Rig,Old);
    if (R.T<=0.) {std::memcpy(B,Old,sizeof(Old));return Before;}
    const float W=R.Friend ? Ease(R.T,.01,.62):Ease(R.T,.4,.85);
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
        const bool Left=(I>=5 && I<=8) || I==21 || I==23;
        const bool Right=(I>=9 && I<=12) || I==22 || I==24;
        const float Fade=R.Friend ? W:Left ? Ease(R.T,.4,1.16):Right ? Ease(R.T,.24,.96):W;
        const Vec Origin=I ? Get(B,Parent[I]).Point(Bind[I]):Mix(Was.Point(Bind[I]),Now.Point(Bind[I]),W);
        Axes::Read(Now).BlendFrom(Axes::Read(Was),Fade).Put(B,I,Bind[I],Origin);
    }
    BlendEyes(Rig,Old,B,W);
    if (!R.Friend)
    {
        FreeHand(B,-1.f,-.077f*Pulse(R.T,.212,.394,.45,.81));
        FreeHand(B,1.f,.058f*Pulse(R.T,.40,.533,.561,.823));
    }
    return Before+(Lids-Before)*W;
}
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Movement;
    const Route R(V,Friend);
    // Поза после контакта не должна зависеть от времени в меню выбора.
    const float Clock=V.AtStairs() ? float(R.T-std::max(0.,R.Hit-1.49)):
        float(std::fmod(V.Clock-std::max(0.,R.Hit-1.49),2512.));
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=.78f*F.Glance;
    P.Pitch=F.Pitch;
    P.Shoulders=.164f*F.Glance;
    P.Lean+=(Friend ? -.073f:.072f)*R.Jolt();
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(R,Bones);
    PosadkaFirst::Bow(Bones,.05f+.37f*R.Duck()+.093f*R.Flinch()-.27f*R.Jolt()+
        .26f*Ease(R.Hit,.19,.64)-.18f*R.Rest()-.071f*Kick(R.T,Friend));
    const float Offset=PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    if (R.Hit>.21)
        for (int I=0;I<25;++I) Bones[I*12+7]-=Offset*Ease(R.Hit,.21,.374);
    Hands(V,R,Bones);
    if (V.AtStairs()) Settle(R,Bones,Friend ? -1.f:1.f);
    Fall(R,Bones,Rig);
    auto Next=V;
    Next.T+=.133;
    Next.Clock+=.133;
    const auto Eyes=Face(Next,Friend);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.28f*F.Glance+Eyes.Glance-F.Glance,-.29f,.29f);
    Layer.EyePitch=std::clamp(.38f*F.Pitch+Eyes.Pitch-F.Pitch,-.19f,.15f);
    Layer.Gaze(Rig,Bones,2.f);
    const float Reflex=Friend && V.Pick==3 ? Pulse(R.T,5.368,5.411,5.452,5.562):0.f;
    const float Blink=std::max({Reflex,Layer.Closed,R.Rest(),Pulse(R.Hit,.01,.056,.16,.28),
        Friend ? Pulse(R.T,4.64,4.71,4.81,4.91):0.f});
    const float Lids=Join(V,R,Gait,Rig,Bones,Blink);
    if (R.T>0. && R.T<1.16) PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    return Lids;
}
}
