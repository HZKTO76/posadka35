#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEightRun.h"

void APosadkaHud::EightDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaEight::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=57) return;
    const auto& V=Mode.Motel.Eight;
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
            Label(V.Misses==2 ? TEXT("E    Начать без таймера") : TEXT("E    Начать       Нажимай E в зелёной зоне"),
                X+20,Y+62,18,Mint,785);
        else if (V.Now==Phase::Count || V.Now==Phase::Lead)
        {
            const auto Prompt=V.Now==Phase::Lead ? TEXT("Приготовься") : V.Broken ? TEXT("Сбой") :
                V.Focus() ? TEXT("E    Удар") : V.Hits==4 ? TEXT("Готово") : TEXT("Жди доли");
            Label(Prompt,X+20,Y+56,18,V.Focus() ? Mint:Amber,260);
            for (int I=0;I<8;++I)
            {
                const float Left=X+314.f+I*59.f+(I>=4 ? 13.f:0.f);
                const bool Current=I==V.Total();
                Box(Left,Y+49,51,11,I<V.Total() ? Mint:Current ? Amber:Dim);
            }
            if (V.Now==Phase::Count && !V.Broken && V.Hits<4 && V.Misses<2)
            {
                // Три секунды от левого до правого края. Оценка по T показанного кадра.
                constexpr float Unit=156.f;
                Box(X+314,Y+89,471,5,Dim);
                Box(X+314+float(V.Centre()-V.Width())*Unit,Y+85,float(2.*V.Width())*Unit,13,Mint);
                Box(X+314+float(V.T)*Unit,Y+80,3,23,Amber);
            }
        }
        else if (V.Now==Phase::Choose)
            Label(TEXT("1    Дождаться Антона       2    Уехать вдвоём"),X+20,Y+62,18,Mint,785);
        else if (V.Ready())
            Label(TEXT("E    Подтвердить и вернуться в Читырку"),X+20,Y+62,18,Mint,785);
        else Label(TEXT("57    /    РОВНО ВОСЕМЬ"),X+20,Y+65,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("57    /    РОВНО ВОСЕМЬ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaEight::Venue;
    const double Range=PosadkaEight::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaEight::Radius,Resume=Mode.EightOrder.Active();
    const bool Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Банк «Рубеж»    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(Mode.Story.Lead!=PosadkaStory::Hero::Tsarev ? TEXT("Tab    Передай руль Царёву на стоянке"):
        !AtStop ? TEXT("M    Стоянка у «Рубежа»"):!Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить в банке"):TEXT("E    Войти в банк"),44,Top+81,18,Mint,453);
    Label(Mode.bEightMissing ? TEXT("Не удалось открыть сцену. Повтори вход."):
        Mode.EightOrder.Resume==Phase::Review ? TEXT("Осталось подтвердить решение."):
        Mode.EightOrder.Resume>=Phase::Reply ? TEXT("Утюг дошёл до выхода."):
        Resume ? (Mode.EightOrder.Bar ? TEXT("Начни с пятого удара."):TEXT("Начни с первого удара.")):
        B.ExitedFirst==1 ? TEXT("Кассир нашла туфлю."):TEXT("Утюг остался за шторой."),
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
