// Контроллер с тремя пэдами. Дисплеи строятся по звуковым дорожкам игры.
#pragma once
#include "PosadkaWallStage.h"
#include "PosadkaWallSound.h"
#include "PosadkaDuetProps.h"

namespace PosadkaWall::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaProof::Props::Graphite;
using PosadkaProof::Props::Slate;
inline void Monitor(Mesh& M,double Y,const std::vector<int16_t>& Samples,bool Pipe)
{
    const auto Shell=PosadkaDuet::Props::Mobile();
    const auto K=Mesh::Index(M.Vertices.size());
    for (auto V:Shell.Vertices)
    {
        V.Position[0]+=44.f;V.Position[1]+=float(Y);V.Position[2]+=100.07f;
        M.Vertices.push_back(V);
    }
    for (auto I:Shell.Indices) M.Indices.push_back(K+I);
    PosadkaDawn::Parcel::Bench::Print(M,{46.01,Y,100.99},Pipe ? U"ТРУБА":U"СТЕНА",1.13,Sheet);
    for (int I=0;I<60;++I)
    {
        double Energy=0.;
        const auto First=I*Samples.size()/60;
        for (auto J=First;J<First+Samples.size()/60;++J) Energy+=double(Samples[J])*Samples[J];
        Stroke(M,{43.47,Y+(I-29.5)*.18,101.},.1+std::min(2.67,std::sqrt(Energy/(Samples.size()/60))*.0011),
            .119,.054,Pipe ? Jade:Vermilion);
    }
    for (int I=0;I<11;++I) Stroke(M,{41.88,Y+(I-5)*1.08,101.},.12+(1-I%2)*.26,.041,.03,Sheet);
}
inline Mesh Desk()
{
    Mesh M;
    for (double Y:{-97.,3.}) for (double X:{31.,70.})
        Stroke(M,{X,Y,48.6},5.,5.,97.2,Ash);
    for (int I=0;I<5;++I)
    {
        const double X=30.9+I*9.8;
        Plaque(M,{X,-42.,96.9},124.,9.72,3.1,.58,I%2 ? Elm:Ash,5,Axis::Top);
        for (int J=0;J<14;++J)
            Pen{M,{X-4.+.58*J,-71.+2.31*J,100.015},true}.Line(.035+(J%4)*.02,J%3 ? Grain:Ink,
                {{-27.,0.},{-15.,.11},{7.,.02},{20.,-.09},{37.,.03}});
        for (double Y:{-97.,3.})
            M.Part({X,Y,99.87},Axis::Top,0.,0.,6,{{0.,.46,-40.,Wire},{.19,.411,56.,Nickel}});
    }
    const auto& Pair=Foley::Detail::Mics();
    Monitor(M,-28.,Pair.Wall,false);
    Monitor(M,6.,Pair.Pipe,true);
    for (double Y:{-28.,6.})
    {
        const double End=Y-7.;
        Plaque(M,{44.,End-1.,100.29},2.08,.92,.46,.18,Wire,4,Axis::Top);
        Tube(M,Wire,.17,8,1.37,{{44.,End-1.,100.49},{44.,End-5.,100.3},{51.,End-6.,100.2},
            {Y<0 ? 57.:63.,End-12.,100.2},{Y<0 ? 57.:63.,-63.+(Y<0 ? -3.:4.),100.2},{51.,-63.+(Y<0 ? -3.:4.),100.87}});
    }
    Plaque(M,{45.,-69.,100.04},29.,14.,1.3,1.13,Graphite,7,Axis::Top);
    Plaque(M,{45.,-69.,101.34},28.,13.,.13,.91,Slate,6,Axis::Top);
    for (int I=-1;I<=1;++I)
    {
        const double C=-69.+I*8.;
        M.Part({49.18,C,101.49},Axis::Top,0.,0.,8,{{0.,1.43,-54.,Nickel},{.16,1.37,28.,Steel},
            {1.3,1.19,4.,Graphite},{1.46,1.,70.,Wire}});
        Stroke(M,{49.5,C,102.97},.71,.13,.05,Sheet);
        Plaque(M,{44.,C,101.47},6.4,5.9,.65,.58,Wire,6,Axis::Top);
        const char32_t D[]={char32_t(U'2'+I),0};
        Pen{M,{44.,C,102.13},true}.Text(D,1.53,Sheet);
    }
    return M;
}
// Экран телефона Утюга. Два отрезка по две секунды, пустая
// половина шкалы сохраняет время вырезанного ответа Дюши.
inline Mesh CopyDisplay(bool Edited)
{
    Mesh M;
    Plaque(M,{44.,6.,101.05},12.64,6.02,.052,.3,Graphite,6,Axis::Top);
    PosadkaDawn::Parcel::Bench::Print(M,{46.,6.,101.12},U"КОПИЯ",1.03,Sheet);
    for (int I=0;I<2;++I)
    {
        const double Y=6.+(I ? 2.74:-2.74);
        Stroke(M,{43.58,Y,101.13},1.63,5.21,.03,Slate);
        if (Edited && I) Stroke(M,{43.58,Y,101.16},.074,4.68,.02,Sheet);
        else
        {
            Stroke(M,{43.58,Y,101.16},1.32,4.93,.024,I ? Vermilion:Jade);
            Pen{M,{43.58,Y,101.19},true}.Text(I ? U"2":U"1",.94,Ink);
        }
    }
    for (int I=0;I<=8;++I)
        Stroke(M,{42.,6.+(I-4)*1.3475,101.13},I%2 ? .16:.45,.059,.03,Sheet);
    return M;
}
inline Mesh Needle()
{
    Mesh M;
    Stroke(M,{-.45,0.,0.},3.08,.067,.04,Sheet);
    return M;
}
inline std::array<Mesh,Total-1> Objects()
{
    using PosadkaProof::Props::Light;
    return {Desk(),Light(),Light(),Light(),Needle(),CopyDisplay(false),CopyDisplay(true)};
}
}
