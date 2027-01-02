// Походка героя из Human.update. Локальные повороты суставов смешиваются до
// расчёта иерархии. Выход — skinning-матрицы Three.js в метрах, строки 3×4.
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace PosadkaGait
{
// Локальный слой верхней части тела. Радианы в осях UE (вправо, вверх).
// Базовая походка и касание подошв остаются на исходной фазе.
struct UpperBody
{
    float IdleTime=0,Focus=0,Shoulders=0,Turn=0,Pitch=0,Lean=0,ArmSwing=0;
    float Bank=0,Load=0;
};

class Library
{
    static constexpr int Bones=25, Idle=320, Stride=96, Steering=33, Period=16;
    static constexpr int Block=Idle+2*Stride, States=4, Total=Block*States+Steering;
    struct Vec { float X,Y,Z; };
    struct Joint { std::int32_t Parent; Vec Bind; };
    struct Quat { float X,Y,Z,W; };
    struct Pose { Vec Hips; Quat Local[Bones]; };
    Joint Rig[Bones]{};
    std::vector<Pose> Keys;
    bool LegChain=false;

    static float Dot(Quat A,Quat B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z+A.W*B.W; }
    static Quat Unit(Quat Q)
    {
        const float D=1.f/std::sqrt(Dot(Q,Q));
        return {Q.X*D,Q.Y*D,Q.Z*D,Q.W*D};
    }
    static Quat Near(Quat Q,Quat Reference)
    {
        return Dot(Q,Reference)<0 ? Quat{-Q.X,-Q.Y,-Q.Z,-Q.W} : Q;
    }
    static Quat Product(Quat A,Quat B)
    {
        return Unit({A.W*B.X+A.X*B.W+A.Y*B.Z-A.Z*B.Y,
                     A.W*B.Y+A.Y*B.W+A.Z*B.X-A.X*B.Z,
                     A.W*B.Z+A.Z*B.W+A.X*B.Y-A.Y*B.X,
                     A.W*B.W-A.X*B.X-A.Y*B.Y-A.Z*B.Z});
    }
    static float Clean(float V) { return std::isfinite(V) ? V : 0.f; }
    static float Weight(float W) { return std::clamp(Clean(W),0.f,1.f); }

    // Нормализованная интерполяция по короткой дуге. При полном весе
    // отдаём исходную позу без лишнего округления.
    static Pose Mix(const Pose& A,const Pose& B,float T)
    {
        if (T<=0) return A;
        if (T>=1) return B;
        Pose Result;
        const auto L=[T](float X,float Y) { return X+(Y-X)*T; };
        Result.Hips={L(A.Hips.X,B.Hips.X),L(A.Hips.Y,B.Hips.Y),L(A.Hips.Z,B.Hips.Z)};
        for (int I=0; I<Bones; ++I)
        {
            const auto P=A.Local[I], Q=Near(B.Local[I],P);
            Result.Local[I]=Unit({L(P.X,Q.X),L(P.Y,Q.Y),L(P.Z,Q.Z),L(P.W,Q.W)});
        }
        return Result;
    }

    // Периодический сплайн Катмулла — Рома. На стыке циклов совпадают
    // значения и касательные, включая смену знака одного из кватернионов.
    Pose Loop(int First,int Count,float Phase) const
    {
        const float X=(Phase-std::floor(Phase))*Count;
        const int J=int(X);
        const float T=X-J;
        const Pose* K=Keys.data()+First;
        const Pose& A=K[(J+Count-1)%Count], &B=K[J%Count], &C=K[(J+1)%Count], &D=K[(J+2)%Count];
        if (T==0) return B;
        const auto Curve=[T](float A0,float B0,float C0,float D0)
        {
            return B0+.5f*T*(C0-A0+T*(2*A0-5*B0+4*C0-D0+T*(3*(B0-C0)+D0-A0)));
        };
        Pose Result;
        Result.Hips={Curve(A.Hips.X,B.Hips.X,C.Hips.X,D.Hips.X),
                     Curve(A.Hips.Y,B.Hips.Y,C.Hips.Y,D.Hips.Y),
                     Curve(A.Hips.Z,B.Hips.Z,C.Hips.Z,D.Hips.Z)};
        for (int I=0; I<Bones; ++I)
        {
            const Quat Q=B.Local[I], P=Near(A.Local[I],Q), R=Near(C.Local[I],Q), S=Near(D.Local[I],R);
            Result.Local[I]=Unit({Curve(P.X,Q.X,R.X,S.X),Curve(P.Y,Q.Y,R.Y,S.Y),
                                  Curve(P.Z,Q.Z,R.Z,S.Z),Curve(P.W,Q.W,R.W,S.W)});
        }
        return Result;
    }

    static void Overlay(Pose& P,const UpperBody& A,float Move,float Air,float Phase)
    {
        const auto Spin=[&](int JointIndex,float Yaw,float Pitch,float Roll)
        {
            const float Y=-.5f*Yaw,X=-.5f*Pitch,Z=.5f*Roll;
            const auto Q=Product({0,std::sin(Y),0,std::cos(Y)},{std::sin(X),0,0,std::cos(X)});
            P.Local[JointIndex]=Product(Product(Q,{0,0,std::sin(Z),std::cos(Z)}),P.Local[JointIndex]);
        };
        // Стопы и таз следуют контактной фазе. Меняется ритм рук Утюга.
        if (A.ArmSwing!=0 && Move>0)
        {
            const float Swing=A.ArmSwing*Move*(1.f-Air)*std::sin(6.283185307f*Phase);
            Spin(5,0,Swing,0);
            Spin(9,0,-Swing,0);
        }
        // При передаче управления герой может сразу пойти. Направление
        // головы отпускает собственная пружина, не быстрый вес шага.
        const float Rest=1.f-Air;
        if (Rest<=0) return;
        if (A.Bank!=0 || A.Load!=0) Spin(1,0,-A.Load*Rest,A.Bank*Rest);
        Spin(2,A.Shoulders*Rest,0,A.Lean*Rest*(1.f-Move));
        // Сохраняем кивок и наклон старого ключа, гасим только горизонтальный
        // обзор, чтобы он не суммировался со взглядом на собеседника.
        for (int I:{3,4})
        {
            const auto Q=P.Local[I];
            const float Base=std::atan2(-2.f*(Q.X*Q.Z+Q.W*Q.Y),1.f-2.f*(Q.X*Q.X+Q.Y*Q.Y));
            const float Fraction=I==3 ? .53f : .47f;
            Spin(I,Rest*(A.Turn*Fraction-A.Focus*Base),Rest*A.Pitch*Fraction,0);
        }
    }

    void Skin(const Pose& P,float* Out) const
    {
        Quat World[Bones];
        for (int I=0; I<Bones; ++I)
        {
            const auto [Parent,Rest]=Rig[I];
            World[I]=I ? Product(World[Parent],P.Local[I]) : Unit(P.Local[I]);
            const auto [X,Y,Z,W]=World[I];
            float* M=Out+12*I;
            M[0]=1-2*(Y*Y+Z*Z); M[1]=2*(X*Y-W*Z); M[2]=2*(X*Z+W*Y);
            M[4]=2*(X*Y+W*Z); M[5]=1-2*(X*X+Z*Z); M[6]=2*(Y*Z-W*X);
            M[8]=2*(X*Z-W*Y); M[9]=2*(Y*Z+W*X); M[10]=1-2*(X*X+Y*Y);
            // В нейтральной позе у всех костей единичный поворот. Для сустава
            // i его новая точка — матрица родителя, применённая к Bind[i].
            auto Row=[&](int R,float Origin)
            {
                const auto Apply=[&](const float* V) { return V[0]*Rest.X+V[1]*Rest.Y+V[2]*Rest.Z; };
                if (I)
                {
                    const float* Prev=Out+12*Parent+R;
                    Origin=Apply(Prev)+Prev[3];
                }
                M[R+3]=Origin-Apply(M+R);
            };
            Row(0,P.Hips.X); Row(4,P.Hips.Y); Row(8,P.Hips.Z);
        }
    }

public:
    bool Load(const std::uint8_t* Data,std::size_t Size)
    {
        static_assert(std::endian::native==std::endian::little);
        static_assert(sizeof(Joint)==16 && sizeof(Pose)==412);
        constexpr std::uint32_t Header[]={1,Bones,Idle,Stride,Steering,Period,States};
        constexpr std::size_t Prefix=4+sizeof(Header);
        if (!Data || Size!=Prefix+sizeof(Rig)+Total*sizeof(Pose) ||
            std::memcmp(Data,"P35G",4) || std::memcmp(Data+4,Header,sizeof(Header))) return false;
        Joint Next[Bones];
        std::memcpy(Next,Data+Prefix,sizeof(Next));
        constexpr int Parents[]={-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19,8,12,7,11};
        const auto Inside=[](Vec V)
        {
            return std::abs(V.X)<2 && std::abs(V.Y)<2 && std::abs(V.Z)<2;
        };
        for (int I=0; I<Bones; ++I)
            if (Next[I].Parent!=Parents[I] || !Inside(Next[I].Bind)) return false;
        std::vector<Pose> Frames(Total);
        std::memcpy(Frames.data(),Data+Prefix+sizeof(Next),Total*sizeof(Pose));
        for (const auto& P : Frames)
        {
            if (!Inside(P.Hips)) return false;
            for (const auto Q : P.Local) if (!(std::abs(Dot(Q,Q)-1)<.0001f)) return false;
        }
        std::copy_n(Next,Bones,Rig);
        // Проверка для двухзвенной IK. Совпадения родительских индексов
        // недостаточно, например после ретаргета на более короткую голень.
        LegChain=true;
        for (int Side:{0,1})
        {
            const float X=Side ? -.095f:.095f;
            const Vec Expected[]={{X,.94f,0},{X,.50f,0},{X,.08f,0},{X,.035f,.12f}};
            for (int I=0;I<4;++I)
            {
                const auto A=Rig[13+4*Side+I].Bind;
                const auto B=Expected[I];
                if (std::abs(A.X-B.X)>.0001f || std::abs(A.Y-B.Y)>.0001f ||
                    std::abs(A.Z-B.Z)>.0001f) LegChain=false;
            }
        }
        Keys.swap(Frames);
        return true;
    }

    // Read-only bind data for hierarchical pose transitions after Load.
    int ParentOf(int I) const {return Rig[I].Parent;}
    template<typename Vector> Vector BindPoint(int I) const
    {
        const auto P=Rig[I].Bind;
        return {P.X,P.Y,P.Z};
    }
    bool SupportsFootIK() const {return LegChain && !Keys.empty();}

    // Постановочный ключ. Тот же скелет, порядок XYZW и длины костей,
    // что у походки. При ошибке не трогаем буфер последнего кадра.
    bool Keyframe(float HipHeight,const float (&Local)[Bones][4],float* Out) const
    {
        if (!Out || Keys.empty() || !(HipHeight>0 && HipHeight<2.f)) return false;
        Pose Frame{};
        Frame.Hips={0,HipHeight,0};
        for (int I=0; I<Bones; ++I)
        {
            const auto& Q=Local[I];
            Frame.Local[I]={Q[0],Q[1],Q[2],Q[3]};
            if (!(std::abs(Dot(Frame.Local[I],Frame.Local[I])-1.f)<.0001f)) return false;
        }
        Skin(Frame,Out);
        return true;
    }

    // Полный цикл, от контакта левой пятки до следующего. Длины из
    // Human.pose при 2 и 5.5 м/с. Фазу увеличиваем на путь / StrideCm.
    static float StrideCm(float Run01)
    {
        return 159.f+(300.91125f-159.f)*Weight(Run01);
    }

    void Sample(float Seconds,float StridePhase01,float Move01,float Run01,float Airborne01,
                float VerticalCmPerSecond,float Steer,float* Out,const UpperBody* Acting=nullptr) const
    {
        if (!Out) return;
        if (Keys.empty())
        {
            std::fill_n(Out,Bones*12,0.f);
            for (int I=0; I<Bones; ++I) Out[I*12]=Out[I*12+5]=Out[I*12+10]=1.f;
            return;
        }
        if (std::abs(Steer)<=1)
        {
            const float X=(Steer+1)*.5f*(Steering-1);
            const int J=std::min(int(X),Steering-2);
            Skin(Mix(Keys[Total-Steering+J],Keys[Total-Steering+J+1],X-J),Out);
            return;
        }
        const float Phase=Clean(StridePhase01), Move=Weight(Move01), Run=Weight(Run01), Air=Weight(Airborne01);
        auto Motion=[&](int State)
        {
            const int Start=State*Block;
            const auto Moving=[&]()
            {
                if (Run==1) return Loop(Start+Idle+Stride,Stride,Phase);
                const Pose Walk=Loop(Start+Idle,Stride,Phase);
                return Run==0 ? Walk : Mix(Walk,Loop(Start+Idle+Stride,Stride,Phase),Run);
            };
            if (Move==1) return Moving();
            Pose Rest=Loop(Start,Idle,Clean(Seconds)/Period);
            if (Acting && Acting->IdleTime!=0 && !State)
            {
                const Pose Personal=Loop(Start,Idle,Clean(Acting->IdleTime)/Period);
                for (int I=1;I<=12;++I) Rest.Local[I]=Personal.Local[I];
                for (int I=21;I<Bones;++I) Rest.Local[I]=Personal.Local[I];
            }
            return Move==0 ? Rest : Mix(Rest,Moving(),Move);
        };
        auto Finish=[&](Pose P)
        {
            if (Acting && Air<1) Overlay(P,*Acting,Move,Air,Phase);
            Skin(P,Out);
        };
        if (Air==0) { Finish(Motion(0)); return; }
        const float V=std::clamp(Clean(VerticalCmPerSecond)*.0012f,-1.f,1.f);
        const Pose Apex=Motion(2);
        const Pose Jump=V==0 ? Apex : Mix(Apex,Motion(V<0 ? 1 : 3),std::abs(V));
        Finish(Air==1 ? Jump : Mix(Motion(0),Jump,Air));
    }
};
}
