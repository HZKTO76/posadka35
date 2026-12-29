// Временный образ Утюга на общей P35H. Работать с копией после Fit портрета
// и причёски Царёва. Все изменения в исходной позе, до ходьбы и посадки.
#pragma once
#include "PosadkaPortrait.h"

namespace PosadkaUtyug
{
using PosadkaRig::Vec;

// Вход и смещения в мм. Y вверх, Z вперёд. Не смещаем глазницы и веки.
inline Vec Delta(Vec P)
{
    using PosadkaPortrait::Ramp;
    const float X=std::abs(P.X),Y=P.Y,Z=P.Z;
    const float Side=P.X<0.f ? -1.f : 1.f;
    const auto Bell=[](float Q)
    {
        const float T=std::max(0.f,1.f-Q*Q);
        return T*T;
    };
    const float Front=Ramp(66,114,Z);
    const float Brow=Bell((Y-1715)/42)*Ramp(23,67,X)*Ramp(20,88,Z);
    const float Cheek=Bell((Y-1620)/49)*Ramp(29,63,X)*Front*Ramp(1647,1621,Y);
    const float Ear=Ramp(74,91,X)*Bell((Y-1645)/49)*Ramp(86,57,Z);
    const float Chin=Bell((Y-1555)/34)*Front;
    const float Point=Chin*Bell(X/38);
    const float Smile=Bell((Y-1596)/27)*Ramp(4,35,X)*Ramp(68,33,X)*Ramp(106,146,Z);
    // Улыбка поднимает также щёки. Широкая часть складки обходит крыло носа.
    const float Pad=Bell((Y-1622)/30)*Bell((X-39)/34)*Ramp(96,140,Z)*Ramp(1647,1631,Y);
    const float Lip=Bell((Y-1592)/12)*Bell(X/27)*Ramp(138,161,Z);
    const float Wing=Bell((Y-1622)/19)*Bell((X-13)/17)*Ramp(131,164,Z);
    const float Tip=Bell((Y-1626)/28)*Bell(X/26)*Ramp(139,178,Z);
    const float Bridge=Bell((Y-1650)/40)*Bell(X/14)*Ramp(150,169,Z);
    const float Arch=Bell((Y-1688)/23)*Bell((X-35)/34)*Ramp(133,161,Z);
    return {Side*(5.f*Brow+3.3f*Cheek+.9f*Ear-1.4f*Chin*Ramp(3,31,X)+6.4f*Smile+2.1f*Wing*Ramp(0,11,X)),
            (6.7f+.54f*Side)*Smile-1.9f*Point+2.1f*Pad-.15f*Lip+2.f*Tip+1.6f*Arch,
            4.8f*Point-1.f*Smile+1.5f*Cheek+2.5f*Ear+2.9f*Pad+.8f*Lip-6.1f*Tip-3.4f*Bridge-.9f*Arch};
}

inline void Shape(Vec& Position,Vec& Normal,Vec* Tangent)
{
    using PosadkaPortrait::Cross;
    const Vec P=Position*1000.f;
    const auto D=Delta(P);
    if (D.Size2()==0.f) return;
    const auto Axis=[P](Vec A)
    {
        return A+(Delta(P+A*.05f)+Delta(P+A*(-.05f))*(-1.f))*10.f;
    };
    const auto X=Axis({1,0,0}),Y=Axis({0,1,0}),Z=Axis({0,0,1});
    Position=Position+D*.001f;
    Normal=(Cross(Y,Z)*Normal.X+Cross(Z,X)*Normal.Y+Cross(X,Y)*Normal.Z).Unit();
    if (Tangent) *Tangent=(X*Tangent->X+Y*Tangent->Y+Z*Tangent->Z).Unit();
}

inline void Crop(PosadkaRig::Section& Hair)
{
    // Только 8 121 лента головы. Брови и щетина начинаются за ними.
    constexpr unsigned Count=8121;
    for (unsigned I=0;I<Count;++I)
    {
        auto* V=Hair.Rest.data()+8*I;
        const Vec Root=(V[0].P+V[1].P)*.5f;
        const Vec Reach=(V[6].P+V[7].P)*.5f+Root*(-1.f);
        const float Noise=float((I*2654435761u)&65535u)/65535.f;
        const float Crown=PosadkaPortrait::Ramp(1.667f,1.742f,Root.Y);
        const Vec N=Vec{1.55f*Root.X,1.92f*(Root.Y-1.687f),Root.Z-.062f}.Unit();
        const Vec Axis=N*(.0023f+.0014f*Crown+.001f*Noise)+Reach*.087f;
        if (Root.Y<1.687f && std::abs(Root.X)>.065f && Root.Z>.027f && Root.Z<.080f)
            continue; // у уха уже выстрижены короткие виски
        const Vec T=Axis.Unit();
        const Vec Across=V[1].P+V[0].P*(-1.f);
        const Vec Side=(Across+T*(-Across.Dot(T))).Unit();
        const Vec Normal=PosadkaPortrait::Cross(Side,T).Unit();
        for (int J=0;J<4;++J)
        {
            auto& A=V[2*J].P;
            auto& B=V[2*J+1].P;
            const float Ratio=float(J)/3.f;
            const Vec Half=Side*(std::sqrt((B+A*(-1.f)).Size2())*(.5f-.085f*Ratio));
            const Vec Centre=Root+Axis*Ratio;
            V[2*J].N=V[2*J+1].N=Normal;
            V[2*J].T=V[2*J+1].T=Side;
            A=Centre+Half*(-1.f);
            B=Centre+Half;
        }
    }
    for (unsigned I=0;I<Hair.Rest.size();++I)
    {
        auto& V=Hair.Rest[I];
        const bool Scalp=I<8*Count;
        const float Gain=Scalp ? 5.f : V.P.Y>1.65f ? 3.4f : 1.9f;
        const float Tone=std::min(152.f,Gain*V.Color[0]+(Scalp ? 14.f : 2.f));
        V.Color[0]=uint8_t(Tone);
        V.Color[1]=uint8_t(.74f*Tone);
        V.Color[2]=uint8_t(.47f*Tone);
    }
}

inline bool Fit(PosadkaRig::Model& M)
{
    auto& Body=M.Parts[PosadkaRig::Body].Rest;
    auto& Hair=M.Parts[PosadkaRig::Hair];
    if (Body.size()!=15519 || Hair.Rest.size()!=91980 || Hair.Index.size()!=63922*3 ||
        M.Parts[PosadkaRig::Face].Rest.size()!=18322 ||
        std::count_if(Body.begin(),Body.end(),[](const auto& V){return V.Color[0]==143;})!=7551)
        return false;
    // G свободен в исходном Body. R=143 принадлежит только куртке этого P35H.
    for (auto& V:Body) if (V.Color[0]==143) { V.Color[0]=174; V.Color[1]=255; }
    Crop(Hair);
    // Серо-голубой оттенок. В исходной P35H только радужка имеет
    // отношение R/G около 2, у склеры оно ниже 1,4. Зрачок чёрный.
    for (auto& V:M.Parts[PosadkaRig::Eyes].Rest)
    {
        const float R=V.Color[0],G=V.Color[1];
        if (R<4.f || R<1.6f*G) continue;
        V.Color[0]=uint8_t(.51f*R);
        V.Color[1]=uint8_t(.78f*R);
        V.Color[2]=uint8_t(.94f*R);
    }
    for (int I:{PosadkaRig::Face,PosadkaRig::Hair,PosadkaRig::Teeth})
    {
        auto& Part=M.Parts[I];
        for (auto& Key:Part.Blink)
        {
            const auto& V=Part.Rest[Key.Id];
            auto P=V.P,N=V.N,Closed=P+Key.P,End=N+Key.N;
            Shape(P,N,nullptr);
            Shape(Closed,End,nullptr);
            Key.P=Closed+P*(-1.f);
            Key.N=End+N*(-1.f);
        }
        for (auto& V:Part.Rest) Shape(V.P,V.N,&V.T);
    }
    return true;
}
}
