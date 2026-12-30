#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaDawnRoad.h"
#include "PosadkaDawnDisplay.h"

void APosadkaHud::DawnDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaDawn::Phase;
    namespace Road=PosadkaDawn::Road;
    const auto& D=Mode.Motel.Trip;
    const auto& B=Mode.Chapters.Book;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Teal=Color(0x7deadd),Paper=Color(0xfffaf1),Gold=Color(0xffc672);
    if (D.Inside())
    {
        PosadkaDawn::Display(D,W,H,[&](float X,float Y,float Width,float Height,unsigned Tint)
            {Box(X,Y,Width,Height,Color(Tint));},
            [&](const char* Words,float X,float Y,float Size,float Width,unsigned Tint)
            {Label(UTF8_TO_TCHAR(Words),X,Y,Size,Color(Tint),Width,true);});
        if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,W*.5f,24,19,Gold,W-40,true);
        return;
    }
    Box(26,Top,472,Mode.ChapterWarning.IsEmpty() ? 149.f:177.f,Color(0x0b1621));
    Label(TEXT("28   /   ДО ПЕРВЫХ ПЕТУХОВ"),44,Top+22,17,Teal,436);
    if (!Mode.ChapterWarning.IsEmpty()) Label(Mode.ChapterWarning,44,Top+157,16,Gold,436);
    const auto Prompt=[&](const FString& A,const FString& Second,const FString& Third)
    {
        Label(A,44,Top+56,19,Paper,436);
        Label(Second,44,Top+88,18,Teal,436);
        Label(Third,44,Top+120,17,Gold,436);
    };
    if (!Mode.ChapterRole() || !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Prompt(TEXT("Царёв ждёт лекарства в «Старлете»"),Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            !Mode.ChapterRole() ? TEXT("Tab    В салоне передай руль Утюгу"):TEXT("Поставь машину на колёса"),
            D.Active() ? TEXT("Backspace    Отменить рейс"):TEXT("I    Читка на стоянке"));
        return;
    }
    if (!D.Active())
        Prompt(TEXT("Утюг    ·    Кому звонить за лекарством?"),Mode.CanEnterStarlet() ?
            TEXT("E    Сверить адреса с Вики"):TEXT("Остановись у обочины"),TEXT("I    Читка в припаркованной машине"));
    else if (D.Now==Phase::Offer)
        Prompt(TEXT("1    Самому в дальнюю аптеку"),TEXT("2    Заплатить Данку за доставку"),
            B.FoundryRide() ? TEXT("3    У проходной с ребятами БПАН"):
            B.PharmacyRide() ? TEXT("3    Забрать у ребят со сходки"):TEXT("В этот раз попутки нет    ·    Backspace    Назад"));
    else if (D.Now==Phase::Collect)
        Prompt(UTF8_TO_TCHAR(D.Hint()),TEXT("1    Птица        2    Чек        3    Динамик"),
            D.Wait>0. ? TEXT("Чужой пакет. Сверь метку ещё раз."):TEXT("Выбери метку на посылке"));
    else
    {
        const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
        const auto Goal=Road::Target(D.Destination());
        const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
        const double Range=std::hypot(X,Y);
        const bool Here=Range<=Road::Radius;
        const bool Ready=!Mode.Walker && Mode.CanPassKey();
        const auto Name=FString(UTF8_TO_TCHAR(D.Address()));
        Prompt(FString::Printf(TEXT("%s    ·    %.1f м"),*Name,Range),
            Mode.Walker ? TEXT("F    Садись в Читырку"):
            !Here ? (Range<5. ? TEXT("Подъедь ближе к метке"):TEXT("M    Карта    ·    Стрелка на место встречи")):
            !Ready ? TEXT("Остановись и выровняй машину"):D.Now==Phase::Home ?
            TEXT("E    Подняться к Царёву"):TEXT("E    Сверить посылку"),
            TEXT("Backspace    Отменить рейс"));
        if (!Here)
        {
            const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
            const FVector2D Center(459,Top+23);
            const FVector2D Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
            const auto Head=Center+Dir*14.;
            Line(Center-Dir*12.,Head,Teal,2.5f);
            for (double Side:{-1.,1.}) Line(Head,Center+Dir*3.+Wing*(Side*7.),Teal,2.5f);
        }
    }
}
