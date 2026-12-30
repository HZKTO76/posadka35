#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::AppraisalDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaAppraisal::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=39) return;
    const auto& V=Mode.Motel.Appraisal;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    const auto Outcome=[](int Pick)
    {
        return Pick==1 ? TEXT("Выслушать хозяйку"):Pick==2 ? TEXT("Уйти вместе"):TEXT("Звонок Касперу");
    };
    const auto Evidence=[](int Step)
    {
        return Step==1 ? TEXT("Взвешивание завершено"):Step==2 ? TEXT("Оттиск у Царёва"):TEXT("Без оттиска");
    };
    if (V.Active())
    {
        const bool Choose=V.Now==Phase::Choose,Weigh=V.Now==Phase::Weigh;
        const float X=(W-828.f)*.5f;
        const float Y=H-(Choose && V.Tea ? 177.f:Weigh ? 162.f:141.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):Choose || V.Now==Phase::Review ? TEXT("ЛАВКА"):TEXT("ВЕСЫ"),
            X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (Weigh)
        {
            Label(TEXT("Снять показание"),X+20,Y+59,18,Mint,425);
            if (V.Assist)
            {
                Label(TEXT("E    Когда готов"),X+491,Y+59,19,Mint,306);
                Label(TEXT("Без таймера    ·    Утюг держит весы"),X+20,Y+90,17,Dim,785);
            }
            else
            {
                Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),X+491,Y+59,19,V.Window() ? Amber:Paper,306);
                constexpr float Length=784.f;
                Box(X+20,Y+86,Length,8,Track);
                Box(X+20+Length*(2.f/3.2f),Y+86,Length*(1.2f/3.2f),8,Amber);
                Box(X+18+Length*float(std::clamp(V.T/3.2,0.,1.)),Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Повторить       2    С Утюгом без таймера"),X+20,Y+63,18,Amber,785);
        else if (V.Now==Phase::Check)
        {
            Label(TEXT("1    Снять оттиск номера"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Оставить всё как есть"),X+20,Y+82,18,Paper,785);
        }
        else if (Choose)
        {
            Label(TEXT("1    Дослушать хозяйку"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Уйти за Утюгом"),X+20,Y+82,18,Mint,785);
            if (V.Tea) Label(TEXT("3    Спросить про термос и вместе позвонить Касперу"),X+20,Y+111,18,Amber,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Завершить встречу       1    Другой ответ"):TEXT("1    Другой ответ"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("39    /    БРОНЗА НЕ ЗВЕНИТ    ·    Антикварная лавка"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Step>=2) Label(Evidence(V.Step),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("39    /    БРОНЗА НЕ ЗВЕНИТ"),44,Top+22,17,Mint,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Amber,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned)
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):TEXT("F    Садись в Читырку"),
            44,Top+64,19,Amber,453);
        return;
    }
    const auto P=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Goal=PosadkaAppraisal::Road::Bay;
    const double Range=PosadkaAppraisal::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaAppraisal::Road::Radius,Resume=Mode.AppraisalOrder.Active();
    Label(FString::Printf(TEXT("Лавка    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):!Mode.ChapterRole() ? TEXT("Tab    Передай руль Царёву"):
        Resume ? TEXT("E    Продолжить в лавке"):TEXT("E    Отнести бронзу в лавку"),44,Top+81,18,Mint,453);
    if (Mode.bAppraisalMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна. I    Читка"),
            44,Top+109,17,Amber,453);
    else if (Resume)
        Label(Mode.AppraisalOrder.Pick ? Outcome(Mode.AppraisalOrder.Pick):Evidence(Mode.AppraisalOrder.Step),
            44,Top+109,17,Amber,453);
    else Label(B.First(38) ? TEXT("Хозяйка ждёт до шести."):
        B.Choice[38]==2 ? TEXT("Утюг взял копию с печатью."):TEXT("Чистый звон остался на диктофоне."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Tab    На стоянке    ·    Backspace    Сбросить выбор"):
        TEXT("Tab    Смена    ·    I    Читка без оттиска"),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
