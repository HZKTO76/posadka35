// Мышь выбирает слой по непрозрачным пикселям. ПКМ оставляет возможность обойти автомобиль.
#include "PosadkaStickers.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaStickerPanel.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::StickerInput()
{
    using Act=PosadkaStickers::Action;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Held=[this](const FKey& K){return Driver->IsInputKeyDown(K);};
    int32 W=0,H=0;
    float X=0,Y=0;
    Driver->GetViewportSize(W,H);
    const float Unit=FMath::Min(W/1280.f,H/720.f);
    const bool Pointer=Driver->GetMousePosition(X,Y) && Unit>0;
    const bool Left=Pointer && Held(EKeys::LeftMouseButton);
    const bool Right=Pointer && Held(EKeys::RightMouseButton);
    const bool Ctrl=Held(EKeys::LeftControl) || Held(EKeys::RightControl);
    const bool Shift=Held(EKeys::LeftShift) || Held(EKeys::RightShift);
    const int Delta=Press(EKeys::MouseScrollUp) ? 1 : (Press(EKeys::MouseScrollDown) ? -1 : 0);
    const int OldFace=Stickers.Face;
    if (!Left) Stickers.Dragging=bComparingMouse=false;
    if (!Right) bOrbiting=false;
    if (Right && Press(EKeys::RightMouseButton) && !Left)
    {
        bOrbiting=true;
        LastPointer=FVector2D(X,Y);
    }
    if (bOrbiting)
    {
        const auto Step=FVector2D(X,Y)-LastPointer;
        LastPointer=FVector2D(X,Y);
        Rig.Orbit(-Step.X*.0058,-Step.Y*.0046);
    }
    PosadkaStickers::Hit Hit;
    const bool Click=Pointer && Press(EKeys::LeftMouseButton) && !bOrbiting;
    if (Click)
    {
        Hit=PosadkaStickers::Panel{W/Unit,H/Unit,X/Unit,Y/Unit}.Pick(Stickers);
        bComparingMouse=Hit.Command==Act::Compare && Left;
    }
    const bool Compare=bComparingMouse || Held(EKeys::SpaceBar);
    bool Refresh=Compare!=Stickers.Comparing;
    Stickers.Comparing=Compare;
    if (Compare) Stickers.Dragging=false;
    if (!Compare && !Rig.Flying() && !bOrbiting &&
        ((Click && Hit.Command==Act::None) || Stickers.Dragging))
    {
        PosadkaStickers::Point P;
        if (PosadkaStickers::Project(LastStickerShot,Stickers.Face,W,H,X,Y,P,Car->Ride.Applied.Pitch()))
        {
            if (Click) Stickers.BeginDrag(P,Ink.Pick(Stickers.Visible(),Stickers.Face,P.X,P.Y));
            if (Stickers.Dragging && Left)
            {
                Stickers.Drag(P);
                Refresh=true;
            }
        }
    }
    if (Press(EKeys::BackSpace)) Hit={Act::Close};
    else if (!Compare)
    {
        if (Press(EKeys::Enter)) Hit={Act::Apply};
        else if (Press(EKeys::T)) Hit={Act::NewText};
        else if (Press(EKeys::E)) Hit={Act::EditText};
        else if (Press(EKeys::One)) Hit={Act::Tab,0};
        else if (Press(EKeys::Two)) Hit={Act::Tab,1};
        else if (Press(EKeys::Three)) Hit={Act::Tab,2};
        else if (Press(EKeys::Four)) Hit={Act::Tab,3};
        else if (Press(EKeys::Tab)) Hit={Act::Side,Stickers.Zone%6+1};
        else if (Ctrl && Press(EKeys::Z)) Hit={Shift ? Act::Redo : Act::Undo};
        else if (Ctrl && Press(EKeys::Y)) Hit={Act::Redo};
        else if (Ctrl && Press(EKeys::D)) Hit={Act::Duplicate};
        else if (Press(EKeys::Delete)) Hit={Act::Remove};
        else if (Press(EKeys::PageUp)) Hit={Act::Raise};
        else if (Press(EKeys::PageDown)) Hit={Act::Lower};
        else if (Press(EKeys::Left)) Hit={Act::MoveX,Shift ? -10 : -1};
        else if (Press(EKeys::Right)) Hit={Act::MoveX,Shift ? 10 : 1};
        else if (Press(EKeys::Up)) Hit={Act::MoveY,Shift ? 10 : 1};
        else if (Press(EKeys::Down)) Hit={Act::MoveY,Shift ? -10 : -1};
        else if (Delta)
        {
            if (Ctrl || Right) Rig.Orbit(0,0,Delta>0 ? 1./1.08 : 1.08);
            else if (Pointer && Y>H-205*Unit && Stickers.Tab<2) Hit={Act::Page,-Delta};
            else Hit=Shift ? PosadkaStickers::Hit{Act::Rotate,Delta*5} : PosadkaStickers::Hit{Act::Scale,Delta};
        }
    }
    const auto A=Hit.Command;
    if (A==Act::NewText || A==Act::EditText)
    {
        const bool Edit=A==Act::EditText;
        if (!Compare && (Edit ? Stickers.Current() && !Stickers.Current()->Text.empty() :
                         Stickers.Draft.Layers.size()<PosadkaStickers::Editor::Limit))
        {
            Stickers.Dragging=bComparingMouse=bOrbiting=false;
            OpenLetterBox(Edit);
            bLetterGate=LetterBox.IsValid();
        }
        return;
    }
    if (A!=Act::None && A!=Act::Block && A!=Act::Compare)
    {
        const bool Save=A==Act::Apply && Stickers.Visible()!=Stickers.Installed;
        if (Save && Shop.Budget)
        {
            Purchase(PosadkaShop::Job::Vinyl);
            return;
        }
        Stickers.Do(A,Hit.Row);
        if (Save) SaveBuild();
        Refresh=true;
        GarageAudio(A==Act::Apply ? 2 : 1);
        if (!Stickers.Active)
        {
            bComparingMouse=bOrbiting=false;
            Rig.Look(ReturnView);
        }
        else if (OldFace!=Stickers.Face || A==Act::Side) Rig.Look(PosadkaOrbit::StickerView(Stickers.Face));
    }
    if (Refresh) UpdateStickers();
}
