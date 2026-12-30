// Шаг свидетеля с уже принятым грузом. Все цели заданы в см площадки,
// матрицы позы возвращаются в исходном базисе P35H и в метрах.
#pragma once
#include "PosadkaCarry.h"
#include "PosadkaCarryActing.h"

namespace PosadkaCarry
{
inline constexpr float WalkEnd=4.5f;
namespace Step
{
using PosadkaRig::Vec;
using PosadkaRig::Transform;
inline constexpr Vec Pivot{0,0,86.5f};
inline constexpr Vec End[2]={{5,-20,8.405f},{29,18,7.86f}};
inline Vec Bind(Vec V) { return {-V.Y*.01f,V.Z*.01f,V.X*.01f}; }
inline Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}
inline Transform Read(const float* Bones,int Joint)
{
    Transform T;
    std::memcpy(T.M,Bones+12*Joint,sizeof(T.M));
    return T;
}

// Базис в осях UE. Ортонормальный поворот без масштаба, углы в градусах.
struct Basis
{
    Vec X,Y,Z;
    Vec Rotate(Vec V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    Vec Back(Vec V) const { return {V.Dot(X),V.Dot(Y),V.Dot(Z)}; }
};
inline Basis Angles(float Roll,float Pitch,float Yaw)
{
    constexpr float Rad=.01745329252f;
    const float A=std::cos(Rad*Roll),B=std::sin(Rad*Roll);
    const float C=std::cos(Rad*Pitch),D=std::sin(Rad*Pitch);
    const float E=std::cos(Rad*Yaw),F=std::sin(Rad*Yaw);
    return {{E*C,F*C,-D},{E*D*B-F*A,F*D*B+E*A,C*B},{E*D*A+F*B,F*D*A-E*B,C*A}};
}
inline Basis Orientation(const Transform& T)
{
    return {T.Rotate({0,0,1}).UE(),T.Rotate({-1,0,0}).UE(),T.Rotate({0,1,0}).UE()};
}
inline void Store(float* Bones,int Joint,const Basis& Rot,Vec Rest,Vec Now)
{
    const Vec P=Bind(Now+Rot.Rotate(Rest)*(-1));
    const Vec A=Rot.Y*(-1),B=Rot.Z,C=Rot.X;
    const Transform T{{-A.Y,-B.Y,-C.Y,P.X,A.Z,B.Z,C.Z,P.Y,A.X,B.X,C.X,P.Z}};
    std::memcpy(Bones+12*Joint,T.M,sizeof(T.M));
}

// Кратчайший поворот прежней оси сегмента. Сохраняется исходный
// разворот ткани вокруг оси кости, включая шов штанины у колена.
inline Basis Swing(const Basis& Old,Vec From,Vec To)
{
    const Vec A=From.Unit(),B=To.Unit(),K=Cross(A,B);
    const float Factor=1.f/(1.f+A.Dot(B));
    const auto Turn=[&](Vec V)
    {
        const Vec D=Cross(K,V);
        return V+D+Cross(K,D)*Factor;
    };
    return {Turn(Old.X),Turn(Old.Y),Turn(Old.Z)};
}
inline float Phase(float T,float Start,float Finish)
{
    return std::clamp((T-Start)/(Finish-Start),0.f,1.f);
}
inline float Ease(float T)
{
    return T*T*T*(10.f+T*(6.f*T-15.f));
}
}

// В исходных ботинках есть примесь веса голени даже на нижней плоскости.
// Запекаем её один раз в локальные координаты ботинка, без изменения
// исходного файла и без скачка формы в заключительном ключе.
inline void LockSoles(PosadkaRig::Section& Body,const float* Bones)
{
    using namespace Step;
    for (auto& V:Body.Rest)
    {
        if (V.Color[0]!=102 || V.P.Y>.113f) continue;
        const int Ankle=V.P.X>0 ? 15 : 19;
        const Transform Shoe=Read(Bones,Ankle);
        const Transform Old=PosadkaRig::Bone(Bones,V);
        const Basis Axis=Orientation(Shoe);
        V.P=Bind(Axis.Back((Old.Point(V.P)+Shoe.Point({})*(-1)).UE(100)));
        V.N=Bind(Axis.Back(Old.Rotate(V.N).UE(100))).Unit();
        V.T=Bind(Axis.Back(Old.Rotate(V.T).UE(100))).Unit();
        V.Joint[0]=uint8_t(Ankle);
        V.Weight[0]=255;
        for (int J=1;J<4;++J) V.Weight[J]=0;
    }
}

// Локальная подгонка под наклон и широкий шаг в сцене kros.
inline void FitSuit(PosadkaRig::Section& Body)
{
    using namespace Step;
    // В смокинге обувь и носки используют один код ткани. Выше
    // верхнего края ботинка (112 мм) должна работать голень.
    for (auto& V:Body.Rest)
    {
        if (V.P.Y>1.02f) continue;
        const bool bSock=V.Color[0]==102 && V.P.Y>.113f && V.P.Y<.23f;
        if (V.Color[0]!=230 && !bSock) continue;
        const float Y=V.P.Y,X=V.P.X;
        bool bLeft=X>0;
        bool bArm=false;
        float Polarity=0;
        for (int I=0;I<4;++I)
        {
            const int J=V.Joint[I];
            if (!V.Weight[I]) continue;
            if (J==13 || J==17) Polarity+=(J==13 ? 1 : -1)*V.Weight[I]/255.f;
            if (J>=5 && J<=12) bArm=true;
            if (I==0 && J>=13 && J<=20) bLeft=J<17;
        }
        if (bArm) continue;
        const int Leg=bLeft ? 13 : 17;
        auto Blend=[&](int A,int B,float W)
        {
            V.Joint[0]=uint8_t(A);
            V.Joint[1]=uint8_t(B);
            V.Weight[1]=uint8_t(W*255.f+.5f);
            V.Weight[0]=uint8_t(255-V.Weight[1]);
            V.Weight[2]=V.Weight[3]=0;
        };
        // В нейтральной сетке внутренний шов заходит за среднюю линию.
        // Сторону определяет вес бедра, даже если X сменил знак.
        if (!bSock) V.P.X+=.031f*Polarity*Phase(Y,.625f,.74f)*(1-Phase(std::abs(X),.02f,.09f));
        if (bSock)
        {
            V.P.Z+=.013f*Phase(Y,.113f,.168f)*Phase(-V.P.Z,0.f,.04f);
            Blend(Leg+2,Leg+1,Phase(Y,.14f,.22f));
        }
        else if (Y<.30f)
        {
            // Подтянуть низ брюк к щиколотке. У низа штанины и носка
            // общий переход от ботинка к голени с 14 до 22 см.
            V.P.Y+=.054f*(1-Phase(Y,.09f,.26f));
            V.P.Z-=.002f*(1-Phase(Y,.14f,.3f));
            Blend(Leg+2,Leg+1,Phase(V.P.Y,.14f,.22f));
        }
        else if (Y<.68f)
        {
            // Распределить сгиб на длину ткани по обе стороны колена.
            Blend(Leg+1,Leg,Phase(Y,.32f,.68f));
        }
        else
        {
            // Общий переход у пояса удерживает полы пиджака над брюками.
            const float Thigh=1-Phase(Y,.68f,.988f);
            const float Left=Phase(V.P.X,-.09f,.09f);
            const float T=Ease(Phase(Y,.70f,.82f));
            const float Ratio=(bLeft ? 1-T : 0)+T*Left;
            V.Joint[0]=0;
            V.Joint[1]=13;
            V.Joint[2]=17;
            V.Joint[3]=1;
            V.Weight[1]=uint8_t(Thigh*Ratio*255.f+.5f);
            V.Weight[2]=uint8_t(Thigh*(1-Ratio)*255.f+.5f);
            V.Weight[3]=uint8_t(.5f*255*Phase(Y,.94f,1.02f));
            V.Weight[0]=uint8_t(255-V.Weight[1]-V.Weight[2]-V.Weight[3]);
        }
    }
}

struct Motion
{
    PosadkaRig::Vec Root,Degrees,Ankles[2];
    float Toe[2];
    Step::Basis Axis;

    PosadkaRig::Vec World(PosadkaRig::Vec In,bool bPoint) const
    {
        if (!bPoint) return Axis.Rotate(In);
        return Axis.Rotate(In+Step::Pivot*(-1))+Step::Pivot+Root;
    }

    // На входе всегда копия ключа Pose, без накопления коррекций за кадр.
    bool Apply(float* Bones) const
    {
        using namespace Step;
        if (!Bones) return false;
        for (int Side=0;Side<2;++Side)
        {
            const int J=13+4*Side;
            const float Y=Side ? 9.5f : -9.5f;
            const Vec A{0,Y,94},B{0,Y,50},C{0,Y,8};
            const Transform Thigh=Read(Bones,J),Shin=Read(Bones,J+1),Shoe=Read(Bones,J+2);
            const Vec Hip=Thigh.Point(Bind(A)).UE(100);
            const Vec OldKnee=Shin.Point(Bind(B)).UE(100);
            const Vec OldAnkle=Shoe.Point(Bind(C)).UE(100);
            const Vec Ankle=Axis.Back(Ankles[Side]+(Root+Pivot)*(-1))+Pivot;
            const Vec Span=Ankle+Hip*(-1);
            const float Length=std::sqrt(Span.Size2());
            if (!(Length>2.01f && Length<85.99f)) return false;
            const Vec Along=Span*(1.f/Length);
            const Vec RestAxis=(OldAnkle+Hip*(-1)).Unit();
            const Vec Upper=OldKnee+Hip*(-1);
            const Vec Pole=Upper+RestAxis*(-Upper.Dot(RestAxis));
            const Vec Across=(Pole+Along*(-Pole.Dot(Along))).Unit();
            // Пересечение сфер с радиусами 44 и 42 см.
            const float Reach=(Span.Size2()+44*44-42*42)/(2*Length);
            const Vec Knee=Hip+Along*Reach+Across*std::sqrt(std::max(0.f,44*44-Reach*Reach));
            Store(Bones,J,Swing(Orientation(Thigh),Upper,Knee+Hip*(-1)),A,Hip);
            Store(Bones,J+1,Swing(Orientation(Shin),OldAnkle+OldKnee*(-1),Ankle+Knee*(-1)),B,Knee);
            const Basis Heel=Angles(0,Toe[Side],Side ? 13.f : -13.f);
            const Basis Local{Axis.Back(Heel.X),Axis.Back(Heel.Y),Axis.Back(Heel.Z)};
            Store(Bones,J+2,Local,C,Ankle);
            Store(Bones,J+3,Local,C,Ankle);
        }
        return true;
    }
};

inline Motion At(float Seconds)
{
    using namespace Step;
    const float T=std::isfinite(Seconds) ? std::clamp(Seconds,0.f,WalkEnd) : 0.f;
    const auto Ramp=[&](float Begin,float Finish) { return Ease(Phase(T,Begin,Finish)); };
    const float Rise=Ramp(.10f,1.22f);
    const float Right=Ramp(.88f,1.92f)-Ramp(1.94f,3.24f);
    const float Left=Ramp(1.94f,3.24f)-Ramp(3.28f,4.48f);
    const float Shift=Right-Left;
    const float Forward=Ramp(1.04f,4.22f);
    const float Sink=Ramp(1.8f,2.43f)-Ramp(2.47f,3.20f)+Ramp(3.36f,3.86f)-Ramp(3.90f,WalkEnd);
    Motion M{};
    M.Root={-48*(1-Forward)-3*(1-Rise),12*Shift,-18*(1-Rise)-4*Sink-1.6f*(Left+Right)};
    M.Degrees={-3*Shift,-3*(1-Rise)-1.2f*Sink,3.5f*Shift};
    M.Axis=Angles(M.Degrees.X,M.Degrees.Y,M.Degrees.Z);
    for (int I=0;I<2;++I)
    {
        const float U=I ? Phase(T,2.8f,3.75f) : Phase(T,1.5f,2.35f);
        const float Arch=16*U*U*(1-U)*(1-U);
        M.Ankles[I]=End[I]+Vec{48*(Ease(U)-1),(I ? 1.2f : -1.2f)*Arch,8.2f*Arch};
        M.Toe[I]=12.f*(1-2*U)*Arch;
    }
    return M;
}
}
