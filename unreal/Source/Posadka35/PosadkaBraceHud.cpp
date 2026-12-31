#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaBraceRun.h"

void APosadkaHud::BraceDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaBrace::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=56) return;
    const auto& V=Mode.Motel.Brace;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const float X=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const float Y=Footer-123.f;
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("РУБЕЖ"),X+20,Y+22,16,Mint,116);
        Label(UTF8_TO_TCHAR(V.Line()),X+145,Y+22,19,Paper,660);
        if (V.Now==Phase::Ready)
            Label(TEXT("E    Приготовиться       Нажми E ещё раз в зелёной зоне"),X+20,Y+62,18,Mint,785);
        else if (V.Now==Phase::Fall && !V.Pick)
        {
            Label(V.Focus() ? TEXT("E    Подхватить"):TEXT("Дождись сигнала"),
                X+20,Y+55,18,V.Focus() ? Mint:Amber,343);
            Box(X+377,Y+53,412,6,Dim);
            constexpr float Unit=206.f;
            Box(X+377+float(V.Open())*Unit,Y+50,float(V.Close()-V.Open())*Unit,12,Mint);
            Box(X+377+float(V.T)*Unit,Y+45,3,22,Amber);
        }
        else if (V.Now==Phase::Lift)
        {
            Label(TEXT("Удерживай E    Поднять"),X+20,Y+55,18,Mint,343);
            Box(X+377,Y+53,412,8,Dim);
            if (V.Held>0.) Box(X+377,Y+53,float(V.Held)*206.f,8,Mint);
            Label(TEXT("Можно отпустить. Защёлка удержит дверь."),X+20,Y+88,17,Paper,785);
        }
        else if (V.Now==Phase::Choose)
            Label(TEXT("1    Сначала кассира       2    Сначала старика"),X+20,Y+62,18,Mint,785);
        else if (V.Now==Phase::Next)
            Label(V.Senior() ? TEXT("E    Позвать кассира"):TEXT("E    Позвать старика"),X+20,Y+62,18,Mint,785);
        else if (V.Ready())
        {
            Label(TEXT("E    Подтвердить и вернуться в Читырку"),X+20,Y+54,18,Mint,785);
            Label(V.Lost() ? TEXT("В доле будет на 50 000 $ меньше."):
                V.Assisted() ? TEXT("Знакомство на показе уберегло долю."):TEXT("Утюг удержал дверь сам."),
                X+20,Y+87,17,Paper,785);
        }
        else Label(TEXT("56    /    ДЕРЖИ ДВЕРЬ"),X+20,Y+65,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("56    /    ДЕРЖИ ДВЕРЬ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaBrace::Venue;
    const double Range=PosadkaBrace::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaBrace::Radius,Resume=Mode.BraceOrder.Active();
    const bool Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Банк «Рубеж»    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(Mode.Story.Lead!=PosadkaStory::Hero::Utyug ? TEXT("Tab    Передай руль Утюгу на стоянке"):
        !AtStop ? TEXT("M    Стоянка у «Рубежа»"):!Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить в банке"):TEXT("E    Войти в банк"),44,Top+81,18,Mint,453);
    Label(Mode.bBraceMissing ? TEXT("Не удалось открыть сцену. Повтори вход."):
        Resume ? TEXT("Створка у лестницы."):
        B.GuardStatement() ? TEXT("Сторож зовёт Утюга."):TEXT("Мотор над лестницей загудел."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить решение"):TEXT("Сбросить решение можно на стоянке")):
        TEXT("I    Читка"),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
