#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCourtesyRun.h"

void APosadkaHud::CourtesyDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaCourtesy::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=55) return;
    const auto& V=Mode.Motel.Courtesy;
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
        if (V.Now==Phase::Switch)
        {
            Label(TEXT("Tab    Переключиться на Утюга"),X+20,Y+58,18,Mint,785);
            Label(TEXT("Царёв останется с Антоном."),X+20,Y+88,17,Paper,785);
        }
        else if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Поднять сторожа       2    Пройти мимо"),X+20,Y+54,18,Mint,785);
            Label(TEXT("Решение принимает Утюг."),X+20,Y+87,17,Paper,785);
        }
        else if (V.Now==Phase::Grip)
        {
            Label(V.Misses>=2 ? TEXT("E    Поднять без таймера"):
                V.Focus() ? TEXT("E    Поднять сторожа"):TEXT("Дождись руки"),
                X+20,Y+55,18,V.Focus() ? Mint:Amber,343);
            Box(X+377,Y+53,412,6,Dim);
            const float Unit=412.f/3.f;
            const float Left=V.Misses>=2 ? 0.f:float(V.Open())*Unit;
            const float Right=V.Misses>=2 ? 412.f:float(V.Close())*Unit;
            Box(X+377+Left,Y+50,Right-Left,12,Mint);
            Box(X+377+std::min(409.f,float(V.T)*Unit),Y+45,3,22,Amber);
            Label(TEXT("Tab    Вернуться к решению"),X+20,Y+88,17,Paper,785);
        }
        else if (V.Ready())
            Label(TEXT("E    Подтвердить и вернуться в Читырку"),X+20,Y+62,18,Mint,785);
        else Label(V.Now==Phase::Slip ? TEXT("Попробуй перехватить руку."):TEXT("55    /    ВЕЖЛИВЫЕ ЛЮДИ"),
            X+20,Y+65,16,Dim,785);
        if (Mode.bCourtesyMissing)
            Label(V.Now==Phase::Switch ? TEXT("Смена героя не удалась. Повтори Tab.       Backspace    К машине"):
                TEXT("Не удалось начать заново. Повтори R.       Backspace    К машине"),X+20,Footer,16,Amber,785);
        else Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("55    /    ВЕЖЛИВЫЕ ЛЮДИ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaCourtesy::Venue;
    const double Range=PosadkaCourtesy::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaCourtesy::Radius,Resume=Mode.CourtesyOrder.Active();
    const bool Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Банк «Рубеж»    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    const bool Friend=PosadkaCourtesy::Partner(Mode.CourtesyOrder.Resume);
    const bool Wrong=Friend!=(Mode.Story.Lead==PosadkaStory::Hero::Utyug);
    Label(Wrong ? (Friend ? TEXT("Tab    Передай руль Утюгу на стоянке"):TEXT("Tab    Передай руль Царёву на стоянке")):
        !AtStop ? TEXT("M    Стоянка у «Рубежа»"):!Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить в банке"):TEXT("E    Войти в банк"),44,Top+81,18,Mint,453);
    Label(Mode.bCourtesyMissing ? TEXT("Не удалось открыть сцену. Повтори вход."):
        Resume ? TEXT("У лестницы ждёт напарник."):
        B.FareCovered() ? TEXT("Антон заплатил за ожидание."):TEXT("Вика удержала пятьдесят тысяч."),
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
