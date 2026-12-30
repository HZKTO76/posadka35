#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaBulletinDisplay.h"
#include "PosadkaShiftDisplay.h"
#include "PosadkaBillDisplay.h"
#include "Engine/Texture2D.h"

void APosadkaHud::DrawBulletin(const APosadkaMode& Mode,float W,float H)
{
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Bar=[&](float X,float Y,float Width,float Height,unsigned Hex)
    {
        Box(X,Y,Width,Height,Color(Hex));
    };
    const auto Caption=[&](const char* Words,float X,float Y,float Size,float Width,unsigned Hex)
    {
        Label(UTF8_TO_TCHAR(Words),X,Y,Size,Color(Hex),Width,true);
    };
    const auto Picture=[&](int Index,float X,float Y,float Side)
    {
        if (Mode.BulletinFrames.IsValidIndex(Index) && IsValid(Mode.BulletinFrames[Index].Get()))
            DrawTexture(Mode.BulletinFrames[Index].Get(),X*Unit,Y*Unit,Side*Unit,Side*Unit,
                0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Opaque);
        else Label(TEXT("Фото недоступно"),X+Side*.5f,Y+Side*.5f,20,FLinearColor::White,Side*.9f,true);
    };
    if (Mode.BillRun.Active()) PosadkaBill::Display(Mode.BillRun,W,H,Bar,Caption);
    else if (Mode.Duty.Active()) PosadkaShift::Display(Mode.Duty,W,H,Bar,Caption);
    else PosadkaBulletin::Display(Mode.Broadcast,W,H,Bar,Caption,Picture);
    if (!PosadkaBulletin::OnAir(Mode.Broadcast) && !Mode.ChapterWarning.IsEmpty())
        Label(Mode.ChapterWarning,W*.5f,24,19,Color(0xffc976),W-40,true);
}

void APosadkaHud::BulletinDirection(const APosadkaMode& Mode,float Top)
{
    const FLinearColor Paper(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 114.f:141.f,FLinearColor(.006f,.013f,.021f,.94f));
    const bool bShift=Mode.Chapters.Book.Page==26;
    const bool bBill=Mode.Chapters.Book.Page==27;
    Label(bBill ? TEXT("27    /    ДОКТОР БИЛЛ"):bShift ? TEXT("26    /    ДЕЖУРНАЯ СМЕНА"):TEXT("25    /    НАС УЖЕ ПОКАЗЫВАЮТ"),44,Top+22,17,Teal,430);
    Label(Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку") :
        !Mode.ChapterRole() ? (Mode.Walker ? TEXT("F    Вернись в Читырку и передай руль") :
            TEXT("Tab    Передай руль Утюгу на стоянке")) :
        Mode.CanEnterBulletin() ? (bBill ? TEXT("E    Помочь Биллу в ФАПе"):bShift ? TEXT("E    Подойти к стойке Вики"):TEXT("E    Смотреть новости в кафе мотеля")):
        TEXT("Остановись. Читырка должна стоять на месте."),44,Top+55,19,Paper,430);
    Label(TEXT("I    Читка в припаркованной машине"),44,Top+88,17,Paper,430);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+119,16,Gold,430);
}
