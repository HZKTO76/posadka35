// №23–24. Мотель «Старлет» над прачечной. В UE вид вдоль +X,
// Z от пола. Стойка, ключ и номер — независимые компоненты MI_1.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaStarlet::Room
{
namespace Craft
{
inline void SplitRing(Mesh& M,Point At,double R,double WireR,bool Flat)
{
    constexpr unsigned N=36,D=8;
    for (unsigned I=0;I<=N;++I)
    {
        const double A=2.*Pi*I/N,C=std::cos(A),S=std::sin(A);
        for (unsigned J=0;J<D;++J)
        {
            const double B=2.*Pi*J/D,T=std::cos(B),V=std::sin(B);
            const auto K=Mesh::Index(M.Vertices.size());
            const auto L=K-J+(J+1)%D;
            const auto Q=[&](double X,double Y,double Z){return Flat ? Point{Z,Y,-X}:Point{X,Y,Z};};
            M.Add(Plus(At,Q(WireR*V,C*(R+WireR*T),S*(R+WireR*T))),Q(V,C*T,S*T),Nickel);
            if (I) M.Indices.insert(M.Indices.end(),{K-D,L-D,K,K,L-D,L});
        }
    }
}

inline void Bell(Mesh& M)
{
    M.Part({-4.,35.,105.},Axis::Top,0.,0.,12,{
        {0.,4.96,-90.,Rubber},{.14,5.46,-58.,Bakelite},{.37,5.56,-4.,Bakelite},
        {.75,5.55,10.,Bakelite},{.96,5.33,55.,Brass},{1.17,5.13,27.,Dull},
        {1.32,5.04,64.,Bakelite},{1.46,4.71,83.,Bakelite},{1.58,2.2,85.,Felt},
        {1.94,2.2,2.,Steel},{2.,4.54,-84.,Steel},{2.19,4.79,-34.,Nickel},
        {2.5,4.84,4.,Nickel},{2.6,4.72,41.,Brass},{3.56,4.53,15.,Brass},
        {4.39,4.22,25.,Gilt},{5.08,3.75,39.,Gilt},{5.69,3.09,51.,Gilt},
        {6.14,2.25,68.,Brass},{6.41,1.31,81.,Gilt},{6.45,.83,82.,Gilt},
        {6.56,.63,34.,Steel},{6.7,.54,58.,Felt},{6.71,.32,90.,Nickel},
        {7.87,.32,0.,Nickel},{7.93,1.13,-83.,Steel},{8.14,1.34,-21.,Nickel},
        {8.4,1.34,8.,Nickel},{8.59,1.15,55.,Nickel},{8.71,.6,82.,Nickel}});
    for (int I=0;I<32;++I)
    {
        const double A=I*Pi/16.;
        Tube(M,Steel,.058,5,0.,{{-4.+1.331*std::cos(A),35.+1.331*std::sin(A),113.14},
                               {-4.+1.331*std::cos(A),35.+1.331*std::sin(A),113.4}});
    }
}

// Штампованная пластина с номером и лицевой вставкой. В декорации
// крючки соответствуют местам выдачи, седьмой остаётся пустым.
inline void Rack(Mesh& M)
{
    Shell(M,{149.,0.,145.},Axis::Face,139.,51.,6.5,4.,Lacquer,5,1.15);
    Plaque(M,{142.6,0.,145.},135.,47.,.98,3.2,Brass);
    Plaque(M,{141.8,0.,145.},133.,45.,.96,2.72,Pine);
    for (int N=1;N<=8;++N)
    {
        const double Y=15.7*(N-4.5);
        const char32_t No[]={char32_t(U'0'+N),0};
        Plaque(M,{140.98,Y,158.},11.6,8.8,1.23,1.54,N==7 ? Vermilion:Dull);
        Pen{M,{139.69,Y,158.}}.Text(No,5.35,Porcelain);
        Disk(M,{140.96,Y,149.6},1.46,1.3,Brass,3);
        Tube(M,Gilt,.39,8,.71,{{140.,Y,149.6},{135.,Y,149.6},{134.46,Y,151.33}});
        if (N==7 || N==3) continue;
        const auto Start=M.Vertices.size();
        const double Shift=std::sin(7.71*N);
        SplitRing(M,{0.,0.,0.},1.92,.14,false);
        Plaque(M,{.33,0.,-8.5},6.23,13.9,.64,3.1,N%3 ? Maroon:Jade,5);
        Plaque(M,{-.26,0.,-9.1},5.51,11.56,.22,2.75,Brass,4);
        Plaque(M,{-.43,0.,-9.1},4.98,10.98,.21,2.49,N%3 ? Vermilion:Bottle,4);
        Pen{M,{-.69,0.,-9.1}}.Text(No,4.21,Gilt);
        Disk(M,{-.25,0.,-2.89},.61,.23,Nickel,3);
        Tube(M,Steel,.44,7,0.,{{.61,1.,-1.49},{.61,4.,-10.7}});
        Disk(M,{.82,1.31,-3.44},1.48,.63,Nickel,4);
        for (auto K=Start;K<M.Vertices.size();++K)
        {
            auto& V=M.Vertices[K];
            for (auto* P:{V.Position,V.Normal})
            {
                const double C=std::cos(.095*Shift),S=std::sin(.095*Shift),U=P[1],H=P[2];
                P[1]=float(C*U-S*H); P[2]=float(S*U+C*H);
            }
        }
        Yaw(M,Start,{136.3,Y,147.94},9.*Shift);
    }
    for (double S:{-1.,1.}) for (double Z:{125.,165.})
        Disk(M,{140.93,63.4*S,Z},.69,.67,Gilt,3);
    Shell(M,{149.,0.,193.},Axis::Face,209.,41.,5.46,7.4,Elm,5,1.26);
    Plaque(M,{143.64,0.,193.},205.,37.,1.21,6.65,Brass,5);
    Plaque(M,{142.56,0.,193.},202.,34.17,.86,5.78,Bottle,5);
    Pen{M,{141.55,.5,187.85}}.Text(U"СТАРЛЕТ",16.51,Maroon,.168,.173);
    Pen{M,{141.41,0.,188.55}}.Text(U"СТАРЛЕТ",16.51,Light,.168,.151);
    Pen{M,{141.43,0.,203.08}}.Text(U"МОТЕЛЬ",4.86,Gilt,0.,.111);
    for (double S:{-1.,1.})
    {
        Pen{M,{141.49,79.*S,191.}}.Star(11.8,Gilt);
        for (int J=0;J<3;++J)
            Pen{M,{141.46,0.,201.5+J*1.35}}.Line(.59,Brass,{{(20.+3.*J)*S,0.},{(58.-J*2.)*S,0.}});
    }
}

// Зелёный плафон из двух слоёв опалового стекла, тумблер и ввод шнура.
inline void OfficeLamp(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,8,{{0.,8.,-90.,Felt},{.5,8.6,-32.,Brass},{1.14,8.63,13.,Dull},
        {1.61,8.15,48.,Brass},{1.92,6.93,75.,Brass},{2.13,6.18,62.,Gilt},
        {2.93,4.21,78.,Bottle},{3.37,2.44,75.,Bottle},{4.86,1.61,23.,Brass},
        {5.63,.95,56.,Brass},{26.52,.95,0.,Brass},{26.96,1.45,-37.,Gilt},
        {28.,1.46,13.,Brass},{28.64,1.17,72.,Brass}});
    Tube(M,Brass,.56,10,2.3,{{0.,-15.9,36.},{0.,-15.9,28.},{0.,15.9,28.},{0.,15.9,36.}});
    for (double S:{-1.,1.})
        Tube(M,Gilt,.98,12,0.,{{0.,S*13.,36.},{0.,S*16.93,36.}});
    M.Part({0.,0.,33.},Axis::Top,8.28,0.,8,{{0.,5.95,-81.,Light},{.25,6.25,-40.,Porcelain},
        {.68,6.34,-5.,Jade},{1.14,6.22,20.,Jade},{1.34,6.12,14.,Bottle},
        {3.43,5.59,23.,Bottle},{5.61,4.39,38.,Jade},{6.9,2.89,61.,Jade},
        {7.65,1.1,78.,Bottle},{7.78,.58,83.,Bottle}});
    Tube(M,Brass,.074,6,0.,{{-1.,11.,33.},{-1.41,11.23,20.}});
    Shell(M,{-1.41,11.23,18.9},Axis::Top,.92,.92,2.,.46,Brass,4,.38);
    Yaw(M,Begin,{15.,-68.,105.},11.);
    Tube(M,Rubber,.36,7,4.,{{22.,-67.,106.},{27.,-66.,105.41},{33.,-58.,105.41},{34.,-55.,23.}});
}

inline void Paperwork(Mesh& M)
{
    // Тетрадь учёта с пружиной, закладкой и ручкой.
    const auto Begin=M.Vertices.size();
    Shell(M,{},Axis::Top,20.,24.,.51,.7,Bottle,4,.14);
    Shell(M,{0.,.23,.46},Axis::Top,18.45,22.7,1.17,.35,Paper,3,.12);
    for (int I=-6;I<=6;++I)
    {
        Stroke(M,{1.55*I,.52,1.64},.054,15.,.018,Silk);
        SplitRing(M,{1.61*I,-8.85,1.23},.81,.082,false);
    }
    Stroke(M,{0.,-5.1,1.654},21.,.06,.018,Maroon);
    Tube(M,Ink,.59,10,0.,{{-8.,6.,2.23},{8.,5.,2.23}});
    Tube(M,Nickel,.26,8,0.,{{8.,5.,2.23},{9.48,4.91,2.23}});
    Tube(M,Steel,.14,6,.29,{{-7.3,5.98,2.74},{-7.16,5.99,3.06},{-3.,5.68,3.02}});
    Yaw(M,Begin,{-.6,-36.1,105.},-12.);
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,36.,18.,1.84,1.26,Elm);
    for (int I=-1;I<=1;++I)
    {
        const double Y=I*11.6,Z=12.4+(I+1)*1.22;
        Shell(M,{3.,Y,Z},Axis::Face,11.,21.4,1.7,.53,Paper);
        Plaque(M,{1.32,Y,Z},10.86,21.3,.12,.53,I==0 ? Vermilion:Bottle);
        Pen{M,{1.17,Y,Z+2.1}}.Text(U"35",5.05,Porcelain,.13);
        Pen{M,{1.17,Y,Z+7.2}}.Text(U"ХАРОВСК",1.21,Light);
        for (int J=0;J<5;++J)
            Stroke(M,{1.15,Y-1.25+.16*J,Z-1.66-.64*J},.05,6.91-.32*J,.16,Paper);
    }
    Shell(M,{1.3,0.,5.9},Axis::Face,35.,8.65,1.47,1.2,Brass,3,.33);
    Plaque(M,{-.11,0.,5.9},33.4,7.03,.44,1.01,Elm);
    Yaw(M,Start,{1.,80.,105.},-14.);
}

inline void Grille(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        for (int J=0;J<9;++J)
        {
            const double Y=(45.+J*9.86)*S;
            Tube(M,Dull,.56,8,0.,{{26.,Y,105.},{26.,Y,222.}});
            for (double Z:{110.,181.,215.})
                Shell(M,{26.,Y,Z},Axis::Top,2.5,2.5,2.3,1.25,Brass,3,.31);
        }
        for (double Z:{111.,182.,216.})
            Tube(M,Brass,1.,11,0.,{{26.,44.*S,Z},{26.,126.*S,Z}});
        for (double Y:{43.83,125.})
        {
            Tube(M,Dull,1.59,12,0.,{{26.,Y*S,105.},{26.,Y*S,223.}});
            Shell(M,{26.,Y*S,105.},Axis::Top,6.78,6.78,3.6,3.39,Brass,5,.83);
        }
        for (int I=0;I<8;++I)
        {
            const double Y=(49.94+I*9.86)*S;
            Tube(M,Dull,.34,6,2.8,{{26.,Y-5.,193.},{26.,Y-1.61,215.},{26.,Y+1.61,215.},{26.,Y+5.,193.}});
        }
    }
    Shell(M,{29.,0.,222.},Axis::Face,258.,7.,6.,2.1,Elm,4,.64);
    Stroke(M,{22.91,0.,222.},.23,256.,.81,Brass);
}
}

inline Mesh Key()
{
    using namespace Craft;
    Mesh M;
    // Тяжёлый лаковый брелок с впрессованной обечайкой.
    const auto Begin=M.Vertices.size();
    M.Part({0.,-3.82,0.},Axis::Top,2.74,0.,8,{{0.,2.36,-90.,Lacquer},
        {.08,2.51,-41.,Dull},{.21,2.56,-4.,Brass},{.44,2.56,0.,Brass},
        {.58,2.47,43.,Gilt},{.63,2.31,81.,Gilt},{.74,2.2,24.,Maroon},
        {.88,1.98,59.,Vermilion},{.91,1.64,85.,Vermilion}});
    Plaque(M,{0.,-4.56,.88},4.24,3.95,.17,1.97,Brass,8,Axis::Top);
    Plaque(M,{0.,-4.56,1.03},3.72,3.5,.14,1.75,Maroon,8,Axis::Top);
    Pen{M,{0.,-4.56,1.19},true}.Text(U"7",2.53,Light,.11,.153);
    Plaque(M,{0.,.19,.83},1.19,1.19,.21,.595,Gilt,6,Axis::Top);
    Plaque(M,{0.,.19,1.01},.66,.66,.15,.33,Ebony,5,Axis::Top);
    // Неглубокие риски на лаке вокруг втулки от вращения кольца.
    const Pen Nicks{M,{0.,0.,.916},true};
    Noise Marks{375u};
    for (int I=0;I<27;++I)
    {
        const double A=(Marks.Next()-.5)*3.82,R=.79+.41*Marks.Next(),C=std::cos(A),S=std::sin(A);
        Nicks.Line(.017+.023*Marks.Next(),I%4 ? Maroon:Scratch,
                   {{.19-R*C,R*S},{.19-(R+.29)*C,(R+.28)*S}});
    }
    Yaw(M,Begin,{},-9.);
    SplitRing(M,{0.,1.45,.99},1.41,.12,true);
    SplitRing(M,{0.,1.45,.796},1.41,.096,true);
    for (int I=0;I<2;++I)
    {
        const auto Start=M.Vertices.size();
        const auto F=I ? Nickel:Brass;
        const double Z=I ? .025:.416;
        Plaque(M,{0.,.98,Z},3.13,3.2,.34,1.44,F,6,Axis::Top);
        Plaque(M,{0.,.96,Z+.312},2.66,2.78,.083,1.32,I ? Steel:Dull,6,Axis::Top);
        Plaque(M,{0.,.38,Z+.38},.7,.7,.06,.35,Bakelite,5,Axis::Top);
        const Pen Stamp{M,{0.,.96,Z+.408},true};
        Stamp.Star(.47,I ? Nickel:Gilt);
        Shell(M,{0.,4.85,Z},Axis::Top,5.41,.72,.31,.21,F,3,.055);
        Shell(M,{.18,4.42,Z+.27},Axis::Top,5.84,.21,.14,.105,F);
        Shell(M,{0.,2.71,Z},Axis::Top,.91,1.76,.36,.41,F);
        for (int J=0;J<6;++J)
        {
            const double D=.48+.23*std::sin(I+4.3*J);
            Plaque(M,{-.29-.5*D,3.54+J*.68,Z+.02},.63,D,.25,.11,F,2,Axis::Top);
        }
        Yaw(M,Start,{0.,2.23,0.},I ? -17.:26.);
    }
    return M;
}

// Карманный фонарь на поворотной скобе. Начало координат в центре
// магнитной подошвы. Светит вдоль +X, угол к горизонту 35 градусов.
inline Mesh Torch()
{
    using namespace Craft;
    constexpr Finish Graphite{0x0c1112,.52f,.044f},Boot{0x262522,.71f,.03f},
        Guard{0xbe3904,.43f,.03f},Diode{0xffe6a4,.22f,.01f},Mirror{0xc2c6bb,.16f,.75f};
    Mesh M;
    // Неодимовая вставка утоплена между резиновыми дорожками.
    Shell(M,{0.,0.,.06},Axis::Top,4.48,4.83,.55,.74,Graphite,4,.19);
    Plaque(M,{0.,0.,.59},4.27,4.62,.23,.67,Boot,4,Axis::Top);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,S*1.64,0.},Axis::Top,.55,3.74,.19,.27,Rubber,3,.061);
        Shell(M,{0.,S*1.68,.72},Axis::Top,.37,3.6,1.18,.173,Graphite,3,.13);
        Tube(M,Trim,.44,12,0.,{{.85,S*1.58,1.66},{.85,S*1.96,1.66}});
        Tube(M,Steel,.29,8,0.,{{.85,S*1.95,1.66},{.85,S*2.04,1.66}});
        Stroke(M,{.85,S*2.045,1.66},.34,.022,.064,Bakelite);
    }
    Shell(M,{0.,0.,.022},Axis::Top,2.16,2.16,.11,1.08,Steel,5);
    const auto Pivot=M.Vertices.size();
    Shell(M,{-.67,0.,3.46},Axis::Back,2.96,7.21,1.34,.52,Graphite,5,.21);
    Shell(M,{.35,0.,3.69},Axis::Back,3.19,6.91,.47,.54,Guard,5,.14);
    Plaque(M,{.765,0.,3.56},2.92,6.16,.148,.44,Bakelite,4,Axis::Back);
    Plaque(M,{.892,0.,3.56},2.58,5.69,.12,.36,Mirror,4,Axis::Back);
    Plaque(M,{.985,0.,3.56},2.27,5.4,.09,.29,Porcelain,3,Axis::Back);
    // Два столбца светодиодов, у каждого свой отражатель и линза.
    for (double S:{-1.,1.}) for (int I=0;I<5;++I)
    {
        const double Y=S*.515,Z=1.54+1.01*I;
        M.Part({1.057,Y,Z},Axis::Back,0.,0.,4,{
            {0.,.434,-75.,Steel},{.064,.436,0.,Mirror},{.086,.39,67.,Mirror},
            {.058,.314,124.,Nickel},{.052,.26,93.,Amber},{.106,.225,32.,Diode},{.142,.131,65.,Diode}});
    }
    // Съёмная крышка аккумулятора и кнопка на тыльной стороне.
    Plaque(M,{-.629,0.,2.73},2.53,4.51,.18,.35,Rubber);
    Plaque(M,{-.795,0.,2.7},2.41,4.27,.07,.28,Boot);
    for (int I=0;I<5;++I)
        Stroke(M,{-.89,0.,3.43+.22*I},.078,1.43,.081,Graphite);
    Disk(M,{-.65,0.,5.97},.78,.181,Bakelite,5);
    Disk(M,{-.81,0.,5.97},.604,.139,Guard,5);
    Pen{M,{-.961,0.,5.97}}.Line(.079,Bakelite,
        {{-.185,.26},{-.31,.11},{-.31,-.12},{-.17,-.29},{.17,-.29},{.31,-.12},{.31,.11},{.185,.26}});
    Stroke(M,{-.964,0.,6.21},.034,.079,.42,Bakelite);
    for (double S:{-1.,1.}) for (double H:{.38,6.55})
    {
        Disk(M,{-.646,S*1.06,H},.116,.059,Steel,3);
        Stroke(M,{-.711,S*1.06,H},.019,.119,.033,Rubber);
    }
    constexpr double C=.819152044289,S=.573576436351;
    for (auto I=Pivot;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const double X=P[0],Z=P[2];
            P[0]=float(X*C-Z*S);
            P[2]=float(X*S+Z*C);
        }
        V.Position[0]+=.85f;
        V.Position[2]+=1.66f;
    }
    return M;
}

inline Mesh Desk()
{
    using namespace Craft;
    Mesh M;
    Stroke(M,{-42.,0.,-2.},397.,425.,4.,Elm);
    Stroke(M,{153.,0.,131.},6.,420.,262.,Plaster);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-42.,210.*S,131.},397.,6.,262.,Pine);
        for (double Y:{133.,155.,177.,199.})
        {
            Plaque(M,{150.,S*Y,126.},21.,252.,3.7,.93,Elm);
            Plaque(M,{146.3,S*Y,126.},18.3,245.,.64,.91,Ash);
        }
        for (int I=0;I<15;++I)
        {
            const double Y=S*(4.+I*8.);
            Stroke(M,{149.91,Y,131.},.3,.55,261.,Silk);
        }
    }
    for (double Z:{82.,114.,228.})
        Shell(M,{150.,0.,Z},Axis::Face,245.,4.8,4.21,1.07,Elm);
    Stroke(M,{-42.,0.,264.},397.,425.,4.,Silk);
    Rack(M);
    Shell(M,{0.,0.,2.},Axis::Top,249.,53.,97.4,3.8,Elm,5,.71);
    Shell(M,{0.,0.,0.},Axis::Top,251.,55.,10.,3.4,Lacquer,4,.6);
    for (int I=-14;I<=14;++I)
    {
        const double Y=8.3*I;
        Plaque(M,{-26.,Y,54.},8.11,85.1,3.87,2.65,I%3 ? Ash:Elm,4);
    }
    for (double Z:{13.,92.})
        Tube(M,Dull,1.21,9,0.,{{-30.,-122.,Z},{-30.,122.,Z}});
    Shell(M,{0.,0.,98.8},Axis::Top,255.,63.,4.35,4.8,Brass,6,.85);
    Shell(M,{0.,0.,100.13},Axis::Top,256.,64.,4.87,4.84,Ash,7,1.43);
    Veneer(M,{0.,0.,105.012},256.,64.,2187u);
    // На торце под локтями сбита морилка, просвечивает шпон.
    Noise Wear{917u};
    for (int I=0;I<63;++I)
    {
        const double Y=41.*(Wear.Next()-.5),Z=102.+1.47*Wear.Next();
        Pen{M,{-32.016,Y,Z}}.Line(.048+.13*Wear.Next(),I%4 ? Scratch:Grain,
                                  {{0.,0.},{.44+2.41*Wear.Next(),-.08}});
    }
    Bell(M);
    Paperwork(M);
    Grille(M);
    OfficeLamp(M);
    return M;
}

namespace Craft
{
// Кант простыни на свисающем крае. Центральное ложе остаётся
// ровным, чтобы сохранить контакты локтей, пяток и затылка WardPose.
inline void Drape(Mesh& M,double S)
{
    constexpr unsigned Steps=72,Bands=15;
    const auto Surface=[&](double U,double T)
    {
        const double Y=96.5*U;
        const double Fold=std::sin(24.*U+.6*T)+.49*std::cos(42.*U-.41*T)+.17*std::cos(84.*U);
        const double Top=std::clamp(T/.34,0.,1.)*Pi*.5;
        const double Down=(T-.34)/.66;
        const double X=42.91+5.77*std::sin(Top)+1.68*std::max(0.,Down)+(.24+.82*T)*Fold;
        const double Z=58.09-5.65*(1.-std::cos(Top))-std::max(0.,Down)*(17.4-5.*std::pow(U,8))+
                       .68*T*Fold;
        return Point{S*X,Y,Z};
    };
    for (unsigned J=0;J<=Bands;++J)
    {
        auto Base=Mesh::Index(M.Vertices.size());
        for (unsigned I=0;I<=Steps;++I)
        {
            const double T=double(J)/Bands,U=I*2./Steps-1.;
            const auto A=Minus(Surface(U,T+.002),Surface(U,T-.002));
            const auto B=Minus(Surface(U+.002,T),Surface(U-.002,T));
            const Finish Dye=J==Bands-2 || J==Bands ? Seam:Sheet;
            M.Add(Surface(U,T),Unit(Scale(Cross(A,B),S)),Dye);
            const auto K=Base+I,L=K-Steps-1;
            if (I && J)
            {
                if (S>0.) M.Indices.insert(M.Indices.end(),{L-1,L,K-1,K-1,L,K});
                else M.Indices.insert(M.Indices.end(),{L-1,K-1,L,K-1,K,L});
            }
        }
    }
}

inline void Bed(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double H=S>0. ? 51.:109.;
        for (double D:{-1.,1.})
        {
            M.Part({48.6*D,S*101.,0.},Axis::Top,0.,0.,6,{
                {0.,2.64,-87.,Lacquer},{1.8,3.,-12.,Dull},{3.74,2.87,12.,Dull},
                {6.4,2.56,10.,Ash},{11.,2.12,-4.,Elm},{22.,3.37,-10.,Elm},
                {23.51,3.39,11.,Brass},{25.,3.2,3.,Ash},{H-5.4,3.2,0.,Elm},
                {H-5.,3.46,-57.,Brass},{H-4.4,3.47,12.,Brass},{H-4.,3.11,64.,Lacquer},
                {H-3.,3.4,-34.,Elm},{H-1.7,3.23,21.,Ash},{H-.53,2.43,59.,Ash},{H,1.31,79.,Ash}});
        }
        Tube(M,Elm,2.22,12,0.,{{-48.,101.*S,H-8.},{48.,101.*S,H-8.}});
        Shell(M,{47.*S,0.,25.},Axis::Top,202.,4.,13.,1.55,Lacquer,4,.76);
    }
    Shell(M,{0.,0.,34.},Axis::Top,196.,94.,5.,3.91,Lacquer,4,.79);
    // Высокая деревянная спинка с мягкой стёганой вставкой.
    const auto Begin=M.Vertices.size();
    Shell(M,{3.,0.,69.},Axis::Face,96.,64.,5.72,4.2,Elm,5,.81);
    Shell(M,{-2.6,0.,79.},Axis::Face,90.,39.,1.24,5.79,Brass,5,.73);
    Shell(M,{-3.73,0.,79.},Axis::Face,88.74,37.6,5.64,5.52,Maroon,6,2.74);
    for (int I=-2;I<=2;++I)
        for (double Z:{70.7,87.3})
        {
            const double Y=I*17.;
            Disk(M,{-9.28,Y,Z},1.19,.73,Lacquer,4);
            Disk(M,{-9.93,Y,Z},.72,.25,Dull,3);
        }
    Yaw(M,Begin,{0.,-105.,0.},-90.);
    Shell(M,{0.,0.,38.},Axis::Top,197.6,94.,19.34,4.73,Seam,6,3.4);
    Shell(M,{0.,0.,40.},Axis::Top,198.2,94.7,1.48,4.81,Sheet,6,.64);
    Shell(M,{0.,0.,53.24},Axis::Top,198.,95.,4.76,4.87,Sheet,6,1.91);
    for (double S:{-1.,1.}) Drape(M,S);
    PosadkaBeat::Trolley::Fabric(M,{0.,-79.,57.95},28.5,16.5,15.7,true);
}

// Лампа на тумбе. Пластина под выключателем, керамика с двумя
// деколями и рельефная плиссировка. Свет задаётся отдельным компонентом.
inline void Bedside(Mesh& M)
{
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        M.Part({112.+S*33.,D*68.,0.},Axis::Top,0.,0.,6,{{0.,2.,-90.,Bakelite},
            {3.17,2.26,-6.,Dull},{4.13,2.29,19.,Brass},{53.,3.52,-3.,Elm},{72.,3.68,0.,Ash}});
    }
    Shell(M,{112.,0.,52.},Axis::Top,141.,69.,20.,2.35,Lacquer,4,.6);
    for (int I=-1;I<=1;++I)
    {
        const double Y=46.4*I;
        Shell(M,{77.7,Y,62.},Axis::Face,45.96,18.01,2.61,1.23,Ash,4,.64);
        for (double D:{-1.,1.}) Disk(M,{75.25,Y+D*8.7,62.},1.51,1.23,Brass,3);
        Tube(M,Dull,.59,8,1.84,{{74.4,Y-8.7,62.},{71.06,Y-8.7,62.},{71.06,Y+8.7,62.},{74.4,Y+8.7,62.}});
    }
    Shell(M,{112.,0.,70.9},Axis::Top,149.7,79.7,4.,3.17,Elm,5,.87);
    Shell(M,{112.,0.,72.63},Axis::Top,150.,80.,3.37,3.29,Ash,6,.98);
    Veneer(M,{112.,0.,76.009},150.,80.,4513u);
    const Point P{133.,-56.,76.};
    M.Part(P,Axis::Top,0.,0.,12,{{0.,9.64,-90.,Felt},{.32,10.41,-36.,Dull},{1.19,10.51,3.,Brass},
        {1.9,9.77,57.,Gilt},{2.2,8.71,73.,Brass},{3.,8.44,2.,Pine},{4.9,8.46,6.,Bottle},
        {6.34,8.06,27.,Bottle},{7.4,7.17,43.,Gilt},{7.86,6.9,57.,Pine},
        {10.,5.46,38.,Jade},{14.,4.17,11.,Bottle},{16.,4.13,-1.,Bottle},
        {16.43,4.19,0.,Gilt},{19.4,4.38,-3.,Bottle},{20.7,4.12,16.,Bottle},
        {21.4,3.39,52.,Gilt},{21.72,2.28,76.,Brass},{22.,1.27,86.,Brass},
        {26.,1.27,0.,Brass},{26.7,2.11,-53.,Lacquer},{29.6,2.23,-5.,Bakelite},
        {30.,2.19,23.,Porcelain},{33.,3.76,-15.,Light},{35.61,3.94,6.,Light},
        {37.69,3.38,23.,Light},{39.11,2.05,63.,Light},{39.5,.71,89.,Light}});
    for (unsigned I=0;I<=112;++I)
    {
        const double A=2.*Pi*I/112.,C=std::cos(A),S=std::sin(A),D=I%2 ? .5:-.5;
        const auto K=Mesh::Index(M.Vertices.size());
        for (double V:{0.,1.})
        {
            const double R=(1.-V)*16.42+V*9.18+D;
            M.Add(Plus(P,{R*C,R*S,24.9+V*21.2}),Unit({C,S,.37}),I%2 ? Lace:Silk);
        }
        if (I) M.Indices.insert(M.Indices.end(),{K-2,K-1,K,K-1,K+1,K});
    }
    for (double H:{24.53,45.97})
    {
        const double R=H<30 ? 16.87:9.74;
        M.Part(P,Axis::Top,0.,0.,15,{{H,R,-79.,Dull},{H+.21,R+.19,-9.,Brass},
            {H+.62,R+.18,7.,Brass},{H+.77,R,73.,Dull},{H+.82,R-1.53,89.,H<30 ? Light:Silk}});
    }
    Tube(M,Lacquer,.29,7,2.13,{{139.,-62.,77.24},{143.,-68.,76.31},{144.,-77.,76.31},
        {148.,-78.,47.},{169.,-78.,43.},{170.,-78.,47.}});
    Plaque(M,{172.,-78.,52.},10.,16.,2.37,.81,Porcelain);
    Disk(M,{169.71,-78.,48.},3.43,1.71,Bakelite,5);
    Disk(M,{169.74,-78.,56.},3.03,1.36,Steel,5);
    for (double D:{-1.,1.}) Disk(M,{168.51,-78.+D*.98,56.},.36,.25,Bakelite,2);
}

inline void Exit(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{0.,0.,105.},Axis::Face,104.,210.,6.,1.9,Lacquer);
    Plaque(M,{-5.82,0.,102.81},93.,205.4,.81,.69,Bakelite);
    Plaque(M,{-6.62,0.,102.81},91.5,204.2,2.44,.84,Elm);
    for (double S:{-1.,1.})
    {
        const double H=S>0 ? 153.:51.;
        Plaque(M,{-8.94,0.,H},69.,79.,1.9,2.48,Ash);
        Plaque(M,{-10.63,0.,H},65.,75.,1.14,2.1,Lacquer);
        Plaque(M,{-11.61,0.,H},61.,71.,.94,1.84,Elm);
        for (double D:{-1.,1.})
        {
            Tube(M,Dull,.89,10,0.,{{-7.21,-46.,H+31.*D},{-7.21,-46.,H+31.*D+6.1}});
        }
    }
    Plaque(M,{-9.,38.,98.},6.71,22.,1.63,2.54,Brass);
    Disk(M,{-10.57,38.,102.},2.04,3.23,Gilt,4);
    Tube(M,Brass,1.27,10,2.21,{{-13.,38.,102.},{-17.,38.,102.},{-17.,24.,102.}});
    Disk(M,{-10.58,38.,94.},1.44,.95,Steel,4);
    Stroke(M,{-11.57,38.,94.},.16,.29,2.,Felt);
    Disk(M,{-12.42,0.,149.},1.21,1.13,Brass);
    Disk(M,{-13.45,0.,149.},.68,.41,Glass);
    Plaque(M,{-12.44,0.,169.},12.6,16.8,1.07,3.1,Brass);
    Pen{M,{-13.61,0.,169.}}.Text(U"7",9.3,Lacquer);
    Yaw(M,Begin,{-145.,-12.,0.},180.);
}

inline void WindowWall(Mesh& M)
{
    Shell(M,{172.,111.,156.},Axis::Face,119.,139.,5.4,1.23,Elm);
    Plaque(M,{166.7,111.,156.},112.,132.,1.34,.53,Porcelain);
    Plaque(M,{165.4,111.,156.},106.,126.,.63,.31,Finish{0x263745,.28f,.08f});
    for (int I=-1;I<=1;++I)
        Plaque(M,{164.93,111.+I*47.,156.},3.51,126.,2.81,.49,Paper);
    for (double H:{96.,177.,216.})
        Plaque(M,{164.62,111.,H},109.,4.21,2.96,.53,Paper);
    Shell(M,{161.,111.,84.},Axis::Top,123.,22.,4.44,1.59,Paper);
    Tube(M,Brass,1.2,10,0.,{{156.,42.,229.},{156.,180.,229.}});
    for (double S:{-1.,1.})
    {
        constexpr unsigned N=64;
        for (unsigned J=0;J<=12;++J) for (unsigned I=0;I<=N;++I)
        {
            const double T=J/12.,U=double(I)/N;
            const double A=U*12.*Pi+.31*std::cos(7.*T+U*4.);
            const double X=156.7+1.73*std::cos(A)+.38*std::cos(2.*A)-T*.94;
            const double Y=111.+S*(69.-U*(49.-13.*T+4.*std::sin(T*9.)));
            const double Z=228.-T*138.+T*.81*std::sin(A);
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({X,Y,Z},Unit({-1.,1.51*S*std::sin(A),0.}),I==0 || I==N || J==12 ? Maroon:Elm);
            if (I && J)
            {
                const auto L=K-N-1;
                if (S>0.) M.Indices.insert(M.Indices.end(),{L-1,L,K-1,K-1,L,K});
                else M.Indices.insert(M.Indices.end(),{L-1,K-1,L,L,K-1,K});
            }
        }
        for (int J=0;J<=6;++J) SplitRing(M,{156.,111.+S*(20.+J*8.),229.},1.83,.31,false);
    }
    // Радиатор под окном связан с двумя наружными стояками.
    for (int I=0;I<12;++I)
    {
        const double Y=79.+I*7.81;
        Shell(M,{165.,Y,14.},Axis::Top,6.91,13.52,59.,3.42,Porcelain,4,3.);
        Shell(M,{163.,Y,19.},Axis::Top,4.84,13.65,48.,2.41,Silk,3,1.8);
    }
    for (double H:{20.,67.})
        Tube(M,Steel,2.23,11,7.,{{166.,77.,H},{166.,174.,H},{166.,175.,H+(H>35 ? 192.:-20.)}});
}

// Панно за изголовьем. Тёмная кромка леса, река и пролёт моста
// выложены полосами шпона на отдельной сосновой подложке.
inline void Inlay(Mesh& M)
{
    const auto K=M.Vertices.size();
    Shell(M,{},Axis::Face,119.,64.,4.63,2.,Elm,4,.82);
    Plaque(M,{-4.57,0.,0.},115.2,60.2,1.11,1.84,Dull);
    Plaque(M,{-5.54,0.,0.},113.6,58.6,.81,1.83,Grain);
    Plaque(M,{-6.23,0.,0.},111.3,56.3,.41,1.65,Lace);
    Plaque(M,{-6.59,0.,0.},99.,45.,.51,.46,Finish{0x695b49,.82f,.02f});
    Disk(M,{-7.08,27.,7.2},7.01,.12,Paper,8);
    Noise R{361};
    for (int J=0;J<87;++J)
    {
        const double Y=J*1.114-48.;
        const double H=5.6+3.43*std::sin(Y*.147)+4.*R.Next();
        Pen{M,{-7.25,0.,0.}}.Line(1.16,Pine,{{Y,-6.},{Y,H-5.7}});
        const double L=6.2*R.Next();
        Pen{M,{-7.38,0.,0.}}.Line(.23+.51*R.Next(),J%3 ? Silk:Pine,{{Y*.8,-20.+L*2.4},{Y*.8+L,-20.+L*2.4}});
    }
    for (int J=0;J<12;++J)
    {
        const double Y=7.9*J-42.;
        Pen{M,{-7.43,0.,0.}}.Line(.41,Grain,{{Y,-4.},{Y+3.95,1.},{Y+7.9,-4.}});
        if (J%4==0) Pen{M,{-7.45,0.,0.}}.Line(1.27,Elm,{{Y,-12.},{Y,-4.}});
    }
    Pen{M,{-7.48,0.,0.}}.Line(.96,Grain,{{-48.,-4.},{48.,-4.}});
    Yaw(M,K,{0.,-130.,165.},-90.);
}

inline void Walls(Mesh& M)
{
    Stroke(M,{13.5,29.,-2.8},317.,318.,5.6,Lacquer);
    Stroke(M,{13.5,29.,262.},318.,319.,6.,Paper);
    for (int I=0;I<18;++I)
    {
        const double X=-136.2+I*17.6;
        Stroke(M,{X,29.,-.38},17.52,317.96,.76,I%5 ? Elm:Ash);
    }
    // Орнамент по обоям и цоколь с рейками. В углах непрерывный карниз.
    for (int I=0;I<4;++I)
    {
        const auto Begin=M.Vertices.size();
        Stroke(M,{2.,0.,129.5},4.,319.,259.,Plaster);
        Stroke(M,{-.7,0.,46.},1.4,318.,92.,Elm);
        for (int J=-8;J<=8;++J)
        {
            const double Y=18.37*J;
            Plaque(M,{-1.34,Y,47.},17.89,78.,.92,1.3,J%4 ? Ash:Elm,2);
            const Pen Draw{M,{-.063,Y,0.}};
            Draw.Line(.81,Silk,{{0.,93.},{0.,253.}});
            for (int B=0;B<6;++B)
            {
                const double Z=108.+26.*B+(J%2 ? 4.:0.);
                for (double S:{-1.,1.})
                    Draw.Line(.41,Silk,{{0.,Z-6.},{S*3.2,Z-.71},{S*2.63,Z+1.02},{S*.87,Z+1.43}});
                Draw.Line(1.13,Silk,{{0.,Z+1.91},{0.,Z+3.93}});
            }
        }
        for (double H:{7.,91.,252.}) Shell(M,{.26,0.,H},Axis::Face,317.6,7.,3.53,1.91,Elm,3,.47);
        Stroke(M,{-3.27,0.,91.},.17,317.1,1.22,Dull);
        Stroke(M,{-1.37,0.,257.},3.2,318.,4.,Ash);
        Yaw(M,Begin,I==0 ? Point{172.,29.,0.}:I==1 ? Point{13.5,188.,0.}:
            I==2 ? Point{-145.,29.,0.}:Point{13.5,-130.,0.},I*90.);
    }
    // Короткие сколы морилки вокруг ответной части замка.
    Noise Wear{732u};
    for (int I=0;I<21;++I)
    {
        const double Y=33.+3.75*Wear.Next(),Z=95.+12.31*Wear.Next();
        const double W=.22+Wear.Next();
        Stroke(M,{-135.9,Y,Z},.09,W,.061+Wear.Next()*.092,Scratch);
    }
    // Узорный коврик у изножья, с короткой бахромой.
    Shell(M,{-13.,142.,.03},Axis::Top,61.,152.,.81,2.,Maroon,3,.28);
    for (int I=0;I<10;++I)
    {
        const double X=-80.5+I*15.;
        Pen{M,{X,142.,.86},true}.Line(1.42,Silk,{{0.,-6.},{19.,0.},{0.,6.},{-19.,0.},{0.,-6.}});
        Pen{M,{X,142.,.89},true}.Star(3.92,Silk);
    }
    for (double S:{-1.,1.})
    {
        for (int J=0;J<3;++J)
            Stroke(M,{-13.,142.+S*(23.+2.23*J),.862},148.,1.1,.12,J%2 ? Elm:Silk);
        for (int J=-24;J<=24;++J)
            Stroke(M,{-13.+77.3*S,142.+J*1.19,.29},5.+.57*std::sin(J*31.1),.63,.43,Paper);
    }
}
}

inline Mesh Bedroom()
{
    using namespace Craft;
    Mesh M;
    Walls(M);
    Bed(M);
    Bedside(M);
    Exit(M);
    WindowWall(M);
    Inlay(M);
    return M;
}
}
