#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickWest(float Dt)
{
    using PosadkaWest::Stage;
    auto& V=WestRun;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Down=[this](const FKey& K){return Driver->IsInputKeyDown(K);};
    const bool Cancel=Hit(EKeys::BackSpace) || Hit(EKeys::F6) || Hit(EKeys::PageDown) ||
        Hit(EKeys::F) || Hit(EKeys::I) || Hit(EKeys::M) || Hit(EKeys::G);
    if (Cancel || !Walker || !V.Ready || !IsValid(Car) || !ChapterRole() || Pursuit.Stars ||
        Car->TyreState().Overturned || Variant!=PosadkaLineup::Torp)
    {
        if (!V.Active()) return false;
        StopWestSound();
        V={};
        return true;
    }
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Tab) || Hit(EKeys::Enter));
    const bool Act=Decision.Use;
    const bool Retry=Decision.Retry;
    if (!V.Active() || Retry)
    {
        if (!V.Active() && (!V.InPlace || (!Act && !(Retry && WestNote.Pick)))) return false;
        if (V.Active()) StopWestSound();
        V.Begin(!B.First(21),B.Choice[18]==2,PosadkaWest::Path().Length());
        if (Retry)
        {
            if (WestNote.Pick) {WestNote={};SaveChapters();}
        }
        else WestNote.Resume(V);
        if (V.Now==Stage::Loading) LoadWestSound();
        else WestAnswer(V.Pick);
        return true;
    }
    if (V.Now==Stage::Finish)
    {
        if (Act && B.Record(V.Pick,true))
        {
            B.WestPass=V.Pass();
            WestNote={};
            StopWestSound();
            V={};
            SaveChapters();
        }
        return true;
    }
    if (Act) V.PressBelt();
    if (Hit(EKeys::H)) V.Honk();
    if (V.NeedHelp())
    {
        const int Pick=Decision.Pick;
        if (V.Answer(Pick))
        {
            WestAnswer(Pick);
            WestNote.Remember(V);
            SaveChapters();
            return true;
        }
    }
    const bool Driving=V.Running();
    const PosadkaWest::Input Keys{Down(EKeys::W),Down(EKeys::S),int(Down(EKeys::D))-int(Down(EKeys::A))};
    PosadkaWest::Path().Step(V,Keys,Dt);
    if (V.Running()) WestMotor(V.Speed,V.Siren);
    else if (Driving) StopWestSound();
    return true;
}
