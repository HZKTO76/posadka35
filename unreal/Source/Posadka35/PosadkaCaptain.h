// №92. Капитан Витя. Fit применяется один раз к независимой копии P35H.
// Руки и лицо остаются на родных суставах. Фуражка и детали кителя
// заданы в сантиметрах UE до поворота костей головы (4) и груди (2).
#pragma once
#include "PosadkaOral.h"
#include "PosadkaScalp.h"
#include "PosadkaFirstDeck.h"

namespace PosadkaCaptain
{
using PosadkaStory::Handset::Mesh;
namespace Tailor
{
using PosadkaRig::Vec;
using PosadkaPortrait::Ramp;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Axis;
using namespace PosadkaStory::FirstDeck::Detail;

constexpr Finish Serge{0x040811,.82f,.015f},Pocket{0x060a14,.74f,.016f},
    Lapel{0x090f1d,.72f,.02f},Edge{0x101825,.74f,.04f},Piping{0x69070a,.63f,.04f},
    FeltBand{0x020408,.91f,0.f},Leather{0x030406,.34f,.07f},Brim{0x020203,.21f,.13f},
    Brass{0x8c5622,.36f,.8f},Glint{0xdb9b42,.28f,.84f},Stitch{0x1b2734,.84f,.01f},
    Badge{0x8d0c06,.29f,.24f},Letter{0xafb8b9,.46f,.15f};

inline float Bell(float X,float Width)
{
    const float U=X/Width;
    if (std::abs(U)>=1.f) return 0.f;
    const float W=1.f-U*U;
    return W*W;
}

// Поле смещений в миллиметрах. Оставляем орбиту и полосу смыкания губ
// в координатах артикуляции. По краям форма плавно переходит в скулы.
inline Vec Shape(Vec P)
{
    const float A=std::abs(P.X),S=P.X<0.f ? -1.f:1.f,H=P.Y,Z=P.Z;
    const float Side=Ramp(24,55,A)*Ramp(94,71,A);
    const float Jaw=Side*Bell(H-1584,61)*Ramp(-10,68,Z);
    const float JawTip=Bell(A,43)*Ramp(76,123,Z)*Bell(H-1556,29);
    const float Temple=Side*Ramp(30,95,Z)*Bell(H-1630,38);
    const float Nose=Bell(A,24)*Ramp(149,173,Z)*Bell(H-1626,24);
    const float Bridge=Bell(A,12)*Ramp(135,161,Z)*Bell(H-1650,31);
    const float Arch=Bell(A-29,33)*Ramp(109,158,Z)*Bell(H-1681,12);
    const float Neck=Bell(H-1535,49)*Ramp(9,41,A)*Ramp(87,49,A)*Ramp(96,59,Z);
    const float Crease=Bell(A-(19+.32f*(1620-H)),4.8f)*Bell(H-1611,19)*Ramp(112,139,Z);
    const float Fold=Bell(H-1647+.13f*(A-33),5.1f)*Bell(A-33,21)*Ramp(122,138,Z);
    const float Corner=Bell(A-40,17)*Ramp(96,131,Z)*Bell(H-1604,34);
    return {S*(10.9f*Jaw+4.7f*Temple+4.1f*Neck)+P.X*(.15f*Nose+.22f*Bridge+.11f*JawTip)+1.4f*Nose,
        -3.8f*Jaw-4.5f*JawTip-1.7f*Nose-(1.7f+.44f*S)*Arch-.65f*Corner,
        7.2f*JawTip+2.3f*Jaw+3.2f*Temple-5.3f*Nose+3.1f*Bridge+3.45f*Arch-1.65f*Crease-.93f*Fold-2.2f*Corner};
}

// Переносим касательную дифференциалом и нормаль обратной
// транспонированной матрицей, в том числе на втором ключе моргания.
template<class Delta> inline void Sculpt(Vec& P,Vec& N,Vec* Tangent,Delta F)
{
    const auto Q=P*1000.f;
    const auto Column=[&](Vec AxisValue)
    {
        return AxisValue+(F(Q+AxisValue*.1f)+F(Q+AxisValue*(-.1f))*(-1.f))*5.f;
    };
    const auto X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
    using PosadkaPortrait::Cross;
    N=(Cross(Y,Z)*N.X+Cross(Z,X)*N.Y+Cross(X,Y)*N.Z).Unit();
    if (Tangent) *Tangent=(X*Tangent->X+Y*Tangent->Y+Z*Tangent->Z).Unit();
    P=P+F(Q)*.001f;
}
inline std::uint8_t Pigment(float C)
{
    return std::uint8_t(std::clamp(C+.5f,0.f,255.f));
}
inline void Face(PosadkaRig::Section& Head)
{
    for (auto& K:Head.Blink)
    {
        const auto& A=Head.Rest[K.Id];
        Vec P=A.P,N=A.N,Closed=P+K.P,Normal=N+K.N;
        Sculpt(P,N,nullptr,Shape);
        Sculpt(Closed,Normal,nullptr,Shape);
        K.P=Closed+P*(-1.f);K.N=Normal+N*(-1.f);
    }
    for (auto& V:Head.Rest)
    {
        const auto Q=V.P*1000.f;
        const float A=std::abs(Q.X),H=Q.Y;
        const float Temple=Ramp(53,67,A)*Bell(H-1661,46)*Bell(Q.Z-54,37);
        const float Stubble=Ramp(1626,1599,H)*Ramp(50,118,Q.Z)*
            std::max(Ramp(1585,1568,H),Ramp(28,48,A));
        const float Moustache=Bell(H-1605+.058f*A,7.4f)*Ramp(31,21,A)*Ramp(123,145,Q.Z);
        const float Crease=Bell(A-(19+.32f*(1620-H)),3.1f)*Bell(H-1611,19)*Ramp(116,139,Q.Z);
        const float Eye=Bell(H-1649,8)*Bell(A-32,23)*Ramp(118,139,Q.Z);
        const float Tone=1.f-.49f*Moustache-.17f*Crease-.16f*Eye;
        V.Color[0]=Pigment(V.Color[0]*Tone*(.87f-.29f*Stubble));
        V.Color[1]=Pigment(V.Color[1]*Tone*(.93f-.21f*Stubble)+4.f*Temple);
        V.Color[2]=Pigment(V.Color[2]*Tone*(.95f-.15f*Stubble)+7.f*Temple);
        Sculpt(V.P,V.N,&V.T,Shape);
    }
}
inline void Groom(PosadkaRig::Section& Hair)
{
    for (std::size_t I=0;I<Hair.Rest.size();++I)
    {
        auto& V=Hair.Rest[I];
        const bool Top=I<8121*8;
        const auto Root=Top ? (Hair.Rest[I/8*8].P+Hair.Rest[I/8*8+1].P)*.5f:V.P;
        const float A=std::abs(Root.X);
        const float Noise=float(((I/(Top ? 8:4))*2654435761u)&65535u)/65535.f;
        const float White=Top ? Ramp(.054f,.071f,A)*Ramp(1.727f,1.678f,Root.Y):.22f;
        const float Tint=Top ? (4.f+White*(8.f+29.f*Noise)):2.f+Noise*(Root.Y>1.648f ? 3.f:9.f);
        V.Color[0]=Pigment(Tint*1.17f);V.Color[1]=Pigment(Tint*1.02f);V.Color[2]=Pigment(Tint*.92f);
        if (Top)
        {
            // Короткая стрижка под околышем, сохранены места выхода прядей.
            const auto Mid=(Hair.Rest[I/2*2].P+Hair.Rest[I/2*2+1].P)*.5f;
            const auto Short=(Mid+Root*(-1.f))*(-.68f);
            if (I%2==0)
            {
                V.P=V.P+Short;
                auto& Pair=Hair.Rest[I+1];
                Pair.P=Pair.P+Short;
            }
        }
        else Sculpt(V.P,V.N,&V.T,Shape);
    }
}

inline Vec Torso(Vec P)
{
    const float A=std::abs(P.X);
    const float Coat=Ramp(812,1030,P.Y)*Ramp(1522,1465,P.Y);
    const float Side=Ramp(91,193,A);
    const float Cuff=Ramp(824,1048,P.Y)*Ramp(1300,1134,P.Y);
    const float Front=Ramp(82,157,P.Z)*Ramp(1130,1250,P.Y)*Ramp(1487,1434,P.Y);
    return {P.X*(.05f*Coat*Side-.026f*Side*Cuff),0.f,-20.f*Front-7.6f*Coat*Ramp(-39,-118,P.Z)};
}

inline void Dress(PosadkaRig::Section& Body)
{
    for (auto& V:Body.Rest)
    {
        const auto P=V.P*1000.f;
        Finish F=Serge;
        const auto Group=V.Color[0];
        if (Group==102) F=P.Y<30 ? FeltBand:Leather;
        else if (Group==128 && P.Y<900) F={0x773f26,.58f,.014f};
        else if (Group==230) F=P.Y<930 ? Finish{0x04060c,.84f,.015f}:Pocket;
        else if (Group==242) F=FeltBand;
        else if (P.Y<873) F=Lapel;
        const float Groove=std::sin(P.Y*.212f+P.X*.038f+P.Z*.016f);
        const float Grain=.968f+.053f*Groove+.071f*V.N.Y+.037f*std::sin(P.X*.39f+P.Z*.17f);
        V.Color[0]=Pigment((F.RGB>>16)*Grain);
        V.Color[1]=Pigment(((F.RGB>>8)&255u)*Grain);
        V.Color[2]=Pigment((F.RGB&255u)*Grain);
        V.Color[3]=255;
        V.U=-12.f-F.Rough-.029f*Groove;V.V=-12.f-F.Metal;
        if (P.Y>810 && P.Y<1524) Sculpt(V.P,V.N,&V.T,Torso);
    }
}
}

inline bool Fit(PosadkaRig::Model& Rig)
{
    if (Rig.Parts[PosadkaRig::Body].Rest.size()!=15519 ||
        Rig.Parts[PosadkaRig::Eyes].Index.size()!=9856*3 ||
        Rig.Parts[PosadkaRig::Teeth].Rest.size()!=14824 ||
        Rig.Parts[PosadkaRig::Hair].Rest.size()!=91980) return false;
    auto Copy=Rig;
    if (!PosadkaPortrait::Fit(Copy) || !PosadkaScalp::Fit(Copy) || !PosadkaOral::Fit(Copy,false)) return false;
    Tailor::Face(Copy.Parts[PosadkaRig::Face]);
    Tailor::Groom(Copy.Parts[PosadkaRig::Hair]);
    Tailor::Dress(Copy.Parts[PosadkaRig::Body]);
    Rig=std::move(Copy);
    return true;
}

namespace Tailor
{
// Выпуклая чеканка. Независимая нормаль каждой грани даёт блик
// на скатах звезды, не нарушая плавности околыша под ней.
inline void Star(Mesh& M,Point P,double Radius,bool OnTop=false)
{
    const auto Map=[&](double X,double Y,double Z)
    {
        return Plus(P,OnTop ? Point{-Z,Y,X}:Point{X,Y,Z});
    };
    const auto End=[&](int I)
    {
        const double A=I*Pi/5.,R=Radius*(I%2 ? .445:1.);
        return Map(0.,R*std::sin(A),R*std::cos(A));
    };
    for (int I=0;I<10;++I)
    {
        const auto A=Map(.29*Radius,0.,0.),B=End(I),C=End(I+1);
        const auto N=Unit(Cross(Minus(C,A),Minus(B,A)));
        const auto K=Mesh::Index(M.Vertices.size());
        for (const auto Q:{A,B,C}) M.Add(Q,N,Glint);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2});
    }
}
inline void Roundel(Mesh& M,Point P,double R)
{
    M.Part(P,Axis::Back,0.,0.,9,{
        {-.12*R,R,-61.,Brass},{.05*R,R,7.,Brass},{.12*R,.94*R,57.,Glint},
        {.15*R,.87*R,92.,Brass},{.15*R,.81*R,92.,Glint},{.11*R,.76*R,121.,Brass},
        {.12*R,.69*R,89.,Badge},{.16*R,.54*R,73.,Badge}});
    Star(M,Plus(P,{.172*R,0.,0.}),R*.49);
    for (int I=0;I<28;++I)
    {
        const double A=Pi*I/14.,S=std::sin(A)*R,C=std::cos(A)*R;
        Tube(M,Glint,R*.021,7,0.,{Plus(P,{.15*R,.78*S,.78*C}),Plus(P,{.14*R,.94*S,.94*C})});
    }
}
inline void Peak(Mesh& M)
{
    const auto Start=M.Vertices.size();
    // Широкая тулья со смещённой вперёд вершиной, кант и шов по кругу.
    M.Part({},Axis::Top,0.,0.,22,{
        {169.32,8.12,-72.,FeltBand},{169.51,8.46,-16.,FeltBand},
        {169.62,8.54,-6.,Piping},{169.86,8.55,6.,Piping},
        {170.12,8.49,3.,Serge},{171.22,8.49,0.,Serge},
        {173.68,8.42,1.,Serge},{173.82,8.61,-18.,Piping},
        {173.96,8.65,12.,Piping},{174.09,8.59,37.,Piping},
        {174.17,8.69,-29.,Pocket},{174.64,9.37,-56.,Pocket},
        {175.77,11.74,-63.,Pocket},{176.51,12.93,-44.,Pocket},
        {177.24,13.33,-17.,Pocket},{177.53,13.34,16.,Edge},
        {177.75,13.17,32.,Piping},{177.86,12.94,67.,Piping},
        {178.11,12.16,75.,Lapel},{178.39,10.46,83.,Lapel},
        {178.57,8.16,87.,Lapel},{178.71,3.89,89.,Lapel}});
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double Z=V.Position[2],X=V.Position[0];
        const double U=std::clamp((Z-174.)/3.6,0.,1.);
        const double K=1.33-.229*U;
        const double D=Z>=174. && Z<177.6 ? (1.02-.229*X)/3.6:0.;
        const double Tilt=.08*std::clamp((Z-169.)/9.,0.,1.);
        const double E=1.+X*.08/9.;
        const auto N=Unit({V.Normal[0]*E-Tilt*V.Normal[2],
            V.Normal[1]*(K*E-Tilt*D),V.Normal[2]*K-D*V.Normal[0]});
        V.Position[0]=float(6.31+X*K+U*1.02);
        V.Position[2]=float(Z+Tilt*X);
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    // Скруглённый козырёк с лаковой кромкой и утопленной строчкой.
    const auto K=M.Vertices.size();
    Shell(M,{15.63,0.,169.49},Axis::Top,19.82,15.63,.43,7.81,Brim,15,.19);
    for (int I=-1;I<=1;I+=2)
        Tube(M,Edge,.058,8,1.33,{{15.12,9.07*I,169.91},{19.27,8.56*I,169.91},
            {21.3,6.94*I,169.91},{22.51,4.64*I,169.91},{22.87,2.48*I,169.91},{22.89,0.,169.91}});
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double X=V.Position[0],Y=V.Position[1];
        const auto N=Unit({V.Normal[0]+.135*V.Normal[2],V.Normal[1]+.038*Y*V.Normal[2],V.Normal[2]});
        V.Position[2]-=float(.135*(X-17.)+.019*Y*Y);
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    // Плетёный шнур и боковые пуговицы. Обе жилы огибают овал фуражки.
    for (double D:{-1.,1.})
    {
        for (int I=0;I<58;++I)
        {
            const auto At=[&](int J)
            {
                const double A=(J-29)*.044;
                return Point{6.31+(11.48+.11*D*std::cos(J*1.8))*std::cos(A),
                    (8.71+.08*D*std::cos(J*1.8))*std::sin(A),
                    170.76+.88*std::sin(A)*std::sin(A)+D*.135*std::sin(J*1.8)};
            };
            Tube(M,D<0. ? Brass:Glint,.146,8,0.,{At(I),At(I+1)});
        }
        Shell(M,{9.65,8.18*D,171.69},Axis::Top,1.08,1.54,1.27,.49,Brass,5,.23);
    }
    Roundel(M,{17.54,0.,172.91},1.69);
    for (double S:{-1.,1.}) for (int J=0;J<5;++J)
    {
        const double A=J*.4;
        Tube(M,Brass,.097,8,0.,{{17.48-.1*A,S*(.91+.6*A),171.72+.65*A},
            {17.39-.1*A,S*(1.6+.36*A),172.04+.77*A}});
    }
}
}

inline Mesh Hat()
{
    Mesh M;
    Tailor::Peak(M);
    return M;
}

namespace Tailor
{
// Вышивка на нагрудной планке. Смотрит вдоль +X, чтение от +Y к -Y.
inline void Patch(Mesh& M)
{
    Shell(M,{.79,8.,138.5},Axis::Back,11.84,3.41,.32,.31,FeltBand);
    Shell(M,{1.08,8.,138.5},Axis::Back,11.57,3.22,.09,.24,Piping);
    Shell(M,{1.16,8.,138.5},Axis::Back,11.29,2.96,.08,.19,Serge);
    for (int I=0;I<7;++I)
    {
        const double Y=12.56-1.52*I;
        const auto Thread=[&](double A,double B,double C,double D)
        {
            Tube(M,Letter,.092,8,0.,{{1.283,Y-A,138.53+B},{1.283,Y-C,138.53+D}});
        };
        if (I!=2 && I!=6) Thread(-.51,-.79,-.51,.79);
        Thread(.51,-.79,.51,.79);
        if (I<3 || I==6) Thread(-.51,.79,.51,.79);
        if (I==1 || I==4) Thread(-.51,-.79,.51,-.79);
        if (I==2) Thread(-.59,-.79,-.37,.79);
        if (I==3 || I==5) Thread(-.51,-.79,.51,.79);
        if (I==4) Thread(.58,-.74,.58,-1.07);
        if (I==6)
        {
            Thread(-.51,.79,-.51,.02);
            Thread(-.51,.02,.51,.02);
            Thread(-.51,-.79,.26,.02);
        }
    }
}

inline void PocketFlap(Mesh& M,double S)
{
    const double Y=S*8.;
    const auto Start=M.Vertices.size();
    Shell(M,{-1.07,Y,131.02},Axis::Back,14.81,23.83,1.96,1.37,Serge,5,.52);
    Shell(M,{.82,Y,127.6},Axis::Back,13.18,14.02,1.07,.86,Pocket,4,.29);
    Shell(M,{1.84,Y,127.5},Axis::Back,3.08,13.49,.37,.43,Lapel,4,.16);
    Shell(M,{1.82,Y,133.17},Axis::Back,13.54,4.51,.53,.91,FeltBand,4,.21);
    Shell(M,{2.27,Y,133.36},Axis::Back,13.46,4.17,.24,.82,Lapel,4,.11);
    Tube(M,Edge,.071,8,.41,{{2.51,Y-6.25,135.09},{2.51,Y-6.25,131.69},
        {2.51,Y+6.25,131.69},{2.51,Y+6.25,135.09}});
    for (double D:{-1.,1.})
        Tube(M,Edge,.064,8,0.,{{1.9,Y+D*6.08,121.17},{1.9,Y+D*6.08,130.89}});
    M.Part({2.52,Y,132.84},Axis::Back,0.,0.,8,{{-.07,.72,-71.,Leather},{.13,.72,4.,Leather},
        {.22,.67,41.,Steel},{.27,.57,75.,Trim},{.33,.27,83.,Leather}});
    if (S>0.) Patch(M);
    else
    {
        Roundel(M,{1.18,Y,138.77},2.09);
        Shell(M,{.87,Y,136.46},Axis::Back,4.63,.96,.28,.42,Brass,4,.13);
        for (int J=0;J<8;++J)
            Stroke(M,{1.16,Y+J*.42-1.47,136.46},.046,.105,.42,FeltBand);
    }
    // Планки наклонены по грудной клетке, независимые фаски по линии застёжки.
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[0]+=float(15.55-.35*(V.Position[2]-134.)-.194*S*(V.Position[1]-Y));
        const auto N=Unit({V.Normal[0],V.Normal[1]+.194*S*V.Normal[0],V.Normal[2]+.35*V.Normal[0]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
}

inline void Rank(Mesh& M,double S)
{
    const auto K=M.Vertices.size();
    const double Y=14.23*S;
    Shell(M,{3.04,Y,-1.46},Axis::Top,13.77,5.52,1.48,.71,Serge,5,.28);
    Shell(M,{3.04,Y,-.07},Axis::Top,13.45,5.38,.35,.61,Piping);
    Shell(M,{3.04,Y,.26},Axis::Top,13.14,5.14,.19,.57,Pocket);
    Stroke(M,{3.04,Y,.45},.31,12.97,.069,Piping);
    for (double U:{-1.,1.}) Tube(M,Edge,.054,7,0.,{{3.04+U*2.19,Y-6.02,.47},{3.04+U*2.19,Y+6.02,.47}});
    // Капитанские звёзды и пуговица у воротника.
    for (double D:{-1.,1.}) Star(M,{3.04+D*1.14,Y+S*4.14,.48},.83,true);
    for (double D:{1.61,-1.02}) Star(M,{3.04,Y+S*D,.48},.83,true);
    Shell(M,{3.04,Y-S*4.73,.43},Axis::Top,1.31,1.31,.29,.655,Brass,6,.14);
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[2]+=float(150.76-.289*S*(V.Position[1]-Y)-.061*(V.Position[0]-3.04));
        const auto N=Unit({V.Normal[0]+.061*V.Normal[2],V.Normal[1]+.289*S*V.Normal[2],V.Normal[2]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
}

inline void Zip(Mesh& M)
{
    const auto Start=M.Vertices.size();
    Shell(M,{-.79,0.,132.76},Axis::Back,2.59,28.3,1.65,.51,Leather,5,.31);
    for (int I=0;I<64;++I)
        Shell(M,{.78,I%2 ? .11:-.11,119.46+.398*I},Axis::Back,.72,.23,.17,.112,Trim,2,.053);
    Shell(M,{.84,0.,145.09},Axis::Back,1.32,2.14,.44,.34,Steel,4,.19);
    Tube(M,Nickel,.125,8,.44,{{1.31,0.,145.57},{1.69,.34,145.11},{1.51,.36,142.31},
        {1.43,-.47,142.32},{1.54,-.31,145.11},{1.31,0.,145.36}});
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[0]+=float(16.29-.358*(V.Position[2]-134.));
        const auto N=Unit({V.Normal[0],V.Normal[1],V.Normal[2]+.358*V.Normal[0]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
}
}

inline Mesh Jacket()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        Tailor::PocketFlap(M,S);
        Tailor::Rank(M,S);
    }
    Tailor::Zip(M);
    return M;
}
}
