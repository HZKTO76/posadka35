#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"

void APosadkaHud::WarmDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaWarm::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=37) return;
    const auto& V=Mode.Motel.Warm;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    const auto Topic=[](int Pick)
    {
        return Pick==1 ? TEXT("Чай с Каспером"):Pick==2 ? TEXT("Отмена заказа"):TEXT("Место в команде");
    };
    if (V.Active())
    {
        const bool Edit=V.Now==Phase::Edit;
        const bool Choose=V.Now==Phase::Choose,Wait=V.Now==Phase::Wait;
        const float X=(W-828.f)*.5f;
        const float Y=H-((Choose || Edit) && V.CanJoin() ? 177.f:Wait ? 162.f:141.f)-(Warn ? 26.f:0.f);
        const float Footer=H-36.f-(Warn ? 26.f:0.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        if (V.Caption())
        {
            if (Wait || *V.Who()) Label(Wait ? TEXT("КИОСК"):UTF8_TO_TCHAR(V.Who()),X+20,Y+25,16,Mint,110);
            if (*V.Line()) Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        }
        if (Edit)
        {
            Label(TEXT("1    Стереть запись и позвать Каспера на чай"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Оставить брак для возврата и снять заказ"),X+20,Y+82,18,Mint,785);
            if (V.CanJoin()) Label(TEXT("3    Только шумы для бита. Взять Каспера в команду"),X+20,Y+111,18,Amber,785);
        }
        else if (Choose)
        {
            Label(TEXT("1    Посидеть с Каспером за чаем"),X+20,Y+55,18,Mint,785);
            Label(TEXT("2    Помочь отменить заказ"),X+20,Y+82,18,Mint,785);
            if (V.CanJoin()) Label(TEXT("3    Предложить Касперу место в команде"),X+20,Y+111,18,Amber,785);
        }
        else if (V.Filming())
            Label(V.Now==Phase::Watch ? TEXT("Чуть позже    /    Читырка") :
                  V.Now==Phase::Call ? TEXT("04:00    /    Аня, у клуба") :
                  TEXT("Пробный дубль    /    Гимн аэрогриля"),X+20,Y+63,16,Dim,785);
        else if (Wait)
        {
            const auto Prompt=V.Pick==1 ? TEXT("Предложить чай"):V.Pick==2 ? TEXT("Снять заказ"):
                V.Hits==0 ? TEXT("Дать сигнал"):TEXT("Включить запись");
            Label(FString::Printf(TEXT("%d / %d     %s"),V.Hits+1,V.Need(),Prompt),X+20,Y+59,18,Mint,425);
            if (V.Assist)
            {
                Label(TEXT("E    Когда готов"),X+491,Y+59,19,Mint,306);
                Label(TEXT("Без таймера    ·    Утюг рядом"),X+20,Y+90,17,Dim,785);
            }
            else
            {
                Label(V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В цветной зоне"),X+491,Y+59,19,V.Window() ? Amber:Paper,306);
                // Для двух хлопков оставляем курсор на одной шкале.
                auto Beat=V;
                Beat.Hits=V.Need()-1;
                const double Span=Beat.Centre()+Beat.Radius();
                constexpr float Length=784.f;
                const float Zone=Length*float(2.*V.Radius()/Span);
                Box(X+20,Y+86,Length,8,Track);
                for (int I=0;I<V.Need();++I)
                {
                    Beat.Hits=I;
                    const auto Tone=I<V.Hits ? Dim:I==V.Hits && V.Window() ? Amber:Mint;
                    Box(X+20+Length*float(Beat.Centre()/Span)-Zone*.5f,Y+86,Zone,8,Tone);
                }
                Box(X+18+Length*float(std::clamp(V.T/Span,0.,1.)),Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
            Label(TEXT("E    Повторить       1    Другой ответ       2    С Утюгом без таймера"),X+20,Y+63,18,Amber,785);
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Взять чек с рисунком       1    Другой ответ"):TEXT("1    Другой ответ"),
                X+20,Y+63,19,Mint,785);
        else Label(TEXT("37    /    ПОКА ТЁПЛАЯ    ·    Киоск у вокзала"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (Choose) Label(TEXT("E    Снять распаковку"),X+510,Footer,16,Amber,295);
        if (V.Pick) Label(Topic(V.Pick),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("37    /    ПОКА ТЁПЛАЯ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaWarm::Road::Bay;
    const double Range=PosadkaWarm::Distance(.01*P.X,.01*P.Y);
    const bool AtStop=Range<=PosadkaWarm::Road::Radius,Resume=Mode.WarmOrder.Active();
    Label(FString::Printf(TEXT("Киоск · Вокзал    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Mode.CanPassKey() ? TEXT("Останови Читырку"):!Mode.ChapterRole() ? TEXT("Tab    Передай руль Царёву"):
        Resume ? TEXT("E    Продолжить разговор"):TEXT("E    Подойти к Касперу"),44,Top+81,18,Mint,453);
    Label(Mode.bWarmMissing ? (Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна. I    Читка")):
        Resume ? Topic(Mode.WarmOrder.Pick):
        !B.First(36) ? TEXT("Адрес киоска на обороте афиши."):
        B.Choice[35]==2 ? TEXT("На фото машины брата виден Каспер."):TEXT("Каспер в кадре с Бпанчиком. И с чеком."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Tab    На стоянке    ·    Backspace    Сбросить выбор"):
        TEXT("Tab    Смена на стоянке    ·    I    Читка"),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
