// №40. Огибающая трёх фрагментов получена из того же PCM, который слышно в сцене.
#pragma once
#include "PosadkaProofStage.h"
#include "PosadkaProofSound.h"
#include "PosadkaAppraisalProps.h"
namespace PosadkaProof::Props
{
using PosadkaStory::Handset::Mesh;
using namespace PosadkaStarlet::Room::Craft;
constexpr Finish Graphite{0x111924,.36f,.26f},Dark{0x060912,.18f,.14f},Mint{0x4ef6bc,.23f,.06f},
    Amber{0xffb736,.31f,.02f},Blue{0x76cffa,.18f,.05f},Slate{0x273847,.37f,.38f};
inline Mesh Cables()
{
    Mesh M;
    Tube(M,Wire,.19,9,2.,{{0.,22.,1.2},{-.2,25.,.4},{-.2,32.,.23},{.5,40.,.23},{3.,40.,.23},{3.,34.,.34},{2.,31.,.8}});
    Tube(M,Wire,.23,9,1.7,{{1.,-22.,1.27},{2.,-25.,.4},{3.,-39.,.24},{-4.,-49.,.24},{-11.,-50.,.24},{-12.,-40.,.24},{-9.,-40.,.9}});
    // Сумка диджея и рулон билетов у края стола.
    Plaque(M,{19.,63.,0.},25.,35.,3.7,3.,Graphite,6,Axis::Top);
    Plaque(M,{19.,63.,3.7},23.,33.,.48,2.75,Slate,6,Axis::Top);
    for (int J=0;J<40;++J) Stroke(M,{2.5,53.+.49*J,3.84},.21,.17,.29,Nickel);
    Tube(M,Wire,.65,10,2.,{{23.,75.,1.4},{25.,79.,1.6},{14.,79.,1.6},{15.,75.,1.4}});
    for (int J=0;J<4;++J)
    {
        Plaque(M,{23.+.36*J,-55.+.87*J,.088*J},13.,6.5,.083,.23,Paper,3,Axis::Top);
        for (int I=0;I<11;++I) Stroke(M,{22.+.36*J,-59.+I*.24+.87*J,.088*J+.09},3.,.09,.011,Ink);
    }
    Pen{M,{24.,-50.,.38},true}.Text(U"35",1.3,Ink);
    return M;
}
inline void Grip(Mesh& M,double Y)
{
    Plaque(M,{-5.,Y,1.69},1.51,2.2,.74,.21,Nickel,4,Axis::Top);
    Stroke(M,{-5.,Y,2.48},2.,.12,.09,Ink);
}
inline Mesh Shuttle()
{
    Mesh M;
    Grip(M,-35.);
    return M;
}
inline Mesh Mixer()
{
    Mesh M;
    Plaque(M,{1.,0.,0.},46.,27.,2.8,1.6,Graphite,6,Axis::Top);
    Plaque(M,{1.,0.,2.8},45.,26.,.35,1.4,Nickel,6,Axis::Top);
    Plaque(M,{1.,0.,3.15},44.,25.,.16,1.1,Dark,6,Axis::Top);
    for (int I=-4;I<=4;++I) Stroke(M,{1.,I*4.,3.32},15.,.025,.015,Slate);
    for (int J=0;J<3;++J)
    {
        const char32_t D[]={char32_t(U'1'+J),0};
        Pen{M,{6.-5.*J,-19.,3.33},true}.Text(D,1.38,Sheet);
        Stroke(M,{3.5-5.*J,0.,3.32},.027,39.,.017,Slate);
    }
    for (int I=-9;I<=9;++I) Stroke(M,{10.,I*2.,3.33},I%3 ? .5:1.,.088,.038,Nickel);
    for (int J=0;J<2;++J)
    {
        const double Y=J ? 36.:-35.;
        Plaque(M,{-4.,Y,0.},J ? 24.:20.,13.,1.3,1.13,Graphite,7,Axis::Top);
        Plaque(M,{-4.,Y,1.3},J ? 23.:19.,12.,.13,.91,Slate,6,Axis::Top);
        for (int I=-1;I<=1;++I)
        {
            const double C=Y+I*(J ? 8.:6.);
            M.Part({.18,C,1.45},Axis::Top,0.,0.,8,{{0.,1.43,-54.,Nickel},{.16,1.37,28.,Steel},{1.3,1.19,4.,Graphite},{1.46,1.,70.,Wire}});
            Stroke(M,{.5,C,2.93},.71,.13,.05,Paper);
            if (J)
            {
                Plaque(M,{-5.,C,1.43},6.4,5.9,.65,.58,Wire,6,Axis::Top);
                const char32_t D[]={char32_t(U'2'+I),0};
                Pen{M,{-5.,C,2.09},true}.Text(D,1.53,Sheet);
            }
            else
            {
                Stroke(M,{-5.,C,1.6},.58,5.1,.12,Dark);
                if (I!=0) Grip(M,C+.94*I);
            }
        }
    }
    return M;
}
inline Mesh Wave(int Lane)
{
    Mesh M;
    const auto Out=Foley::Sound(Event(int(Event::First)+Lane));
    const auto Color=Lane==0 ? Mint:Lane==1 ? Amber:Blue;
    const int Zero=800+Lane*600;
    for (int I=-65;I<65;++I)
    {
        double Peak=0.;
        for (int S=(Zero+10*I)*96;S<(Zero+10*I+10)*96;++S) Peak=std::max(Peak,double(std::abs(int(Out[S]))));
        Stroke(M,{0.,I*.1,.05},.07+3.48*std::sqrt(std::min(Peak/12000.,1.)),.068,.09,Color);
    }
    Stroke(M,{0.,0.,.07},4.38,.13,.12,Sheet);
    return M;
}
inline Mesh Cursor()
{
    Mesh M;
    Stroke(M,{},16.,.12,.09,Vermilion);
    Stroke(M,{8.14,0.,.03},.68,.59,.12,Vermilion);
    return M;
}
inline Mesh Light()
{
    Mesh M;
    for (double S:{-1.,1.}) Stroke(M,{S*2.43,0.,0.},.23,5.7,.06,Mint);
    return M;
}
inline Mesh Mask()
{
    Mesh M;
    for (int I=0;I<25;++I) Stroke(M,{0.,I*.7-8.4,0.},.17+.18*(I%5),.29,.05,I%3 ? Slate:Vermilion);
    return M;
}
// У поддельного факсимиле есть характерный брызг у второго штриха.
// На подложке с весов он остаётся в том же масштабе, что на акте.
inline void Fleck(Pen P,Finish F)
{
    P.Line(.18,F,{{-4.67,-6.37},{-4.94,-6.66},{-5.11,-6.34},{-4.81,-6.29}});
    P.Line(.33,F,{{-4.97,-6.46},{-4.76,-6.44}});
    P.Line(.16,F,{{-5.62,-6.62},{-5.53,-6.48}});
    P.Line(.12,F,{{-5.44,-6.91},{-5.33,-6.86}});
}
inline Mesh Receipt()
{
    auto M=PosadkaMarket::Props::Stamp();
    Fleck(Pen{M,{0.,0.,.177},true},Finish{0x162e5a,.68f,.02f});
    return M;
}
inline Mesh Slip()
{
    auto M=PosadkaAppraisal::Props::PaperTrace();
    Plaque(M,{0.,0.,-.094},15.,10.,.072,.4,Sheet,4,Axis::Top);
    Pen Imprint{M,{3.,0.,.006},true};
    Imprint.Line(.095,Ink,{{-6.,-5.1},{-4.51,-5.54},{-4.1,-5.12},{-4.95,-6.64},{-2.6,-5.11},{-3.6,-6.87},{-.63,-6.71}});
    Fleck(Pen{M,{3.,0.,.012},true},Ink);
    return M;
}
inline std::array<Mesh,Total-1> Objects()
{
    return {Cables(),Mixer(),Wave(0),Wave(1),Wave(2),Cursor(),Receipt(),Slip(),
            Light(),Light(),Light(),Mask(),Shuttle()};
}
}
