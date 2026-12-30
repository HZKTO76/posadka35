// После второй опоры Каспер переводит взгляд первым, Утюг отвечает.
// Ключи привязаны к времени сцены. Нет накопления поворотов при перемотке.
#pragma once
#include "PosadkaCarry.h"
#include "PosadkaFacePatch.h"

namespace PosadkaCarry::Acting
{
using PosadkaRig::Vec;
inline constexpr float FriendOffset=.52f;

struct Cue
{
    float Glance,Squint,Smile;
    float Lids(float Blink) const { return Blink+(1.f-Blink)*Squint; }
};

inline Cue At(float Time,bool Witness)
{
    const float T=Witness ? Time : Time-FriendOffset;
    const auto Ramp=[T](float A,float B)
    {
        const float U=std::clamp((T-A)/(B-A),0.f,1.f);
        return U*U*(3.f-2.f*U);
    };
    if (!Witness)
    {
        // Каспер ловит взгляд Утюга, замечает улыбку и отвечает чуть позже.
        return {Ramp(7.24f,7.38f)-Ramp(10.46f,10.67f),
                .21f*(Ramp(8.76f,9.09f)-Ramp(9.28f,9.79f)),
                Ramp(8.59f,9.08f)-Ramp(9.53f,10.38f)};
    }
    // После двойного моргания сначала взгляд, затем улыбка.
    const float Turn=Ramp(7.65f,7.78f)-Ramp(10.16f,10.34f);
    // Внешний край века сопровождает поворот глаза. Оставляем просвет
    // до роговицы и при дополнительной саккаде в 9,17 секунды.
    return {Turn,.225f*Turn+.07f*(Ramp(8.15f,8.52f)-Ramp(8.81f,9.40f)),
            -.42f*(Ramp(6.02f,6.72f)-Ramp(7.90f,8.29f))
               +Ramp(8.08f,8.55f)-Ramp(9.34f,10.42f)};
}

// Направление на партнёра в координатах актёра. Измерено по серединам
// между глазами пары в ключе Pose / Place после окончания двух шагов.
inline Vec Partner(bool Witness)
{
    if (Witness) return {52.2083f,-52.6061f,162.805f};
    const Vec Delta=Vec{6.76848f,3.97142f,159.449f}+Place({},true)*(-1.f);
    return {Delta.Dot(Place({1,0,0},false)),Delta.Dot(Place({0,1,0},false)),
            Delta.Dot(Place({0,0,1},false))};
}

// Небольшой перевод зрачков в сторону партнёра. Оси проходят через
// собственные центры глаз. Исходная микросаккада остаётся в матрице.
inline void Glance(const PosadkaRig::Model& Rig,float* Bones,bool Witness,float Weight)
{
    if (Weight<=0.f) return;
    const auto& Eyes=Rig.Parts[PosadkaRig::Eyes].Rest;
    if (Eyes.empty() || Eyes.size()%2) return;
    const auto To=Partner(Witness);
    const Vec Target={-.01f*To.Y,.01f*To.Z,.01f*To.X};
    const auto Cross=[](Vec A,Vec B)
    {
        return Vec{A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
    };
    const float Angle=(Witness ? .285f : .235f)*Weight;
    const float C=std::cos(Angle),S=std::sin(Angle);
    for (int I=0;I<2;++I)
    {
        auto* Mat=Bones+(25+I)*12;
        PosadkaRig::Transform Eye;
        std::memcpy(Eye.M,Mat,sizeof(Eye.M));
        const Vec Origin=Rig.Centers[I],Pivot=Eye.Point(Origin);
        const auto Pole=Eyes[I*(Eyes.size()/2)].P;
        const Vec Axis=Cross(Eye.Rotate(Pole+Origin*(-1.f)),Target+Pivot*(-1.f)).Unit();
        if (Axis.Size2()<.99f) continue;
        for (int J=0;J<3;++J)
        {
            const Vec V{Mat[J],Mat[J+4],Mat[J+8]};
            const Vec Turn=V*C+Cross(Axis,V)*S+Axis*(Axis.Dot(V)*(1.f-C));
            Eye.M[J]=Turn.X;
            Eye.M[J+4]=Turn.Y;
            Eye.M[J+8]=Turn.Z;
        }
        const Vec Shift=Pivot+Eye.Rotate(Origin)*(-1.f);
        Eye.M[3]=Shift.X;
        Eye.M[7]=Shift.Y;
        Eye.M[11]=Shift.Z;
        std::memcpy(Mat,Eye.M,sizeof(Eye.M));
    }
}

// Подъём углов закрытого рта и мягкой части щёк в метрах P35H.
// Сохраняем только задетые точки. Обе губы следуют одному полю смещений.
// Волосы, верхняя половина лица, ресницы, зубы и костюм остаются на месте.
class Smile
{
    struct Node
    {
        size_t Index;
        Vec P,N,T,Gradient;
        float Rise;
    };
    std::vector<Node> Patch;
    float Last=0;
public:
    void Prepare(const PosadkaRig::Section& Face,bool Witness)
    {
        Patch.clear();
        Last=0;
        // У Melange угол рта ближе к центру. Поле гаснет ниже век.
        const Vec Centre=Witness ? Vec{.034f,1.605f,.155f}:Vec{.026f,1.604f,.151f};
        const Vec Width=Witness ? Vec{.031f,.027f,.052f}:Vec{.021f,.021f,.042f};
        for (size_t I=0;I<Face.Rest.size();++I)
        {
            const auto& V=Face.Rest[I];
            const float X=V.P.X+(Witness ? .001f:0.f);
            const float Side=X<0.f ? -1.f : 1.f;
            // Не тянем внутренний край губ за зубную дугу Утюга. Снаружи
            // сохраняем широкий спад на щеке. В вершине обе касательные нулевые.
            const float Span=Witness && std::abs(X)<Centre.X ? .013f:Width.X;
            const float U=(std::abs(X)-Centre.X)/Span;
            const float Y=(V.P.Y-Centre.Y)/Width.Y;
            const float Z=(V.P.Z-Centre.Z)/Width.Z;
            if (std::abs(U)>=1.f || std::abs(Y)>=1.f || std::abs(Z)>=1.f) continue;
            const float A=1.f-U*U,B=1.f-Y*Y,C=1.f-Z*Z;
            const float Lift=Witness ? .0031f+.0004f*Side:.00135f-.00015f*Side;
            const Vec Gradient={Side*U*B*C/Span,Y*A*C/Width.Y,Z*A*B/Width.Z};
            Patch.push_back({I,V.P,V.N,V.T,Gradient*(-4.f*Lift*A*B*C),Lift*A*A*B*B*C*C});
        }
    }

    bool Apply(PosadkaRig::Section& Face,float Amount)
    {
        if (Amount==Last) return false;
        Last=Amount;
        for (const auto& D:Patch)
        {
            auto& V=Face.Rest[D.Index];
            V.P.Y=D.P.Y+Amount*D.Rise;
            // Касательная преобразуется якобианом сдвига, нормаль — обратной
            // транспонированной матрицей. Нулевой ключ восстанавливаем точно.
            const Vec G=D.Gradient*Amount;
            V.N=Amount==0 ? D.N : (D.N+G*(-D.N.Y/(1.f+G.Y))).Unit();
            V.T=Amount==0 ? D.T : (D.T+Vec{0,G.Dot(D.T),0}).Unit();
        }
        return true;
    }
};

// Оба пути получают свежие P35H. Убираем портретную улыбку Утюга
// однократно перед настройкой ключей, вне Show и перемотки.
inline void BindFace(PosadkaRig::Section& Face,bool Witness,Smile& Response)
{
    if (Witness)
    {
        PosadkaFace::Patch Neutral;
        Neutral.Prepare(Face,true);
        Neutral.Apply(Face,0.f,0.f);
    }
    Response.Prepare(Face,Witness);
}
}
