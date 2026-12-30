// Лера. Вечерний костюм и пара вееров для общих планов «Дилайтс».
// Центр поворота платья на полу, рукавов — в головках плечевых суставов.
#pragma once
#include "PosadkaBronze.h"
#include "PosadkaStarletCraft.h"

namespace PosadkaDelights::Set
{
using PosadkaStory::Handset::Mesh;
namespace Wardrobe
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStarlet::Find::Bench::Cast;
constexpr Finish Satin{0x901025,.35f,.04f},Wine{0x4b0213,.53f,.012f},Obsidian{0x130812,.36f,.05f},
    Face{0xab6040,.58f,.014f},Rouge{0x7c0b16,.39f,.012f},Hair{0x1e0c0a,.46f,.02f},
    Cord{0xe2a247,.31f,.68f},Pearl{0xeaddc9,.33f,.16f},Silvery{0x81a0af,.26f,.73f};
constexpr Point Along{1.,0.,0.},Across{0.,1.,0.},Up{0.,0.,1.};

// Тяжёлая юбка с косыми складками и узким поясом. Края вышивки
// встроены в поверхность. Блики следуют складкам, без наложенных декалей.
struct Row {double Z,X,A,B,Ripple;Finish F;};
inline void Gown(Mesh& M)
{
    constexpr Row Rows[]={
        {.2,-11.,35.,40.,2.7,Wine},{1.,-11.,35.,40.,2.7,Cord},{1.8,-10.8,34.8,39.7,2.65,Satin},
        {4.,-10.6,34.,39.,2.6,Satin},{4.6,-10.4,33.9,38.8,2.6,Cord},{5.1,-10.2,33.8,38.7,2.6,Satin},
        {12.,-8.,30.,35.,2.4,Satin},{24.,-6.,24.,28.,1.8,Satin},{42.,-3.,17.5,20.,1.1,Wine},
        {59.,-2.,13.7,17.4,.5,Satin},{74.,-2.5,13.9,18.7,.28,Satin},{85.,-2.8,14.1,19.3,.17,Satin},
        {92.,-1.9,13.3,18.1,.1,Satin},{101.,-.7,11.,15.,.17,Wine},{104.,0.,10.3,13.9,.12,Obsidian},
        {105.,0.,10.8,14.2,.1,Cord},{106.,0.,10.8,14.2,.1,Obsidian},{109.,0.,10.5,13.7,.1,Obsidian},
        {110.,0.,10.6,13.9,.1,Cord},{111.,0.,10.1,13.6,.08,Wine},{117.,.2,10.4,14.4,.15,Satin},
        {126.,.8,11.3,15.7,.17,Satin},{132.,1.4,12.7,16.9,.11,Satin},{136.,.4,11.5,17.1,.17,Wine},
        {141.,-.1,9.4,18.2,.09,Obsidian},{143.,-.4,8.8,17.3,.08,Obsidian},{145.,-.5,7.7,13.5,.07,Cord},
        {146.7,-.4,6.,6.,.04,Obsidian},{149.,-.4,5.55,5.97,.02,Cord},{149.9,-.4,5.3,5.7,.02,Cord}};
    const auto At=[&](int J,int I)
    {
        const auto& R=Rows[J];
        const double T=2.*Pi*I/112.,D=R.Ripple*(std::cos(14.*T+.052*R.Z)+.28*std::sin(21.*T-.025*R.Z));
        return Point{R.X+(R.A+D)*std::cos(T),(R.B+D)*std::sin(T),R.Z};
    };
    const int Last=int(std::size(Rows))-1;
    for (int J=0;J<=Last;++J)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        for (int I=0;I<112;++I)
        {
            const Point D=Minus(At(std::min(Last,J+1),I),At(std::max(0,J-1),I));
            M.Add(At(J,I),Unit(Cross(Minus(At(J,I+1),At(J,I-1)),D)),Rows[J].F);
            if (!J) continue;
            const auto A=K+I,B=K+(I+1)%112;
            M.Indices.insert(M.Indices.end(),{A-112,A,B,B-112,A-112,B});
        }
    }
    for (double S:{-1.,1.})
    {
        Tube(M,Cord,.26,6,3,{{7.,S*8.,144.},{12.,S*7.,135.},{12.,S*4.,128.},{10.6,S*2.,118.},{10.5,0.,110.}});
        for (int I=0;I<9;++I)
        {
            const double T=S*(I+1)*.14;
            const Point P{5.9*std::cos(T),6.75*std::sin(T),146.5+.48*I};
            Cast(M,Pearl,Plus(P,{0.,0.,-.62}),Plus(P,{0.,0.,.62}),Across,{},.62,.62,0.,6,9);
        }
    }
    Cast(M,Cord,{10.7,0.,104.},{10.7,0.,111.},Across,{},3.4,.8);
    Cast(M,Jade,{11.2,0.,105.},{11.2,0.,110.},Across,{},2.4,.9);
}
inline void Masquerade(Mesh& M)
{
    Cast(M,Face,{-.7,0.,141.},{0.,0.,161.},Across,{},5.2,5.2);
    Cast(M,Face,{4.6,0.,150.6},{-.8,0.,174.},Across,{},7.36,9.2,-.15,20,32);
    Cast(M,Hair,{-3.9,0.,150.7},{-.6,0.,175.},Across,{},8.15,8.93,-.19,21,30);
    Cast(M,Hair,{-10.,0.,162.},{-8.,0.,176.},Across,{},6.4,6.8);
    Cast(M,Face,{10.9,0.,157.6},{9.8,0.,163.4},Across,{},1.01,1.45,.46);
    Cast(M,Rouge,{9.,-2.,155.8},{9.,2.,155.8},Along,{.72,0.,-.1},.82,.45);
    for (double S:{-1.,1.})
    {
        Cast(M,Hair,{6.,S*6.9,158.3},{4.9,-S*2.,174.},Along,{.6,S*3.,1.1},3.7,2.27,.12);
        Cast(M,Cord,{1.,S*7.4,157.5},{1.,S*7.4,160.},Across,{},.67,.67);
        Cast(M,Pearl,{1.,S*7.4,154.9},{1.,S*7.4,158.3},Across,{},.78,.78,.31);
        Cast(M,Obsidian,{11.1,0.,160.8},{6.6,S*8.4,164.2},Up,{1.02,0.,.47},3.2,.98,.04);
        Cast(M,Cord,{11.3,0.,161.6},{6.6,S*8.6,165.},Up,{1.09,0.,2.55},.5,.37);
        Cast(M,Pearl,{11.78,S*1.86,161.45},{9.9,S*5.7,162.2},Up,{.22,0.,0.},.69,.35);
        Cast(M,Hair,{11.14,S*3.34,161.},{11.14,S*3.34,162.76},Across,{},.59,.59);
        for (int I=0;I<5;++I)
        {
            const double Y=S*(2.+I*3.35);
            const Point Tip{-6.-I*1.1,Y,192.-.92*I*I};
            Cast(M,I%2 ? Wine:Satin,{3.,0.,170.},Tip,Across,{4.,0.,.8},2.53,1.21,-.23,12,10);
            Cast(M,I%2 ? Cord:Silvery,{4.,0.,170.},Tip,Across,{4.8,0.,.8},.12,.19,0.,12,6);
        }
    }
    Cast(M,Cord,{8.2,0.,165.},{6.5,0.,174.8},Across,{},2.3,1.19);
}
}
inline Mesh Lera()
{
    Mesh M;
    Wardrobe::Gown(M);
    Wardrobe::Masquerade(M);
    return M;
}
inline Mesh Fan(bool RightSide)
{
    using namespace Wardrobe;
    Mesh M;
    const double S=RightSide ? 1.:-1.;
    const Point B{28.,S*3.,-1.5},C{51.,-S*4.,2.};
    Cast(M,Obsidian,{-6.,0.,0.},Plus(B,{5.,0.,0.}),Across,{0.,0.,.24},5.28,5.22,.29);
    Cast(M,Wine,{21.,S*2.,-.5},Plus(C,{5.,0.,0.}),Across,{},4.31,4.26,.41);
    Cast(M,Obsidian,{47.,-S*2.8,1.7},{62.,-S*6.,1.9},Across,{},2.3,3.7);
    for (int I=-2;I<=2;++I)
    {
        const double Z=1.8+1.34*I;
        Cast(M,Obsidian,{55.,-S*4.,Z},{61.,-S*6.6,Z},Up,{1.,1.*S,0.},.79,.91);
    }
    Cast(M,Cord,{47.,-S*2.75,1.4},{50.,-S*3.8,1.9},Across,{},3.23,3.48);
    // Лучи веера и опахало. Лицевая сторона почти перпендикулярна взгляду
    // из зала, при подъёме руки виден рельеф с обеих сторон.
    const Point Knot{58.,-S*6.,2.};
    for (int I=-8;I<=8;++I)
    {
        const double T=.122*I;
        const Point Ray{std::cos(T),0.,std::sin(T)};
        const Point Begin=Plus(Knot,Scale(Ray,8.));
        const Point Tip=Plus(Knot,Scale(Ray,34.+3.*std::cos(T*5.)));
        const Point Arch{0.,1.6*S,0.};
        Cast(M,Cord,Knot,Tip,Across,Arch,.38,.31,0.,9,6);
        Cast(M,I%2 ? Wine:Satin,Begin,Tip,Across,Arch,.92,2.78,-.39,12,12);
        Cast(M,I%2 ? Cord:Pearl,Plus(Begin,{0.,.65*S,0.}),Tip,Across,Arch,.44,.2,-.4,9,7);
    }
    Cast(M,Cord,Plus(Knot,{0.,-3.,0.}),Plus(Knot,{0.,3.,0.}),Up,{},2.3,2.3);
    return M;
}
}
