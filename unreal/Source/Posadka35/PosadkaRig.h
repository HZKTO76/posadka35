// Кости, вершины и мимика Царёва. Экспорт и вычисления в метрах Three,
// сразу перед записью в буфер компонента переводим в сантиметры UE.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "PosadkaButtons.h"

namespace PosadkaRig
{
enum Layer { Body, Face, Lashes, Eyes, Hair, Teeth, Glasses, LayerCount };
struct Vec
{
    float X,Y,Z;
    Vec operator+(Vec A) const {return {X+A.X,Y+A.Y,Z+A.Z};}
    Vec operator*(float W) const {return {X*W,Y*W,Z*W};}
    float Dot(Vec A) const {return X*A.X+Y*A.Y+Z*A.Z;}
    float Size2() const {return Dot(*this);}
    Vec Unit() const {return (*this)*(1.f/std::sqrt(std::max(1.e-16f,Size2())));}
    Vec UE(float Scale=1) const {return {Z*Scale,-X*Scale,Y*Scale};}
    bool Valid(float Limit) const {return Size2()<=Limit*Limit;}
};
struct Vertex
{
    Vec P,N,T;
    float Sign,U,V;
    uint8_t Color[4],Joint[4],Weight[4];
};
struct BlinkKey {uint32_t Id;Vec P,N;};
static_assert(sizeof(Vertex)==60 && sizeof(BlinkKey)==28);
struct Section
{
    std::vector<Vertex> Rest;
    std::vector<int32_t> Index;
    std::vector<BlinkKey> Blink;
};
struct Model
{
    std::array<Section,LayerCount> Parts;
    Vec Centers[2]{};
    void Gaze(float* Bones,float Time,float Steer,bool Local=false) const;
    // Формат LE, Windows x64. Все размеры и индексы проверяются до передачи в GPU.
    bool Load(const uint8_t* Data,size_t Size)
    {
        if (!Data || Size<36 || Size>32*1024*1024 || std::memcmp(Data,"P35H",4)) return false;
        const auto* Ptr=Data+4;
        const auto* End=Data+Size;
        auto Count=[&](){uint32_t N; std::memcpy(&N,Ptr,4); Ptr+=4;return N;};
        if (Count()!=2 || Count()!=LayerCount) return false;
        std::memcpy(Centers,Ptr,sizeof(Centers));
        Ptr+=sizeof(Centers);
        for (const auto& C:Centers) if (!C.Valid(1.8f) || C.Y<1.5f) return false;
        if (Centers[0].X<=0 || Centers[1].X>=0) return false;
        for (int L=0;L<LayerCount;++L)
        {
            if (End-Ptr<12) return false;
            const auto N=Count(),I=Count(),M=Count();
            if (!N || N>160000 || !I || I>6*N*2 || I%3 || M>N ||
                (M!=0)!=(L==Face || L==Lashes)) return false;
            auto Read=[&](auto& Dest,size_t Len)
            {
                const size_t Bytes=sizeof(Dest[0])*Len;
                if (size_t(End-Ptr)<Bytes) return false;
                Dest.resize(Len);
                if (Bytes) std::memcpy(Dest.data(),Ptr,Bytes);
                Ptr+=Bytes;
                return true;
            };
            auto& S=Parts[L];
            if (!Read(S.Rest,N)||!Read(S.Index,I)||!Read(S.Blink,M)) return false;
            for (auto Id:S.Index) if (Id<0 || uint32_t(Id)>=N) return false;
            for (const auto& V:S.Rest)
            {
                if (!V.P.Valid(2.5f) || !V.N.Valid(1.01f) || V.N.Size2()<.99f ||
                    !V.T.Valid(1.01f) || V.T.Size2()<.99f || std::abs(V.Sign)!=1 ||
                    !(std::abs(V.U)<=2 && std::abs(V.V)<=2)) return false;
                int Total=0;
                for (int J=0;J<4;++J)
                {
                    if (L==Eyes)
                    {
                        if (V.Joint[J]>=27 || (V.Weight[J] && V.Joint[J]<25)) return false;
                    }
                    else if (V.Joint[J]>=25 || (L>=Lashes && V.Weight[J] && V.Joint[J]!=4)) return false;
                    Total+=V.Weight[J];
                }
                if (Total!=255) return false;
            }
            uint32_t Min=0;
            for (const auto& Key:S.Blink)
            {
                if (Key.Id<Min || Key.Id>=N || !Key.P.Valid(.05f) || !Key.N.Valid(2.01f)) return false;
                Min=Key.Id+1;
            }
        }
        return Ptr==End;
    }
};
struct Transform
{
    float M[12];
    Vec Rotate(Vec P) const
    {
        return {P.X*M[0]+P.Y*M[1]+P.Z*M[2],P.X*M[4]+P.Y*M[5]+P.Z*M[6],P.X*M[8]+P.Y*M[9]+P.Z*M[10]};
    }
    Vec Point(Vec P) const {return Rotate(P)+Vec{M[3],M[7],M[11]};}
};
inline constexpr Transform Identity{{1,0,0,0,0,1,0,0,0,0,1,0}};
// Два дополнительных преобразования для глаз. Веки остаются на голове.
// Резкая смена фокуса медленно компенсируется шеей, руль задаёт боковой взгляд.
inline void Model::Gaze(float* Bones,float Time,float Steer,bool Local) const
{
    const float T=std::fmod(Time,15.7f);
    auto Shift=[T](float Start,float Release)
    {
        const float A=std::clamp((T-Start)/.057f,0.f,1.f);
        const float B=std::clamp((T-Release)/.123f,0.f,1.f);
        return A*A*(3-2*A)-B*B*(3-2*B);
    };
    const float Turn=std::abs(Steer)<=1 ? -Steer*.115f : 0.f;
    const float Yaw=Turn+.096f*Shift(1.13f,1.91f)-.102f*Shift(4.82f,5.75f)
        +.055f*Shift(9.17f,9.59f)-.070f*Shift(13.1f,14.37f);
    const float Pitch=.024f*Shift(1.19f,1.91f)+.05f*Shift(6.7f,7.39f)-.029f*Shift(13.12f,14.23f);
    const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cx=std::cos(Pitch),Sx=std::sin(Pitch);
    Transform Head=Identity;
    if (!Local) std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
    const Vec X=Head.Rotate({Cy,0,-Sy}),Y=Head.Rotate({Sy*Sx,Cx,Cy*Sx}),Z=Head.Rotate({Sy*Cx,-Sx,Cy*Cx});
    for (int I=0;I<2;++I)
    {
        Transform Eye{{X.X,Y.X,Z.X,0,X.Y,Y.Y,Z.Y,0,X.Z,Y.Z,Z.Z,0}};
        const Vec P=Head.Point(Centers[I])+Eye.Rotate(Centers[I])*(-1);
        Eye.M[3]=P.X; Eye.M[7]=P.Y; Eye.M[11]=P.Z;
        std::memcpy(Bones+(25+I)*12,Eye.M,sizeof(Eye.M));
    }
}

inline Transform Bone(const float* Bones,const Vertex& V)
{
    Transform Out{};
    if (V.Weight[0]==255) {std::memcpy(Out.M,Bones+12*V.Joint[0],sizeof(Out.M));return Out;}
    for (int J=0;J<4;++J)
        if (V.Weight[J])
        {
            const float* Source=Bones+12*V.Joint[J];
            const float W=V.Weight[J]*(1.f/255.f);
            for (int K=0;K<12;++K) Out.M[K]+=Source[K]*W;
        }
    return Out;
}
// Короткое закрытие и более медленное открытие, сдвоенное моргание раз в цикл.
inline float Blink(float Seconds)
{
    float T=std::fmod(Seconds,15.7f);
    for (const float At:{2.82f,7.16f,7.53f,11.84f})
    {
        const float Dt=T-At;
        if (Dt>=0 && Dt<.184f)
        {
            const float A=std::min(1.f,std::min(Dt/.064f,(.184f-Dt)/.105f));
            return A*A*(3-2*A);
        }
    }
    return 0;
}
// Только тело и шея требуют взвешивания каждый кадр. При Bones==nullptr
// оставляем детали головы в исходной позе, в UE они следуют за осью головы.
template<class Write>
void Skin(const Section& S,const float* Bones,float Closed,Write&& Emit)
{
    const PosadkaHem::Lap<Transform,Vec> Hem(S.Rest,Bones);
    using Fastener=PosadkaHem::Button<Vec>;
    Fastener Upper,Lower,Bow;
    if (Hem.Tuxedo)
    {
        const auto Rest=[&](int I){return S.Rest[I].P;};
        const auto Surface=[&](int I)
        {
            const auto& V=S.Rest[I];
            Vec At=Bone(Bones,V).Point(V.P);
            if (Hem.Amount>0.f)
            {
                Vec N=V.N,T=V.T;
                Hem.Apply(V,At,N,T);
            }
            return At;
        };
        Upper={Fastener::Frame(true,Rest),Fastener::Frame(true,Surface)};
        Lower={Fastener::Frame(false,Rest),Fastener::Frame(false,Surface)};
    }
    // У старой P35H другие веса подола. Фасон бабочки опознаём
    // по её собственным швам и месту крепления на вороте.
    const bool Tie=Bones && S.Rest.size()==16782 &&
        (S.Rest[4327].P+Vec{-.000125f,-1.4915f,-.093875f}).Size2()<1.e-10f &&
        (S.Rest[13738].P+Vec{-.0045f,-1.482125f,-.1045f}).Size2()<1.e-10f &&
        (S.Rest[14245].P+Vec{.0675f,-1.47975f,-.09675f}).Size2()<1.e-10f;
    if (Tie)
    {
        const auto Rest=[&](int I){return S.Rest[I].P;};
        const auto Surface=[&](int I)
        {
            const Vec P=Rest(I);
            const Vec At=Bone(Bones,S.Rest[I]).Point(P);
            // Узел следует за пуговицей. Ориентацию жёсткой стойки
            // задают грудь и ткань ворота, без полного поворота шеи.
            if (I==4327) return At;
            Transform Chest;
            std::memcpy(Chest.M,Bones+2*12,sizeof(Chest.M));
            return At*.45f+Chest.Point(P)*.55f;
        };
        // Ворот сорочки держит узел и оба крыла. Исходные веса тянут
        // вершины в разные стороны при повороте шеи и подъёме плеча.
        const auto Collar=[](const auto& Get)
        {
            const Vec Across=(Get(3728)+Get(4128)*(-1.f)).Unit();
            const Vec Out=Fastener::CrossProduct(Across,Get(4318)+Get(4344)*(-1.f)).Unit();
            return Fastener::Basis{Get(4327),Fastener::CrossProduct(Out,Across),Across,Out};
        };
        Bow={Collar(Rest),Collar(Surface)};
    }
    size_t Next=0;
    for (size_t I=0;I<S.Rest.size();++I)
    {
        const auto& V=S.Rest[I];
        Vec P=V.P,N=V.N;
        if (Closed>0 && Next<S.Blink.size() && S.Blink[Next].Id==I)
        {
            const auto& B=S.Blink[Next++];
            P=P+B.P*Closed;
            N=(N+B.N*Closed).Unit();
        }
        const Transform M=Bones?Bone(Bones,V):Identity;
        Vec At=M.Point(P);
        Vec Normal=M.Rotate(N).Unit();
        Vec Tangent=M.Rotate(V.T);
        if (Hem.Tuxedo && I>=6985 && I<13738)
        {
            // UV splits at the rim live at the end of the jacket.
            if (I<7130 || I==13712) Lower.Carry(V,At,Normal,Tangent);
            else if (I<7276 || (I>=13713 && I<=13715)) Upper.Carry(V,At,Normal,Tangent);
            else
            {
                if (Hem.Amount>0.f) Hem.Apply(V,At,Normal,Tangent);
                if (V.P.Z>.08f && V.P.Y>.91f && V.P.Y<1.16f)
                {
                    Upper.Press(V.P,At);
                    Lower.Press(V.P,At);
                }
            }
        }
        if (Tie && I>=13738 && I<14946)
        {
            // Узел вынесен вперёд на толщину прокладки 1,9 мм.
            At=Bow.Pose.Centre+Bow.Pose.Out*.0019f+Bow.Rotate(P+Bow.Rest.Centre*(-1.f));
            Normal=Bow.Rotate(V.N).Unit();
            Tangent=Bow.Rotate(V.T);
        }
        else if (Tie && I>=3564 && I<13738 && P.Z>0.f &&
                 std::abs(P.X)<.122f && std::abs(P.Y-1.49f)<.099f)
        {
            // Локальная подкладка под крыльями. За пределами отворотов
            // плавно возвращаем исходные веса плеча и шеи.
            using PosadkaHem::Ease;
            const float W=Ease(.122f,.053f,std::abs(P.X))*Ease(.099f,.036f,std::abs(P.Y-1.49f))*
                          Ease(0.f,.056f,P.Z);
            const float Press=.0009f*Ease(.032f,.017f,std::abs(P.X))*Ease(.002f,.004f,std::abs(P.X));
            const Vec Collar=Bow.Pose.Centre+Bow.Rotate(P+Bow.Rest.Centre*(-1.f))+Bow.Pose.Out*(-Press);
            At=At*(1.f-W)+Collar*W;
            Normal=(Normal*(1.f-W)+Bow.Rotate(V.N)*W).Unit();
            Tangent=Tangent*(1.f-W)+Bow.Rotate(V.T)*W;
        }
        Tangent=(Tangent+Normal*(-Tangent.Dot(Normal))).Unit();
        Emit(I,At.UE(100),Normal.UE(),Tangent.UE());
    }
}
}
