// №92. Завершение сцены у отбойника. Дорога 22 в тех же сантиметрах,
// что и ClashStage. Материалы, нормали и порядок обхода как у Handset.
#pragma once
#include "PosadkaClashRoad.h"
#include "PosadkaFirstDeck.h"

namespace PosadkaTerms::Props
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;

inline constexpr Finish Zinc{0x797d79,.42f,.69f},Dull{0x515955,.62f,.45f},
    Glint{0x9a9d95,.29f,.78f},Crease{0x282e2e,.61f,.38f},Stain{0x72371a,.84f,.07f},
    ShellWhite{0xbab9ac,.54f,.18f},Ruby{0xd50f03,.18f,.08f},Bezel{0x131719,.49f,.05f};

// На Y = −370 кончается покрытие и меняется уклон. Отметки второй
// кромки взяты в тех же сечениях из P35M 63. Здесь Y от −490 до −370.
inline double Shoulder(double X,double Y)
{
    constexpr double Rim[]={-155.89738,-143.85420,-131.71339,-119.70513,-107.67894,
        -95.79976,-83.98740,-72.32825,-60.82454};
    const auto* Row=PosadkaClash::Road::Detail::Profile+9;
    int I=0;
    while (I+2<int(std::size(Rim)) && X>Row[I+1].Along) ++I;
    const auto A=Row[I],B=Row[I+1];
    const double U=(X-A.Along)/(B.Along-A.Along),V=(Y+490.)/120.;
    if (U+V<=1.) return Rim[I]+U*(Rim[I+1]-Rim[I])+V*(A.Left-Rim[I]);
    return B.Left+(1.-U)*(A.Left-B.Left)+(1.-V)*(Rim[I+1]-B.Left);
}

inline void SidePad(Mesh& M,Point P,double W,double H,double Depth,double R,Finish F,
                    double Side=1.,int Segments=3)
{
    const auto Start=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Back,W,H,Depth,R,F,Segments,.17);
    for (auto J=Start;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        const auto Turn=[Side](float* A)
        {
            const float X=A[0];
            A[0]=float(-Side*A[1]);A[1]=float(Side*X);
        };
        Turn(V.Position);Turn(V.Normal);
        V.Position[0]+=float(P.X);V.Position[1]+=float(P.Y);V.Position[2]+=float(P.Z);
    }
}

// Двухволновой профиль. Последние 90 см развёрнуты к откосу.
// Небольшая заломина в цинке у места, где останавливается капитан.
inline Point Wave(double X,double H,double Lift)
{
    const double S=std::clamp((std::abs(X-300.)-1710.)/90.,0.,1.);
    const double U=(X-532.)/35.,V=(H-20.+.038*(X-532.))/7.;
    const double Deform=1.85*std::exp(-U*U-V*V);
    const double Fold=3.73*(1.-std::cos(H*Pi/8.));
    return {X,-421.18+Fold-30.*S*S-Deform+Lift,Shoulder(X,-445.)+45.+H-16.*S*S};
}
inline void Quad(Mesh& M,Point A,Point B,Point C,Point D,Finish F)
{
    const auto N=Unit(Cross(Minus(C,A),Minus(B,A)));
    const auto K=Mesh::Index(M.Vertices.size());
    for (auto Q:{A,B,C,D}) M.Add(Q,N,F);
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3});
}

inline void Strip(Mesh& M,double Start,double End,int Sections,double Offset,bool Joint)
{
    constexpr int Edges=32;
    for (bool Front:{false,true})
    {
        const double Lift=Offset+(Front ? 0.:-.46);
        for (int I=0;I<=Sections;++I)
        {
            const double X=Start+(End-Start)*I/Sections;
            for (int J=0;J<=Edges;++J)
            {
                const double H=Front ? J:Edges-J;
                const Point Tangent=Minus(Wave(X+.02,H,Lift),Wave(X-.02,H,Lift));
                const Point Up=Minus(Wave(X,H+.02,Lift),Wave(X,H-.02,Lift));
                const auto N=Unit(Front ? Cross(Up,Tangent):Cross(Tangent,Up));
                Finish F=Front ? Zinc:Dull;
                if (H==0. || H==32.) F=Glint;
                else if (H<4. || std::abs(H-16.)<1.2) F=Dull;
                if (Joint) F=I==Sections ? Crease:Glint;
                else if (Front && H>4.)
                {
                    const int Delta=int(13.*std::sin(.043*X+.87*H)*std::cos(.019*X-.25*H));
                    F.RGB=unsigned(int(F.RGB)+Delta*0x010101);
                }
                const auto K=Mesh::Index(M.Vertices.size());
                M.Add(Wave(X,H,Lift),N,F);
                if (I && J)
                {
                    const auto A=K-Edges-2,B=K-1;
                    M.Indices.insert(M.Indices.end(),{A,B,K,A,K,A+1});
                }
            }
        }
    }
    for (int I=0;I<Sections;++I)
    {
        const double A=Start+(End-Start)*I/Sections,B=Start+(End-Start)*(I+1)/Sections;
        for (double H:{0.,32.})
        {
            const double L=Offset-(H ? 0.:.46),R=Offset-(H ? .46:0.);
            Quad(M,Wave(A,H,L),Wave(B,H,L),Wave(B,H,R),Wave(A,H,R),Glint);
        }
    }
    for (double X:{Start,End}) for (int J=0;J<Edges;++J)
    {
        const double L=Offset-(X==Start ? 0.:.46),R=Offset-(X==Start ? .46:0.);
        Quad(M,Wave(X,J,L),Wave(X,J+1.,L),Wave(X,J+1.,R),Wave(X,J,R),Crease);
    }
}

inline void Rivet(Mesh& M,double X,double H,double Offset)
{
    auto P=Wave(X,H,Offset-.13);
    SidePad(M,P,3.68,3.68,.47,1.84,Crease,1.,2);
    P.Y+=.36;
    SidePad(M,P,2.57,2.57,1.18,1.285,Glint,1.,2);
}
inline void Post(Mesh& M,double X,int I)
{
    const double Z=Shoulder(X,-445.);
    // П-образный профиль заглублён в насыпь. Башмак за волной виден
    // между стойками в косых ракурсах со стороны съезда.
    for (double S:{-1.,1.}) Stroke(M,{X,-445.+7.*S,Z+32.},13.,1.24,71.,Zinc);
    Stroke(M,{X-5.81,-445.,Z+32.},1.38,13.,71.,Dull);
    Stroke(M,{X,-445.,Z+67.5},13.4,15.54,1.04,Glint);
    for (double S:{-1.,1.}) Stroke(M,{X+5.45*S,-429.,Z+59.},1.16,17.6,16.8,Dull);
    Stroke(M,{X,-428.9,Z+66.97},11.6,17.5,.96,Zinc);
    Stroke(M,{X,-422.26,Z+60.},12.,1.54,14.,Crease);
    Rivet(M,X,16.,I%2 ? .54:0.);
    if (I%2)
    {
        Strip(M,X-14.,X+14.,4,.54,true);
        for (double U:{-8.,8.}) for (double H:{8.,24.}) Rivet(M,X+U,H,.54);
    }
    if (I%4==2)
    {
        // Световозвращатель на белом отгибе. Панели разных цветов
        // смотрят на встречные направления. Узкая полоса видна в фас.
        Stroke(M,{X,-428.8,Z+72.},1.44,14.,20.6,ShellWhite);
        for (int S:{-1,1})
        {
            const Axis A=S>0 ? Axis::Back:Axis::Face;
            Shell(M,{X+.62*S,-428.8,Z+75.},A,11.,12.,.98,.72,Bezel);
            Shell(M,{X+1.49*S,-428.8,Z+75.},A,9.51,10.38,.73,.62,S<0 ? Ruby:ShellWhite);
            for (int J=-1;J<=1;++J)
                Stroke(M,{X+2.25*S,-428.8,Z+75.+2.96*J},.14,8.5,.25,S<0 ? Finish{0xfa4a20,.22f,.15f}:Glint);
        }
        SidePad(M,{X,-420.8,Z+61.},9.,6.,1.44,.82,Bezel);
        SidePad(M,{X,-419.5,Z+61.},7.5,4.47,.93,.58,Ruby);
    }
}
inline void Scuffs(Mesh& M)
{
    // Окисление кромки и полированные следы вдоль двух выступов.
    for (int I=0;I<81;++I)
    {
        const double A=I<54 ? 506.+45.*std::cos(I*37.11):-1341.+118.*(I-54);
        const double W=3.8+17.1*(1.+std::cos(13.63*I));
        const double H=(I%3 ? 24.:8.)+1.88*std::cos(3.23*I);
        for (int J=0;J<10;++J)
        {
            const double X=A+W*J/10.,Y=X+.1*W;
            const double B=H-.022*(X-A)+.046*std::sin(3.*J),C=H-.022*(Y-A)+.046*std::sin(3.*(J+1));
            const double L=.19+.018*(I%5);
            const double R=.018+.12*(1.-std::abs(J-4.5)/5.);
            Quad(M,Wave(X,B-R,L),Wave(Y,C-R,L),Wave(Y,C+R,L),Wave(X,B+R,L),I%4 ? Dull:Stain);
        }
    }
}
}

inline Mesh Rail()
{
    Mesh M;
    Detail::Strip(M,-1500.,2100.,360,0.,false);
    for (int I=0;I<18;++I) Detail::Post(M,-1400.+200.*I,I);
    Detail::Scuffs(M);
    return M;
}

// Цельнолитой бутафорский силуэт. Центр закрытой ладони в начале
// координат, ось +X вперёд. Цветная глухая торцевая грань и цельная
// перемычка под ладонь. Никаких полостей и подвижных частей.
inline Mesh Pistol()
{
    using namespace Detail;
    constexpr Finish Slate{0x191f25,.38f,.16f},Soft{0x0d1115,.68f,.02f},
        Rim{0x343d42,.35f,.18f},Seal{0xd36f18,.46f,.04f},Inlay{0x533727,.55f,.02f};
    Mesh M;
    SidePad(M,{0.,-1.64,-1.16},4.72,10.56,3.28,.83,Soft,1.,6);
    SidePad(M,{0.,-1.72,-6.16},4.87,.83,3.44,.23,Slate,1.,4);
    for (double S:{-1.,1.})
    {
        SidePad(M,{0.,S*1.58,-1.77},4.17,7.78,.17,.73,Inlay,S,5);
        for (int I=0;I<13;++I)
            SidePad(M,{0.,S*1.74,-4.91+.52*I},3.21,.18,.079,.09,Soft,S,2);
    }
    for (auto& V:M.Vertices)
    {
        V.Position[0]+=.16f*V.Position[2];
        auto& N=V.Normal;
        N[2]-=.16f*N[0];
        const float L=std::hypot(N[0],N[1],N[2]);
        for (float& A:N) A/=L;
    }
    SidePad(M,{4.36,-1.34,3.97},17.33,2.24,2.68,.78,Slate,1.,5);
    SidePad(M,{4.64,-.96,1.89},5.92,3.75,1.92,1.33,Soft,1.,6);
    SidePad(M,{5.85,-1.51,5.73},21.55,3.49,3.02,.55,Slate,1.,6);
    for (double S:{-1.,1.})
    {
        SidePad(M,{4.73,.95*S,1.97},4.14,2.28,.064,.94,Bezel,S,4);
        SidePad(M,{5.7,1.48*S,6.9},19.88,.21,.102,.105,Rim,S,4);
        SidePad(M,{1.72,1.48*S,5.42},3.57,.81,.106,.27,Rim,S,3);
        SidePad(M,{.72,1.579*S,5.42},1.06,.29,.054,.122,Seal,S,3);
    }
    Shell(M,{16.49,0.,5.77},Axis::Back,2.93,3.18,.51,.57,Seal,6);
    return M;
}
}
