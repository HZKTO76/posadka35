// №77 «Север». Отдельные косяки и полотна, видимый из коридора свет
// по низу и притвору. Латунь, лак и ткань читаются через пары MI_1.
#pragma once
#include "PosadkaLotProps.h"
#include "PosadkaSuiteSet.h"

namespace PosadkaLot::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaSuite::Set::Detail;
constexpr Finish Walnut{0x4d2114,.39f,.009f},Pulp{0x271009,.59f,.005f},
    Edge{0x844323,.32f,.028f},Cord{0x160d0d,.95f,.002f},Nap{0x45101a,.94f,.001f},
    Haze{0x8d826d,.83f,.001f},Dust{0x33272a,.74f,.008f},Stain{0x114546,.76f,.003f};

inline void Sconce(Mesh& M,double Y)
{
    Shell(M,{105.,Y,190.},Axis::Face,14.,28.,2.,2.,Bronze,5,.35);
    Tube(M,Brass,1.31,12,3.,{{104.,Y,185.},{94.,Y,185.},{94.,Y,194.}});
    M.Part({94.,Y,185.},Axis::Top,0.,0.,7,{
        {0.,3.,-60.,Bronze},{1.,4.,-19.,Brushed},{2.,4.,0.,Brushed},{2.1,4.,0.,Tungsten},
        {19.,7.,-10.,Porcelain},{19.17,7.33,-32.,Brass},{20.,7.45,7.,Brass},{20.17,7.12,70.,Glaze}});
    for (double A:{-.96,.96}) Disk(M,{102.9,Y,190.+A*11.4},.54,.36,Brushed,3);
}

inline void Lane(Mesh& M,bool Main)
{
    const auto Begin=M.Vertices.size();
    for (int B=-2;B<=2;++B)
    {
        const double At=B*310.;
        for (double S:{-1.,1.})
        {
            const double Y=At+S*100.;
            Stroke(M,{111.,Y,135.},12.,110.,270.,Shade(Haze,1.+.022*std::sin(At+Y)));
            Stroke(M,{103.84,Y,59.},2.34,109.98,118.,Teal);
            Stroke(M,{101.86,Y,117.},3.37,109.95,6.3,Verde);
            Stroke(M,{101.42,Y,119.1},3.96,109.91,.5,Glaze);
            Stroke(M,{101.33,Y,7.},3.6,109.92,14.,Depth);
            Stroke(M,{101.12,Y,13.84},4.,109.94,.89,Brushed);
            for (int I=0;I<6;++I)
                Stroke(M,{102.4,Y+(I-2.5)*18.,64.},.6,1.8,99.,Stain);
            for (double X:{103.,104.})
                Stroke(M,{X,Y,193.},.3,.82,143.,Fog);
        }
        Stroke(M,{111.,At,242.},12.,90.,57.,Haze);
        Stroke(M,{101.46,At,264.},8.,310.,12.,Dove);
        Stroke(M,{100.81,At,258.},11.,310.,2.,Fog);
        if (Main || B!=0) Sconce(M,At-124.);
    }
    Yaw(M,Begin,Main ? Point{}:Point{-69.,0.,0.},Main ? 0.:180.);
}

inline void Exit(Mesh& M,double End)
{
    const auto Start=M.Vertices.size();
    Stroke(M,{5.,0.,133.},10.,291.,272.,Fog);
    Shell(M,{0.,0.,106.},Axis::Face,157.,212.,9.,2.,Verde);
    for (double S:{-1.,1.})
    {
        Plaque(M,{-9.,36.*S,105.},70.,198.,1.2,1.,Teal);
        Plaque(M,{-10.1,36.*S,136.},41.,84.,1.39,1.,Brushed);
        Plaque(M,{-11.46,36.*S,136.},37.,80.,.46,1.,Glass);
        Tube(M,Steel,2.,10,3.,{{-10.,S*9.,101.},{-22.,S*9.,101.},{-22.,S*9.,76.},{-10.,S*9.,76.}});
    }
    Shell(M,{0.,0.,232.},Axis::Face,68.,23.,7.,1.,Pine);
    Type(M,{-7.1,0.,232.},U"ВЫХОД",10.,Ice,false);
    Yaw(M,Start,{-34.,End,0.},End>0. ? 90.:-90.);
}
inline void Passage(Mesh& M)
{
    Stroke(M,{-34.,0.,-4.37},295.,1560.,8.,Dust);
    Stroke(M,{-34.,0.,274.},297.,1560.,8.,Lace);
    for (double X:{-137.,69.})
        for (int K=0;K<31;++K)
            Stroke(M,{X,50.*(K-15),-.326},78.,49.78,.12,Shade(Seam,.68+.17*std::cos(K+X)));
    for (int K=-2;K<=2;++K)
    {
        const double Y=310.*K;
        Stroke(M,{-32.,Y,265.68},238.,6.,10.,PosadkaStarlet::Room::Craft::Sheet);
        Shell(M,{-34.,Y,261.},Axis::Bottom,24.,106.,5.,1.53,Panel);
        Plaque(M,{-34.,Y,256.},20.,98.,1.27,1.2,K%2 ? Ice:Porcelain,4,Axis::Bottom);
        for (int I=-3;I<=3;++I)
            Stroke(M,{-34.+I*13.,Y,254.59},.62,22.,.47,Nickel);
    }
    Lane(M,true);Lane(M,false);
    Exit(M,-775.); Exit(M,775.);
}

inline void Door(Mesh& M,int Index,bool Main)
{
    const auto Start=M.Vertices.size();
    const bool Hero=Index==2 && Main;
    const auto Dye=Shade(Walnut,1.+.087*std::sin(Index*1.1+(Main ? 0.:2.1)));
    // Лампа за дверью светит в щель 17 мм снизу и 9 мм у притвора.
    Stroke(M,{111.,0.,106.},1.,91.,212.,Hero ? Tungsten:Cord);
    Stroke(M,{104.5,0.,.01},8.6,88.,.49,Hero ? Glaze:Bronze);
    Shell(M,{108.,.31,106.5},Axis::Face,88.28,209.1,5.,.56,Dye,4,.38);
    for (double S:{-1.,1.})
    {
        Stroke(M,{102.21,S*48.98,107.},8.6,8.32,214.,Pulp);
        Stroke(M,{97.51,S*49.,107.},1.74,6.58,213.9,Edge);
        Stroke(M,{96.52,S*50.84,107.},.38,.68,213.71,Bronze);
    }
    Shell(M,{106.,0.,215.},Axis::Face,106.34,8.,8.2,.47,Pulp);
    Stroke(M,{96.94,0.,215.12},1.89,106.,6.,Edge);
    for (int K=0;K<2;++K)
    {
        const double Z=K ? 149.:50.,H=K ? 91.:74.;
        Plaque(M,{103.,.31,Z},71.,H,1.67,1.1,Pulp,4);
        Plaque(M,{101.36,.31,Z},68.,H-3.,.97,1.32,Edge,4);
        Plaque(M,{100.41,.31,Z},65.,H-6.,.61,1.,Dye,3);
    }
    if (Hero)
    {
        // Под лаком вытянутые волокна и редкие выщербины около замка.
        for (int K=0;K<110;++K)
        {
            const double Y=31.*std::sin(K*2.49),A=.083*K;
            const double Z=(K%2 ? 150.:50.)+21.*std::cos(K*1.41);
            Pen{M,{99.788-.00013*K,Y,Z}}.Line(.031+.017*std::sin(A),
                Shade(Walnut,.98+.39*std::sin(4.*A)),
                {{0.,-9.},{.26*std::sin(A),-4.6},{.41*std::cos(A),1.49},{.09,8.1}});
        }
        for (int K=0;K<14;++K)
            Stroke(M,{102.96,-35.-.83*std::sin(K*3.7),79.1+1.21*K},.108,.41+.37*std::sin(K),.12,Scratch);
    }
    // Номер на эмалированной табличке и тот же знак, что на картах из №60.
    const auto D=Index*2+(Main ? 1:2);
    const char32_t Room[]={U'4',char32_t(U'0'+D/10),char32_t(U'0'+D%10),0};
    Plaque(M,{99.80,0.,169.},39.,18.,1.57,2.,Brushed,5);
    Plaque(M,{98.29,0.,169.},37.7,16.67,.26,1.9,Verde,5);
    Type(M,{97.97,4.1,169.},Room,9.57,Tungsten,false);
    North({M,{97.98,-12.6,169.},false},3.57,Glaze);
    for (double S:{-1.,1.}) Disk(M,{98.,S*17.16,175.18},.52,.33,Gilt,3);
    Disk(M,{99.79,0.,145.},1.91,.75,Brushed,6);
    Disk(M,{99.02,0.,145.},1.43,.49,Glass,6);
    Disk(M,{98.51,.28,145.51},.27,.04,Ice,3);
    for (double Z:{32.,115.,184.})
    {
        Tube(M,Brushed,.61,10,0.,{{101.21,44.46,Z},{101.21,44.46,Z+11.}});
        Stroke(M,{102.07,43.,Z+4.},2.,2.,6.,Brass);
    }
    Shell(M,{103.,-38.65,101.},Axis::Face,8.43,25.,2.41,1.3,Brass,5,.28);
    Plaque(M,{100.67,-38.65,109.},7.,7.,.37,.71,Graphite);
    Plaque(M,{100.31,-38.65,110.8},1.4,.57,.16,.27,Hero ? Amber:Jade);
    Disk(M,{100.62,-38.65,99.4},2.52,1.,Brushed,6);
    Tube(M,Brushed,1.19,12,2.5,{{99.7,-38.65,99.4},{94.,-38.65,99.4},{94.,-25.,99.4},{99.56,-25.,99.4}});
    Disk(M,{100.62,-38.65,93.2},1.55,.35,Nickel,5);
    Stroke(M,{100.22,-38.65,93.21},.12,.41,1.9,Ebony);
    Yaw(M,Start,{Main ? 0.:-69.,(Index-2)*310.,0.},Main ? 0.:180.);
}
inline void Carpet(Mesh& M)
{
    Stroke(M,{-34.,0.,-.195},126.,1550.,.39,Nap);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-34.+62.3*S,0.,-.078},1.29,1549.,.25,Cord);
        for (double D:{46.,49.,57.,59.})
            Stroke(M,{-34.+D*S,0.,.029},.79,1549.,.066,D==49. ? Maple:Lace);
    }
    for (int J=-42;J<=42;++J)
    {
        const double Y=18.*J;
        const auto F=Shade(Plaster,.79+.11*std::cos(Y*.12));
        for (double S:{-1.,1.})
        {
            const Pen Border{M,{-34.+53.*S,Y,.084},true};
            Border.Line(.72,F,{{-7.,0.},{0.,2.83},{7.,0.},{0.,-2.83},{-7.,0.}});
            Border.Line(.92,Maple,{{-1.,0.},{1.,0.}});
        }
        for (int K=-2;K<=2;++K)
        {
            const Pen Leaf{M,{-34.+K*17.8,Y+(K%2 ? 0.:8.),.054},true};
            Leaf.Line(.46,Shade(Nap,1.08+.33*std::sin(J*.33+K)),
                {{-7.,0.},{-2.,2.},{0.,5.},{2.,2.},{7.,0.},{2.,-2.},{0.,-5.},{-2.,-2.},{-7.,0.}});
        }
    }
}
inline void Screen(Mesh& M,int I)
{
    const bool Missed=I==Ended,Off=I==QuietScreen;
    const auto Dye=Off ? Fog:Missed ? Stripe:Ice;
    Type(M,{-.422,-1.64,1.14},I==Buzzing ? U"ВИБРО":Off ? U"БЕЗ ЗВУКА":U"АНТОН",.82,Dye,false);
    Type(M,{-.422,-1.2,-.79},Missed ? U"ОТБОЙ":I==Dial ? U"ВЫЗОВ":Off ? U"ТИХО":U"ПРИГЛУШИТЬ",.54,Dove,false);
    for (int K=0;K<4;++K)
        Stroke(M,{-.421,-5.56+.34*K,2.22+.108*K},.014,.20,.36+.21*K,Dye);
    Shell(M,{-.414,4.18,1.11},Axis::Face,2.63,2.61,.036,1.27,Missed ? Vermilion:Teal,9,.012);
    const Pen Icon{M,{-.458,4.18,1.11}};
    if (I==Dial || Missed)
        Icon.Line(.184,Tungsten,{{-.81,-.14},{-.67,.2},{-.16,.37},{.52,.27},{.77,-.14}});
    else
    {
        Icon.Line(.134,Dove,{{-.69,.05},{-.5,.11},{-.4,.65},{0.,.79},{.44,.57},{.51,.04},{.72,-.13},{-.7,-.13}});
        Icon.Line(.28,Tungsten,{{-.15,-.41},{.16,-.41}});
        if (Off) Icon.Line(.18,Stripe,{{-.82,-.79},{.76,.95}});
    }
    Pen{M,{-.423,0.,-2.7}}.Line(.13,PosadkaStarlet::Room::Craft::Sheet,{{-2.,0.},{2.,0.}});
}
}
inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Hall:Passage(M);break;
    case Rooms:
        for (bool Main:{false,true}) for (int K=0;K<5;++K) Door(M,K,Main);
        break;
    case Runner:Carpet(M);break;
    case Phone:return PosadkaStory::Handset::Build();
    case Recorder:
        M=PosadkaStory::Handset::Build();
        Type(M,{-.425,.64,.69},U"ЗАПИСЬ",1.01,Dove,false);
        Disk(M,{-.42,0.,-1.28},.69,.03,Scarlet,6);
        break;
    case Buzzing:case QuietScreen:case Dial:case Ended:Screen(M,I);break;
    }
    return M;
}
}
