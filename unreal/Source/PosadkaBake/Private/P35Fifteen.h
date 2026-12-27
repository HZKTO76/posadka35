#pragma once
#include "P35FifteenBody.h"
#include "P35SamaraShell.h"
#include "P35FifteenBumper.h"
#include "P35FifteenWing.h"
#include "P35FifteenTail.h"
#include "P35FifteenFront.h"
#include "P35FifteenMudguards.h"

namespace PosadkaBake::Fifteen
{
using namespace FifteenBody;

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Mat)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Mat) return &Storage[I];
        return nullptr;
    };
    if (Panel==14)
    {
        if (!Find(18)) return false;
        const auto I=Find(18)-Storage.data();
        Parts[I].Material=4;
        Storage[I]={};
    }
    if (Panel==3)
    {
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(18));
    }
    auto* Paint=Find(21);
    auto* Trim=Find(1);
    if (!Trim) return false;
    if (Panel<0)
    {
        if (!Paint || !SamaraBumpers::RemoveSheet(*Paint,false,true)) return false;
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return SamaraBumpers::OriginalTrim(V) ||
                (X< -154. && Z<=56. && (Match(V,.52,.06) || Match(V,.24,.82)));
        });
    }
    if (Panel==2 || Panel==3)
    {
        if (!Paint) return false;
        *Paint={}; *Trim={};
    }
    if (Panel<=0)
    {
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X< -180. && std::abs(Y-45.)<6. && Z<31. &&
                (Match(V,.21,.89) || Match(V,.82,0.) || Match(V,.2,1.));
        });
    }
    const bool Side=Panel<=0 || (Panel>=8 && Panel<=13);
    if (Side)
    {
        if (!Paint || (Panel<=0 && !SamaraDoors::InsidePost(*Trim,true))) return false;
        Vintage::Remove(*Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return SamaraDoors::OriginalMirror(V,true) || FactoryDetails::Fixture(V,false)!=0 ||
                SamaraDoors::OriginalSeal(V,false) || (Match(V,.50,0.) && V.Color[0]==4 &&
                 std::abs(Y)>79. && Z>41. && Z<55. && X>=-82. && X<=94.);
        });
        for (int S:{-1,1})
        {
            const SamaraDoors::Opening Frame{15,S,WindowFrame::Profiles[4]};
            if (Panel<=0) { SamaraDoors::Seal(*Trim,Frame,2); SamaraDoors::Post(*Trim,Frame); }
            for (int J=0;J<2;++J)
            {
                if (Panel>=0 && Panel!=10+2*J+(S>0)) continue;
                SamaraDoors::Seal(*Trim,Frame,J);
                if (!J) SamaraDoors::Mirror(*Trim,Frame);
            }
        }
    }
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==18)
        {
            auto& Plate=Storage[I];
            if (Panel<0) Vintage::Remove(Plate,[](const FVertex& V){return V.Position[0]<0.;});
            for (auto& V:Plate.Vertices) { V.Position[0]=215.f; V.Position[2]-=1.1f; }
            continue;
        }
        for (auto& V:Storage[I].Vertices)
        {
            const bool Inside=Parts[I].Material==1;
            if (!SamaraShell::FitLiner(V,Inside,false,.88,Form)) return false;
            if (Inside && (Panel==4 || Panel<0) && V.Position[0]< -165.f && V.Position[2]<49.f &&
                (Match(V,.47,.69) || Match(V,.44,.65) || Match(V,.38,.71)))
                V.Position[0]+=4.9f;
        }
    }
    if (Panel<=0)
    {
        FifteenMudguards::Build(*Trim);
        const auto Start=Trim->Vertices.size();
        TorpBumpers::Exhaust(*Trim);
        for (auto I=Start;I<Trim->Vertices.size();++I)
        {
            Trim->Vertices[I].Position[0]-=20.8f;
            Trim->Vertices[I].Position[1]-=84.f;
        }
    }
    if (Panel<0 || Panel==2) TorpBumpers::Bumper{true}.Build(*Paint,*Trim);
    if (Panel<0 || Panel==3)
    {
        if (!Find(18)) return false;
        FifteenBumper::Build(*Paint,*Trim,*Find(18));
    }
    // Повторитель и ручки монтируем после формовки. Так длина линзы
    // не зависит от расстояния между дверным швом и кромкой арки.
    for (int S:{-1,1})
    {
        if (Panel>=0 && Panel!=8+(S>0)) continue;
        const FactoryDetails::Patch Sheet(*Paint,S,96.,65.);
        FactoryDetails::Detail Marker{*Trim,Sheet,S,96.,65.};
        Marker.Repeater(true);
        if (!Marker.Valid) return false;
    }
    if (Side && (!TorpBody::Handles(Panel,*Paint,*Trim,true) ||
                 !TorpBody::Band(Panel,*Paint,*Trim,Form,true))) return false;
    if (!FifteenFront::Apply(Panel,Parts,Storage) || !FifteenWing::Apply(Panel,Parts,Storage) ||
        !FifteenTail::Apply(Panel,Parts,Storage)) return false;
    TorpBody::FinishFaces(*Trim);
    if (Paint) TorpBody::FinishFaces(*Paint);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
