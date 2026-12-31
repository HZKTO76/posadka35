// №47. Звуковой фургон БПАН. Шарниры, ступицы и остекление общие с №22.
// Весь стационарный обвес запекается в непрозрачную секцию кузова (MI_1).
#pragma once
#include "PosadkaMedicVan.h"

namespace PosadkaSoundcheck::Van
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Point;
using PosadkaMedic::Van::FaceOut;
using PosadkaMedic::Van::Pad;
constexpr Finish Storm{0x131e2c,.298f,.54f},Aqua{0x027877,.295f,.23f},
    Ice{0xcadad7,.36f,.13f},Sill{0x11161a,.57f,.27f},Silver{0x687073,.34f,.76f},
    Tar{0x090b0d,.72f,.05f},Cloth{0x10151d,.83f,.01f},Skin{0x5f3020,.58f,.01f},
    Hair{0x170d09,.76f,.005f},BlueGlass{0x071017,.13f,.2f},Strap{0x943307,.68f,.01f};

inline void Paint(Mesh& M)
{
    namespace Base=PosadkaMedic::Van;
    for (auto& V:M.Vertices)
    {
        const unsigned RGB=(unsigned(V.Color[0])<<16)|(unsigned(V.Color[1])<<8)|V.Color[2];
        Finish F;
        switch (RGB)
        {
        case Base::Cream.RGB:F=Storm;break;
        case Base::Roof.RGB:F={0x182433,.41f,.45f};break;
        case Base::Lower.RGB:F=Sill;break;
        case Base::Band.RGB:F=Aqua;break;
        case Base::Letter.RGB:F=Ice;break;
        case Base::Tint.RGB:F=BlueGlass;break;
        case Base::Frost.RGB:F={0x101d24,.195f,.105f};break;
        case Base::Lining.RGB:F={0x424445,.65f,.04f};break;
        default:continue;
        }
        V.Color[0]=std::uint8_t(F.RGB>>16);V.Color[1]=std::uint8_t(F.RGB>>8);V.Color[2]=std::uint8_t(F.RGB);
        V.UV[0]=-12.f-F.Rough;V.UV[1]=-12.f-F.Metal;
    }
}

// Белая окантовка и три смещённых штриха на свободном участке между надписями.
inline void Stripe(Mesh& M,double Side)
{
    const auto K=M.Vertices.size();
    Stroke(M,{95.12,0.,127.55},.14,385.,1.8,Ice);
    Stroke(M,{95.10,0.,130.},.15,385.,.64,Aqua);
    for (int I=0;I<3;++I)
    {
        const double X=95.31,Y=Side*(-39.+9.*I);
        const auto J=Mesh::Index(M.Vertices.size());
        for (int H:{-1,1}) for (int End:{-1,1})
            M.Add({X,Y+H*Side*5.8+End*(3.4-.64*I),114.+10.8*H},{1.,0.,0.},I==2 ? Ice:Storm);
        M.Indices.insert(M.Indices.end(),{J,J+2,J+1,J+1,J+2,J+3});
    }
    FaceOut(M,K,Side);
}

// Скруглённое сечение ткани или головы с независимыми радиусами.
// Нормали преобразуются обратной транспонированной матрицей.
inline void Oval(Mesh& M,Point P,Point R,Finish F,int N=5)
{
    const auto K=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,N,{{-1.,.17,-88.,F},{-.92,.43,-64.,F},
        {-.68,.735,-43.,F},{-.39,.922,-23.,F},{0.,1.,0.,F},{.39,.922,23.,F},
        {.68,.735,43.,F},{.92,.43,64.,F},{1.,.17,88.,F}});
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[0]=float(P.X+V.Position[0]*R.X);
        V.Position[1]=float(P.Y+V.Position[1]*R.Y);
        V.Position[2]=float(P.Z+V.Position[2]*R.Z);
        const auto A=Unit({V.Normal[0]/R.X,V.Normal[1]/R.Y,V.Normal[2]/R.Z});
        V.Normal[0]=float(A.X);V.Normal[1]=float(A.Y);V.Normal[2]=float(A.Z);
    }
}

inline void Driver(Mesh& M)
{
    // Водитель фургона остаётся за рулём. Линия глаз проходит выше обода.
    constexpr double Y=-49.;
    Oval(M,{116.,Y,128.},{15.,21.5,31.},Cloth,7);
    Oval(M,{114.,Y,147.},{13.,25.,11.},Cloth);
    Oval(M,{116.,Y,154.},{10.,13.,4.2},Tar);
    Oval(M,{116.,Y,159.},{6.9,7.,10.},Skin);
    Oval(M,{117.,Y,172.},{10.1,8.8,12.},Skin,8);
    Oval(M,{113.,Y,174.},{7.5,9.,10.6},Hair);
    Oval(M,{121.9,Y,164.2},{5.,6.1,4.5},Hair);
    Oval(M,{126.,Y,170.7},{2.34,1.72,2.84},Skin);
    for (double S:{-1.,1.})
    {
        Oval(M,{115.8,Y+S*8.68,171.3},{1.9,1.08,3.05},Skin);
        Oval(M,{126.1,Y+S*4.,173.2},{1.03,3.86,2.53},BlueGlass);
        Tube(M,Tar,.34,6,1.35,{{126.,Y+S*6.6,174.},{123.,Y+S*8.6,174.},{115.,Y+S*8.82,173.6}});
        // Локоть опущен, кисть охватывает наклонный обод.
        Tube(M,Cloth,6.25,14,0.,{{115.,Y+S*19.,147.},{127.,Y+S*25.,126.}});
        Tube(M,Cloth,5.72,14,0.,{{127.,Y+S*25.,126.},{147.,Y+S*18.,148.}});
        Oval(M,{127.,Y+S*25.,126.},{6.44,6.43,6.48},Cloth,4);
        Tube(M,Tar,5.02,12,0.,{{145.,Y+S*18.,145.},{148.,Y+S*17.,149.}});
        Oval(M,{150.7,Y+S*17.33,150.3},{4.52,3.83,5.36},Skin);
        Oval(M,{150.6,Y+S*14.95,152.4},{2.17,1.81,3.55},Skin);
        Oval(M,{133.,Y+S*11.,106.},{25.,9.,10.},Cloth);
        Tube(M,Cloth,7.4,12,0.,{{153.,Y+S*11.,106.},{163.,Y+S*11.,87.}});
    }
    Tube(M,Tar,.41,8,0.,{{126.5,Y-1.,174.},{126.5,Y+1.,174.}});
    Oval(M,{116.3,Y,178.4},{11.7,10.1,7.28},Tar,7);
    Oval(M,{127.,Y,177.2},{7.63,10.4,.79},Cloth,8);
    Oval(M,{116.3,Y,185.5},{.81,.81,.57},Tar,3);
    Pad(M,{127.4,Y,180.},3.1,1.21,.22,.36,Aqua);
    Tube(M,Tar,1.96,9,4.,{{110.,-75.,166.},{125.,-67.,151.},{132.,-51.,136.},{128.,-30.,112.}});
}

inline void Monitor(Mesh& M,double Side)
{
    // Локальная передняя плоскость смотрит по +X. Конус утоплен за подвесом,
    // пыльник и частая защитная решётка лежат на разных глубинах.
    const auto K=M.Vertices.size();
    const double Y=-56.*Side;
    Shell(M,{38.,Y,252.},Axis::Back,78.,38.,43.,3.,Tar,5,1.15);
    Pad(M,{80.92,Y,252.},74.,34.6,.49,2.,Felt);
    const double Bass=Y-18.,Horn=Y+17.;
    M.Part({81.42,Bass,252.},Axis::Back,0.,0.,11,{
        {0.,15.5,-68.,Trim},{.82,15.57,6.,Trim},{1.06,15.12,67.,Silver},
        {1.16,14.02,88.,Sill},{.86,13.72,131.,Rubber},{1.28,13.26,59.,Rubber},
        {1.46,12.58,95.,Rubber},{1.12,11.86,125.,Rubber},{.21,5.8,98.,Panel},
        {.41,5.16,66.,Sill},{1.51,3.93,54.,Sill},{1.99,1.62,84.,Sill}});
    for (int I=0;I<8;++I)
    {
        const double A=I*Pi/4.;
        Pad(M,{82.42,Bass+14.62*std::cos(A),252.+14.62*std::sin(A)},.85,.85,.21,.425,Steel,2);
    }
    for (int I=-14;I<=14;++I)
    {
        const double Offset=I*.97,H=std::sqrt(14.35*14.35-Offset*Offset);
        // Загиб концов в обечайку. У центральной полосы остаётся зазор над пыльником.
        const auto Base=Mesh::Index(M.Vertices.size());
        for (int End:{-1,0,1}) for (int J=0;J<5;++J)
        {
            const double C=std::cos(.4*Pi*J),S=std::sin(.4*Pi*J);
            const double Bow=End ? 0.:1.47-.006*Offset*Offset;
            M.Add({82.43+Bow+.103*C,Bass+Offset+.103*S,252.+End*H},{C,S,0.},Wire);
            if (End>=0)
            {
                const auto A=Base+5*End+J,B=Base+5*End+(J+1)%5;
                M.Indices.insert(M.Indices.end(),{A,B+5,B,A,A+5,B+5});
            }
        }
    }
    for (int I:{-1,1})
    {
        const double Z=252.+I*6.67;
        Tube(M,Wire,.136,6,1.,{{82.44,Bass-12.84,Z},{83.4,Bass,Z},{82.44,Bass+12.84,Z}});
    }
    // Волновод с сужением горла, два щелевых порта и шильда.
    M.Part({81.44,Horn,257.},Axis::Back,7.9,2.9,5,{
        {0.,6.2,-85.,Trim},{.9,6.18,11.,Trim},{1.18,5.66,85.,Trim},
        {1.12,5.1,100.,Sill},{.1,1.7,110.,Sill},{.08,.94,90.,Felt}});
    for (double D:{-1.,1.}) Pad(M,{81.52,Horn+7.55*D,242.},12.3,4.1,.46,1.64,Sill);
    Pad(M,{82.,Horn,247.},8.1,2.,.18,.29,Aqua);
    for (double U:{-36.,36.}) for (double Z:{236.,268.})
        Pad(M,{81.02,Y+U,Z},1.64,1.64,.69,.82,Steel,2);
    FaceOut(M,K,Side);
}

inline void Carrier(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        Tube(M,Sill,1.89,12,8.,{{-165.,S*72.,223.},{-165.,S*72.,230.},
            {151.,S*72.,230.},{151.,S*72.,223.}});
        for (double X:{-165.,-52.,29.,83.,151.})
        {
            Shell(M,{X,S*72.,222.4},Axis::Top,8.,13.,2.4,1.55,Tar,3,.64);
            Shell(M,{X,S*72.,224.5},Axis::Top,6.,10.,5.7,1.42,Trim,2,.43);
            for (double D:{-1.,1.})
                Shell(M,{X+4.8*D,72.*S,224.63},Axis::Top,1.46,1.46,.83,.73,Steel,2);
        }
        Monitor(M,S);
        for (double X:{20.5,91.5})
        {
            // Хомут захватывает корпус снизу и стянут винтами на траверсе.
            Shell(M,{X,S*59.,232.86},Axis::Top,45.,4.,.5,.8,Silver,2,.19);
            Shell(M,{X,S*59.,270.92},Axis::Top,45.,4.,.57,.8,Silver,2,.19);
            for (double U:{37.67,81.35})
            {
                Shell(M,{X,S*U,233.},Axis::Top,.83,4.,38.,.4,Silver,2,.16);
                for (double H:{235.6,268.3})
                    Tube(M,Trim,.82,7,0.,{{X,S*(U-.92),H},{X,S*(U+.92),H}});
            }
        }
        Tube(M,Rubber,.73,9,4.,{{40.,39.*S,249.},{40.,25.*S,249.},
            {52.,20.*S,226.},{90.,13.*S,226.},{110.,12.*S,223.}});
        Tube(M,Steel,1.53,11,0.,{{40.,38.*S,249.},{40.,33.*S,249.}});
        Shell(M,{110.,S*12.,222.58},Axis::Top,5.8,7.5,1.83,2.,Tar);
    }
    for (double X:{-149.,-52.,29.,83.,136.})
        Shell(M,{X,0.,230.4},Axis::Top,155.,4.4,2.63,.91,Trim,3,.46);
}

inline void Crate(Mesh& M,double X,double Y,double Z,double Width,double Height)
{
    // Крышка обращена к корме. Корпус уходит вперёд по ходу машины.
    Shell(M,{X+60.,Y,Z},Axis::Face,Width,Height,60.,1.96,Tar,4,.61);
    for (double D:{-1.,1.})
    {
        const double U=Y+D*(Width*.5-.89),H=Z+D*(Height*.5-.89);
        Shell(M,{X+1.,Y,H},Axis::Face,Width,1.96,1.73,.62,Silver,2,.27);
        Shell(M,{X+1.,U,Z},Axis::Face,1.96,Height,1.73,.64,Silver,2,.27);
        for (double E:{-1.,1.})
        {
            const double V=Z+E*(Height*.5-2.);
            Shell(M,{X+.27,U-D*1.42,V},Axis::Face,5.32,4.77,1.61,1.36,Steel,3,.51);
            Disk(M,{X-1.29,U-D*1.42,V},.54,.42,Nickel,2);
        }
        const double Lock=Y+D*(Width*.5-9.);
        Shell(M,{X+.21,Lock,Z},Axis::Face,7.,11.8,.88,1.5,Trim);
        Shell(M,{X-.59,Lock,Z},Axis::Face,5.43,10.,.35,.84,Sill);
        Shell(M,{X-.87,Lock,Z},Axis::Face,3.,7.5,1.13,.72,Steel);
        Tube(M,Nickel,.35,7,0.,{{X-2.,Lock-1.98,Z},{X-2.,Lock+1.98,Z}});
    }
    Shell(M,{X+.11,Y,Z},Axis::Face,21.,12.7,.76,1.6,Trim);
    Shell(M,{X-.59,Y,Z},Axis::Face,19.,10.51,.37,1.25,Felt);
    Tube(M,Steel,.84,9,2.,{{X-1.02,Y-7.6,Z+3.},{X-2.,Y-7.6,Z-3.},
        {X-2.,Y+7.6,Z-3.},{X-1.02,Y+7.6,Z+3.}});
    Shell(M,{X+.1,Y,Z+Height*.31},Axis::Face,18.5,4.51,.21,.41,Aqua);
}

inline void SpareMic(Mesh& M)
{
    // Корпус по локальной X, корзина из проволоки и кольцевой шов.
    const auto K=M.Vertices.size();
    constexpr double Z=136.2;
    M.Part({0.,187.,Z},Axis::Back,0.,0.,6,{
        {-12.8,.89,-71.,Steel},{-12.49,1.12,-14.,Steel},{-11.2,1.14,0.,Sill},
        {2.5,1.6,-2.,Tar},{3.7,1.65,0.,Aqua},{4.38,1.65,0.,Bakelite},
        {4.71,1.44,36.,Bakelite},{5.27,1.44,0.,Steel},{5.48,1.34,53.,Steel}});
    for (int I=0;I<8;++I)
        Tube(M,Trim,.083,5,0.,{{5.41,187.+1.27*std::cos(I*Pi/4.),Z+1.27*std::sin(I*Pi/4.)},
            {6.5,187.+1.77*std::cos(I*Pi/4.),Z+1.77*std::sin(I*Pi/4.)}});
    Oval(M,{7.52,187.,Z},{2.74,2.54,2.54},Wire,8);
    // Сетка огибает поролон. Широкий центральный обод держит обе половины корзины.
    const auto Grid=[&](double A,double B,double R,Finish F)
    {
        const double U=std::sin(A),V=std::cos(A)*std::cos(B),W=std::cos(A)*std::sin(B);
        M.Add({7.52+(R+.2)*U,187.+R*V,Z+R*W},Unit({U/(R+.2),V/R,W/R}),F);
    };
    for (int I=-6;I<=6;++I)
    {
        const auto K0=Mesh::Index(M.Vertices.size());
        for (int J=0;J<28;++J)
        {
            for (double D:{-1.,1.})
                Grid(.201*I+(I ? .018:.063)*D,J*Pi/14.,I ? 2.61:2.66,I ? Steel:Nickel);
            const auto A=K0+2*J,B=K0+2*((J+1)%28);
            M.Indices.insert(M.Indices.end(),{A,A+1,B,A+1,B+1,B});
        }
    }
    for (int J=0;J<20;++J)
    {
        const auto K0=Mesh::Index(M.Vertices.size());
        for (int I=-6;I<=6;++I)
        {
            for (double D:{-1.,1.}) Grid(.201*I,J*Pi/10.+.022*D,2.59,Steel);
            if (I==-6) continue;
            const auto A=K0+2*(I+5);
            M.Indices.insert(M.Indices.end(),{A,A+2,A+1,A+2,A+3,A+1});
        }
    }
    Shell(M,{-2.6,187.,Z+1.36},Axis::Top,1.04,2.89,.33,.4,Steel);
    FaceOut(M,K,1.);
}

inline void Cargo(Mesh& M)
{
    Crate(M,-198.,0.,87.,94.,50.);
    Crate(M,-134.,0.,92.,92.,60.);
    Crate(M,-131.,0.,145.,83.,45.);
    for (double S:{-1.,1.}) for (double X:{-129.,-80.})
        Shell(M,{X,34.*S,121.83},Axis::Top,6.28,6.28,.82,3.14,Tar);
    // Двухканальный усилитель стоит на заднем кофре, над ним открыт лоток микрофона.
    Shell(M,{-142.,0.,121.7},Axis::Face,58.,19.,55.,1.43,Sill,3,.5);
    Shell(M,{-196.82,0.,121.7},Axis::Face,57.,18.,.8,.65,Trim);
    for (double S:{-1.,1.})
    {
        Shell(M,{-172.,S*24.,111.96},Axis::Top,6.28,42.,.35,2.,Rubber);
        Disk(M,{-197.53,11.43*S,122.},2.66,.63,Tar);
        Disk(M,{-198.11,11.43*S,122.},2.03,1.63,Silver);
        Stroke(M,{-199.81,11.43*S,122.89},.18,.23,1.61,Felt);
        for (int I=-4;I<=4;++I)
            Stroke(M,{-197.71,20.7*S,122.+1.29*I},.23,9.81,.72,Felt);
        for (int I=0;I<7;++I)
            Stroke(M,{-197.74,2.1*S,116.+1.87*I},.23,1.41,.84,I<4 ? Aqua:Tar);
        Tube(M,Strap,.79,10,6.,{{-176.,S*31.,62.},{-176.,S*31.,113.},{-115.,S*42.,156.}});
    }
    Shell(M,{-183.,0.,131.15},Axis::Top,45.,26.,2.36,1.86,Felt);
    Shell(M,{-169.,0.,132.4},Axis::Top,45.,3.5,18.,1.5,Sill);
    for (double Y:{-8.,.5})
        Shell(M,{-187.,Y,133.4},Axis::Top,2.33,6.24,1.74,.88,Foam);
}
}

inline Mesh Microphone()
{
    Mesh M;
    Detail::SpareMic(M);
    return M;
}

inline Mesh Body()
{
    auto M=PosadkaMedic::Body(true);
    Detail::Paint(M);
    for (double S:{-1.,1.}) Detail::Stripe(M,S);
    Detail::Stroke(M,{214.05,0.,127.55},.15,148.,1.8,Detail::Ice);
    Detail::Stroke(M,{214.05,0.,130.},.15,148.,.64,Detail::Aqua);
    Detail::Driver(M);
    Detail::Carrier(M);
    Detail::Cargo(M);
    return M;
}

inline Mesh Door(int Side)
{
    auto M=PosadkaMedic::Door(Side,true);
    Detail::Paint(M);
    Detail::Stroke(M,{.534,-Side*38.32,127.55},.15,73.44,1.8,Detail::Ice);
    Detail::Stroke(M,{.534,-Side*38.32,130.},.15,73.44,.64,Detail::Aqua);
    return M;
}
}
