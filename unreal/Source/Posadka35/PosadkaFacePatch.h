// Локальная мимика нижней части лица. Исходный слепок P35H остаётся
// неизменным для артикуляции, второй роли, повторов и смены костюма.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaFace
{
class Patch
{
    using Vec=PosadkaRig::Vec;
    using Section=PosadkaRig::Section;
    struct Field
    {
        float Lift;
        Vec Gradient;
    };
    struct Node
    {
        size_t Index;
        Vec P,N,T;
        Field Cheer,Strain;
    };
    std::vector<Node> Nodes;
    bool Witness=false;
    float LastSmile=-1,LastTension=-1;

    static float Ramp(float A,float B,float X)
    {
        const float U=std::clamp((X-A)/(B-A),0.f,1.f);
        return U*U*(3.f-2.f*U);
    }
    // В миллиметрах, в исходных осях P35H. Обе губы и внутренняя
    // поверхность следуют одному полю, без разрыва вдоль цветовой карты.
    float Lift(Vec P,bool Strain) const
    {
        const float A=std::abs(P.X);
        // Порог до уголков разный для двух зубных дуг. Спереди
        // подключаем мягкую часть губы, оставляя дальний край в покое.
        const float Corner=Witness ? Ramp(17.5f,32,A):Ramp(21.8f,28,A);
        const float Lip=Corner+(Witness && !Strain ? .27f*(1-Corner)*Ramp(161,175,P.Z+.032f*A*A):0.f);
        const float Mask=Ramp(1535,1596,P.Y)*Ramp(1640,1608,P.Y)*
            Lip*Ramp(82,140,P.Z)*Ramp(68,35,A)*Ramp(2,9,A);
        if (Mask==0) return 0;
        const float Side=P.X<0 ? -1.f:1.f;
        if (Strain) return -(Witness ? 2.35f:2.08f)*Mask*Ramp(4,31,A);
        if (!Witness) return (4.15f-.39f*Side)*Mask*Ramp(3,32,A);
        // У Утюга улыбка уже в сетке. Повторяем кривую смыкания губ
        // из UtugPortrait.lip_seal, затем плавно гасим подъём в щеке.
        const float D=std::clamp(A-29.f,0.f,7.f);
        const float X=std::min(A,29.f)+D*(1.f-D/14.f);
        return (.0065f*X+.032f*Side)*X*Mask;
    }
    Field Sample(Vec P,bool Strain) const
    {
        const auto Derivative=[&](Vec Axis)
        {
            constexpr float H=.05f;
            return (Lift(P+Axis*H,Strain)-Lift(P+Axis*(-H),Strain))/(2*H);
        };
        return {Lift(P,Strain)*.001f,{Derivative({1,0,0}),Derivative({0,1,0}),Derivative({0,0,1})}};
    }

public:
    void Prepare(const Section& Input,bool Utug)
    {
        Nodes.clear();
        Witness=Utug;
        LastSmile=LastTension=-1;
        for (size_t I=0;I<Input.Rest.size();++I)
        {
            const auto& V=Input.Rest[I];
            const Vec P=V.P*1000;
            if (P.Y<=1535 || P.Y>=1640 || P.Z<=82 || std::abs(P.X)>=68) continue;
            const auto Cheer=Sample(P,false),Strain=Sample(P,true);
            if (Cheer.Lift!=0 || Strain.Lift!=0) Nodes.push_back({I,V.P,V.N,V.T,Cheer,Strain});
        }
    }

    // Output — собственная копия секции на весь срок жизни этого актёра.
    // Меняем только координаты и касательный базис, сохраняя UV и Blink.
    bool Apply(Section& Output,float Smile,float Tension)
    {
        Smile=std::clamp(Smile,0.f,1.f);
        Tension=std::clamp(Tension,0.f,1.f);
        if (Smile==LastSmile && Tension==LastTension) return false;
        LastSmile=Smile;
        LastTension=Tension;
        const float S=Smile-(Witness ? 1.f:0.f);
        for (const auto& D:Nodes)
        {
            auto& V=Output.Rest[D.Index];
            V.P.Y=D.P.Y+D.Cheer.Lift*S+D.Strain.Lift*Tension;
            const auto G=D.Cheer.Gradient*S+D.Strain.Gradient*Tension;
            // Якобиан сдвига J для касательной, J^(-T) для нормали.
            // Подъём до 4,54 мм и спад до 10,26 мм при ширине переходов
            // 32 и 61 мм удерживают det J = 1 + G.Y выше 0,74.
            V.N=G.Size2()==0 ? D.N:(D.N+G*(-D.N.Y/(1.f+G.Y))).Unit();
            V.T=G.Size2()==0 ? D.T:(D.T+Vec{0,G.Dot(D.T),0}).Unit();
        }
        return true;
    }
};
}
