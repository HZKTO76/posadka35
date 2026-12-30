// №26. Кухонные заказы «Старлета» и чай на стойке. См UE, +X от зрителя.
// Термобумага, штампы, обойма и чай используют параметры поверхности MI_1.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaShift::Props
{
using PosadkaStory::Handset::Mesh;
namespace Counter
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Roll{0xd3c8ac,.91f,.002f},Edge{0x89745a,.96f,0.f},Back{0xbfb69f,.93f,0.f},
    Toner{0x050708,.81f,.001f},Ribbon{0x161617,.89f,.01f},Stamp{0x700e08,.81f,.004f},
    Biro{0x07153e,.61f,.002f};

// Низ опирается на стол по двум поперечным полосам, между ними
// оставлено 0,09 мм для чернил на обороте. Концы скручиваются
// с разными радиусами. Кромка повторяет зубья ножа принтера.
inline void SheetStock(Mesh& M,int Number)
{
    constexpr double Xs[]{-7.8,-7.52,-7.27,-6.99,-6.73,-6.46,-5.2,-4.6,-4.2,0.,
                           4.2,4.6,5.2,6.46,6.73,6.99,7.27,7.52,7.8};
    constexpr unsigned NX=18,NY=52,Stride=NY+1;
    static_assert(std::size(Xs)==NX+1);
    const auto Surface=[&](unsigned I,unsigned J,bool Top)
    {
        const double V=J*2./NY-1.,Y=V*5.1;
        double X=Xs[I];
        if (I==0 || I==NX)
        {
            const double Tooth=.117*(J%2)+.0026*((J*11+I+Number*3)%18);
            X-=std::copysign(Tooth+(J<2 && I==0 ? .069:0.),X);
        }
        const double Bend=std::pow(std::max(0.,std::abs(X)-6.46),2.);
        const double Peak=X<0. ? .095+.023*V:.132-.035*V;
        const double Z=Bend*(Peak+.016*std::sin(Number*2.67+V*2.)+.009*V*V);
        const double Gap=Number==35 && std::abs(X)<=4.2 ? .009:0.;
        return Point{X,Y,Z+(Top ? .035:Gap)};
    };
    for (bool Top:{false,true})
        for (unsigned I=0;I<=NX;++I) for (unsigned J=0;J<=NY;++J)
        {
            const auto P=[&](unsigned U,unsigned V){return Surface(U,V,Top);};
            const auto A=Minus(P(I+(I<NX),J),P(I-(I>0),J));
            const auto B=Minus(P(I,J+(J<NY)),P(I,J-(J>0)));
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add(P(I,J),Unit(Scale(Cross(A,B),Top ? 1.:-1.)),Top ? Roll:Back);
            if (I && J)
            {
                const auto L=K-Stride;
                if (Top) M.Indices.insert(M.Indices.end(),{L-1,L,K-1,L,K,K-1});
                else M.Indices.insert(M.Indices.end(),{L-1,K-1,L,L,K-1,K});
            }
        }
    const auto End=[&](unsigned I,unsigned J,unsigned U,unsigned V)
    {
        const Point A=Surface(I,J,false),B=Surface(U,V,false);
        const auto N=Unit(Cross(Minus(B,A),{0.,0.,1.}));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(A,N,Edge);M.Add(Surface(I,J,true),N,Edge);
        M.Add(B,N,Edge);M.Add(Surface(U,V,true),N,Edge);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+2,K+1,K+3});
    };
    for (unsigned I=0;I<NX;++I)
    {
        End(I,0,I+1,0);
        End(I+1,NY,I,NY);
    }
    for (unsigned J=0;J<NY;++J)
    {
        End(NX,J,NX,J+1);
        End(0,J+1,0,J);
    }
}

inline void Circle(Pen P,double R,double Weight,Finish F,int N,bool Broken=false)
{
    for (int I=0;I<N;++I)
    {
        if (Broken && (I==7 || I==17)) continue;
        const double A=2.*Pi*I/N,B=A+2.*Pi/N;
        P.Line(Weight,F,{{R*std::cos(A),R*std::sin(A)},{R*std::cos(B),R*std::sin(B)}});
    }
}

inline void ItemName(Mesh& M,double X,std::u32string_view Word)
{
    for (std::size_t I=0;I<Word.size();++I)
    {
        const Pen P{M,{X,-4.+.536*I,.046},true};
        const char32_t C=Word[I];
        switch (C)
        {
        case U'Ч':
            P.Line(.073,Ribbon,{{-.161,.29},{-.161,.043},{-.096,-.012},{.161,-.012}});
            P.Line(.073,Ribbon,{{.161,.29},{.161,-.29}}); break;
        case U'Й':
            P.Line(.057,Ribbon,{{-.12,.4},{-.031,.35},{.033,.35},{.121,.4}});
            [[fallthrough]];
        case U'И':
            P.Line(.073,Ribbon,{{-.16,.279},{-.16,-.26},{.16,.26},{.16,-.279}}); break;
        case U'Г': P.Line(.073,Ribbon,{{-.16,-.285},{-.16,.25},{.197,.25}}); break;
        case U'П': P.Line(.073,Ribbon,{{-.16,-.285},{-.16,.25},{.16,.25},{.16,-.285}}); break;
        case U'Б':
            P.Line(.073,Ribbon,{{.187,.25},{-.16,.25},{-.16,-.25},{.082,-.25},{.16,-.18},
                {.16,-.063},{.09,.003},{-.16,.003}}); break;
        case U'Щ':
            P.Line(.067,Ribbon,{{-.179,.28},{-.179,-.25},{.157,-.25},{.157,.28}});
            P.Line(.067,Ribbon,{{-.013,.28},{-.013,-.25}});
            P.Line(.064,Ribbon,{{.122,-.25},{.219,-.25},{.219,-.353}}); break;
        default:P.Text(Word.substr(I,1),.51,Ribbon); break;
        }
    }
}

inline void Print(Mesh& M,int Number)
{
    constexpr double Z=.046;
    Pen{M,{5.91,0.,Z},true}.Text(U"СТАРЛЕТ",.87,Toner,.14,.154);
    for (double S:{-1.,1.}) Pen{M,{5.91,3.78*S,Z},true}.Star(.41,Stamp);
    Pen{M,{4.98,0.,Z},true}.Text(U"ХАРОВСК",.374,Ribbon);
    const char32_t Id[]={U'3',char32_t(U'0'+Number-30),0};
    Pen{M,{2.96,.92,Z},true}.Text(Id,2.49,Toner,0.,.147);
    const Pen No{M,{2.91,-2.81,Z},true};
    No.Line(.134,Toner,{{-.72,-.7},{-.72,.66},{.06,-.63},{.06,.72}});
    Circle(Pen{M,{3.22,-2.23,Z},true},.236,.111,Toner,16);
    No.Line(.121,Toner,{{.29,-.11},{.89,-.11}});
    for (double H:{1.24,-1.58})
        for (int I=-8;I<=8;++I)
            Pen{M,{H,I*.52,Z},true}.Line(.043,Ribbon,{{-.17,0.},{.17,0.}});
    // В каждом заказе ровно та сумма, которую набирает кассир.
    const auto Item=[&](double X,std::u32string_view Name,std::u32string_view Price)
    {
        ItemName(M,X,Name);
        for (int I=0;I<11;++I)
            Pen{M,{X-.19,-.74+.287*I,Z},true}.Line(.045,Ribbon,{{-.037,0.},{.045,0.}});
        Pen{M,{X,3.61,Z},true}.Text(Price,.496,Toner);
    };
    if (Number==34) {Item(.32,U"ЧАЙ",U" 80");Item(-.76,U"ПИРОГ",U"100");}
    else if (Number==35) {Item(.32,U"ЧАЙ Х2",U"160");Item(-.76,U"ТОСТ",U"100");}
    else {Item(.32,U"БОРЩ",U"240");Item(-.76,U"ЧАЙ",U" 80");}
    const auto Sum=Number==34 ? U"180":Number==35 ? U"260":U"320";
    Pen{M,{-3.11,-.89,Z},true}.Text(Sum,1.91,Toner,0.,.14);
    const Pen Ruble{M,{-3.12,2.79,Z},true};
    Ruble.Line(.194,Toner,{{-.32,-.81},{-.32,.76},{.36,.76},{.574,.65},{.64,.39},{.54,.144},{.34,.041},{-.62,.041}});
    Ruble.Line(.159,Toner,{{-.63,-.29},{.31,-.29}});
    // Двойной след неровно прижатой подушки, беглая метка смены.
    const Pen Seal{M,{-5.33,-3.57,.052},true};
    Circle(Seal,.851,.054,Stamp,39,true);
    Circle(Seal,.746,.029,Stamp,36,true);
    Seal.Star(.39,Stamp);
    const auto K=M.Vertices.size();
    Pen{M,{0.,0.,Z},true}.Text(U"КАССА 1",.38,Ribbon);
    Yaw(M,K,{-5.91,2.58,0.},0.);
    Noise R{unsigned(Number)*537u};
    for (int I=0;I<26;++I)
    {
        const double W=.029+.071*R.Next();
        const double L=I%6 ? .413:.528;
        Pen{M,{-5.86,-2.13+.114*I,Z},true}.Line(W,Ribbon,{{0.,-L},{0.,L}});
    }
}

// Шариковая ручка на обратной стороне среднего заказа. Сначала
// пишем в читаемой ориентации и поворачиваем только штрихи.
inline void Address(Mesh& M)
{
    const auto K=M.Vertices.size();
    const Pen B{M,{1.65,-3.,0.},true};
    B.Line(.139,Biro,{{.74,.98},{-.45,1.03},{-.51,-.98},{.218,-1.01},{.53,-.85},
                      {.69,-.56},{.65,-.18},{.39,.067},{-.48,.102}});
    const Pen I{M,{1.65,-1.08,0.},true};
    I.Line(.14,Biro,{{-.58,1.06},{-.58,-.98},{.61,.97},{.57,-1.08}});
    for (double Y:{.92,2.9})
        Pen{M,{1.66,Y,0.},true}.Line(.148,Biro,{{-.81,-1.04},{-.48,-.93},{-.31,-.41},
                         {-.24,.49},{-.22,1.02},{.49,1.03},{.53,-1.07}});
    const Pen F{M,{-1.41,-3.09,0.},true};
    F.Line(.149,Biro,{{.03,1.24},{-.036,-1.07}});
    F.Line(.125,Biro,{{.11,.772},{-.42,.75},{-.777,.54},{-.811,.1},{-.611,-.39},
                       {-.29,-.52},{.326,-.48},{.754,-.24},{.831,.168},{.771,.516},{.456,.759},{.05,.781}});
    const Pen A{M,{-1.41,-1.04,0.},true};
    A.Line(.143,Biro,{{-.72,-1.03},{-.06,1.06},{.086,1.07},{.68,-1.09}});
    A.Line(.117,Biro,{{-.51,-.29},{.59,-.27}});
    Pen{M,{-1.41,.91,0.},true}.Line(.143,Biro,{{-.51,-1.07},{-.48,1.02},{.57,1.07},{.54,-1.12}});
    const Pen Seven{M,{-1.31,3.53,0.},true};
    Seven.Line(.157,Biro,{{-.72,1.06},{.68,1.1},{-.234,-1.17}});
    Seven.Line(.123,Biro,{{-.47,.04},{.61,.086}});
    Seven.Line(.075,Biro,{{-1.21,-1.59},{-.54,-1.52},{.61,-1.41}});
    for (auto J=K;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        const double X=V.Position[0],Y=V.Position[1];
        V.Position[0]=-float(X+.041*Y+.023*std::sin(4.*Y+X));
        V.Position[1]=float(Y+.162*X+.018*std::sin(5.*X-Y));
        V.Position[2]=.0006f;
        V.Normal[2]=-1.f;
    }
}
}

inline Mesh Ticket(int Number)
{
    if (Number<34 || Number>36) return {};
    Mesh M;
    Counter::SheetStock(M,Number);
    Counter::Print(M,Number);
    if (Number==35) Counter::Address(M);
    return M;
}

namespace Counter
{
constexpr Finish Alloy{0x716150,.35f,.69f},Silver{0x938d79,.235f,.81f},Tea{0x1e0903,.145f,.009f},
    Rim{0x70502c,.22f,.022f},AmberTea{0x3e1504,.19f,.01f},Crystal{0x697f78,.12f,.03f},Glint{0xc9ddca,.116f,.032f};

// Шестнадцать плоских граней с узкими зализами. Сверху круглый
// ободок переходит в тёмную внутреннюю поверхность и мениск чая.
inline void Facets(Mesh& M)
{
    const auto K=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,16,{
        {.63,2.64,-89.,Alloy},{.84,2.763,-28.,Rim},{1.62,2.788,-1.,AmberTea},
        {5.37,2.857,-2.,AmberTea},{7.86,2.919,-2.,AmberTea},{8.16,2.949,-9.,Rim},
        {8.421,2.961,-3.,Rim},{8.51,2.961,1.,Crystal},{8.62,2.987,6.,Crystal},
        {9.48,2.987,1.,Crystal},{9.58,2.944,41.,Glint},{9.61,2.86,83.,Glint},
        {9.576,2.754,137.,Crystal},{9.47,2.724,175.,Crystal},{8.48,2.689,178.,Rim},
        {8.39,2.655,152.,Rim},{8.34,2.45,98.,AmberTea},{8.336,2.1,90.,Tea}});
    constexpr double Arc=Pi/8.;
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double X=V.Position[0],Y=V.Position[1],H=V.Position[2];
        const double R=std::hypot(X,Y);
        if (H>=8.62 || H<1. || R<2.73) continue;
        const double A=std::atan2(Y,X);
        const double C=std::round(A/Arc)*Arc;
        const double F=H<7.87 ? 1.:std::clamp((8.62-H)/.75,0.,1.);
        const double S=1.+F*(std::cos(.5*Arc)/std::cos(A-C)-1.);
        V.Position[0]=float(X*S);
        V.Position[1]=float(Y*S);
        const double B=F*(C-A)+A;
        const auto N=Unit({std::cos(B),std::sin(B),V.Normal[2]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    for (int I=0;I<7;++I)
    {
        const double A=3.42+.153*I,R=2.55-.09*std::sin(3.67*I),D=.045+.03*std::cos(2.11*I);
        M.Part({R*std::cos(A),R*std::sin(A),8.345},Axis::Top,0.,0.,3,{
            {0.,D,0.,Rim},{D*.56,D*.79,44.,Rim},{D*.72,D*.54,78.,Tea}});
    }
}

// Обод и прорезной орнамент подстаканника. Рёбра лежат по касательной,
// поэтому между ними видно янтарное стекло.
inline void Holder(Mesh& M)
{
    M.Part({},Axis::Top,0.,0.,11,{
        {0.,3.11,-90.,Alloy},{.063,3.31,-28.,Silver},{.18,3.33,0.,Silver},
        {.327,3.21,49.,Alloy},{.44,3.17,11.,Alloy},{.493,3.245,-41.,Brass},
        {.57,3.25,1.,Dull},{.655,3.12,43.,Alloy},{.99,3.023,18.,Alloy},
        {1.16,3.064,-3.,Silver},{1.215,3.109,-19.,Brass},{1.31,3.087,26.,Brass},
        {1.49,3.011,62.,Alloy},{1.515,2.676,87.,Alloy}});
    M.Part({},Axis::Top,0.,0.,11,{
        {5.39,2.894,-78.,Alloy},{5.46,3.082,-47.,Silver},{5.58,3.129,-11.,Brass},
        {5.66,3.134,3.,Dull},{5.794,3.087,26.,Alloy},{6.018,3.134,-21.,Silver},
        {6.121,3.163,7.,Silver},{6.23,3.102,71.,Silver},{6.26,2.741,87.,Alloy}});
    for (int I=0;I<16;++I)
    {
        const auto K=M.Vertices.size();
        Shell(M,{-2.78,0.,1.37},Axis::Top,.33,.27,4.15,.121,Alloy,2,.061);
        for (double S:{-1.,1.})
            Tube(M,Silver,.096,6,.57,{{-2.94,0.,1.53},{-3.03,S*.605,3.32},{-2.94,0.,5.48}});
        if (I>=2 && I<=14)
        {
            Disk(M,{-3.031,0.,3.38},.182,.124,Brass,3);
            Disk(M,{-3.12,0.,3.38},.126,.081,Dull,2);
        }
        Yaw(M,K,{},I*22.5);
    }
    Disk(M,{-2.708,0.,3.45},1.951,.54,Alloy,8);
    Disk(M,{-3.204,0.,3.45},1.786,.134,Brass,8);
    Disk(M,{-3.316,0.,3.45},1.661,.101,Maroon,8);
    Pen{M,{-3.43,0.,3.26}}.Text(U"35",1.07,Paper,.117,.127);
    Pen{M,{-3.43,0.,4.54}}.Star(.353,Gilt);
    Tube(M,Silver,.216,10,.687,{{0.,2.979,5.79},{0.,4.698,5.94},
        {0.,4.673,2.453},{0.,3.001,1.13}});
    for (double H:{1.19,5.81})
        Tube(M,Alloy,.372,10,0.,{{0.,2.78,H},{0.,3.313,H}});
}

// Ручка ложки опирается на край стакана. Чаша ниже уровня непрозрачного чая.
inline void Spoon(Mesh& M)
{
    const auto K=M.Vertices.size();
    Shell(M,{0.,0.,7.54},Axis::Top,.12,.389,3.93,.059,Silver,3,.028);
    Shell(M,{0.,0.,10.34},Axis::Top,.151,.75,1.28,.074,Silver,4,.063);
    for (double S:{-1.,1.})
        Tube(M,Alloy,.031,7,0.,{{S*.217,-.066,10.48},{S*.237,-.066,11.41}});
    Tube(M,Brass,.077,8,0.,{{0.,-.061,11.13},{0.,-.061,11.36}});
    constexpr double Lean=.56;
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double Z=V.Position[2];
        V.Position[1]+=float(2.635+Lean*(Z-9.5));
        const auto N=Unit({V.Normal[0],V.Normal[1],V.Normal[2]-Lean*V.Normal[1]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    Yaw(M,K,{},-39.);
}
}

inline Mesh Glass()
{
    Mesh M;
    Counter::Facets(M);
    Counter::Holder(M);
    Counter::Spoon(M);
    return M;
}
}
