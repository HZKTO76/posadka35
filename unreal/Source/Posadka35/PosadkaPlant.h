// Опора каждой ноги в мире. Точка компонента в см UE, поза в метрах P35G.
// Две короткие пробы земли передаёт игра. В тестах их заменяет профиль дороги.
#pragma once
#include "PosadkaLeg.h"
#include "PosadkaLocomotion.h"
#include "PosadkaFooting.h"

namespace PosadkaLocomotion
{
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Cross;
using PosadkaRig::Vec;

struct Floor
{
    float Height=0; // отклонение от плоскости под капсулой, м
    Vec Normal{0,1,0};
};

inline Vec Ankle(int Side){return {Side ? -.095f:.095f,.08f,0};}

inline Vec Rotate(Vec V,float Yaw)
{
    const float C=std::cos(Yaw),S=std::sin(Yaw);
    return {C*V.X-S*V.Z,V.Y,C*V.Z+S*V.X};
}

inline float Support(float Phase,int Side,float Run)
{
    // У бега опора короче, а обе ноги могут находиться в воздухе.
    float P=Phase-.5f*Side;
    P-=std::floor(P);
    const float First=.125f-.085f*Run,Last=.47f-.23f*Run;
    return Smooth((P-First)/(.065f-.03f*Run))*Smooth((Last-P)/.073f);
}

class Feet
{
    struct Shoe
    {
        double X=0,Y=0,Yaw=0;
        float Height=0;
        Vec Toe{};
        Vec Normal{0,1,0};
        bool Held=false;
    } Pair[2];
    float Pivot=0,StopTime=1;
    int SupportSide=0;
    bool Moving=false;
    static constexpr float Rad=.01745329252f;

    static Axes Map(Axes A,const auto& Fn){return {Fn(A.X),Fn(A.Y),Fn(A.Z)};}

    // Кратчайшее вращение между направлениями. Сохраняет исходную
    // скрутку бедра и голени, в том числе на выпрямленной ноге.
    static Axes Aim(Axes Original,Vec Up)
    {
        const Vec Axis=Cross(Original.Y,Up);
        const float Scale=1.f/std::max(.01f,1.f+Original.Y.Dot(Up));
        return Map(Original,[&](Vec V){return V+Cross(Axis,V)+Cross(Axis,Cross(Axis,V))*Scale;});
    }

    static void Solve(float* B,int Side,Vec Goal,Axes Boot)
    {
        const int K=13+Side*4;
        const Vec A=Ankle(Side),H{A.X,.94f,0},Knee{A.X,.50f,0},Toe{A.X,.035f,.12f};
        const Axes Upper=Axes::Read(Get(B,K)),Lower=Axes::Read(Get(B,K+1));
        const Axes Old=Axes::Read(Get(B,K+2)),Tip=Axes::Read(Get(B,K+3));
        PosadkaLeg::Leg(B,Side,Goal,Boot,{Side ? -.065f:.065f,0,1});
        for (int J:{K,K+1})
        {
            const Vec Bind=J==K ? H:Knee;
            const auto Joint=Get(B,J);
            Aim(J==K ? Upper:Lower,Axes::Read(Joint).Y).Put(B,J,Bind,Joint.Point(Bind));
        }
        // Сохраняем перекат носка из текущего клипа относительно ботинка.
        const auto Relative=[&](Vec V)
        {
            return Boot.X*Old.X.Dot(V)+Boot.Y*Old.Y.Dot(V)+Boot.Z*Old.Z.Dot(V);
        };
        Map(Tip,Relative).Put(B,K+3,Toe,Get(B,K+2).Point(Toe));
    }

public:
    void Reset(){*this=Feet{};}

    template<class Trace>
    void Apply(const State& S,float* B,const PosadkaRig::Model& Rig,float GapCm,Trace Sample)
    {
        if (S.Cut || S.Current==Mode::Flight || S.Air>.4f || !S.Tracked)
        {
            Reset();
            return;
        }
        const float Dt=S.Dt;
        const bool Travel=S.Speed>1;
        const float Contact=1.f-S.Air;
        if (Moving && !Travel)
        {
            StopTime=0;
            SupportSide=Support(S.Phase,1,S.Run)>Support(S.Phase,0,S.Run) ? 1:0;
        }
        Moving=Travel;
        StopTime=Travel ? 1.f:std::min(1.f,StopTime+Dt);
        // При повороте на месте поочерёдно переставляем стопы.
        if (S.Current==Mode::Pivot)
            Pivot=std::fmod(Pivot+std::abs(S.YawStep)/58.f,2.f);
        else if (Pivot!=std::floor(Pivot))
            Pivot=std::fmod(std::min(std::ceil(Pivot),Pivot+5.f*Dt),2.f);

        Vec Goal[2];
        float Planted[2],Inside[2],Raised[2];
        Axes Boot[2];
        float Drop=.044f*S.Landing;
        const float BendStep=Travel ? Smooth((1.f-S.Amplitude)*2.4f):0.f;
        for(int I:{0,1})
        {
            auto& P=Pair[I];
            const auto M=Get(B,15+4*I);
            Vec A=M.Point(Ankle(I));
            float W=Support(S.Phase,I,S.Run),Lift=0;
            float Phase=S.Phase-.5f*I;
            Phase-=std::floor(Phase);
            if (Travel)
            {
                // При смене курса задерживаем касание пятки. Кривая
                // непрерывна при переходе через границу цикла.
                const float HeelUp=Smooth((.22f-Phase)/.12f)+Smooth((Phase-.75f)/.19f);
                const float Delay=1.f-S.StepWeight;
                Lift=(.018f+.05f*Delay*Delay*Smooth((.9f-S.StepWeight)/.2f))*Delay*HeelUp;
                // Пятка уходит вверх, пока вес ещё на подушечке стопы.
                const float Heel=.105f-.084f*S.Run;
                // В дуге стопа дольше поддерживает корпус. На прямой
                // оставляем колену больше времени для переноса вперёд.
                const float ArcHold=.02f*Smooth((std::abs(S.Turn)-.14f)/.19f);
                const float Toe=.55f-.30f*S.Run+(.02f+ArcHold)*(1.f-S.Run);
                W=Smooth((Phase-Heel)/.041f)*Smooth((Toe+.123f-Phase)/.123f);
                // На переносе бегового шага исходный клип задевает землю
                // до реального приземления. Убираем повторный удар пятки.
                Lift+=.035f*S.Run*Smooth((Phase-.79f)/.115f)*Smooth((1.f-Phase)/.045f);
                // На шаге отрываем носок до маха. При укороченном шаге
                // разворота вес ещё на этой ноге, вторую рано ставить на пол.
                const float Swing=.018f*(1.f-S.Run)*Smooth((S.Amplitude-.86f)/.14f);
                Lift+=(.025f*(1.f-S.Move)+Swing)*Smooth((Phase-.545f)/.114f)*Smooth((1.f-Phase)/.19f);
            }
            if (!Travel)
            {
                const float T=(StopTime-(I==SupportSide ? .16f:0.f))/.17f;
                W=1.f-Smooth(T);
                Lift=.032f*4.f*W*(1.f-W);
                if (S.Current==Mode::Pivot || Pivot!=std::floor(Pivot))
                {
                    const float F=std::clamp(Pivot-float(I),0.f,1.f);
                    Lift=.045f*std::max(0.f,std::sin(3.14159265f*F));
                    W=1.f-Smooth(F*2.f);
                    if (F>=1.f) W=1;
                }
            }
            if (W>0 && !P.Held)
            {
                const Vec D=Rotate(A,float(S.At.Yaw)*Rad);
                P.X=S.At.X+100.*D.Z;
                P.Y=S.At.Y-100.*D.X;
                P.Yaw=S.At.Yaw;
                P.Toe=M.Rotate({0,-.08f,.106f});
            }
            P.Held=W>0;
            W*=Contact;
            float Heading=0;
            if (P.Held)
            {
                const Vec Offset{float(S.At.Y-P.Y)*.01f,0,float(P.X-S.At.X)*.01f};
                const Vec Local=Rotate(Offset,-float(S.At.Yaw)*Rad);
                const float Arc=std::clamp(float(std::remainder(P.Yaw-S.At.Yaw,360.)),-36.f,36.f)*Rad;
                const Vec Toe=Rotate(M.Rotate({0,-.08f,.106f}),Arc);
                const Vec Roll=(Rotate(P.Toe,Arc)+Toe*(-1))*Smooth((Phase-.315f+.138f*S.Run)/.067f);
                const Vec Delta{Local.X+Roll.X-A.X,0,Local.Z+Roll.Z-A.Z};
                // Отпустить опору на слишком крутом развороте, не скрещивая ноги.
                const float Length=std::sqrt(Delta.Size2());
                const float ReachLimit=.195f-.07f*Smooth((std::abs(S.Turn)-.45f)/.45f);
                const float Strength=W*std::min(1.f,ReachLimit/std::max(.001f,Length));
                A=A+Delta*Strength;
                // Если разворот вынуждает снять опору раньше, переносим ногу через воздух.
                Lift+=.044f*Smooth((Length-.115f)/.145f)*W*(1.f-BendStep);
                A.X=I ? std::min(-.043f,A.X):std::max(.043f,A.X);
                // При разгрузке ботинок доворачивается чуть позже лодыжки.
                Heading=Arc*(Strength+.25f*(W-Strength)*BendStep);
            }
            if (BendStep>0.f)
            {
                // Освободить место для другой ноги и оторвать носок
                // только после того, как вес перешёл на новую опору.
                const float Clearance=.043f+.018f*BendStep*(1.f-W);
                A.X=I ? std::min(-Clearance,A.X):std::max(Clearance,A.X);
                const float Swing=Smooth((Phase-.615f)/.21f)*Smooth((1.f-Phase)/.14f);
                Lift+=.042f*Swing*BendStep;
            }
            Boot[I]=Map(Axes::Read(M),[&](Vec V){return Rotate(V,Heading);});
            Raised[I]=Lift;
            Goal[I]=A;
            // При повороте носок смотрит внутрь шага. Учитываем и пятку,
            // и носок. Приоритет остаётся за ногой, уже нагруженной весом.
            const float Inward=Boot[I].Z.X*(I ? 1.f:-1.f);
            Inside[I]=std::max(.172f*Inward,-.060f*Inward);
            Planted[I]=W;
        }
        const float Near=Smooth((.49f-std::abs(Goal[0].Z-Goal[1].Z))/.17f);
        const float Bend=Smooth(std::abs(S.Turn)*7.f);
        const float Need=std::max(0.f,.106f+Inside[0]+Inside[1]-Goal[0].X+Goal[1].X);
        const float Separate=Need*Near*Bend;
        const float Left=.5f+.44f*(Planted[1]-Planted[0]);
        Goal[0].X+=Separate*Left;
        Goal[1].X-=Separate*(1.f-Left);
        // На прямом шаге смягчить приём веса от пятки до середины
        // опоры. При повороте ноги уже согнуты из-за короткого шага.
        const float Strike=std::fmod(S.Phase,.5f);
        const float Load=Smooth(Strike/.10f)*Smooth((.34f-Strike)/.14f);
        // Запас сгиба при длинной опоре на повороте.
        const float Flex=.016f*Smooth((std::abs(S.Turn)-.35f)/.55f);
        const float Extension=.859f-.009f*BendStep-Flex-.012f*Load*S.Move*(1.f-S.Run)*(1.f-Smooth(std::abs(S.Turn)*3.f));
        for (int I:{0,1})
        {
            // Берём высоту под окончательной опорой. На краю бордюра
            // даже сдвиг в два сантиметра может поменять уровень земли.
            Vec& A=Goal[I];
            auto& P=Pair[I];
            const Floor F=Sample(A);
            const bool Safe=std::abs(F.Height)<=.185f && F.Normal.Y>=.75f && F.Normal.Valid(1.01f);
            const float Response=1.f-std::exp(-26.f*Dt);
            P.Height+=Response*((Safe ? F.Height:0.f)-P.Height);
            P.Normal=(P.Normal*(1.f-Response)+(Safe ? F.Normal:Vec{0,1,0})*Response).Unit();
            const float Ground=Contact*(1.f-Smooth((A.Y-.11f)/.13f));
            const auto Tilt=Aim(Axes::Read(PosadkaRig::Identity),
                (Vec{0,1.f-Ground,0}+P.Normal*Ground).Unit());
            Boot[I]=Map(Boot[I],[&](Vec D)
            {
                return Tilt.X*D.X+Tilt.Y*D.Y+Tilt.Z*D.Z;
            });
            A.Y+=Raised[I]+P.Height*Ground;
            const Vec Hip=Get(B,0).Point({Ankle(I).X,.94f,0});
            const Vec D=Hip+A*(-1);
            const float Reach=std::sqrt(std::max(0.f,Extension*Extension-D.X*D.X-D.Z*D.Z));
            Drop=std::max(Drop,D.Y-Reach);
        }
        // Разгружаем таз, если иначе колено пришлось бы вытянуть за длину костей.
        Drop=std::min(.112f,Drop);
        for(int I=0;I<25;++I) B[12*I+7]-=Drop;
        for(int I:{0,1}) Solve(B,I,Goal[I],Boot[I]);

        // Проверка уже деформированной сетки, включая перекат носка.
        // Если смена направления подняла обе ноги, вернуть опору нижней.
        // В беговом полёте разрешён положительный просвет.
        float Low=1;
        const float Gap=.01f*std::clamp(GapCm,0.f,4.f);
        for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
        {
            if (V.P.Y>.125f) continue;
            const int I=V.P.X<0;
            const Vec P=PosadkaRig::Bone(B,V).Point(V.P);
            const Vec N=Pair[I].Normal;
            const float Plane=Pair[I].Height-Gap-
                ((P.X-Goal[I].X)*N.X+(P.Z-Goal[I].Z)*N.Z)/N.Y;
            Low=std::min(Low,P.Y-Plane);
        }
        const float Align=std::clamp(Low,-.04f,.05f)*(Low>0 ? 1.f-S.Run:1.f)*Contact;
        if (Low<.12f) for(int I=0;I<25;++I) B[12*I+7]-=Align;
    }
};
}
