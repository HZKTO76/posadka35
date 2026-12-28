#pragma once
#include "../../Posadka35/PosadkaSamaraParts.h"
#include "P35SamaraFrontKit.h"
#include "P35ClassicFrontKit.h"
#include "P35ClassicRails.h"
#include "P35ClassicRearKit.h"
#include "P35SixFront.h"
#include "P35TroykaFront.h"
#include "P35LanosNose.h"
#include "P35LanosApron.h"
#include "P35TicoNose.h"
#include "P35TicoApron.h"
#include "P35SamaraRearKit.h"
#include "P35SamaraGrille.h"
#include "P35TorpFrontKit.h"
#include "P35TorpRearKit.h"
#include "P35TorpGrilleKit.h"
#include "P35FifteenRearKit.h"
#include "P35TenBumperKits.h"
#include "P35TenFront.h"
#include "P35PrioraFront.h"
#include "P35PrioraBumper.h"
#include "P35PrioraTail.h"
#include "P35TwelveRear.h"
#include "P35Kalina.h"
#include "P35KalinaAero.h"
#include "P35TenAero.h"
#include "P35SamaraAero.h"

namespace PosadkaBake::SamaraKits
{
// На входе штатная панель после формовки и подгонки. Структура секций,
// материал номера и место крепления у кузова сохраняются при замене.
inline bool Apply(int Id,int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!PosadkaLineup::SamaraKit(Id) || Parts.size()!=Storage.size()) return false;
    if (!Style) return true;
    const auto* Slot=PosadkaSamara::ForPanel(Id,Panel);
    if (!Slot || Style<0 || Style>=Slot->Count) return false;
    if (Id==PosadkaLineup::Tico)
        return Panel==2 || Panel==3 ? TicoApron::Apply(Panel,Style,Parts,Storage) :
            TicoNose::Apply(Panel,Style,Parts,Storage);
    if (Id==PosadkaLineup::Lanos)
        return Panel==2 || Panel==3 ? LanosApron::Apply(Panel,Style,Parts,Storage) :
            LanosNose::Apply(Panel,Style,Parts,Storage);
    if (PosadkaLineup::ClassicStyle(Id))
    {
        // BakeSamaraKits получает уже собранный брус. Убираем секцию
        // номера перед заменой металла, затем ставим площадку и знак
        // на новую деталь. При сборке с нуля это делает Lineup::Build.
        const bool Mounted=Panel==2 && !Parts.empty() && Parts.back().Material==18;
        if (Mounted)
        {
            Parts.pop_back();
            Storage.pop_back();
        }
        const bool Built=Panel==3 || Panel==14 ? ClassicRearKit::Apply(Id,Panel,Style,Parts,Storage) :
            Id==PosadkaLineup::Troyka ? TroykaFront::Apply(Id,Panel,Style,Parts,Storage) :
            Id==PosadkaLineup::Klassik ? SixFront::Apply(Id,Panel,Style,Parts,Storage) :
            ClassicFrontKit::Apply(Id,Panel,Style,Parts,Storage);
        return Built && (!Mounted || ClassicRails::Fit(Id,Panel,Parts,Storage));
    }
    if (Id==PosadkaLineup::Kalina && Panel!=PosadkaSamara::RearWing.Panel) return Kalina::Build(Panel,Parts,Storage,Style);
    const auto Find=[&](unsigned Mat)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),[=](const FSection& P)
            {return P.Material==Mat;})-Parts.begin());
    };
    const bool Torp=PosadkaLineup::Samara2(Id);
    const auto Trim=Find(1);
    if (Trim>=Parts.size()) return false;
    if (Id==PosadkaLineup::Priora)
    {
        const auto Paint=Find(21);
        if (Panel==5 || Panel==6 || Panel==7) return PrioraFront::Apply(Panel,Parts,Storage,Style);
        if (Paint>=Parts.size()) return false;
        auto& Skin=Storage[Paint];
        auto& Hardware=Storage[Trim];
        if (Panel==14)
        {
            if (!PrioraTail::Spoiler(Skin,Hardware,Style)) return false;
        }
        else
        {
            Skin={}; Hardware={};
            if (Panel==2)
            {
                const auto Number=Find(18),Lamps=Find(3);
                if (Number>=Parts.size() || Lamps>=Parts.size()) return false;
                Storage[Number]={}; Storage[Lamps]={};
                if (!PrioraBumper::Build(Skin,Hardware,Storage[Number],Storage[Lamps],Style)) return false;
            }
            else if (Panel!=3 || !PrioraTail::Bumper(Skin,Hardware,Style)) return false;
        }
        for (std::size_t J=0;J<Parts.size();++J) Parts[J]=Storage[J].View(Parts[J].Material);
        return true;
    }
    if (Panel==PosadkaSamara::RearWing.Panel)
    {
        const auto Paint=Find(Id==PosadkaLineup::Kalina ? 22 : 21);
        if (Paint>=Parts.size()) return false;
        auto& Skin=Storage[Paint];
        auto& Hardware=Storage[Trim];
        const bool Ok=Id==PosadkaLineup::Kalina ? KalinaAero::Build(Style,Skin,Hardware) :
            Id==PosadkaLineup::Ten ? TenAero::Build(Style,Skin,Hardware) : SamaraAero::Build(Style,Skin,Hardware);
        if (!Ok) return false;
        for (auto I:{Paint,Trim}) Parts[I]=Storage[I].View(Parts[I].Material);
        return true;
    }
    if (PosadkaLineup::TenFamily(Id))
    {
        if (Panel==5 || Panel==6)
        {
            const auto Lens=Find(5),Beam=Find(3);
            if (Lens>=Parts.size() || Beam>=Parts.size()) return false;
            Storage[Trim]={}; Storage[Beam]={}; Storage[Lens]={};
            TenFront::Lamp{Panel==5 ? -1 : 1,Storage[Trim],Storage[Beam],Storage[Lens],Style}.Build();
            TorpBody::FinishFaces(Storage[Trim],1.e-8);
            for (auto I:{Trim,Lens,Beam}) Parts[I]=Storage[I].View(Parts[I].Material);
            return true;
        }
        const auto Paint=Find(21),Lamps=Find(3);
        if (Paint>=Parts.size() || (Panel==2 && Lamps>=Parts.size())) return false;
        auto& Skin=Storage[Paint];
        auto& Insert=Storage[Trim];
        if (Panel==7)
        {
            if (!TenFront::Grille(Style,Skin,Insert)) return false;
        }
        else if (!TenBumperKits::Apply(Panel,Style,Skin,Insert,Panel==2 ? &Storage[Lamps] : nullptr,Id==PosadkaLineup::Eleven)) return false;
        if (Id==PosadkaLineup::Twelve && Panel==3 && !TwelveRear::Kit(Parts,Storage)) return false;
        TorpBody::FinishFaces(Insert);
        TorpBody::FinishFaces(Skin);
        Parts[Paint]=Skin.View(21);
        if (Panel==2) Parts[Lamps]=Storage[Lamps].View(3);
    }
    else if (Panel==7)
    {
        if (Torp ? !TorpGrilleKit::Apply(Style,Storage[Trim]) :
                   !SamaraGrille::Apply(Id,Style,Storage[Trim])) return false;
    }
    else
    {
        const auto Paint=Find(Id==PosadkaLineup::Torp ? 20 : Id==13 || Id==PosadkaLineup::Fifteen ? 21 : 19);
        if (Paint>=Parts.size()) return false;
        if (Panel==2)
        {
            FRefinedSection Lamps;
            if (Torp ? !TorpFrontKit::Apply(Style,Storage[Paint],Storage[Trim],&Lamps) :
                       !SamaraFrontKit::Apply(Id,Style,Storage[Paint],Storage[Trim],&Lamps)) return false;
            if (Style==1)
            {
                if (Lamps.Indices.empty() || Find(3)<Parts.size()) return false;
                Storage.push_back(std::move(Lamps));
                Parts.push_back(Storage.back().View(3));
            }
        }
        else
        {
            if (Panel!=3) return false;
            auto& Skin=Storage[Paint];
            auto& Insert=Storage[Trim];
            const bool Ok=Id==PosadkaLineup::Fifteen ? FifteenRearKit::Apply(Style,Skin,Insert) :
                Torp ? TorpRearKit::Apply(Style,Skin,Insert) : SamaraRearKit::Apply(Id,Style,Skin,Insert);
            if (!Ok) return false;
        }
        Parts[Paint]=Storage[Paint].View(Parts[Paint].Material);
    }
    Parts[Trim]=Storage[Trim].View(1);
    return true;
}
}
