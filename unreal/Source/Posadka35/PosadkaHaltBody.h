// №79. Сцена снята со спины Антона. Не используем лица напарников
// для третьего актёра. Подъём от таза, отдельный шарнир кисти.
#pragma once
#include "PosadkaHaltSet.h"
namespace PosadkaHalt
{
namespace Ward
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
constexpr Finish Knit{0x142333,.93f,.002f},Rib{0x0a111c,.87f,.002f},Seam{0x273d4c,.78f,.004f},
    Denim{0x091424,.89f,.008f},Palm{0x9f5640,.61f,.002f},Fold{0x652e24,.68f,.001f},
    Nail{0xb77464,.39f,.002f},Heel{0x060606,.72f,.001f};
inline void Round(Mesh& M,Point At,double X,double Y,double Z,Finish F,double W=0.,double Tilt=0.)
{
    // Закрытые параллели у торцов, без вырожденных полюсов.
    Drapery(M,36,26,[&](double U,double V)
    {
        const double T=-2.*Pi*U,L=3.133*(V-.5),B=std::cos(L),D=std::sin(L);
        const double R=B*(1.+W*(.48*std::sin(7.*T+L*4.)+std::sin(35.*L+2.*std::cos(3.*T))));
        return Point{At.X+X*D,At.Y+Y*R*std::cos(T),At.Z+Z*R*std::sin(T)+Tilt*D};
    },[=](double U,double V){return Shade(F,1.+W*2.*std::sin(18.*Pi*U+V*7.));});
}
inline void Jeans(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        Drapery(M,40,68,[=](double U,double V)
        {
            const double A=2.*Pi*U;
            const double R=10.9-4.*V-.97*std::sin(1.3*Pi*V)+.42*std::sin(44.*V+1.7*std::cos(A))+
                std::exp(-110.*(V-.52)*(V-.52))*.6*std::sin(89.*V+1.2*std::sin(A));
            return Point{51.+S*(10.5+.9*V)+R*std::cos(A),-2.+86.*V,73.+2.2*std::sin(V*Pi)+1.11*R*std::sin(A)};
        },[=](double U,double V){return Shade(Denim,.87+.09*std::sin(54.*U+7.*V)+.06*std::cos(45.*V+15.*U));});
        const double X=51.+11.4*S;
        Round(M,{X,85.,74.},6.93,12.,10.,Heel,.013);
        Round(M,{X+S*1.5,89.,83.},6.2,7.1,8.8,Rib,.018);
        for (int I=0;I<5;++I)
            Tube(M,Seam,.22,6,.38,{{X-4.,81.+I,77.+1.91*I},{X,77.4+I,78.+1.91*I},{X+4.,81.+I,77.+1.91*I}});
    }
}
inline void Sweatshirt(Mesh& M)
{
    Round(M,{0.,0.,0.},14.,19.,11.99,Denim,.011);
    Drapery(M,72,86,[](double U,double V)
    {
        const double A=-2.*Pi*U;
        const double Folded=.4*std::cos(A*8.+V*4.)+.67*std::sin(V*49.+2.*std::sin(A*3.));
        const double R=17.6+V*2.3+1.68*std::cos(2.*Pi*V)+Folded;
        return Point{-2.+V*52.,R*std::cos(A),(.65*R+.35)*std::sin(A)+V*1.6};
    },[](double U,double V){return Shade(V<.085 ? Rib:Knit,.95+.105*std::sin(42.*U+2.*V)+.042*std::sin(102.*V));});
    Round(M,{46.,0.,0.},10.,22.2,14.,Knit,.022);
    // Капюшон сложен вокруг затылка, лицо обращено к друзьям.
    Round(M,{57.,0.,1.},12.3,15.1,13.8,Rib,.039);
    Round(M,{66.,-.6,2.},15.1,12.31,13.25,Knit,.015);
    Round(M,{65.,-8.49,4.},12.24,5.12,9.9,Rib,.013);
    Tube(M,Seam,.21,7,1.,{{52.,5.,14.},{60.,4.2,14.7},{67.,3.6,14.83},{73.,4.6,13.1},{79.,4.7,8.5}});
    for (double S:{-1.,1.})
    {
        Round(M,{35.,S*19.9,.33},17.,7.4,8.24,Knit,.041,1.23);
        Round(M,{18.7,S*19.,.81},10.,7.,6.47,Rib,.048);
    }
    // Ближний рукав пересекает живот. Дальний заканчивается у кисти Утюга.
    Round(M,{9.,15.,6.},11.5,6.5,6.,Knit,.049,-4.);
    Round(M,{20.5,-19.,8.2},12.5,5.46,5.41,Knit,.041,6.9);
    Round(M,{28.8,-16.5,14.3},5.7,5.2,4.7,Rib,.009,2.1);
    Round(M,{35.5,-14.2,18.76},5.,4.1,2.12,Palm,0.,.21);
    Round(M,{36.8,-14.2,16.9},5.8,4.1,2.98,Rib,.027);
    Round(M,{39.6,-14.6,14.6},8.5,5.3,5.4,Knit,.05,1.);
    Round(M,{32.5,-13.88,18.51},4.1,4.03,1.93,Palm);
    Tube(M,Fold,.054,6,.22,{{34.1,-18.,19.82},{35.8,-17.1,20.57},{38.3,-15.9,20.22}});
    Round(M,{34.,-17.,19.2},4.6,1.8,1.8,Palm);
    Tube(M,Seam,.26,7,1.1,{{52.,-5.,13.},{44.,-5.9,15.},{35.,-4.9,13.97},{29.,-6.5,12.7}});
    Tube(M,Seam,.26,7,1.1,{{52.,4.,12.5},{47.,5.,14.8},{33.,4.5,13.2},{26.,6.,11.56}});
}
inline void Fingers(Mesh& M)
{
    // Указательный палец вытянут, три других постепенно загибаются к ладони.
    for (int I=0;I<4;++I)
    {
        const double Y=(I-1.5)*1.93,Length=I==0 ? 9.5:I==1 ? 9.85:I==2 ? 9.3:7.94;
        const double Drop=.58*I;
        Round(M,{-1.75,Y,.16},3.61,1.081,1.18,Palm,.008,.15);
        Round(M,{-5.61,Y,-.14-.39*Drop},2.22,.966,1.01,Palm,0.,.15+.49*Drop);
        Round(M,{-Length+1.71,Y,-.39-Drop},1.71,.88,.927,Palm,0.,.15);
        Round(M,{-Length+1.15,Y,.461-Drop},.835,.534,.11,Nail,0.,.14);
        for (double X:{-4.37,-4.58}) Round(M,{X,Y,.707},.046,.56,.034,Fold);
    }
}
}
inline PosadkaStory::Handset::Mesh Part(const Take& V,int I)
{
    PosadkaStory::Handset::Mesh M;
    if (I==Legs) Ward::Jeans(M);
    else if (I==Jacket) Ward::Sweatshirt(M);
    else if (I==Knuckle) Ward::Fingers(M);
    else M=Set::Piece(V,I);
    return M;
}
}
