// Индивидуальная реакция пеших героев. Углы на входе в позу в радианах.
// Отдельное состояние на каждого героя, включая момент передачи управления.
#pragma once
#include "PosadkaGait.h"
#include "PosadkaRig.h"

namespace PosadkaDuoPose
{
struct Layer
{
    PosadkaGait::UpperBody Posture;
    float Closed=0,Clock=0,EyeYaw=0,EyePitch=0;

    // В парных сценах шею и голову уже развернула Posture. Прибавляем
    // только доводку зрачков и оставляем запас для саккад Avatar.Gaze.
    void ShotEyes(float Glance,float Pitch)
    {
        EyeYaw=std::clamp(.45f*Glance,-.245f,.245f);
        EyePitch=std::clamp(.36f*Pitch,-.20f,.12f);
    }

    // Как и UPosadkaHero, оставляем обе сферы в системе подвижной головы.
    void Gaze(const PosadkaRig::Model& Avatar,float* Bones,float Steer) const
    {
        Avatar.Gaze(Bones,Clock,Steer,true);
        if (EyeYaw==0 && EyePitch==0) return;
        using namespace PosadkaRig;
        const float Cy=std::cos(EyeYaw),Sy=std::sin(EyeYaw);
        const float Cx=std::cos(EyePitch),Sx=std::sin(EyePitch);
        const Transform Turn{{Cy,Sy*Sx,-Sy*Cx,0, 0,Cx,Sx,0, Sy,-Cy*Sx,Cy*Cx,0}};
        for (int I=0;I<2;++I)
        {
            auto* M=Bones+(25+I)*12;
            Transform Eye;
            std::memcpy(Eye.M,M,sizeof(Eye.M));
            for (int J=0;J<3;++J)
            {
                const auto V=Turn.Rotate({M[J],M[J+4],M[J+8]});
                Eye.M[J]=V.X; Eye.M[J+4]=V.Y; Eye.M[J+8]=V.Z;
            }
            const Vec Centre=Avatar.Centers[I];
            const Vec Shift=Centre+Eye.Rotate(Centre)*(-1);
            Eye.M[3]=Shift.X; Eye.M[7]=Shift.Y; Eye.M[11]=Shift.Z;
            std::memcpy(M,Eye.M,sizeof(Eye.M));
        }
    }
};

class State
{
    // Точное решение критически затухающей пружины за шаг с постоянной целью.
    struct Response
    {
        float Value=0,Speed=0;
        void Follow(float Dt,float Goal,float Rate)
        {
            const float D=Value-Goal,B=Speed+Rate*D,K=std::exp(-Rate*Dt);
            Value=Goal+(D+B*Dt)*K;
            Speed=(Speed-Rate*B*Dt)*K;
            if (std::abs(Value-Goal)<1.e-6f && std::abs(Speed)<1.e-5f)
            {
                Value=Goal;
                Speed=0;
            }
        }
    };
    Response Focus,Chest,Head,Pitch,Look,Height;
    float Since=3;
    bool Noticed=false;
    static float Ramp(float A,float B,float V)
    {
        const float T=std::clamp((V-A)/(B-A),0.f,1.f);
        return T*T*(3-2*T);
    }

public:
    // Вектор между центрами капсул в локальных см UE. При отсутствии
    // видимой цели, в том числе при смене ролей, передаём три нуля.
    void Advance(float Dt,bool Utug,float X,float Y,float Z)
    {
        if (!(Dt>0) || !std::isfinite(Dt)) return;
        Dt=std::min(Dt,.1f);
        float Weight=0,Yaw=0,Up=0;
        const float D2=X*X+Y*Y,Range2=D2+Z*Z;
        if (Range2<600.f*600.f && D2>45.f*45.f)
        {
            const float D=std::sqrt(D2);
            Yaw=std::atan2(Y,X);
            Up=std::clamp(std::atan2(Z,D),-.19f,.17f);
            Weight=(1-Ramp(475,600,std::sqrt(Range2)))*(1-Ramp(1.64f,2.32f,std::abs(Yaw)))*
                   Ramp(45,66,D)*(1-Ramp(.5f,.94f,std::abs(Z)/D));
        }
        const float Speed=Utug ? 1.12f : 1.f;
        const float Side=std::clamp(Yaw,-1.24f,1.24f)*Weight;
        Focus.Follow(Dt,Weight,8*Speed);
        Chest.Follow(Dt,Side*(Utug ? .14f : .12f),5*Speed);
        Head.Follow(Dt,Side*(Utug ? .66f : .69f),8*Speed);
        Pitch.Follow(Dt,Up*Weight*.72f,8*Speed);
        Look.Follow(Dt,Side,28*Speed);
        Height.Follow(Dt,Up*Weight,28*Speed);
        // Не обрываем начатый кивок при передаче управления или на границе сектора.
        if (!Noticed && Weight>.42f && Since>2.f) Since=0;
        Noticed=Weight>(Noticed ? .12f : .42f);
        Since=std::min(3.f,Since+Dt);
    }

    Layer Frame(float Seconds,bool Utug,bool Seated) const
    {
        Layer L;
        if (!std::isfinite(Seconds)) Seconds=0;
        // 2512 с до сброса часов UPosadkaHero. За этот интервал ровно
        // 166 циклов взгляда, 152 цикла ожидания и 556 вдохов Утюга.
        L.Clock=Utug && !Seated ? Seconds*(166.f/160.f)+1.57f : Seconds;
        L.Closed=PosadkaRig::Blink(L.Clock);
        if (Seated) return L;
        auto& A=L.Posture;
        if (Utug)
        {
            A.IdleTime=Seconds*(152.f/157.f)+3.21f;
            A.ArmSwing=.046f;
        }
        A.Focus=Focus.Value;
        A.Shoulders=Chest.Value;
        A.Turn=Head.Value;
        const float Cycle=Seconds*((Utug ? 556.f : 628.f)/2512.f)*6.2831853f;
        A.Lean=(Utug ? .012f : -.008f)*std::sin(Cycle+(Utug ? 1.6f : 0.f));
        const float T=Since*(Utug ? 1.19f : 1.f);
        A.Pitch=Pitch.Value-A.Focus*(Utug ? .057f : .036f)*(Ramp(.48f,.73f,T)-Ramp(.73f,1.2f,T));
        // Сначала саккада, затем встречная компенсация по мере поворота шеи.
        L.EyeYaw=std::clamp(Look.Value-A.Turn-A.Shoulders,-.247f,.247f);
        L.EyePitch=std::clamp(Height.Value-A.Pitch,-.084f,.084f);
        return L;
    }
};
}
