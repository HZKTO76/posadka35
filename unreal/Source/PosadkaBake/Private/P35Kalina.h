// ВАЗ-11183. Одна и та же геометрия в потоке и на 15 независимых
// креплениях игрока. Остекление седана остаётся на стойках кузова.
#pragma once
#include "P35KalinaLights.h"
#include "P35KalinaBumpers.h"
#include "P35TorpBody.h"

namespace PosadkaBake::Kalina
{
using namespace KalinaPanels;

inline void Sill(int S,FRefinedSection& Skin,FRefinedSection& Trim)
{
    Grid(Skin,80,14,[&](double U,double V)
    {
        const double X=std::lerp(Rear+Radius,Front-Radius,U);
        const double Z=std::lerp(17.5,Hub,V);
        auto P=Side(S,X,Z);
        P.Y-=S*((1.-Step(.02,.38,V))*3.35+Step(.865,1.,V)*.8);
        return Paint(P,U,V);
    },S>0);
    Bead(Trim,60,[&](double U){return Side(S,std::lerp(Rear+Radius,Front-Radius,U),17.64,-3.17);},.43,Seal);
}
inline bool Build(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Style)
{
    FRefinedSection Skin,Trim,Glass,Light,Stop,Cover,Number;
    if (Panel<=0 || Panel==4)
        for (std::size_t K=0;K<Parts.size();++K) if (Parts[K].Material==1)
        {
            Trim=std::move(Storage[K]);
            Vintage::Remove(Trim,[&](const FVertex& V)
            {
                const auto [X,Y,Z]=Vintage::Point(V);
                const double B=std::abs(Y);
                if (Panel==4) return B>59. || X>189. || X< -174. || Z>Hood(0.,std::clamp((196.-X)/88.,0.,1.)).Z-5.;
                return B>66. || X< -138. || X>102. || Z>136. ||
                    (Z>96. && (B>52. || X>74. || X< -108.)) || (std::abs(X)>81. && Z<65. && B>51.);
            });
        }
    // Изолируем внутреннюю арку от рабочей ширины покрышки 175/70 R13.
    for (auto& V:Trim.Vertices)
    {
        if (Panel==4)
        {
            const double X=V.Position[0],A=std::abs(V.Position[1]);
            const double T=std::clamp((196.-X)/88.,0.,1.);
            const double Ceiling=Hood(0.,T).Z-4.2-6.*Step(36.,62.,A);
            V.Position[2]=float(std::min(double(V.Position[2]),Ceiling));
        }
        auto& Y=V.Position[1];
        if (std::abs(V.Position[0])>84. && V.Position[2]<68.) Y=std::clamp(Y,-58.5f,58.5f);
    }
    const auto Want=[&](int P){return Panel<0 || Panel==P;};
    if (Want(0))
    {
        KalinaCabin::Canopy(Skin,Trim,Glass);
        GlassBase(Trim);
        KalinaDetail::TailPipe(Trim);
        for (int S:{-1,1})
        {
            KalinaCabin::WindowFrame(S,2,Skin,Trim,Glass);
            Sill(S,Skin,Trim);
            Wing(S,false,Skin,Trim);
            if (S>0) KalinaDetail::Filler(Skin,Trim);
            KalinaBumpers::RearLamp(S,Trim,Stop,Cover);
        }
    }
    if (Want(1)) HoodSheet(Skin,Trim);
    if (Want(14))
    {
        Lid(Skin,Trim);
        KalinaBumpers::Plate(-1,Trim,Number);
    }
    for (int F:{-1,1}) if (Want(F>0 ? 2 : 3)) KalinaBumpers::Build(F,Style,Skin,Trim,Light,Number);
    if (Want(7)) KalinaBumpers::Radiator(Style,Trim);
    for (int S:{-1,1})
    {
        const int Right=S>0;
        if (Want(5+Right)) KalinaLights::Build(S,Style,Trim,Light,Cover);
        if (Want(8+Right)) Wing(S,true,Skin,Trim);
        for (int I:{0,1}) if (Want(10+Right+2*I))
        {
            if (!KalinaCabin::Door(S,I,Skin,Trim,Glass)) return false;
            KalinaDetail::DoorStrip(S,I,Skin);
        }
    }
    Parts.clear(); Storage.clear();
    const auto Add=[&](int Material,FRefinedSection& Group)
    {
        if (Group.Indices.empty()) return;
        TorpBody::FinishFaces(Group,1.e-8);
        Storage.push_back(std::move(Group));
        Parts.push_back(Storage.back().View(Material));
    };
    Add(22,Skin); Add(1,Trim); Add(2,Glass); Add(3,Light); Add(4,Stop); Add(5,Cover); Add(18,Number);
    return !Parts.empty() && (!Want(0) || Windscreen::Attach(PosadkaLineup::Kalina,Parts,Storage,KalinaCabin::FrontPane));
}
}
