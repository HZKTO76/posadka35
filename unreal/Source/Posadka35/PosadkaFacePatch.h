// Локальная мимика нижней части лица. Исходный слепок P35H остаётся
// неизменным для артикуляции, второй роли, повторов и смены костюма.
#pragma once
#include "PosadkaOral.h"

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
    float LastSmile=-1,LastTension=-1,LastJaw=0,LastRound=0;

    // Вершины и смежные треугольники мягких тканей. Смещение раскладывается
    // на открытие, растяжение, вытягивание и их совместный ход. Речь меняет
    // профиль губ и направление блика ещё до поворота головы.
    struct LipVertex
    {
        size_t Index;
        Vec Open,Spread,Round,Funnel;
    };
    std::vector<LipVertex> Lips;
    std::vector<size_t> Fans;
    std::vector<Vec> Areas;

    void Articulate(Section& Output,float Jaw,float Round)
    {
        std::fill(Areas.begin(),Areas.end(),Vec{});
        const float Pucker=std::max(0.f,Round);
        for (const auto& L:Lips)
        {
            auto& V=Output.Rest[L.Index];
            V.P=V.P+(L.Open*Jaw+L.Spread*Round+(L.Round+L.Funnel*Jaw)*Pucker);
        }
        for (size_t Start:Fans)
        {
            const auto* Id=Output.Index.data()+Start;
            const Vec O=Output.Rest[Id[0]].P*(-1);
            const Vec N=PosadkaOral::Cross(Output.Rest[Id[1]].P+O,Output.Rest[Id[2]].P+O);
            for (int K=0;K<3;++K) Areas[Id[K]]=Areas[Id[K]]+N;
        }
        // Не заменяем авторские нормали скачком в первый кадр реплики.
        const float Blend=Ramp(0.f,.55f,Jaw+.25f*std::abs(Round));
        for (const auto& L:Lips)
        {
            auto& V=Output.Rest[L.Index];
            const Vec Normal=Areas[L.Index].Unit();
            if (Normal.Size2()<.99f || Normal.Dot(V.N)<-.9f) continue;
            V.N=(V.N*(1-Blend)+Normal*Blend).Unit();
            V.T=(V.T+V.N*(-V.N.Dot(V.T))).Unit();
        }
    }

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
        // Расслабляем всю дугу верхней и нижней губ Утюга.
        // Если отпускать только уголки, по сторонам остаются две волны.
        const float Corner=Witness ? Ramp(17.5f,32,A):Ramp(21.8f,28,A);
        const float Lip=Corner+(Witness && !Strain ? .91f*(1-Corner):0.f);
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
        return (.00755f*X+.032f*Side)*X*Mask;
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
        Lips.clear();
        Fans.clear();
        LastJaw=LastRound=0;
        Areas.assign(Input.Rest.size(),Vec{});
        Witness=Utug;
        LastSmile=LastTension=-1;
        for (size_t I=0;I<Input.Rest.size();++I)
        {
            const auto& V=Input.Rest[I];
            const Vec P=V.P*1000;
            if (P.Y<=1520 || P.Y>=1640 || P.Z<=79 || std::abs(P.X)>=68) continue;
            const bool Cheek=P.Y>1535 && P.Z>82;
            const auto Cheer=Cheek ? Sample(P,false):Field{},Strain=Cheek ? Sample(P,true):Field{};
            const auto Delta=[&](float Jaw,float Round)
            {
                return PosadkaOral::Speech(Utug,I,P,Jaw,Round)*.001f;
            };
            const Vec Open=Delta(1,0),Spread=Delta(0,-1)*(-1),Purse=Delta(0,1);
            const bool Moves=Open.Size2()+Spread.Size2()+Purse.Size2()>0;
            if (Moves)
            {
                Lips.push_back({I,Open,Spread,Purse+Spread*(-1),Delta(1,1)+(Open+Purse)*(-1)});
                Areas[I].X=1;
            }
            if (Moves || Cheer.Lift!=0 || Strain.Lift!=0) Nodes.push_back({I,V.P,V.N,V.T,Cheer,Strain});
        }
        for (size_t J=0;J<Input.Index.size();J+=3)
        {
            const auto* Id=Input.Index.data()+J;
            if (Areas[Id[0]].X || Areas[Id[1]].X || Areas[Id[2]].X) Fans.push_back(J);
        }
    }

    // Output — собственная копия секции на весь срок жизни этого актёра.
    // Меняем только координаты и касательный базис, сохраняя UV и Blink.
    bool Apply(Section& Output,float Smile,float Tension,float Jaw=0,float Round=0,float Downturn=0)
    {
        Smile=std::clamp(Smile,0.f,1.f);
        Tension=std::clamp(Tension,0.f,1.f);
        // Опустить уголки отдельно от напряжения щёк. На слепке Утюга
        // кривая смыкания уже приподнята. Опускаем всю дугу симметрично
        // вокруг центра, сохраняя зазор открытого рта и смыкание губ.
        if (Witness) Smile-=.48f*std::clamp(Downturn,0.f,1.f);
        if (Smile==LastSmile && Tension==LastTension && Jaw==LastJaw && Round==LastRound) return false;
        LastJaw=Jaw;
        LastRound=Round;
        LastSmile=Smile;
        LastTension=Tension;
        const float S=Smile-(Witness ? 1.f:0.f);
        for (const auto& D:Nodes)
        {
            auto& V=Output.Rest[D.Index];
            V.P=D.P;
            V.P.Y=D.P.Y+D.Cheer.Lift*S+D.Strain.Lift*Tension;
            const auto G=D.Cheer.Gradient*S+D.Strain.Gradient*Tension;
            // Якобиан сдвига J для касательной, J^(-T) для нормали.
            // При опускании уголков градиент считаем и для нижней губы.
            // Ориентацию треугольников проверяет FacePatch.cpp.
            V.N=G.Size2()==0 ? D.N:(D.N+G*(-D.N.Y/(1.f+G.Y))).Unit();
            V.T=G.Size2()==0 ? D.T:(D.T+Vec{0,G.Dot(D.T),0}).Unit();
        }
        if (Jaw!=0 || Round!=0) Articulate(Output,Jaw,Round);
        return true;
    }
};
}
