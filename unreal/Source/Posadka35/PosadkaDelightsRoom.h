// №30. «Дилайтс». Зал с антресольным карнизом, ложами и малой сценой.
// Статичный MI_1. Сантиметры UE, взгляд от входа к +X. Кассовый конверт,
// исполнители и свет управляются сценой отдельно.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaDelights::Set
{
using PosadkaStory::Handset::Mesh;
namespace Theatre
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Wine{0x420812,.76f,.014f},Velour{0x6e0d17,.83f,.011f},Crimson{0x951421,.77f,.008f},
    Hem{0x2b050c,.84f,.006f},Pear{0x62301d,.4f,.036f},Walnut{0x301008,.39f,.023f},
    Polish{0x160a08,.28f,.018f},Inlay{0x93562e,.46f,.019f},Champagne{0xf0c777,.31f,.58f},
    Coal{0x090e13,.51f,.012f},Slate{0x0c1c1e,.43f,.031f},Deep{0x080f16,.61f,.012f},
    Lapis{0x193030,.51f,.014f},InkBlue{0x1c3044,.54f,.038f},Ice{0x38485d,.28f,.142f},
    Plinth{0x100807,.33f,.035f},Milk{0xffebba,.27f,.004f},Taffy{0xfa953a,.32f,.03f},
    Gold{0xb47532,.29f,.73f},Smoke{0x131920,.17f,.21f},Coral{0xff6444,.33f,.03f},
    Sea{0x16484a,.48f,.012f},Marl{0x534037,.76f,.016f},Silhouette{0x1b1111,.54f,.012f};

// Тонкая инкрустация, обратная сторона которой скрыта деревом.
inline void Leaf(Mesh& M,Point P,double Width,double Height,Finish F,bool Flat=false)
{
    const auto K=Mesh::Index(M.Vertices.size());
    const Pen Draw{M,P,Flat};
    for (double U:{-.5,.5}) for (double V:{-.5,.5}) Draw.Dot(U*Width,V*Height,F);
    M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+1,K+2,K+3});
}

inline void Fan(Mesh& M,Point P,double Radius,Finish Dark,Finish Shine)
{
    // Медные лучи с каплевидной огранкой. Соединения прикрыты кокардой.
    const Pen D{M,P};
    for (int J=-7;J<=7;++J)
    {
        const double A=J*.1965,S=std::sin(A),C=std::cos(A);
        const auto K=Mesh::Index(M.Vertices.size());
        for (auto Q:{Point{0.,.13,0.},Point{-.071,.77,0.},Point{0.,1.,0.},Point{.071,.77,0.}})
            D.Dot((S*Q.Y+C*Q.X)*Radius,(C*Q.Y-S*Q.X)*Radius,Dark);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K,K+3,K+2});
        const Pen Edge{M,Plus(P,{-.051,0.,0.})};
        Edge.Line(.017*Radius,Shine,{{.13*Radius*S,.13*Radius*C},{.88*Radius*S,.88*Radius*C}});
    }
    Plaque(M,Plus(P,{-.06,0.,0.}),.34*Radius,.34*Radius,.75,.17*Radius,Shine,5);
    Plaque(M,Plus(P,{-.75,0.,0.}),.23*Radius,.23*Radius,.43,.115*Radius,Dark,5);
}

// Стена в локальной плоскости X=0. Фрезерованный низ и расходящийся
// над ложами орнамент не повторяются на скрытой сценой части стен.
inline void Wall(Mesh& M,double W,int Count,bool Side)
{
    const double Half=W*.5;
    Stroke(M,{6.,0.,212.5},12.,W+1.,425.,Side ? Coal:Slate);
    Stroke(M,{-1.91,0.,61.},4.,W,122.,Walnut);
    for (double Z:{8.,122.,376.,411.})
    {
        Stroke(M,{-4.,0.,Z},9.31,W,11.,Polish);
        Stroke(M,{-8.87,0.,Z-2.38},1.27,W,1.8,Gold);
        Stroke(M,{-7.,0.,Z+6.35},6.5,W,2.31,Pear);
    }
    const double Pitch=W/Count;
    for (int I=0;I<Count;++I)
    {
        const double Y=-Half+(I+.5)*Pitch;
        Leaf(M,{-4.03,Y,62.},Pitch-5.,91.,Dull);
        Leaf(M,{-4.087,Y,62.},Pitch-8.,88.,Walnut);
        Leaf(M,{-4.163,Y,62.},Pitch-14.,81.,Polish);
        for (double S:{-1.,1.})
            Stroke(M,{-4.63,Y+S*(Pitch*.5-4.),63.},2.28,1.41,97.,Pear);
        Leaf(M,{-.08,Y,250.},Pitch-2.6,238.,I%2 ? Lapis:Slate);
        Leaf(M,{-.16,Y,250.},Pitch-6.,234.,Side ? Wine:Coal);
        for (int J=-2;J<=2;++J)
        {
            const double X=J*(Pitch-15.)*.162;
            Leaf(M,{-.20,Y+X,250.},3.5,231.,Side ? Hem:Slate);
        }
        if (Side)
        {
            Fan(M,{-.28,Y,287.},Pitch*.439,Lapis,Dull);
            Pen{M,{-.37,Y,230.}}.Line(1.31,Brass,{{-20.,32.},{0.,50.},{20.,32.}});
        }
    }
}

inline void House(Mesh& M)
{
    Stroke(M,{195.,0.,-5.4},960.,930.,10.5,Polish);
    Stroke(M,{195.,0.,431.},960.,930.,12.,Silhouette);
    Noise N{3535u};
    // Паркет из двух пород. По центральной дорожке старый лак матовый.
    for (int I=0;I<24;++I) for (int J=0;J<24;++J)
    {
        const double X=-265.+I*40.,Y=-445.625+J*38.75;
        const double Wear=std::exp(-Y*Y/11300.);
        const int D=int(9.*N.Next());
        const unsigned Colour=((I+J)%2 ? 0x20100a:0x351913)+unsigned(D*0x10101);
        Leaf(M,{X,Y,0.},38.59,39.84,{Colour,float(.38+.24*Wear),.018f},true);
    }
    for (double S:{-1.,1.})
    {
        const auto Base=M.Vertices.size();
        Wall(M,960.,10,true);
        Yaw(M,Base,{195.,465.*S,0.},90.*S);
        // Латунь на переходе к мягкому покрытию под столиками.
        Leaf(M,{4.,S*331.,.029},224.,522.,Wine,true);
        for (int J=0;J<3;++J) Leaf(M,{4.,S*(220.+4.*J),.063},J==1 ? 2.8:.93,520.,Brass,true);
        for (double Y:{110.,316.})
        {
            Stroke(M,{195.,S*Y,417.},958.,10.,16.,Plinth);
            Stroke(M,{195.,S*Y,408.},955.,2.61,2.52,Brass);
        }
    }
    for (double X:{-200.,25.,250.,471.,652.})
    {
        Stroke(M,{X,0.,419.},12.,924.,12.,Walnut);
        Stroke(M,{X,0.,412.},2.,923.,2.7,Gold);
    }
    const auto Start=M.Vertices.size();
    Wall(M,930.,10,false);
    Yaw(M,Start,{-285.,0.,0.},180.);
    Stroke(M,{681.,0.,212.5},12.,936.,425.,Deep);
}

// Свой штрих для вывески. И и Й делят один контур. Верхняя
// дужка и лапки Д остаются различимыми на общем плане.
inline void Letters(Mesh& M,Point At,double H,Finish F)
{
    constexpr std::u32string_view Name=U"ДИЛАЙТС";
    for (std::size_t I=0;I<Name.size();++I)
    {
        const auto K=M.Vertices.size();
        const Pen D{M,{}};
        if (I==0)
        {
            D.Line(.128,F,{{-.404,-.63},{-.404,-.44},{.401,-.44},{.401,-.63}});
            D.Line(.135,F,{{-.325,-.44},{-.208,-.139},{-.165,.5},{.24,.5},{.24,-.44}});
        }
        else if (I==1 || I==4)
        {
            D.Line(.133,F,{{-.31,.55},{-.31,-.54}});
            D.Line(.133,F,{{-.31,-.51},{.31,.51}});
            D.Line(.133,F,{{.31,.54},{.31,-.55}});
            if (I==4) D.Line(.087,F,{{-.21,.745},{-.087,.677},{.087,.677},{.21,.745}});
        }
        else D.Text(Name.substr(I,1),1.,F);
        for (auto J=K;J<M.Vertices.size();++J)
        {
            auto* V=M.Vertices[J].Position;
            V[0]=float(At.X);
            V[1]=float(At.Y+H*(V[1]+.091*V[2]+.974*(double(I)-3.)));
            V[2]=float(At.Z+H*V[2]);
        }
    }
}

inline void Marquee(Mesh& M)
{
    constexpr double Y=-126.;
    Fan(M,{-5.,Y,194.},119.,Sea,Gold);
    Shell(M,{-1.,Y,176.},Axis::Face,248.,60.,9.,17.,Walnut,6,1.6);
    Shell(M,{-9.84,Y,176.},Axis::Face,243.,56.,4.,16.,Gold,6,1.36);
    Shell(M,{-13.68,Y,176.},Axis::Face,238.,51.6,2.16,14.,Coal,5,.79);
    Shell(M,{-15.72,Y,174.},Axis::Face,209.,44.,1.78,9.,Sea,4,.36);
    for (int I=0;I<5;++I)
        Letters(M,{-17.61-.41*I,Y+.38-.13*I,173.42+.39*I},25.4,I==4 ? Milk:I==3 ? Champagne:Walnut);
    for (double S:{-1.,1.})
    {
        for (int I=-1;I<=1;++I)
        {
            const double U=Y+S*110.,H=174.+11.*I;
            Plaque(M,{-15.77,U,H},6.81,6.81,2.1,3.405,Dull,3);
            M.Part({-17.78,U,H},Axis::Face,0.,0.,4,{{0.,2.69,0.,Taffy},
                {2.34,2.33,32.,Milk},{3.62,.75,81.,Milk}});
        }
        for (int I=0;I<3;++I)
            Leaf(M,{-5.7,Y+S*(58.+I*5.),138.-I*3.52},49.+8.*I,1.61,Gold);
    }
    Pen{M,{-5.74,Y,135.}}.Text(U"ХАРОВСК",7.37,Champagne,.12);
}

inline void Lobby(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Marquee(M);
    // Входной тамбур. Пара ручек, доводчик и тёмные вставки под латунь.
    Shell(M,{-1.,103.,128.},Axis::Face,174.,256.,12.,3.,Polish,4,.96);
    for (double S:{-1.,1.})
    {
        const double Y=103.+39.8*S;
        Shell(M,{-12.8,Y,121.},Axis::Face,78.75,241.57,2.17,1.27,Pear,3,.6);
        for (double Z:{43.,153.})
        {
            const double H=Z<50. ? 58.:130.;
            Plaque(M,{-14.89,Y,Z},60.,H,1.84,1.53,Dull);
            Shell(M,{-16.64,Y,Z},Axis::Face,56.,H-4.,1.41,1.13,Z<50. ? Walnut:Smoke,3,.4);
            if (Z>50.)
            {
                const Pen Deco{M,{-18.12,Y,Z}};
                Deco.Line(1.37,Gold,{{0.,-58.},{23.,0.},{0.,58.},{-23.,0.},{0.,-58.}});
                for (double U:{-9.,9.}) Deco.Line(.87,Brass,{{U,-61.},{U,61.}});
                Deco.Star(8.7,Brass);
            }
        }
        const double U=103.+31.44*S;
        for (double Z:{95.,128.}) Disk(M,{-14.91,U,Z},3.,4.6,Brass,4);
        Tube(M,Champagne,1.29,10,5.,{{-18.51,U,95.},{-24.,U,95.},{-24.,U,128.},{-18.51,U,128.}});
        Shell(M,{-14.9,Y,228.},Axis::Face,27.,6.76,5.32,1.,Trim,2,.61);
        Tube(M,Steel,.71,7,2.,{{-17.,Y,228.},{-25.,Y+17.*S,238.},{-11.,Y+26.*S,246.}});
    }
    // Гардероб с нумерованными крючками и плечиками из гнутой проволоки.
    Shell(M,{-18.,299.,196.},Axis::Top,168.,38.,5.,1.91,Walnut);
    Tube(M,Gold,1.51,11,6.,{{0.,220.,181.},{-28.,220.,181.},{-28.,377.,181.},{0.,377.,181.}});
    for (int J=0;J<6;++J)
    {
        const double Y=235.+J*25.4;
        const char32_t No[]={char32_t(U'1'+J),0};
        Pen{M,{-37.14,Y,198.4}}.Text(No,3.45,Champagne);
        const auto K=M.Vertices.size();
        Tube(M,Brass,.38,7,2.18,{{0.,-2.52,179.},{0.,-2.52,183.71},{0.,2.69,183.71},{0.,2.69,179.2},{0.,0.,176.},{0.,0.,171.}});
        Tube(M,Pear,1.16,7,3.1,{{0.,-19.53,163.},{0.,0.,172.},{0.,19.53,163.}});
        Tube(M,Brass,.39,7,0.,{{0.,-19.53,163.},{0.,19.53,163.}});
        Tube(M,Gold,1.23,7,0.,{{0.,0.,170.3},{0.,0.,173.}});
        Yaw(M,K,{-28.,Y,0.},59.+11.*std::sin(J*4.));
    }
    // Рифлёные плафоны на простенках у тамбура.
    for (double Y:{-316.,-391.,202.,407.})
    {
        Shell(M,{0.,Y,174.},Axis::Face,26.,69.,6.,9.,Gold,3,1.41);
        Shell(M,{-5.,Y,174.},Axis::Face,24.,66.,4.,8.,Polish,3,1.);
        for (int I=-2;I<=2;++I)
        {
            const double D=24.-4.*std::abs(I);
            Tube(M,Milk,1.53,8,0.,{{-10.,Y+3.36*I,174.-D},{-10.,Y+3.36*I,174.+D}});
        }
    }
    Yaw(M,Begin,{-285.,0.,0.},180.);
}

// Опаловый светильник на тумбе. Складки абажура заданы профилем,
// кольца основания и край плафона ловят блики встречного плана.
inline void Lamp(Mesh& M,Point P,bool Tall)
{
    const double H=Tall ? 25.:14.;
    M.Part(P,Axis::Top,0.,0.,7,{{0.,6.9,-84.,Plinth},{.44,7.36,-29.,Coal},
        {1.19,7.41,5.,Gold},{1.54,7.18,39.,Champagne},{2.24,5.9,57.,Dull},
        {2.71,4.72,69.,Brass},{3.5,3.15,40.,Gold},{5.11,1.82,26.,Gold},
        {5.51,1.94,-38.,Champagne},{6.,1.88,28.,Brass},{6.37,1.04,62.,Dull},
        {H-3.,1.06,0.,Brass},{H-1.,3.61,-39.,Gold},{H,4.7,-11.,Coal},
        {H+.44,4.72,9.,Gold},{H+.76,4.15,40.,Gold}});
    // На вершине колпачок из двух латунных штамповок.
    constexpr int N=48;
    const double Width=Tall ? 11.:8.,Height=Tall ? 15.:10.;
    for (int I=0;I<=N;++I)
    {
        const double A=I*2.*Pi/N,C=std::cos(A),S=std::sin(A);
        const auto K=Mesh::Index(M.Vertices.size());
        for (int J=0;J<=3;++J)
        {
            const double T=J/3.,R=Width*(1.-.43*T)+.21*(I%2 ? -1.:1.);
            M.Add(Plus(P,{R*C,R*S,H+1.36+T*Height}),Unit({C,S,.31}),I%2 ? Taffy:Milk);
        }
        if (I) for (int J=0;J<3;++J)
        {
            const auto U=K+J;
            M.Indices.insert(M.Indices.end(),{U-4,U-3,U,U-3,U+1,U});
        }
    }
    for (int I:{0,1})
    {
        const double Z=H+.94+Height*I,R=Width*(1.-.43*I);
        M.Part(P,Axis::Top,0.,0.,7,{{Z,R,-69.,Gold},{Z+.64,R+.37,-4.,Brass},{Z+1.12,R,55.,Champagne}});
    }
    M.Part(P,Axis::Top,0.,0.,5,{{H+Height+1.96,1.31,-14.,Brass},{H+Height+2.92,1.71,-12.,Gold},
                               {H+Height+4.2,.64,74.,Champagne}});
}

// Стойка. От точки, где ладонь передаёт конверт, до обоих краёв
// только единая плоскость Z=104. Декор вынесен за пределы Y=±70.
inline void Cashier(Mesh& M)
{
    Shell(M,{74.,0.,0.},Axis::Top,201.,62.,11.,4.,Plinth,4,.85);
    Shell(M,{74.,0.,9.},Axis::Top,193.,56.,85.,4.,Polish);
    Shell(M,{74.,0.,10.},Axis::Top,199.,61.,3.18,4.,Gold,4,.72);
    for (int J=-18;J<=18;++J)
    {
        const double Y=J*5.11;
        Shell(M,{46.54,Y,52.},Axis::Face,4.71,77.,3.91,1.84,J%5 ? Walnut:Pear,2,1.38);
        Leaf(M,{42.59,Y+.89,52.},.107,74.,Inlay);
    }
    for (int J=-1;J<=1;++J)
    {
        const double Y=J*62.;
        Shell(M,{101.87,Y,53.},Axis::Back,59.,72.,2.12,1.54,Walnut,2,.6);
        for (int K=0;K<3;++K)
        {
            const double Z=30.+K*23.;
            Shell(M,{103.81,Y,Z},Axis::Back,55.,21.19,1.56,1.31,Pear,2,.46);
            Tube(M,Brass,.57,8,1.39,{{104.31,Y-6.,Z},{107.21,Y-6.,Z},{107.21,Y+6.,Z},{104.31,Y+6.,Z}});
        }
    }
    Shell(M,{42.81,0.,59.},Axis::Face,92.,29.,1.74,6.51,Gold,4,.68);
    Shell(M,{41.17,0.,59.},Axis::Face,88.,25.,1.,5.17,Sea,4,.38);
    Pen{M,{40.12,0.,59.}}.Text(U"КАССА",12.6,Champagne,.114,.172);
    for (double S:{-1.,1.})
    {
        Pen{M,{40.098,36.*S,59.}}.Star(2.02,Brass);
        Lamp(M,{64.,84.*S,104.},true);
    }
    Shell(M,{74.,0.,91.},Axis::Top,202.,64.,7.01,3.03,Walnut,4,.95);
    Shell(M,{74.,0.,96.7},Axis::Top,205.,66.,2.01,3.69,Gold,4,.52);
    Shell(M,{74.,0.,98.1},Axis::Top,208.,68.,5.87,5.11,Pear,6,1.21);
    Stroke(M,{40.06,0.,100.1},.12,197.,.46,Gold);
    // Вставка из тёмной кожи под локоть кассира и конверт.
    // Узор и строчка снаружи зоны, где движется ладонь.
    for (double S:{-1.,1.})
    {
        Leaf(M,{74.,S*83.84,104.},27.68,65.21,Pear,true);
        Leaf(M,{74.,S*69.425,104.},1.15,65.5,Gold,true);
    }
    for (int I=-25;I<=25;++I)
    {
        const auto S=unsigned(I*I+125*I+5300)%4;
        const double U=I*2.7;
        Leaf(M,{74.,U,104.},2.7,65.48,{0x2c100b+0x010101*S,.56f,.014f},true);
    }
    Noise N{24721u};
    for (double S:{-1.,1.}) for (int J=0;J<71;++J)
    {
        const double X=N.Next()*56.-27.,U=80.+9.*N.Next(),L=2.+5.*N.Next();
        Pen{M,{74.,0.,104.016},true}.Line(.05+.07*N.Next(),J%3 ? Walnut:Inlay,
                 {{(U-L)*S,X},{U*S,X+.2},{(U+L)*S,X-.08}});
    }
    // Лоток для мелочи и блок отрывных билетов на дальней стороне.
    M.Part({91.,86.,104.},Axis::Top,0.,0.,7,{{0.,6.,-74.,Dull},{.48,6.5,-38.,Brass},
        {1.83,7.3,-24.,Gold},{2.11,7.24,44.,Champagne},{1.98,6.77,115.,Brass},
        {.74,6.12,150.,Dull},{.71,5.82,91.,Gold}});
    for (int J=-1;J<=1;++J)
        Plaque(M,{91.+J*.82,86.+3.04*J,104.69},2.44,2.44,.19,1.22,Nickel,4,Axis::Top);
    const auto K=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Top,17.,12.,1.54,.53,Paper,2,.13);
    Leaf(M,{0.,0.,1.56},14.,9.92,Maroon,true);
    Leaf(M,{0.,0.,1.59},13.4,9.34,Paper,true);
    Pen{M,{.41,0.,1.61},true}.Text(U"35",4.,Vermilion,.08,.162);
    for (int J=0;J<15;++J) Leaf(M,{-4.+.59*J,-4.61,1.64},.12,.24,Maroon,true);
    Yaw(M,K,{91.,-86.,104.02},-11.);
}

inline void Nook(Mesh& M)
{
    // Банкетка с отдельными валиками: углубления у швов,
    // рант по нижнему краю, шляпки у простёганных кареток.
    Shell(M,{-69.,0.,0.},Axis::Top,214.,55.,31.,4.,Plinth,3,1.);
    Shell(M,{-69.,0.,29.},Axis::Top,218.,61.,15.,6.9,Velour,4,4.5);
    Shell(M,{-69.,0.,35.},Axis::Top,218.3,61.23,1.41,6.94,Wine,3,.58);
    Shell(M,{-38.,0.,67.},Axis::Face,216.,97.,15.,9.,Wine,4,2.);
    for (int J=-6;J<=6;++J)
    {
        const double U=16.21*J;
        Shell(M,{-50.,U,77.},Axis::Face,16.11,68.,9.3,6.89,J%3 ? Velour:Wine,3,3.7);
        Plaque(M,{-59.1,U,79.},1.73,1.73,.68,.865,Brass,3);
    }
    // Столик с латунной ножкой и янтарным абажуром.
    M.Part({-165.,0.,0.},Axis::Top,0.,0.,7,{{0.,19.,-85.,Slate},{1.,20.,-36.,Gold},
        {3.,19.5,15.,Dull},{4.,17.,71.,Slate},{6.,8.,55.,Coal},{9.,4.,43.,Dull},
        {10.,3.4,0.,Brass},{63.,3.4,0.,Brass},{68.,6.7,-23.,Dull},{69.,31.7,-88.,Plinth},
        {70.,37.1,-51.,Plinth},{71.,38.,-9.,Gold},{72.,38.,6.,Gold},{73.,37.8,31.,Polish},
        {73.9,36.9,68.,Walnut},{74.,35.,90.,Pear}});
    Lamp(M,{-155.,6.,74.},false);
    for (double S:{-1.,1.})
    {
        // Почти пустая стопка и тёмный подстаканник с латунным краем.
        const Point At{-176.,S*19.,74.};
        M.Part(At,Axis::Top,0.,0.,4,{{0.,4.8,-90.,Gold},{.51,4.92,11.,Plinth},
            {.58,2.66,90.,Pear},{.78,2.06,64.,Ice},{1.36,1.98,0.,Coal},
            {2.18,1.43,37.,Smoke},{7.36,2.59,-11.,Smoke},{7.64,2.68,0.,Gold},
            {7.88,2.57,37.,Gold},{7.89,2.29,90.,Coal}});
    }
}

inline void Tables(Mesh& M)
{
    for (double S:{-1.,1.}) for (double X:{-125.,137.})
    {
        const auto Start=M.Vertices.size();
        Nook(M);
        Yaw(M,Start,{X,S*465.,0.},S*90.);
    }
}

// Собранная тесьмой тяжёлая ткань. Единичные нормали считаем из тех же
// параметров, чтобы блики шли по складкам при движении камеры.
template<class P>
inline void Cloth(Mesh& M,int W,int H,P Shape,bool Curtain)
{
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double U=double(I)/W,V=double(J)/H;
        const auto Across=Minus(Shape(U+.0003,V),Shape(U-.0003,V));
        const auto Up=Minus(Shape(U,V+.0003),Shape(U,V-.0003));
        auto Normal=Unit(Cross(Up,Across));
        const auto K=Mesh::Index(M.Vertices.size());
        const double Lightness=std::clamp(-Normal.X*.68+.24*V,0.,1.);
        const auto Red=unsigned(0x480609+int(73.*Lightness)*0x10000+int(7.*Lightness)*0x101);
        const bool Edge=I==0 || I==W || J==0;
        const Finish Tint=Curtain ? (Edge ? Hem:Finish{Red,.78f,.012f}):(Edge ? Deep:InkBlue);
        M.Add(Shape(U,V),Normal,Tint);
        if (!I || !J) continue;
        const auto A=K-W-1;
        M.Indices.insert(M.Indices.end(),{A-1,A,K,A-1,K,K-1});
    }
}

inline void Drapery(Mesh& M)
{
    // Задник цвета ночного неба. Медь в центре разложена веером.
    Cloth(M,184,10,[](double U,double V){
        const double A=U*Pi*42.+.59*std::sin(7.*U+4.*V);
        return Point{640.+7.62*std::cos(A)+.91*std::cos(2.*A),
            599.*(U-.5),60.1+339.*V+1.3*(1.-V)*std::sin(A)};
    },false);
    Disk(M,{630.,0.,202.},113.,7.,Plinth,12);
    Disk(M,{623.17,0.,202.},107.,3.,Gold,11);
    Disk(M,{620.23,0.,202.},101.,2.,Slate,11);
    Fan(M,{617.6,0.,176.},119.,Sea,Champagne);
    for (int J=0;J<23;++J)
    {
        const double A=J*Pi/11.5;
        Pen{M,{617.7,81.*std::cos(A),202.+81.*std::sin(A)}}.Star(3.41,Gold);
    }
    for (double S:{-1.,1.})
    {
        Cloth(M,63,23,[&](double U,double V){
            const double H=V-.43,Stretch=std::abs(H);
            const double Fold=.5+.5*std::cos(2.*Pi*.86*H);
            const double T=S>0. ? U:1.-U;
            const double A=2.*Pi*7.*T+.71*std::cos(1.64*T+6.*V)+.29*std::sin(11.*T+7.*V);
            const double X=353.+(2.1+13.5*Stretch)*std::cos(A)+1.47*std::cos(2.*A)+6.*T;
            const double Y=290.-(153.-102.*Fold)*(1.-T);
            return Point{X,S*Y,60.28+330.*V+1.59*(1.-V)*std::cos(A)};
        },true);
        // Подхват из двойного каната, кисть и подвес.
        for (int J:{0,1})
            Tube(M,Gold,1.59,8,7.,{{364.,S*266.,207.+4.*J},{355.,S*235.,196.+4.*J},
                 {342.,S*235.,196.+4.*J},{337.,S*266.,202.+4.*J},{350.,S*295.,220.+4.*J}});
        Tube(M,Gold,.87,8,2.1,{{341.,S*236.,198.},{338.,S*222.,186.},{338.,S*222.,162.}});
        M.Part({338.,S*222.,137.},Axis::Top,0.,0.,5,{{0.,5.61,-77.,Brass},{19.,3.,17.,Gold},
            {20.5,3.5,-9.,Champagne},{22.7,3.31,12.,Gold},{25.,1.16,74.,Dull}});
    }
    // Ламбрекен с тремя провисами и отдельной золотой кромкой.
    const auto Scallop=[](double U,double V)
    {
        const double H=std::sin(3.*Pi*U),A=U*62.*Pi+.49*std::cos(5.*V);
        const double Z=336.+59.*V-(1.-V)*(29.*H*H+2.1*std::cos(A));
        return Point{312.+5.44*std::cos(A),562.*(U-.5),Z};
    };
    Cloth(M,216,6,Scallop,true);
    for (int I=0;I<216;++I)
    {
        const auto A=Scallop(double(I)/216.,0.),B=Scallop(double(I+1)/216.,0.);
        const auto K=Mesh::Index(M.Vertices.size());
        const auto Norm=Unit({A.Y-B.Y,B.X-A.X,0.});
        for (const auto P:{A,B}) for (double D:{.07,3.46}) M.Add(Plus(P,{-.93,0.,D}),Norm,Gold);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+1,K+2,K+3});
    }
}

inline void Stage(Mesh& M)
{
    Stroke(M,{475.,0.,29.},350.,560.,58.,Polish);
    for (int I=0;I<28;++I)
        Stroke(M,{475.,20.*I-270.,58.93},350.,20.,2.14,I%3 ? Walnut:Pear);
    for (double S:{-1.,1.})
    {
        Stroke(M,{298.,S*215.,54.},5.,128.,5.1,Gold);
        for (int J=0;J<7;++J)
        {
            const double Y=S*(162.+J*16.);
            Disk(M,{300.,Y,36.},5.51,4.,Dull,3);
            Plaque(M,{296.13,Y,36.},7.6,7.6,2.14,3.8,Taffy,4);
        }
        // Каркас портала с парой ребристых пилястр и короной.
        Shell(M,{336.,S*301.,0.},Axis::Top,53.,55.,400.,5.86,Polish);
        for (int J=-3;J<=3;++J)
            Tube(M,J%2 ? Brass:Gold,1.84,8,0.,{{307.62,S*301.+J*5.7,36.},{307.62,S*301.+J*5.7,366.}});
        for (double Z:{14.,40.,361.,383.})
        {
            Shell(M,{336.,S*301.,Z},Axis::Top,59.,63.,14.,4.,Dull,3,1.1);
            Stroke(M,{303.52,S*301.,Z+7.},3.,57.,2.84,Champagne);
        }
    }
    for (int I=0;I<3;++I)
    {
        const double X=225.+30.*I,Z=15.+15.*I;
        Shell(M,{X,0.,0.},Axis::Top,295.,30.1,Z,1.81,Walnut,3,.54);
        Stroke(M,{X-15.,0.,Z-1.51},1.24,291.,2.17,Gold);
        Leaf(M,{X,0.,Z+.03},226.,29.,Wine,true);
    }
    Stroke(M,{336.,0.,390.},57.,666.,20.,Plinth);
    Stroke(M,{306.,0.,389.},4.,663.,7.4,Gold);
    Drapery(M);
    // Прожекторы с внешним ободом, тубусом и скобой подвеса.
    for (int I=-2;I<=2;++I)
    {
        const double Y=I*96.;
        Tube(M,Coal,2.16,8,3.,{{383.,Y,423.},{383.,Y,373.}});
        Tube(M,Trim,1.14,6,3.,{{383.,Y-15.,354.},{383.,Y-15.,378.},{383.,Y+15.,378.},{383.,Y+15.,354.}});
        M.Part({383.,Y,354.},Axis::Bottom,0.,0.,6,{{-15.,8.,-90.,Coal},{-11.,11.,-29.,Coal},
            {7.,12.,-6.,FramePaint},{8.,13.9,-61.,Coal},{11.,14.3,-7.,Coal},{14.,13.63,12.,Brass},
            {14.3,12.64,70.,Trim},{12.,10.5,145.,Gold},{11.6,8.,92.,I<0 ? Coral:Milk}});
    }
}
}

inline Mesh Room()
{
    Mesh M;
    Theatre::House(M);
    Theatre::Lobby(M);
    Theatre::Cashier(M);
    Theatre::Tables(M);
    Theatre::Stage(M);
    return M;
}
}
