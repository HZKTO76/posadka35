// №36. Выставочные кузова. Изначально руль вынесен SplitSteering.
// Обычные SM_* и SM_drive_* сохраняют тормоза, у SM_spot_* их держат
// отдельные компоненты на штатных ступицах, пока кузов опускается.
#pragma once
#include "P35Lineup.h"
#include "P35FactoryBrake.h"
#include "P35Arch.h"

namespace PosadkaBake::SpotBody
{
inline constexpr bool Supported(int Id)
{
    return Id==PosadkaLineup::Klassik || Id==PosadkaLineup::SamaraBase || Id==PosadkaLineup::Torp;
}

inline bool Build(int Id,const std::vector<FSection>& Source,const FSection& OriginalMetal,
                  std::vector<FSection>& Body,
                  std::vector<FRefinedSection>& Storage)
{
    if (!Supported(Id)) return false;
    // Меняем копию представлений. Split обрабатывает только заводские
    // кронштейны. Сами четыре SM_*_brake_* уже создаёт BakePanel.
    auto Parts=Source;
    FRefinedSection Chassis,Arches;
    std::array<FRefinedSection,4> Brakes;
    if (!FactoryBrake::Split(Id,Parts,Chassis,Brakes)) return false;
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Id,Parts,Fitted);
    std::vector<FRefinedSection> Formed;
    if (!Arch::Fit(Id,Parts,Arches) || !RefineBody(Parts,Formed,6.,Arch::Detail(Id)) ||
        !Coachwork::Dress(Id,PosadkaFleet::Cabin(Id).Id,Parts,Formed) ||
        !Coachwork::ShapeBody(Id,Formed) || !Coachwork::Finish(Id,Parts,Formed)) return false;
    Coachwork::MarkGlass(Parts,Formed);
    if (!Lineup::Build(Id,-1,Parts,Formed)) return false;
    // В отличие от дорожной машины у экспоната нет отдельной колонки.
    // Проверенный SplitSteering исходный обод остаётся в салоне, вместе с кузовом.
    const auto Start=std::uint32_t(PosadkaFleet::Cabin(Id).SteeringFirst);
    if (OriginalMetal.Material!=1 || OriginalMetal.NumVertices<Start+PosadkaFleet::SteeringVertices ||
        Formed.size()<2 || Parts[1].Material!=1) return false;
    auto& Metal=Formed[1];
    for (std::uint32_t J=0;J<PosadkaFleet::SteeringVertices;++J)
    {
        Metal.Indices.push_back(std::uint32_t(Metal.Vertices.size()));
        Metal.Vertices.push_back(OriginalMetal.Vertex(Start+J));
    }
    Parts[1]=Metal.View(1);
    Body.swap(Parts);
    Storage.swap(Formed);
    return true;
}
}
