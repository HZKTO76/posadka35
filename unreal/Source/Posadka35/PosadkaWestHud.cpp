#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaLineup.h"
#include "PosadkaWest.h"

void APosadkaHud::WestDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaWest::Stage;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=22) return;
    const auto& V=Mode.WestRun;
    const auto& Park=Mode.WardRun;
    const FLinearColor WhiteInk(.94f,.96f,.96f),Teal(.19f,.87f,.83f),Gold(1.f,.65f,.23f);
    Box(26,Top,466,Mode.ChapterWarning.IsEmpty() ? 177:205,FLinearColor(.006f,.013f,.021f,.94f));
    Label(TEXT("22    /    НА ЗАПАД"),44,Top+22,17,Teal,176);
    FString Tag,Status,Detail,Prompt,Note;
    if (V.Active()) Tag=TEXT("R    Повтор    •    Backspace    Выход");
    if (!Mode.ChapterRole()) Prompt=TEXT("Tab    Передай руль Утюгу");
    else if (Mode.Variant!=PosadkaLineup::Torp) Prompt=TEXT("Нужна Читырка");
    else if (!V.Active())
    {
        if (!Park.Parked && Mode.Walker) Prompt=TEXT("F    Вернись в Читырку");
        else if (!Park.Parked)
        {
            if (Park.Distance>=0.)
                Tag=FString::Printf(TEXT("M    ЦРБ    %d м"),FMath::RoundToInt32(Park.Distance));
            Status=TEXT("У приёмного ждёт скорая");
            if (Park.Distance>=0. && Park.Distance<25.)
            {
                Detail=FString::Printf(TEXT("%s %.1f м    •    %s %.1f м"),Park.Ahead>0. ? TEXT("Назад"):TEXT("Вперёд"),
                    std::abs(Park.Ahead),Park.Right>0. ? TEXT("левее"):TEXT("правее"),std::abs(Park.Right));
                Prompt=std::abs(Park.Heading)>1.57 ? TEXT("Развернись. Стоянка справа по ходу"):
                    std::abs(Park.Heading)>.139627 ? (Park.Heading>0. ? TEXT("Нос машины левее"):TEXT("Нос машины правее")):
                    TEXT("Выровняй машину по ходу дороги");
            }
            else Prompt=TEXT("К приёмному покою через переезд");
        }
        else if (!Mode.Walker)
        {
            Status=TEXT("Скорая у приёмного покоя");
            Detail=TEXT("Подойди к изголовью каталки");
            Prompt=Mode.CanPassKey() ? TEXT("F    Выйди из Читырки"):TEXT("Останови машину");
        }
        else
        {
            if (V.Near && V.Handle>=0.) Tag=FString::Printf(TEXT("До ручек    %.1f м"),V.Handle);
            Status=TEXT("Увези Царёва в мотель");
            Detail=TEXT("Подойди к изголовью каталки");
            Prompt=!V.Near ? TEXT("К дверям приёмного покоя"):!V.Ready ? TEXT("Освободи место для скорой"):
                V.InPlace ? TEXT("E    Погрузить каталку"):TEXT("Встань у ручек лицом к Царёву");
            if (V.Ready && V.InPlace && Mode.WestNote.Pick)
            {
                Detail=TEXT("Ответ другу уже записан");
                Prompt=TEXT("E    Продолжить с остановки у съезда");
                Note=TEXT("R    Сбросить ответ и начать с погрузки");
            }
        }
    }
    else if (V.Now==Stage::Loading)
    {
        Status=TEXT("Утюг    /    Погрузка");
        if (V.Strapped)
        {
            Detail=TEXT("Сумка закреплена. Диктофон цел.");
            Prompt=TEXT("Приготовься к выезду");
        }
        else if (V.Time<4.2-1.e-6)
        {
            Detail=TEXT("Береги диктофон в сумке");
            Prompt=V.CanSecure() ? TEXT("E    Закрепить сумку"):TEXT("Следи за бирюзовой полосой");
        }
        else
        {
            Detail=TEXT("Диктофон вылетел из сумки");
            Prompt=TEXT("R    Повтори погрузку или езжай дальше");
        }
        Note=V.Hurt ? TEXT("Помни про ушибленную кисть"):TEXT("За рулём останется Утюг");
        constexpr float Scale=60.f;
        Box(44,Top+157,7*Scale,5,FLinearColor(.15f,.19f,.21f));
        Box(44+1.1f*Scale,Top+155,3.1f*Scale,9,V.Strapped ? Gold:Teal);
        Box(44+float(V.LoadTime())*Scale,Top+152,3,15,WhiteInk);
    }
    else if (V.Running())
    {
        Status=FString::Printf(TEXT("%d км/ч   •   %d м до остановки   •   %d м до мотеля"),
            FMath::RoundToInt32(V.Speed*3.6),FMath::RoundToInt32(V.Remaining()),
            FMath::RoundToInt32(std::max(0.,V.End-V.At)));
        Detail=FString::Printf(TEXT("Удары  %d     •     %s"),V.Jolts,V.Siren ? TEXT("Сирена включена"):
            V.Loud ? TEXT("Сирену уже слышали"):TEXT("С сиреной нас услышат у мотеля"));
        Note=TEXT("W  Газ    S  Тормоз    A D  В полосе    H  Сирена");
        if (V.Next>=0.)
        {
            const int Metres=FMath::RoundToInt32(V.Next);
            if (V.Signal && V.Next<=45. && V.Signal*V.Lane>=PosadkaWest::SafeOffset)
                Prompt=FString::Printf(TEXT("Стык %d м    Держи %s до стыка"),Metres,V.Signal<0 ? TEXT("A"):TEXT("D"));
            else if (V.Signal)
                Prompt=FString::Printf(TEXT("Стык %d м    %s или до 25 км/ч"),Metres,
                    V.Signal<0 ? TEXT("A  Влево"):TEXT("D  Вправо"));
            else if (V.Siren) Prompt=FString::Printf(TEXT("Сужение %d м    Держи сирену включённой"),Metres);
            else if (V.Next<=100.) Prompt=FString::Printf(TEXT("Сужение %d м    H  Сирена или до 25 км/ч"),Metres);
            else Prompt=FString::Printf(TEXT("Сужение %d м    До 25 км/ч или H со 100 м"),Metres);
        }
        else Prompt=TEXT("Держи полосу. Повороты по маршруту");
        if (V.Shake>0.) Detail=FString::Printf(TEXT("Царёва тряхнуло!    Ударов    %d"),V.Jolts);
        Box(44,Top+157,420,5,FLinearColor(.15f,.19f,.21f));
        if (V.End>0.) Box(44,Top+157,420.f*float(PosadkaWest::Unit(V.At/V.End)),5,Teal);
    }
    else if (V.Now==Stage::Question)
    {
        if (!V.NeedHelp())
        {
            Status=TEXT("Царёв");
            Detail=UTF8_TO_TCHAR(PosadkaWest::Line(0,false));
        }
        else
        {
            Status=TEXT("Утюг    /    Что ответить другу?");
            const auto Choices=B.OptionsNow();
            Detail=FString::Printf(TEXT("1    %s"),UTF8_TO_TCHAR(Choices.A));
            Prompt=FString::Printf(TEXT("2    %s"),UTF8_TO_TCHAR(Choices.B));
            if (V.Duet && Choices.C) Note=FString::Printf(TEXT("3    %s"),UTF8_TO_TCHAR(Choices.C));
        }
    }
    else if (V.Now==Stage::Reply)
    {
        const bool Second=V.Time>=2.12-1.e-6;
        if (V.Time<1.95-1.e-6 || Second)
        {
            Status=Second ? TEXT("Царёв"):TEXT("Утюг");
            Detail=UTF8_TO_TCHAR(PosadkaWest::Line(V.Pick,Second));
        }
    }
    else if (V.Now==Stage::Finish)
    {
        Status=V.Loud ? TEXT("У мотеля слышали сирену"):TEXT("Тихо въехали во двор мотеля");
        Detail=V.Strapped ? TEXT("Сумка на месте. Диктофон цел."):TEXT("Сумка на месте. Диктофон разбит.");
        Prompt=TEXT("E    Принять исход");
        Note=FString::Printf(TEXT("Ударов в пути    %d"),V.Jolts);
    }
    Label(Tag,224,Top+22,14,Teal,250);
    Label(Status,44,Top+52,Status.Len()>40 ? 15:18,WhiteInk,430);
    Label(Detail,44,Top+80,Detail.Len()>40 ? 16:17,WhiteInk,430);
    Label(Prompt,44,Top+108,Prompt.Len()>40 ? 16:18,Gold,430);
    Label(Note,44,Top+136,Note.Len()>40 ? 15:17,WhiteInk,430);
    Label(Mode.ChapterWarning,44,Top+188,16,Gold,430);
}
