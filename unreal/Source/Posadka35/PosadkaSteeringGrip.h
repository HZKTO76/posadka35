// Хват обода ВАЗ-2114 в кадрах через ветровое стекло. Сантиметры UE.
// Скелет P35G ведёт плечо, локоть и запястье. Четыре пальца делят две
// кости, поэтому форму контакта уточняем по привязке вершин P35H/P35W.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaSteeringGrip
{
using PosadkaRig::Vec;
struct Grip
{
    static constexpr float Radius=18.2f;
    static constexpr Vec Centre{40,0,63};
    static constexpr Vec Axis{.91308894f,0,.40776045f},Up{-.40776045f,0,.91308894f};
    struct Hand
    {
        Vec Out,Along;
        float Shift,Spoke[4],Slide=0,Support=0;
    };
    Hand Hands[2]{};
    float Cos,Sin;
    static float Ramp(float X,float A,float B)
    {
        const float T=std::clamp((X-A)/(B-A),0.f,1.f);
        return T*T*(3-2*T);
    }

    explicit Grip(const float* Bones,float Angle):Cos(std::cos(Angle)),Sin(std::sin(Angle))
    {
        for (int I=0;I<2;++I)
        {
            const float Side=I ? -1.f:1.f;
            PosadkaRig::Transform M;
            std::memcpy(M.M,Bones+12*(I ? 11:7),sizeof(M.M));
            const Vec Ref=M.Point({Side*.1803f,.730f,-.005f}).UE(100)+Centre*(-1.f);
            const Vec Radial=Ref+Axis*(-Ref.Dot(Axis));
            auto& H=Hands[I];
            H.Out=Radial.Unit();
            H.Along=Vec{0,Side*H.Out.Dot(Up),0}+Up*(-Side*H.Out.Y);
            H.Shift=22.f-std::sqrt(Radial.Size2());
            // Переходим в систему повёрнутого руля. Вблизи одной из
            // трёх спиц пальцы отпускают внутреннюю кромку по очереди.
            constexpr float Bands[]={4.3f,1.5f,-1.25f,-3.7f};
            const float A=std::atan2(H.Out.Dot(Up),H.Out.Y)+Angle;
            // Большой палец проходит над спицей раньше указательного.
            // Поднимаем кончик плавно, ещё до входа на скругление.
            const auto GapToSpoke=[](float T)
            {
                const float Z=16.f*std::sin(T),Y=16.f*std::cos(T);
                return std::min(std::abs(Z+1.35f)-2.35f,Z<0 ? std::abs(Y)-2.4f:20.f);
            };
            H.Support=1.f-Ramp(GapToSpoke(A-Side*.52f),1.8f,4.7f);
            for (int D=0;D<4;++D)
            {
                const float T=A-Side*Bands[D]/Radius;
                H.Spoke[D]=1.f-Ramp(GapToSpoke(T),1.55f,3.1f);
            }
        }
    }

    // В P35H у большого пальца одна кость. Координата вдоль неё
    // в исходной позе одинакова для обеих рук и всех курток.
    static void Oppose(const Hand& H,float X,float Y,float Z,float Thenar,float Release,
                       float& Reach,float& Across,float& Depth,Vec* N,Vec* T)
    {
        const float U=(14.5f-X)*.78f+(76.2f-Y)*.50f+(Z-6.6f)*.36f;
        if (U<=0.f) return;
        // Противопоставление у основания и сгиб концевой фаланги.
        // При передаче обода сначала снимаем давление с подушечки.
        const float Load=Thenar*(1.f-Ramp(Release,.02f,.57f)*.9f);
        const float Prox=.17f*Load*Ramp(U,0.f,1.9f);
        const float Distal=Load*Ramp(U,1.65f,3.5f);
        const float Flex=.55f*Distal,Curl=(.36f-.115f*H.Support)*Distal;
        const float C=std::cos(Prox),S=std::sin(Prox);
        const float A=std::cos(Flex),B=std::sin(Flex);
        const float D=std::cos(Curl),E=std::sin(Curl);
        const auto Rotate=[&](float& R,float& L,float& F,float W)
        {
            // Локальные оси ладони. Нормаль и касательная следуют тем
            // же поворотам без переносов между суставами.
            R-=15.7f*W;
            L-=9.3f*W;
            F+=2.75f*W;
            const float X1=R*A-L*B;
            const float L1=L*A+R*B+1.5f*W;
            const float X2=X1*D+F*E-2.5f*W;
            F=F*D-X1*E-2.75f*W;
            R=X2*C-L1*S+18.2f*W;
            L=X2*S+L1*C+7.8f*W;
        };
        Rotate(Reach,Across,Depth,1.f);
        for (Vec* V:{N,T})
            if (V)
            {
                float R=V->Dot(H.Out),L=V->Dot(H.Along),F=V->Dot(Axis);
                Rotate(R,L,F,0.f);
                *V=H.Out*R+H.Along*L+Axis*F;
            }
    }

    void Apply(const PosadkaRig::Vertex& V,Vec& P,Vec* N=nullptr,Vec* T=nullptr,float Release=0.f) const
    {
        if (V.P.Y>=.79f || V.P.Y<.6f || std::abs(V.P.X)<.09f ||
            std::abs(V.P.X)>.25f || std::abs(V.P.Z)>.10f) return;
        int Palm=0,Thumb=0;
        for (int I=0;I<4;++I)
        {
            const int J=V.Joint[I];
            if (J==7 || J==8 || J==11 || J==12 || J==21 || J==22) Palm+=V.Weight[I];
            if (J==23 || J==24) Thumb+=V.Weight[I];
        }
        if (!Palm && !Thumb) return;
        const int I=V.P.X<0.f;
        const auto& H=Hands[I];
        const float Relax=std::max(H.Slide,I ? Release:0.f);
        const float Y=100.f*V.P.Y,X=100.f*std::abs(V.P.X),Z=100.f*V.P.Z;
        // Не меняем шов с рукавом и привязку предплечья.
        const float Strength=Ramp(79.f-Y,0.f,3.f)*(Palm+Thumb)/255.f;
        const Vec Original=P+Centre*(-1.f);
        const float A=Original.Dot(Axis),B=Original.Dot(H.Out)+H.Shift;
        const float L=Original.Dot(H.Along);
        float Across=L,Depth=A,Reach=B-.52f+.37f*Ramp(Y,73.1f,74.9f);
        // Подушечка под указательным пальцем опирается на наружную
        // кромку раньше перепонки. Сохраняем толщину складки при сгибе.
        Reach+=.26f*Ramp(Z,2.f,3.f)*Ramp(Y,71.6f,73.f)*Ramp(Y,76.f,74.f);
        const float Thenar=std::max(Thumb/255.f,Ramp(Z+.68f*(Y-73.f),5.f,9.f)*Ramp(17.f-X,0.f,3.f));
        const float Fold=Ramp(75.5f-Y,0.f,3.6f)*(1.f-Thenar);
        if (Thenar>0)
        {
            // Сначала отводим большой палец от тыльной стороны спицы.
            Depth-=Thenar*((1.33f+.7f*Relax)*Ramp(79.f-Y,0.f,5.f));
            Reach-=Thenar*.43f;
            Oppose(H,X,Y,Z,Thenar,Relax,Reach,Across,Depth,N,T);
        }
        if (Fold>0)
        {
            const float D=73.f-Y;
            const int Digit=Z>2.45f+.12f*D ? 0:Z>.25f-.16f*D ? 1:Z>-2.425f-.27f*D ? 2:3;
            constexpr float Root[]={17.16f,17.48f,17.9f,17.65f};
            constexpr float Bend[]={.36f,.316f,.327f,.465f};
            constexpr float Fan[]={.08f,-.17f,-.32f,-.45f};
            const float U=std::max(0.f,D);
            const float Pad=X-Root[Digit]+Bend[Digit]*U;
            const float Arc=Z-Fan[Digit]*U*Ramp(U,1.8f,4.5f);
            const float Phi=.62f+D*(Digit==3 ? .412f:.324f);
            const float Delta=std::max(0.f,Phi-1.57f),Lift=std::max(H.Spoke[Digit],Relax);
            const float Angle=Phi-Delta*Lift;
            const float R=2.72f+.9f*Pad+.16f*Lift-(Digit==3 ? .39f:0.f);
            const float C=std::cos(Angle),S=std::sin(Angle);
            const float Sn=std::sin(Arc/Radius),Cs=std::cos(Arc/Radius);
            const float Unwrap=Relax;
            const float Outer=Radius+R*C-Delta*Lift*3.f*(1.f-Unwrap);
            Across+=(Outer*Sn-L)*Fold;
            Depth+=(R*S+Delta*Unwrap*2.6f-Depth)*Fold;
            Reach+=(Outer*Cs-Reach)*Fold;
            if (N || T)
            {
                const Vec Rad=H.Out*Cs+H.Along*Sn;
                const Vec ArcAxis=H.Along*Cs+H.Out*(-Sn);
                const Vec Back=Axis*S+Rad*C,Forward=Axis*C+Rad*(-S);
                const auto Roll=[&](Vec Bind,Vec Base)
                {
                    const Vec Goal=Back*(I ? -Bind.X:Bind.X)+Forward*(-Bind.Y)+ArcAxis*Bind.Z;
                    return (Base*(1.f-Fold)+Goal*Fold).Unit();
                };
                if (N) *N=Roll(V.N,*N);
                if (T)
                {
                    *T=Roll(V.T,*T);
                    if (N) *T=(*T+*N*(-N->Dot(*T))).Unit();
                }
            }
        }
        // Овал с внутренними выемками. Не продавливаем кожу сквозь обод.
        const float Rho=std::sqrt(Reach*Reach+Across*Across),Dr=Rho-Radius;
        // Восемь утолщений и прилив к боковым спицам. Профиль
        // зависит от направления вершины в системе вращающегося руля.
        const Vec Plane=H.Out*Reach+H.Along*Across;
        const float Vertical=(Plane.Y*Sin+Plane.Dot(Up)*Cos)/Rho;
        const float Cos2=2.f*Vertical*Vertical-1.f;
        const float Quad=2.f*Cos2*Cos2-1.f;
        const float Profile=1.565f+.105f*Ramp(std::abs(Quad),.65f,1.f);
        const float Web=Ramp(Y,71.f,72.2f)*Ramp(Z,1.f,2.5f);
        const float Width=Profile+(1.71f-Profile)*Web;
        const float Outer=Profile+(1.68f-Profile)*Web+.26f*Ramp(Y,73.f,74.9f);
        const float Inner=Dr<0 ? 1.71f+.34f*Ramp(std::abs(Vertical),.55f,.18f):Outer;
        const float Dist=std::sqrt(Depth*Depth/(Width*Width)+Dr*Dr/(Inner*Inner));
        if (Dist<1.f && Dist>1.e-5f)
        {
            const float Stretch=1.f/Dist;
            Depth*=Stretch;
            const float Ratio=(Radius+Dr*Stretch)/Rho;
            Across*=Ratio;
            Reach*=Ratio;
        }
        const Vec Goal=Centre+Axis*Depth+H.Out*Reach+H.Along*Across;
        P=P*(1.f-Strength)+Goal*Strength;
    }
};
}
