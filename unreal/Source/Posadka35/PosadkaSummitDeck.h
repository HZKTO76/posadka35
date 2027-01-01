// №93. Вымышленная башня Гоши. Сантиметры UE, ноль на бетоне в центре H.
// Северная стеклянная галерея и приёмная собраны в один неподвижный компонент.
// В отдельную секцию вынесено только полотно, за ним есть полость в стене.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaSummit::Deck
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStarlet::Room::Craft::Noise;
using PosadkaStarlet::Room::Craft::Yaw;
using PosadkaStarlet::Room::Craft::Plaque;

constexpr Finish Slab{0x464746,.79f,.01f},Mastic{0x15181b,.72f,.01f},Wet{0x26292d,.42f,.01f},
    Chalk{0xb4b7ae,.68f,.02f},Ochre{0xe8911a,.6f,.011f},Zinc{0x6a7176,.36f,.78f},
    Frame{0x131a20,.47f,.51f},Slate{0x383b40,.57f,.09f},Rain{0x061623,.14f,.32f},
    Cyan{0x1dd4b4,.16f,.03f},Cherry{0xd41406,.18f,.06f},Quartz{0xffd087,.34f,.06f},
    Flax{0xbfa67c,.74f,.013f},Walnut{0x461c0e,.38f,.012f},Ash{0x2a170f,.59f,.017f},
    Brass{0xb47933,.31f,.76f},Edge{0xe2a967,.23f,.81f},Basalt{0x151719,.34f,.13f};

inline Finish Tone(Finish F,double Gain)
{
    unsigned C=0;
    for (int I:{0,8,16}) C|=unsigned(std::clamp(((F.RGB>>I)&255)*Gain,0.,255.))<<I;
    F.RGB=C;
    return F;
}

// Щебень и выходы вяжущего дают разную матовость даже между швами одной плиты.
// Водосток у внешней кромки, следы полозьев и тёмный ход к двери.
inline void Concrete(Mesh& M)
{
    Noise N{930130};
    constexpr int Nx=124,Ny=88;
    for (int J=0;J<=Ny;++J) for (int I=0;I<=Nx;++I)
    {
        const double X=25.*I-1100.,Y=25.*J-1100.;
        const double Pad=std::exp(-.000014*X*X-.004*std::pow(std::abs(Y)-103.,2));
        const double Path=std::exp(-.000052*Y*Y-.000004*(X-1140.)*(X-1140.));
        const double Damp=std::max(0.,.6*std::cos(.009*X-.011*Y)+.42*std::cos(.018*Y+.005*X))
            *std::clamp((std::abs(Y)-463.)/408.,0.,1.);
        const auto F=Tone(Slab,.86+.19*N.Next()+.06*std::cos(.023*X+.009*Y)-.25*Pad-.18*Path-.44*Damp);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,0.},Unit({.04*N.Next()-.02,.04*N.Next()-.02,1.}),
            {F.RGB,float(.72+.13*N.Next()-.47*Damp),.01f});
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Nx-2,K-1,K,K-Nx-2,K,K-Nx-1});
    }
    for (int I=-3;I<=6;++I) Stroke(M,{23.+297.*I,0.,.015},.9,2190.,.05,Mastic);
    for (int J=-3;J<=3;++J) Stroke(M,{450.,147.+306.*J,.03},3090.,.94,.05,Mastic);
    for (int I=0;I<136;++I)
    {
        const double Y=(I%2 ? 1.:-1.)*(76.+54.*N.Next());
        const double X=-330.+598.*N.Next();
        Stroke(M,{X,Y,.083+.00037*I},3.+47.*N.Next(),.34+1.5*N.Next(),.021,Tone(Wet,.76+.63*N.Next()));
    }
    // Каждый из двух слоёв здесь — полоса дорожной краски. Разрывы по швам.
    for (int I=0;I<240;++I)
    {
        const double A=2.*Pi*I/240.,B=A+2.*Pi/240.-.00023;
        const auto K=Mesh::Index(M.Vertices.size());
        const double C=std::sin(A),D=std::cos(A);
        const auto F=Tone(Ochre,.6+.37*N.Next()+.05*D);
        M.Add({500.*D,500.*C,.12},{0,0,1},F);
        M.Add({533.*D,533.*C,.12},{0,0,1},F);
        M.Add({533.*std::cos(B),533.*std::sin(B),.12},{0,0,1},F);
        M.Add({500.*std::cos(B),500.*std::sin(B),.12},{0,0,1},F);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K,K+3,K+2});
    }
    for (double S:{-1.,1.})
    {
        for (int I=0;I<18;++I)
            Stroke(M,{-170.+20.*I,S*104.,.102},19.91,47.,.11,Tone(Chalk,.74+.26*N.Next()));
        for (int I=0;I<9;++I)
            Stroke(M,{709.+73.*I,S*134.,.098},47.,7.4,.1,Tone(Ochre,.64+.28*N.Next()));
        for (int I=0;I<14;++I)
            Stroke(M,{-791.+122.*I,S*745.,.104},121.6,9.,.13,Tone(Chalk,.72+.26*N.Next()));
    }
    Stroke(M,{0.,0.,.13},46.,161.,.081,Chalk);
}

// Дальние вертикали и торцы междуэтажных перекрытий. Локальный фасад смотрит в −X.
inline void Bays(Mesh& M,double Width,int Count,Point At,double Angle)
{
    const auto Start=M.Vertices.size();
    Noise N{9331u+unsigned(Count)};
    const double Span=(Width-84.)/Count;
    for (int Level=0;Level<10;++Level)
    {
        const double Z=-185.-345.*Level;
        Stroke(M,{7.,0.,Z-138.},14.,Width-7.,49.,Frame);
        Stroke(M,{2.,0.,Z-109.},4.,Width-7.,7.,Zinc);
        for (int I=0;I<Count;++I)
        {
            const double Y=(I+.5)*Span-.5*(Width-84.);
            const bool Occupied=N.Next()<.15;
            const auto F=Occupied ? Tone(Flax,.3+.59*N.Next()):Tone(Rain,.61+.8*N.Next()+.06*Level);
            Stroke(M,{9.,Y,Z+27.},7.,Span-8.,252.,F);
            Stroke(M,{4.4,Y,Z+78.},3.,Span-5.,6.,Frame);
            if (Occupied) Stroke(M,{5.,Y-33.,Z+28.},1.8,35.,242.,Tone(F,.51));
        }
    }
    for (int I=0;I<=Count;++I)
    {
        const double Y=I*Span-.5*(Width-84.);
        Stroke(M,{4.,Y,-1745.},8.,I%3==0 ? 16.:7.,3450.,Frame);
        if (!(I%3)) Stroke(M,{.85,Y,-1745.},1.7,5.1,3420.,Brass);
    }
    for (double S:{-1.,1.}) Stroke(M,{9.,S*(.5*Width-16.),-1752.},17.,32.,3488.,Slate);
    Yaw(M,Start,At,Angle);
}

inline void Guide(Mesh& M,Point At,Finish F)
{
    M.Part(At,Axis::Top,0,0,6,{{0,10.,-60.,Mastic},{1.1,10.,0.,Frame},{1.8,8.,70.,Zinc},
        {2.3,6.,43.,Frame},{4.,5.8,8.,F},{6.,5.5,22.,F},{6.8,3.8,76.,F},{7.,.7,89.,Chalk}});
}

inline void Guard(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=1076.*S;
        Stroke(M,{450.,Y,6.},3050.,39.,12.,Frame);
        Stroke(M,{450.,Y,13.},3052.,41.,2.4,Zinc);
        for (int I=0;I<=19;++I)
        {
            const double X=-1051.+158.*I;
            Tube(M,Zinc,2.57,12,0.,{{X,Y,14.},{X,Y,105.}});
            Stroke(M,{X,Y,15.},13.,12.,2.3,Frame);
            for (double D:{-1.,1.}) Stroke(M,{X+4.*D,Y,16.46},1.6,2.,.68,Zinc);
        }
        for (double Z:{56.,104.}) Tube(M,Zinc,2.17,14,0.,{{-1051.,Y,Z},{1951.,Y,Z}});
        Stroke(M,{450.,S*993.,.06},3022.,26.,.19,Mastic);
        for (int I=0;I<224;++I) Stroke(M,{-1051.+13.45*I,S*993.,.15},7.4,26.,.19,Frame);
        for (int I=0;I<6;++I) Guide(M,{-820.+325.*I,S*812.,0.},Cyan);
        Guide(M,{-1046.,S*974.,0.},Cherry);
    }
    Stroke(M,{-1084.,0.,5.},32.,2194.,10.,Frame);
    Stroke(M,{-1084.,0.,11.},32.,2194.,2.3,Zinc);
    for (double X:{-965.,844.}) for (int I=-2;I<=2;++I) if (X<0. || I) Guide(M,{X,310.*I,0.},Cyan);
}

// Уличный плафон с рефлектором и латунным хомутом. Ключевой свет в сцене
// ставится отдельно, чтобы сохранялось направление тени от козырька.
inline void Sconce(Mesh& M,Point At)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,19.,75.,3.5,2.4,Frame,4,.45);
    Shell(M,{-3.,0.,0.},Axis::Face,15.,69.,4.1,3.,Brass,5,.52);
    Shell(M,{-6.9,0.,0.},Axis::Face,10.8,64.,6.,4.8,Quartz,7,3.1);
    for (double Z:{-26.,26.})
    {
        Shell(M,{-3.,0.,Z},Axis::Face,16.,5.,11.,1.6,Brass,4,.49);
        for (double S:{-1.,1.}) Disk(M,{-13.96,S*4.,Z},.78,.54,Frame,4);
    }
    Yaw(M,Begin,At,0.);
}

inline void Portico(Mesh& M)
{
    // Вместо глухого тёмного прямоугольника — два ряда бронзовых профилей
    // с уплотнением, подшивка козырька, водоотвод и ниша для верхнего привода.
    for (double S:{-1.,1.})
    {
        const double Y=S*169.;
        Stroke(M,{1397.,Y+S*14.,172.},5.,186.,344.,Basalt);
        for (int K=0;K<6;++K)
        {
            const double Z=28.5+57.*K;
            Stroke(M,{1392.,Y,Z},5.7,151.8,56.45,Tone(Slate,.8+.045*K));
        }
        // Лицевая накладка, за которой уходит полотно в +Y.
        Stroke(M,{1398.3,S*106.,120.25},1.98,32.,240.5,Frame);
        Stroke(M,{1396.2,S*94.,120.25},3.36,7.86,240.5,Brass);
        Stroke(M,{1391.,S*133.,151.},10.,5.4,302.,Brass);
        for (int J=0;J<6;++J)
        {
            const double At=138.5+7.3*J;
            Stroke(M,{1388.,S*At,150.},5.,1.7,300.,Frame);
        }
        Sconce(M,{1389.,S*202.,183.});
        Stroke(M,{1390.,S*235.,171.},13.,8.4,342.,Frame);
        Tube(M,Zinc,4.7,14,4.,{{1372.,S*255.,8.},{1380.,S*255.,19.},
            {1380.,S*255.,346.},{1389.,S*255.,362.}});
        for (double Z:{29.,180.,307.}) Stroke(M,{1384.,S*255.,Z},11.,12.,3.,Frame);
        for (double Z:{281.,328.}) Stroke(M,{1318.,S*243.,Z},155.,9.,5.,Frame);
        Tube(M,Zinc,1.4,12,0.,{{1244.,S*243.,283.},{1383.,S*243.,330.}});
    }
    Stroke(M,{1396.,0.,290.},7.,194.,100.,Frame);
    Stroke(M,{1390.,0.,252.},8.,188.,10.,Brass);
    Stroke(M,{1389.,0.,241.9},7.,180.,3.72,Mastic);
    Shell(M,{1321.,0.,277.},Axis::Top,482.,164.,11.5,5.2,Frame,6,1.2);
    for (int I=0;I<19;++I) Stroke(M,{1321.,24.75*(I-9),276.},155.,23.8,2.68,Tone(Walnut,.86+.05*(I%4)));
    for (double X:{1255.,1356.})
    {
        Stroke(M,{X,0.,274.},5.,439.,2.,Brass);
        Stroke(M,{X,0.,272.86},2.37,431.,1.,Quartz);
    }
    // Номер этажа «11», два объёмных штриха и два коротких заплечика.
    for (double S:{-1.,1.})
    {
        Shell(M,{1388.,155.*S,181.},Axis::Face,37.,35.,3.,1.7,Frame);
        for (double P:{-1.,1.})
        {
            const double A=155.*S+7.*P;
            Shell(M,{1385.,A,181.},Axis::Face,3.68,20.,2.74,1.52,Edge,4,.22);
            Tube(M,Edge,1.62,14,0.,{{1383.7,A-4.,186.},{1383.7,A,189.}});
        }
    }
    // Утопленный считыватель и точечная индикация.
    Shell(M,{1386.,-153.,112.},Axis::Face,15.,29.,4.98,2.,Brass,5,.56);
    Shell(M,{1381.,-153.,112.},Axis::Face,13.,27.,1.,1.95,Glass);
    for (int J=-1;J<=1;++J) for (int I=-1;I<=1;++I)
        Plaque(M,{1379.98,-153.+I*3.5,111.+J*3.4},2.82,2.7,.47,.41,Zinc);
    Disk(M,{1379.98,-153.,122.},1.05,.29,Cyan);
}

inline void Gallery(Mesh& M)
{
    // Двойное остекление с градиентом неба, узкие накладки и солнцерезы.
    Noise N{93730};
    for (double S:{-1.,1.})
    {
        Stroke(M,{1695.,S*609.,172.},560.,702.,344.,Frame);
        for (int I=0;I<5;++I)
        {
            const double Y=S*(327.+138.*I);
            const double Intensity=.76+.54*N.Next();
            for (int K=0;K<8;++K)
            {
                const double Z=25.+40.*K;
                const auto F=Tone(Rain,(.61+.23*K)*Intensity);
                Stroke(M,{1412.2,Y,Z},5.,134.,39.99,F);
            }
            for (double Z:{32.,246.,320.}) Stroke(M,{1392.,Y,Z},12.,138.,6.,Frame);
            Stroke(M,{1398.,Y,164.},10.,3.7,319.,Frame);
            Stroke(M,{1396.,Y-67.*S,166.},7.,10.,322.,Frame);
            for (int K=0;K<3;++K)
            {
                const double V=Y+S*(-57.+16.*K);
                Stroke(M,{1382.,V,167.},34.,3.7,319.,Brass);
                Stroke(M,{1365.,V,167.},1.47,3.98,319.,Edge);
            }
            Stroke(M,{1389.,Y,8.},20.,138.,16.,Basalt);
        }
        Stroke(M,{1674.,955.*S,175.},593.,23.,351.,Slate);
        for (int I=0;I<12;++I)
            Stroke(M,{1405.+48.*I,969.*S,167.},11.,13.,322.,Frame);
        Stroke(M,{1399.,S*953.,163.},29.,14.,326.,Frame);
    }
    Stroke(M,{1661.,0.,336.},630.,1974.,23.,Basalt);
    Stroke(M,{1664.,0.,349.},612.,1950.,6.,Brass);
    Stroke(M,{1664.,0.,358.},618.,1956.,12.,Slate);
    Stroke(M,{1962.,0.,166.},25.,1909.,332.,Frame);
}

// На кровле за карнизом видны вентиляционные шахты, колпаки,
// стойка с кабелем и заградительным огнём.
inline void Plant(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=S*641.;
        Shell(M,{1770.,Y,363.},Axis::Top,213.,193.,107.,8.,Frame,5,1.5);
        for (int I=0;I<14;++I) Stroke(M,{1672.,Y,377.+6.*I},11.,176.,2.68,Zinc);
        Shell(M,{1770.,Y,469.},Axis::Top,218.,202.,7.,7.4,Slate,5,1.3);
        for (double P:{-1.,1.})
        {
            const int J=P<0. ? 0:1;
            const double L=Y+P*53.;
            Tube(M,Frame,23.,26,0.,{{1770.,L,474.},{1770.,L,530.+J*29.}});
            Tube(M,Zinc,31.,26,0.,{{1770.,L,526.+J*29.},{1770.,L,533.+J*29.}});
            Tube(M,Zinc,31.,26,0.,{{1770.,L,539.+J*29.},{1770.,L,547.+J*29.}});
            for (int K=0;K<3;++K)
            {
                const double A=2.*Pi*K/3.,X=1770.+24.*std::sin(A),B=L+24.*std::cos(A);
                Tube(M,Frame,1.4,9,0.,{{X,B,532.+J*29.},{X,B,540.+J*29.}});
            }
        }
        Guide(M,{1374.,Y+S*298.,364.},Cherry);
    }
    Tube(M,Zinc,4.6,14,0.,{{1804.,-374.,360.},{1804.,-374.,766.}});
    for (double Y:{-483.,-281.})
        Tube(M,Frame,.83,9,0.,{{1804.,Y,364.},{1804.,-374.,604.}});
    for (int I=0;I<8;++I)
        Tube(M,Zinc,1.1,10,0.,{{1804.,-424.+I*2.,639.+I*13.},{1804.,-324.-I*2.,639.+I*13.}});
    Guide(M,{1804.,-374.,765.},Cherry);
}

// Сквозная линия взгляда от H к двери кабинета. Отсекаемая стеной
// створка сдвигается между слоями X=1399,5 и X=1410,5.
inline void Vestibule(Mesh& M)
{
    Stroke(M,{1428.,0.,289.},38.,520.,98.,Basalt);
    for (double S:{-1.,1.})
    {
        Stroke(M,{1425.5,182.5*S,120.},30.,185.,240.,Basalt);
        Stroke(M,{1688.,186.*S,157.},500.,17.,314.,Ash);
        for (int J=0;J<24;++J)
            Stroke(M,{1452.+20.*J,176.*S,142.},19.4,4.,284.,Tone(Walnut,.79+.12*(J%4)));
        Stroke(M,{1685.,172.*S,12.},491.,6.,24.,Brass);
        Stroke(M,{1685.,172.*S,207.},491.,6.,4.,Edge);
        Stroke(M,{1685.,173.*S,263.},491.,8.,3.,Quartz);
        Stroke(M,{1670.,173.*S,250.},457.,16.,20.,Brass);
        Stroke(M,{1916.,S*195.,132.},54.,263.,264.,Flax);
    }
    Stroke(M,{1672.,0.,277.},486.,386.,30.,Ash);
    Stroke(M,{1672.,0.,260.6},361.,6.,3.,Quartz);
    for (int I=-2;I<=2;++I) for (int J=0;J<7;++J)
        Stroke(M,{1444.+68.*J,68.*I,.26},67.6,67.4,.49,Tone(Slate,.84+.05*((J+I+2)%4)));
    Stroke(M,{1908.,0.,119.},27.,148.,238.,Frame);
    for (int I=-2;I<=2;++I)
        Stroke(M,{1888.,I*22.,113.},12.,21.6,226.,Tone(Walnut,.81+.067*(I+2)));
    Stroke(M,{1894.,0.,246.},16.,134.,39.,Flax);
    for (double S:{-1.,1.})
    {
        Stroke(M,{1882.,S*57.,113.},8.,4.5,226.,Brass);
        Stroke(M,{1887.,S*113.,172.},9.,3.,173.,Brass);
        Stroke(M,{1881.,S*113.,172.},3.6,4.,122.,Quartz);
    }
    Stroke(M,{1882.,0.,227.},8.,118.,4.,Brass);
    Tube(M,Edge,1.57,14,4.02,{{1882.,-44.,94.},{1873.,-44.,94.},{1873.,-44.,148.},{1882.,-44.,148.}});
}
}
inline Mesh Tower()
{
    using namespace Detail;
    Mesh M;
    Concrete(M);
    Stroke(M,{450.,0.,-1751.},3070.,2170.,3498.,Mastic);
    Stroke(M,{450.,0.,-13.},3100.,2200.,24.,Slab);
    Bays(M,2200.,12,{-1100.,0.,0.},0.);
    Bays(M,2200.,12,{2000.,0.,0.},180.);
    Bays(M,3100.,18,{450.,-1100.,0.},90.);
    Bays(M,3100.,18,{450.,1100.,0.},-90.);
    Guard(M);
    return M;
}
inline Mesh Penthouse()
{
    using namespace Detail;
    Mesh M;
    Portico(M);
    Gallery(M);
    Plant(M);
    Vestibule(M);
    return M;
}

inline Mesh Door()
{
    using namespace Detail;
    Mesh M;
    // Плоскость для контакта костяшками Утюга X=1400, Y=22..46, Z=131..154.
    // Швы, отбортовка и ручка утоплены, снаружи нет выступов на пути к карману.
    Shell(M,{1408.,0.,120.4},Axis::Face,182.,240.,5.,1.4,Frame,4,.53);
    for (double S:{-1.,1.})
    {
        Shell(M,{1403.2,44.8*S,120.4},Axis::Face,87.78,236.,3.2,1.84,
            S>0. ? Tone(Basalt,1.14):Basalt,5,.42);
        for (double Y:{3.,86.}) Stroke(M,{1400.36,Y*S,120.},.8,1.14,232.,Brass);
        for (double Z:{9.,17.,223.,231.}) Stroke(M,{1400.29,S*44.6,Z},.7,80.,1.2,Brass);
        for (double Z:{31.,211.}) for (double Y:{8.,80.})
            Disk(M,{1400.2,S*Y,Z},.65,.27,Zinc);
        for (int I=0;I<9;++I)
            Stroke(M,{1400.4,S*(13.+7.9*I),54.},.94,1.36,16.+4.7*std::sin(I*1.36),Brass);
    }
    Shell(M,{1400.18,-66.,112.},Axis::Face,15.,31.,.31,2.87,Brass);
    Shell(M,{1399.93,-66.,112.},Axis::Face,12.9,28.,.16,2.57,Glass,5,.036);
    Stroke(M,{1399.805,-62.,112.},.16,1.8,24.,Zinc);
    return M;
}
}
