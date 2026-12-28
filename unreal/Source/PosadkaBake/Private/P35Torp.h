#pragma once
#include "P35TorpBody.h"
#include "P35SamaraShell.h"
#include "P35TorpBumpers.h"
#include "P35TorpGrille.h"
#include "P35TorpBadges.h"
#include "P35TorpOptics.h"
#include "P35TorpSeat.h"
#include "P35TorpTail.h"
#include "P35TorpSpoiler.h"

namespace PosadkaBake::Torp
{
using namespace TorpBody;

// Заводская ниша номера между блоками задних фонарей. Плоскость
// с текстурой номера остаётся на своей панели с прежней развёрткой.
inline void Boot(FRefinedSection& Trim)
{
    Vintage::Remove(Trim,[](const FVertex& V)
    {
        const auto [X,Y,Z]=Point(V);
        return X< -197. && std::abs(Y)<18. && Z>78.9 && Z<84. &&
            (Match(V,.34,0.) || Match(V,.23,.73) || Match(V,.24,.87) ||
             Match(V,.31,.37) || Match(V,.4,0.) || Match(V,.5,0.));
    });
    for (auto& V:Trim.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (X< -198. && Z<68. && Z>52. && std::abs(Y)<29. && Match(V,.46,0.))
        {
            V.Position[2]+=14.1f;
            V.Position[0]-=.9f;
        }
    }
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Mat)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Mat) return &Storage[I];
        return nullptr;
    };
    if (!Find(1)) return false;
    if (Panel==14 || Panel<0) Boot(*Find(1));
    if (Panel<=0 || Panel==2 || Panel==3)
        if (!Find(20) || !TorpBumpers::Prepare(Panel,*Find(20),*Find(1))) return false;
    if (!TorpOptics::Apply(Panel,Parts,Storage) || !TorpGrille::Apply(Panel,Parts,Storage) ||
        !TorpTail::Apply(Panel,Parts,Storage) || !TorpBadges::Apply(Panel,Parts,Storage) ||
        !TorpSpoiler::Apply(Panel,Parts,Storage)) return false;
    auto* Trim=Find(1);
    auto* Paint=Find(20);
    const bool Side=Panel<=0 || (Panel>=8 && Panel<=13);
    if (Side && (!Paint || !Trim || !Door(Panel,*Trim))) return false;
    for (std::size_t I=0;I<Parts.size();++I)
        for (auto& V:Storage[I].Vertices)
        {
            if (Parts[I].Material==18)
            {
                if (V.Position[0]<0.) { V.Position[0]=-193.99f; V.Position[2]+=9.98f; }
                else { V.Position[0]=215.f; V.Position[2]-=1.1f; }
            }
            else
            {
                const bool Inside=Parts[I].Material==1;
                if (Inside && SamaraCabin::Preserve(V)) continue;
                if (!SamaraShell::FitLiner(V,Inside,true,.855,Form)) return false;
                if (!TorpSeat::Fit(Panel,Parts[I].Material,V)) return false;
            }
        }
    if (Panel<=0) TorpBumpers::Exhaust(*Trim);
    if (Panel<0 || Panel==2) TorpBumpers::Bumper{true}.Build(*Paint,*Trim);
    if (Panel<0 || Panel==3) TorpBumpers::Bumper{false}.Build(*Paint,*Trim);
    if (Side && (!Handles(Panel,*Paint,*Trim) || !Band(Panel,*Paint,*Trim))) return false;
    FinishFaces(*Trim);
    if (Paint) FinishFaces(*Paint);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
