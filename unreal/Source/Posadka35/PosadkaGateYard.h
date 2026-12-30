// №8 «Столько зим». Проходная. Ось +Y направлена из ворот во двор,
// единицы UE — сантиметры. Статическая секция MI_1 с разными отделками.
#pragma once
#include "PosadkaGateTake.h"
#include "PosadkaBayLight.h"
#include "PosadkaFirstDeck.h"

namespace PosadkaGate
{
// Тёплый свет из-под козырька, холодный заполняющий и контровой.
// Только ключ и контровой отбрасывают тени. Три местных источника
// остаются у окна, калитки и дальнего края ворот.
inline constexpr PosadkaBay::Lamp Light[]={
    {103,103,236, -47,0,141, 1330,94,49,346, 1.f,.69f,.45f,true},
    {-145,95,212, 44,0,146, 935,144,131,346, .48f,.69f,1.f,false},
    {6,-132,258, -6,-3,148, 1435,123,26,351, .63f,.8f,1.f,true},
    {245,-151,205, 241,-235,144, 335,90,55,202, 1.f,.55f,.25f,false},
    {0,-159,253, 0,-248,119, 435,79,24,275, .58f,.8f,1.f,false},
    {-218,-130,313, -200,-252,153, 670,92,53,335, .88f,.59f,.34f,false}
};
namespace YardDetail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
constexpr Finish GateBlue{0x0e2227,.53f,.25f},Seam{0x081617,.49f,.38f},
    EdgeBlue{0x172d34,.43f,.26f},Aged{0x453d33,.90f,.005f},
    Grime{0x251b14,.83f,.07f},
    Burnt{0x6c2812,.78f,.18f},Chalk{0xd7cba8,.65f,.02f};
inline void Ground(Mesh& M)
{
    constexpr int W=106,H=65;
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double X=-740.+1480.*I/W,Y=-334.+756.*J/H;
        const double Grit=std::sin(1.32*X+.47*Y)*std::cos(.87*Y-.82*X);
        const double Rut=std::abs(X+105.-Y*.086)-74.;
        const double Pool=.45+.30*std::cos(.057*X+.065*Y)+.27*std::sin(.039*X-.019*Y);
        const double Wet=std::clamp(Pool*Pool+.37*std::exp(-Rut*Rut*.0024),0.,1.);
        const auto C=unsigned(28.+6.*Grit-16.*Wet);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,-.055-.20*Wet+.04*Grit},Unit({.028*Grit,.031*Wet-.014,1.}),
            {C*65536u+(C+2)*256u+C+4,float(.84-.62*Wet),.01f});
        if (I && J) M.Indices.insert(M.Indices.end(),{K-W-2,K-1,K,K-W-2,K,K-W-1});
    }
}
// Скруглённый крепёж и панели фасада. Начало на задней плоскости.
inline void Face(Mesh& M,Point P,double W,double H,double D,double R,Finish Surface)
{
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Back,W,H,D,R,Surface,3,.19);
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto [X,Y,Z]=V.Position;
        V.Position[0]=float(P.X-Y);
        V.Position[1]=float(P.Y+X);
        V.Position[2]=float(P.Z+Z);
        const float NX=V.Normal[0];
        V.Normal[0]=-V.Normal[1];
        V.Normal[1]=NX;
    }
}

inline void Hinges(Mesh& M,double X,double Y,double Z,double D)
{
    Face(M,{X+8.*D,Y,Z},22.,8.7,1.53,.85,Seam);
    M.Part({X,Y+2.6,Z},Axis::Top,0.,0.,4,{
        {-9.,1.58,-90,Grime},{-8.6,2.3,-33,Burnt},{-.9,2.3,0,Steel},
        {-.5,1.91,70,Wire},{0.,1.91,0,Wire},{.5,2.34,-50,Steel},
        {8.8,2.34,0,Steel},{9.3,1.74,55,Burnt},{9.7,1.11,83,Trim}});
    for (double U:{6.,15.}) Tube(M,Steel,.91,6,.1,{{X+D*U,Y+1.51,Z},{X+D*U,Y+2.54,Z}});
}

// Накладной лист под рёбрами калитки. Вмятина у ручки, дорожки
// дождя от заклёпок и сколы снизу заданы прямо на сетке. У самой
// кромки лист уходит в обвязку, поэтому нет мерцающей декали.
inline void Sheet(Mesh& M)
{
    constexpr int W=44,H=89;
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double X=2.*I-44.,Z=20.+200.*J/H;
        const double Hammer=.5*std::sin(.52*X-.11*Z)+.32*std::cos(.19*X+.34*Z);
        const double Fleck=std::sin(.83*X+1.13*Z)*std::cos(3.48*Z-.25*X);
        const double Top=std::max(0.,147.-Z);
        const double Trace=std::abs(X)-18.+.22*std::sin(.16*Z);
        const double Rust=Z<148. ? std::exp(-.58*Trace*Trace-.034*Top):0.;
        const double Salt=std::clamp((38.-Z+11.*Fleck-6.*Hammer)/15.,0.,1.);
        const double Edge=std::min({I,J,W-I,H-J})==0 ? 0.:1.;
        const double DX=X+29.,DZ=Z-111.;
        const double Grip=std::exp(-(.013*DX*DX+.009*DZ*DZ));
        const double Run=std::clamp(Rust+.68*Salt,0.,1.);
        const double Wear=(1.+.055*Hammer+.06*Fleck+.27*Grip)*(1.-.43*Run);
        const auto Red=unsigned(14.*Wear+56.*Run),Green=unsigned(34.*Wear+11.*Run);
        const auto Blue=unsigned(39.*Wear);
        const double Relief=Edge*(.215+.019*Hammer-.047*Grip+.009*Fleck);
        const Finish Surface{Red*65536u+Green*256u+Blue,
            float(.53+.018*Fleck+.02*Hammer+.16*Run-.19*Grip),float(.25-.1*Run+.28*Grip)};
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,-244.114+Relief,Z},Unit({.014*Hammer-.003*DX*Grip,1.,.011*Fleck-.002*DZ*Grip}),Surface);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-W-2,K-W-1,K,K-W-2,K,K-1});
    }
}

inline void Doors(Mesh& M)
{
    // Замкнутые створки. У калитки профлист прерывается, а нижняя
    // кромка и пятки петель имеют следы воды и соли.
    Stroke(M,{-116,-262,168},512,9.,336,Grime);
    for (double D:{-1.,1.})
    {
        const double Outer=-116.+D*250.;
        Stroke(M,{-116.+D*127.,-257,166.5},252.,7.,329.,GateBlue);
        for (int I=0;I<20;++I)
        {
            const double X=-116.+D*(8.+I*12.44);
            const bool Short=D>0 && X>-54. && X<54.;
            const double L=Short ? 232.:8.;
            const auto C=unsigned(15.+3.*std::cos(2.17*I+D));
            const Finish F{C*65536u+(C+19)*256u+C+23,.53f,.23f};
            Stroke(M,{X,-252.,(L+326.)*.5},11.91,3.02,326.-L,F);
            Stroke(M,{X+4.23,-249.94,(L+326.)*.5},2.11,1.32,325.9-L,EdgeBlue);
            if (!Short)
            {
                const double H=4.6+2.33*std::sin(.4*X);
                Stroke(M,{X+2.,-250.45,L+H*.5},2.6,.13,H,Burnt);
            }
        }
        for (double Z:{5.,328.})
            Face(M,{-116.+D*127.,-251.,Z},252.,7.94,4.7,.71,Z<6. ? Burnt:Seam);
        for (double X:{Outer,-116.+D*3.4})
            Stroke(M,{X,-248.2,166.46},5.91,5.66,314.79,Seam);
        for (double Z:{34.,164.,296.}) Hinges(M,Outer,-245.6,Z,-D);
        Face(M,{-116.+D*8.,-245.34,110.},14.,15.4,2.26,.6,Wire);
        for (double Z:{105.,115.})
            Tube(M,Steel,.85,6,.1,{{-116.+D*12.,-243.2,Z},{-116.+D*12.,-241.8,Z}});
    }
    Tube(M,Steel,1.6,12,3.,{{-139.,-241.5,110.},{-95.,-241.5,110.},{-95.,-241.5,99.}});
    for (double X:{-133.,-123.,-109.}) Stroke(M,{X,-241.41,110.},4.1,5.4,5.7,Grime);
    // Отдельная дверь с коробкой, правым петлевым швом, накладкой личинки
    // и узкой смотровой щелью под отогнутым козырьком.
    Face(M,{0,-253.53,120},114,225,6.,1.05,Seam);
    Face(M,{0,-247.5,120},104.6,215.5,.94,.34,Felt);
    Face(M,{0,-246.6,120},102,213,2.5,.65,GateBlue);
    Sheet(M);
    for (double Z:{43.,191.}) Hinges(M,52.,-244.,Z,-1.);
    for (double X:{-46.,46.}) Stroke(M,{X,-243.,120.},3.1,2.55,205.,EdgeBlue);
    Face(M,{-34,-243.96,107.},8.4,20.,1.28,.81,Wire);
    Face(M,{-34,-242.7,102.},3.7,3.7,.5,1.85,Nickel);
    Stroke(M,{-34,-242.38,102.},.56,.53,2.04,Felt);
    Tube(M,Steel,1.04,12,3.,{{-34,-243,113},{-34,-236.8,113},{-20,-236.8,113}});
    Face(M,{0,-243.93,155.},40.,20.,1.1,.65,Steel);
    Face(M,{0,-242.84,155.},34.,14.,.32,.23,Glass);
    for (int I=0;I<6;++I) Tube(M,Wire,.83,9,.1,{{-15.+6.*I,-241.58,147.},{-15.+6.*I,-241.58,163.}});
    Stroke(M,{0,-240.1,165.8},43,7.9,1.88,EdgeBlue);
    for (double X:{-18.,18.}) for (double Z:{147.,163.})
        Tube(M,Nickel,.58,6,.1,{{X,-242.88,Z},{X,-242.22,Z}});
    for (double X:{-383.,151.})
    {
        Stroke(M,{X,-266.,175.},29.,48.,351.,Aged);
        Stroke(M,{X,-265.,352.},33.,52.,7.,Grime);
        for (double Z:{67.,296.}) Stroke(M,{X,-241.5,Z},28.,1.8,7.,Trim);
    }
    Stroke(M,{-116.,-260.,344.},503,22,17.8,Wire);
    Stroke(M,{-116.,-254.,351.},509,42,4.,Steel);
}
inline void Booth(Mesh& M)
{
    // Кирпичная кладка с перевязкой и отдельным цоколем.
    Stroke(M,{320,-251,186},310.,31.,372.,Aged);
    Stroke(M,{320,-231,24.},310.,9.2,49.,Grime);
    for (int J=0;J<38;++J)
    {
        const double Z=53.+8.21*J;
        for (int I=0;I<13;++I)
        {
            const double X=165.+25.8*I+(J%2 ? 12.9:0.);
            const double L=std::max(165.02,X-12.53),R=std::min(474.98,X+12.53);
            if (R<=L || (X>175. && X<326. && Z>99. && Z<238.)) continue;
            const unsigned C=unsigned(117.+16.*std::cos(X*.47+Z*1.78)+12.*std::sin(.051*Z));
            const Finish F{C*65536u+(C/2+3)*256u+C/3,.84f,.01f};
            Stroke(M,{(L+R)*.5,-233.7+.13*std::sin(X+Z),Z},R-L,4.37,7.57,F);
        }
    }
    // Два слоя переплёта. Отражение лампы на меньшей фрамуге,
    // защитная решётка отстоит от рам, под ней оцинкованный отлив.
    Stroke(M,{251,-231.,168},149.,12.,142.,Wire);
    for (double X:{219.,283.})
    {
        Face(M,{X,-225.,154.},60.9,90.8,.49,.28,{0xb16930,.29f,.09f});
        Face(M,{X,-225.,213.},60.9,21.6,.51,.25,{0xffd187,.22f,.16f});
        for (int I=0;I<5;++I) Stroke(M,{X,-224.4,197.-5.6*I},60.,.54,1.8,Aged);
    }
    for (double X:{185.,251.,317.}) Stroke(M,{X,-222.,167.},5.55,7.2,127.,Chalk);
    for (double Z:{106.,201.,227.}) Stroke(M,{251.,-221.76,Z},137.,6.4,4.12,Chalk);
    Stroke(M,{251.,-220.,102.},149.,26.4,3.68,Steel);
    for (int I=0;I<10;++I)
    {
        const double X=188.+14.*I;
        Tube(M,Wire,.93,8,5.,{{X,-230.,95.},{X,-211.,95.},{X,-211.,238.},{X,-230.,238.}});
    }
    for (double Z:{113.,168.,218.}) Tube(M,Trim,1.26,9,.01,{{184.,-209.,Z},{318.,-209.,Z}});
    Stroke(M,{266,-211,260},196.,93.,7.6,Wire);
    Stroke(M,{266,-211,264.1},201.,96.,1.,Trim);
    for (double X:{178.,354.})
        Tube(M,Steel,1.68,8,.01,{{X,-232.,216.},{X,-172.,258.}});
    Face(M,{250.,-195.,254.},89.,4.,9.1,1.5,Chalk);
    for (double X:{213.,287.}) Stroke(M,{X,-190.,255.},2.2,12.,6.,Steel);
    // Вертикальный водосток с коленом и поясами крепления.
    Tube(M,Trim,5.1,16,14.,{{396.,-212.,363.},{396.,-212.,316.},
        {396.,-223.,299.},{396.,-223.,35.},{396.,-204.,15.}});
    for (double Z:{66.,155.,269.})
    {
        Shell(M,{396.,-223.,Z},Axis::Top,11.7,11.7,3.56,5.85,Wire);
        Stroke(M,{396.,-231.,Z+1.7},18.4,2.4,3.22,Burnt);
    }
}
inline void Perimeter(Mesh& M)
{
    // Плиты ограждения уходят вдоль двора за оба плеча. На повороте
    // камеры дальний план остаётся закрыт даже в широком кадре.
    for (double D:{-1.,1.})
    {
        const double X=D<0 ? -584.:611.;
        Stroke(M,{X,-265.,178.},D<0 ? 372.:272.,26.,356.,Aged);
        for (int I=0;I<5;++I)
        {
            const double Y=-180.+144.*I;
            const auto C=unsigned(99.+14.*std::sin(I+D));
            const Finish F{C*65536u+(C+2)*256u+C-12,.86f,.01f};
            Stroke(M,{D*501.,Y,184.},21.,144.,374.,Grime);
            for (int J=0;J<7;++J)
                Stroke(M,{D*488.,Y,25.+52.*J},8.,143.5,51.53,J==0 ? Grime:F);
            Stroke(M,{D*487.,Y-72.,183.},28.,11.,374.,Aged);
            Stroke(M,{D*495.,Y,369.},40.,144.,7.,Steel);
            Tube(M,Wire,1.6,8,2.,{{D*486.,Y-72.,370.},{D*486.,Y-72.,411.},{D*512.,Y-72.,449.}});
        }
        for (double H:{391.,410.}) Tube(M,Steel,.64,6,.1,{{D*486.,-254.,H},{D*486.,467.,H}});
    }
    for (int I=0;I<11;++I)
    {
        const double X=93.*I-460.;
        Tube(M,Wire,1.64,8,8.,{{X,-261.,348.},{X,-261.,406.},{X,-277.,441.}});
        for (double H:{380.,405.})
            Tube(M,Steel,.62,7,3.,{{X,-261.,H},{X+46.5,-261.,H-3.},{X+93.,-261.,H}});
    }
    for (double X:{-216.,0.})
    {
        const double Z=X<0 ? 319.:282.;
        Tube(M,Trim,2.14,12,13.,{{X,-261.,Z+18.},{X,-186.,Z+18.},{X,-186.,Z}});
        Shell(M,{X,-186.,Z-8.},Axis::Top,24.,61.,9.44,2.64,Wire,3,.81);
        Shell(M,{X,-186.,Z-9.},Axis::Top,20.9,52.,1.01,2.4,X<0 ? Amber:Chalk,3,.29);
        for (int I=-5;I<=5;++I)
            Tube(M,Steel,.43,6,1.6,{{X+I*5.,-197.,Z-7.},{X+I*5.,-197.,Z-10.},
                {X+I*5.,-175.,Z-10.},{X+I*5.,-175.,Z-7.}});
    }
}
}

inline PosadkaStory::Handset::Mesh Yard(const Take&)
{
    PosadkaStory::Handset::Mesh M;
    M.Vertices.reserve(43000);
    M.Indices.reserve(168000);
    YardDetail::Ground(M);
    YardDetail::Doors(M);
    YardDetail::Booth(M);
    YardDetail::Perimeter(M);
    return M;
}
}
