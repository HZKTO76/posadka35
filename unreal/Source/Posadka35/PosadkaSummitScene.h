#pragma once
#include "PosadkaCrossBridge.h"
#include "PosadkaCrossCordon.h"
#include "PosadkaCrossTower.h"
#include "PosadkaSummitStage.h"
#include "PosadkaTwoYearsSet.h"
#include "PosadkaLegacySet.h"
#include "PosadkaShoreSet.h"
#include "PosadkaBogScreen.h"
#include "PosadkaStayPhone.h"
#include "PosadkaTapeSet.h"
#include "PosadkaWaveFoam.h"
#include "PosadkaSummitDeck.h"
#include "PosadkaDiscScene.h"
#include "PosadkaRotorScene.h"
#include "PosadkaTermsProps.h"

namespace PosadkaSummit
{
// За старыми крышами видны два квартала. Окна редкие, группами
// по квартирам. На дальнем плане нет дополнительных компонентов света.
inline PosadkaStory::Handset::Mesh Skyline()
{
    using namespace Deck::Detail;
    auto M=PosadkaRotor::Location::Rooftops();
    Noise Seed{93113};
    for (double Side:{-1.,1.})
    {
        const double Y=Side*6440.;
        Stroke(M,{24300.,Y,-113.},34000.,1120.,44.,Frame);
        for (int I=-19;I<=19;++I)
        {
            const double X=24300.+842.*I;
            Stroke(M,{X,Y,-90.},324.,13.,1.,Tone(Chalk,.51));
            if (I%2) continue;
            Stroke(M,{X,Y+Side*594.,197.},12.,12.,578.,Zinc);
            Stroke(M,{X,Y+Side*510.,485.},13.,181.,11.,Zinc);
            Stroke(M,{X,Y+Side*407.,481.},41.,74.,15.,Quartz);
            Stroke(M,{X,Y+Side*648.,-117.},1440.,84.,40.,Slate);
            Stroke(M,{X+330.,Y+Side*648.,-96.},99.,57.,3.,Chalk);
        }
    }
    for (double Side:{-1.,1.}) for (int I=-8;I<=8;++I)
    {
        const double X=24300.+1743.*I,Y=Side*(7840.+2085.*Seed.Next());
        const int Floors=3+int(8.*Seed.Next());
        const double H=304.*Floors;
        const auto Skin=Tone(Slate,.62+.55*Seed.Next());
        Stroke(M,{X,Y,H*.5-65.},1380.,1060.,H+135.,Skin);
        Stroke(M,{X,Y,H+25.},1410.,1090.,35.,Frame);
        Stroke(M,{X+197.,Y-130.,H+139.},401.,367.,205.,Skin);
        Stroke(M,{X-311.,Y+75.,H+203.},14.,14.,350.,Zinc);
        for (int J=0;J<Floors;++J) for (int K=-2;K<=2;++K)
        {
            const double Chance=Seed.Next();
            if (Chance>.37) continue;
            const auto Light=Tone(Chance<.11 ? Chalk:Quartz,.68+.32*Seed.Next());
            const double Z=159.+304.*J;
            for (double S:{-1.,1.})
                Stroke(M,{X+249.*K+S*42.,Y-530.*Side,Z},72.,7.,133.,Light);
        }
    }
    return M;
}
inline PosadkaStory::Handset::Mesh Part(int I,bool DealMade=true,bool Pier=false)
{
    if (DealMade && I>=Splash+int(PosadkaTape::Studio)) return PosadkaTape::Part(I-Splash);
    if (DealMade && I>=Splash+PosadkaStay::Handset) return PosadkaStay::Phone(I-Splash-PosadkaStay::Handset);
    if (DealMade && I>=Splash) return PosadkaBog::Part(I-Splash);
    if (I==Yard) return Pier ? PosadkaShore::Jetty():PosadkaTwoYears::Set();
    if (I==Shutter) return PosadkaTwoYears::Slide();
    if (I>=Splash) return PosadkaWave::Foam(I-Splash);
    if (I>=Weapons) return PosadkaTerms::Props::Pistol();
    if (I==Outside) return DealMade ? PosadkaCross::Tower::Porch():PosadkaCross::Bridge::Deck();
    if (I==Outside+1) return DealMade ? PosadkaCross::Tower::Street():PosadkaCross::Bridge::Bank();
    if (I==Outside+2) return PosadkaCross::Cordon::Fence();
    if (I>=Room) return PosadkaDisc::Part(I-Room);
    if (I<Craft::Total) return Craft::Part(I);
    if (I==Tower) return Deck::Tower();
    if (I==House) return Deck::Penthouse();
    if (I==Door) return Deck::Door();
    if (I==City) return Skyline();
    auto M=PosadkaRotor::Part(PosadkaRotor::Sky);
    for (auto& V:M.Vertices)
    {
        for (float& Coord:V.Position) Coord*=2.3f;
    }
    return M;
}
inline PosadkaStory::Handset::Mesh Part(int I,const Take& V)
{
    if (I>=Yard && V.CanLegacy() && I>=LegacyBase(V)) return PosadkaLegacy::Part(I-LegacyBase(V));
    return Part(I,V.DealMade,V.CanReach());
}
}
