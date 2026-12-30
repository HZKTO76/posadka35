// №22. Шов под правым или левым колесом и переносной светофор у сужения.
// Система координат касательной к дороге, X вперёд, Y вправо. Размеры в см.
#pragma once
#include "PosadkaRiverProps.h"
#include "PosadkaWest.h"

namespace PosadkaWest::Works
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Mesh;
inline constexpr Finish Grid{0x333635,.72f,.42f}, Scale{0x301d11,.64f,.28f},
    Orange{0xdc4b06,.52f,.0f}, Tape{0xd6d9c4,.23f,.19f}, Marks{0xe49c0d,.48f,.17f};


inline void Cone(Mesh& M,double X,double Y)
{
    Shell(M,{X,Y,-1.3},Axis::Top,31.,31.,4.,2.9,Rubber);
    M.Part({X,Y,2.7},Axis::Top,0.,0.,9,{
        {0.,14.,-66.,Grid},{1.5,13.,14.,Orange},{17.,9.3,14.,Orange},{17.1,9.28,14.,Tape},
        {27.,6.92,14.,Tape},{27.1,6.9,14.,Orange},{43.,3.12,14.,Orange},
        {44.,2.8,39.,Orange},{44.,2.1,90.,Orange},{42.2,1.82,155.,Grid}});
}

inline Mesh Joint(int Direction)
{
    Mesh M;
    const double Side=Direction<0 ? 1.:-1.;
    Cone(M,-200.,187.*Side);
    Cone(M,200.,187.*Side);
    // Передняя ось встречает нахлёст, когда центр фургона достигает отметки.
    const double Y=(PlateStart+32.)*Side;
    Shell(M,{115.,Y,-1.8},Axis::Top,64.,90.,4.4,1.5,Scale);
    Shell(M,{114.,Y,2.6},Axis::Top,63.,88.,.64,.7,Grid);
    for (int I=-5;I<=5;++I)
        Shell(M,{114.+I*7.8,Y,3.24},Axis::Top,61.,1.8,.46,.53,I%3==0 ? Marks:Steel,2);
    for (int I:{-1,1}) for (int J:{-1,1})
        Shell(M,{114.+35.*I,Y+27.*J,3.24},Axis::Top,3.4,3.4,.79,1.7,Steel,1);
    return M;
}
inline Mesh Signal()
{
    Mesh M;
    for (double X:{-230.,0.,230.}) Cone(M,X,-187.);
    for (double X:{-230.,230.}) Cone(M,X,187.);
    constexpr double Y=188.;
    Shell(M,{0.,Y,-1.6},Axis::Top,40.,48.,8.,3.,Rubber);
    Shell(M,{0.,Y,6.4},Axis::Top,7.,7.,156.,3.5,Steel);
    Shell(M,{0.,Y,105.},Axis::Face,29.,104.,3.,2.5,Grid);
    for (int I=0;I<6;++I)
        Shell(M,{-3.,Y,63.+I*16.},Axis::Face,26.,16.,.18,.4,(I&1) ? Orange:Tape,2);
    Shell(M,{6.,Y,187.},Axis::Face,32.,62.,16.,3.2,Ebony);
    for (double Z:{173.,201.})
    {
        Disk(M,{-10.,Y,Z},12.,2.4,Grid);
        Disk(M,{-12.4,Y,Z},10.,1.4,Z>190. ? Finish{0x530901,.22f,0.f}:Finish{0x014016,.22f,0.f});
        Shell(M,{-9.,Y,Z+12.},Axis::Face,26.,1.4,12.,.43,Grid);
    }
    return M;
}
}
