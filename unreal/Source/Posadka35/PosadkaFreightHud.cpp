#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaFirstCamera.h"

void APosadkaHud::DrawFreight(const APosadkaMode& Mode,float W,float H)
{
    const auto& F=Mode.Freight;
    const auto& R=Mode.Verse;
    using Phase=PosadkaVerse::Recording::State;
    const FLinearColor Panel(.005f,.012f,.021f,.97f),Ink(.91f,.94f,.95f),Dim(.62f,.7f,.75f),
        Teal(.10f,.79f,.82f),Amber(1.f,.55f,.16f);
    const float Mid=.5f*W;
    if (R.Live())
    {
        const auto Gate=PosadkaFirst::Gate(W,H);
        Box(0,0,W,Gate.Band,FLinearColor::Black);
        Box(0,H-Gate.Band,W,Gate.Band,FLinearColor::Black);
        if (Gate.Side>0)
        {
            Box(0,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
            Box(W-Gate.Side,Gate.Band,Gate.Side,H-2*Gate.Band,FLinearColor::Black);
        }
        Label(TEXT("04    /    ГОЛОС ЗА СТЕКЛОМ"),Mid-584,34,17,Amber,281);
        Label(TEXT("R    Повтор    Backspace    Выход"),Mid+316,34,16,Dim,280);
        const int At=R.Window();
        const auto* Prompt=At==1 ? TEXT("E     Вступить"):At==2 ? TEXT("E     Закончить строку"):
            R.T<2.1 ? TEXT("Утюгу    /    Дождись щелчка"):
            R.T<5.4 ? (R.Hits&1 ? TEXT("Первая строка записана"):TEXT("Пауза вместо первой строки")):
            R.Hits==3 ? TEXT("Обе строки записаны"):TEXT("Можно повторить дубль");
        Label(Prompt,Mid,33,20,At ? Amber:Teal,530,true);
        Box(Mid-256,54,512,4,Dim);
        Box(Mid-256,54,float(R.T)*64,4,Teal);
        for (float T:{2.1f,5.4f}) Box(Mid-256+T*64,54,48,4,Amber);
        Label(UTF8_TO_TCHAR(R.Line()),Mid,H-34,23,Ink,920,true);
        return;
    }
    const float X=Mid-410,Y=H-360;
    Box(X,Y,820,306,Panel);
    Box(X,Y,4,306,Teal);
    const auto Row=[&](const FString& Words,float Top,float Size,FLinearColor Color)
    { Label(Words,X+35,Y+Top,Size,Color,750); };
    if (F.Offer)
    {
        Row(TEXT("03    /    ЧУЖОЙ БАС     ·     Вокзал"),32,18,Teal);
        Row(TEXT("Саня    Ради Читырки, да? Бросай сумку назад."),77,23,Ink);
        Row(TEXT("Не бросай руль в колее. Если груз сдвинется, придётся остановиться."),115,19,Dim);
        Row(TEXT("1     Через ДК      ·      2,53 км до заправки"),167,21,Ink);
        Row(TEXT("2     Через стадион      ·      2,75 км до заправки"),207,21,Ink);
    }
    else if (R.Now==Phase::Review)
    {
        Row(TEXT("04    /    ПРОСЛУШАТЬ ЕЩЁ РАЗ"),32,18,Teal);
        Row(R.Result()==3 ? TEXT("На записи осталась и демка Сани."):
            !R.Truth ? TEXT("Версия для Утюга    /    Смена на заводе"):TEXT("Версия для Утюга    /    Работа на Дюшу"),77,23,Ink);
        Row(R.Hits!=3 ? TEXT("Не хватает строки. Можно отправить короткое письмо или переписать."):
            !R.Clean ? TEXT("Разъём отошёл в пути. Сохранился только твой куплет."):
            R.Truth ? TEXT("Царёв    Пускай у тебя тоже будет копия."):TEXT("Царёв    Выйдешь, я сам тебе всё объясню."),115,19,Dim);
        Row(R.Hits==3 ? TEXT("E     Отправить запись"):TEXT("E     Оставить короткое письмо с тем же ответом"),167,21,Teal);
        Row(TEXT("R     Переписать"),207,21,Ink);
    }
    else
    {
        Row(TEXT("04    /    ГОЛОС ЗА СТЕКЛОМ     ·     Царёв"),32,18,Teal);
        Row(TEXT("Утюг    Брат, ты сейчас где работаешь?"),77,23,Ink);
        Row(UTF8_TO_TCHAR(Mode.Chapters.Book.Recall()),115,18,Dim);
        Row(TEXT("1     Рассказать про Дюшу"),167,21,Ink);
        Row(TEXT("2     Записать историю про завод"),207,21,Ink);
    }
    Row(TEXT("Backspace     Выйти без отправки"),264,17,Dim);
}

void APosadkaHud::FreightDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    const auto& F=Mode.Freight;
    const double M=Mode.ChapterDistance();
    const FLinearColor Panel(.005f,.012f,.021f,.96f),Ink(.91f,.94f,.95f),Dim(.62f,.7f,.75f),
        Teal(.10f,.79f,.82f),Amber(1.f,.55f,.16f);
    const bool Parked=!Mode.Walker && Mode.CanPassKey();
    const bool Wrong=Mode.Variant!=PosadkaLineup::Torp || Mode.Walker;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const bool Loose=F.Crate.Loose;
    const bool Crossing=F.Next==PosadkaFreight::Trip::Leg::Half;
    const auto* Prompt=Wrong ? TEXT("Вернись в Читырку"):!Mode.ChapterRole() ? TEXT("Tab    Передать руль Царёву"):
        Loose ? (Parked ? TEXT("E    Затянуть ремень"):TEXT("Остановись и закрепи груз")):
        M<0 ? TEXT("Нет метки. Можно вернуться к читке"):
        Crossing ? TEXT("Проедь через метку на карте"):
        M>45. ? TEXT("M    Отметка на карте"):!Parked ? TEXT("Остановись у метки"):
        F.Moving() ? TEXT("E    Сдать груз Дюше"):
        Mode.Chapters.Book.Page==3 ? TEXT("E    Забрать Саню"):TEXT("E    Записать куплет Утюгу");
    const float Bottom=F.Moving() ? 122.f:96.f;
    Box(26,Top,386,Bottom+(Warn ? 29:0),Panel);
    Label(UTF8_TO_TCHAR(F.Name()),46,Top+19,18,Ink,268);
    if (M>=0) Label(FString::Printf(TEXT("%d м"),FMath::RoundToInt32(M)),326,Top+19,16,Amber,76);
    Label(Prompt,46,Top+47,17,Loose ? Amber:Teal,348);
    if (F.Moving())
    {
        const float Fraction=Loose ? 1.f:float(std::clamp(F.Crate.Shift()/F.Crate.Stop,0.,1.));
        Label(TEXT("Сдвиг груза"),46,Top+73,15,Dim,110);
        Box(161,Top+70,228,6,Dim);
        Box(161,Top+70,228*Fraction,6,Fraction>.6f ? Amber:Teal);
        if (!Wrong && Mode.ChapterRole() && *F.Voice())
        {
            Box(W*.5f-368,H-106,736,46,Panel);
            Label(UTF8_TO_TCHAR(F.Voice()),W*.5f,H-83,20,Ink,694,true);
        }
    }
    Label(F.Moving() ? TEXT("Backspace    Отменить рейс"):TEXT("I    Читка"),46,Top+Bottom-19,15,Dim,339);
    if (Warn) Label(Mode.ChapterWarning,46,Top+Bottom+8,16,Amber,352);
}
