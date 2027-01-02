#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWallRun.h"

void APosadkaHud::WallDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaWall::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=43) return;
    const auto& V=Mode.Motel.Dub;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0b1720),Mint=Color(0x80e5c5);
    const auto Track=Color(0x314350),Dim=Color(0xafc1ce),Amber=Color(0xffc672);
    if (V.Active())
    {
        const float X=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const float Y=Footer-(V.Now==Phase::Select || V.Now==Phase::Choose ? 144.f:
            V.Listening() ? 130.f:105.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):V.Listening() || V.Now==Phase::Select ?
            TEXT("ЗАПИСЬ"):TEXT("МОНТАЖ"),X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (V.Now==Phase::Select)
        {
            Label(V.Marked(1) ? TEXT("1    Стена    ·    Метка есть    ·    Переслушать"):TEXT("1    Стена    ·    Царёв"),
                X+20,Y+56,18,Mint,785);
            Label(V.Marked(2) ? TEXT("2    Труба    ·    Метка есть    ·    Переслушать"):TEXT("2    Труба    ·    Утюг"),
                X+20,Y+83,18,Mint,785);
            Label(V.Mask==3 ? TEXT("3    Свести записи"):TEXT("Для сведения нужны обе метки"),
                X+20,Y+110,18,V.Mask==3 ? Mint:Dim,785);
        }
        else if (V.Listening())
        {
            Label(V.Channel==1 ? TEXT("Стена    ·    Царёв"):V.Channel==2 ? TEXT("Труба    ·    Утюг"):
                TEXT("Сведение    ·    Звон ключей"),X+20,Y+56,18,Mint,449);
            Label(V.Hit ? TEXT("Готово"):V.Assist ? TEXT("E    Когда готов"):
                V.Window() ? TEXT("E    СЕЙЧАС"):TEXT("E    В жёлтой зоне"),
                X+491,Y+56,19,V.Window() && !V.Assist ? Amber:Paper,306);
            if (V.Assist)
                Label(TEXT("Без таймера    ·    Утюг держит метку"),X+20,Y+90,17,Dim,785);
            else
            {
                // Пять секунд звучания. После нажатия курсор остаётся на отмеченном кадре.
                constexpr float Length=784.f,PPS=Length/5.f;
                Box(X+20,Y+86,Length,8,Track);
                Box(X+20+PPS*float(V.CueTime()-.20),Y+86,PPS*.50f,8,V.Hit ? Mint:Amber);
                const float Time=float(std::clamp(V.Hit ? V.Pressed:V.T,0.,5.));
                Box(X+18+PPS*Time,Y+80,4,20,Paper);
            }
        }
        else if (V.Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Queued=V.Retry.Pending;
            Label(
                Queued==Action::Repeat ? TEXT("[E    Перемотать]     1    К каналам     2    Без таймера"):
                Queued==Action::Change ? TEXT("E    Перемотать     [1    К каналам]     2    Без таймера"):
                Queued==Action::Assist ? TEXT("E    Перемотать     1    К каналам     [2    Без таймера]"):
                TEXT("E    Перемотать     1    К каналам     2    Без таймера"),
                X+20,Y+62,18,Queued==Action::None ? Amber:Mint,785);
        }
        else if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Весь дубль с ответом Дюши"),X+20,Y+56,18,Mint,785);
            Label(TEXT("2    Только угрозу Вайпера"),X+20,Y+83,18,Mint,785);
            Label(TEXT("3    Переслушать разговор"),X+20,Y+110,18,Mint,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    Завершить монтаж     1    Передумать     2    Проверить копию"):
                TEXT("1    Передумать     2    Проверить копию"),X+20,Y+63,18,Mint,785);
        else if (V.Now==Phase::Preview)
            Label(TEXT("Телефон Утюга    ·    Проверка копии"),X+20,Y+63,18,Dim,785);
        else Label(TEXT("43    /    ЗА СТЕНКОЙ    ·    Шиномонтаж"),X+20,Y+63,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,450);
        if (V.Pick) Label(V.Pick==2 ? TEXT("Без голоса Дюши"):TEXT("Полный дубль"),X+510,Footer,16,Mint,295);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }

    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("43    /    ЗА СТЕНКОЙ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaWall::Road::Yard;
    const double Range=PosadkaWall::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.WallOrder;
    const bool AtStop=Range<=PosadkaWall::Road::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Utug=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Шиномонтаж · Ворошилова    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Utug && Stopped ? TEXT("Tab    Передай руль Утюгу"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить запись"):TEXT("E    К записям"),44,Top+81,18,Mint,453);
    if (Mode.bWallMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick ? TEXT("Копия для Утюга выбрана"):
            Saved.Mask==1 ? TEXT("Есть метка у стены"):Saved.Mask==2 ? TEXT("Есть метка у трубы"):
            Saved.Mask==3 ? TEXT("Обе метки готовы"):TEXT("Записи сведены")):
        B.HonestWithMom() ? TEXT("Мама пустила Утюга за бокс."):TEXT("Утюг жалеет, что соврал Маме."),
        44,Top+109,17,Amber,453);
    Label(Resume ? TEXT("Backspace    Сбросить выбор"):
        !Utug ? (Stopped ? TEXT("M    Карта"):TEXT("На стоянке передай руль Утюгу.")):
        Stopped ? TEXT("I    Читка"):TEXT("Остановись у бокса."),44,Top+138,16,Dim,453);
    if (AtStop) return;
    const double X=Goal.X-.01*P.X,Y=Goal.Y-.01*P.Y;
    const double Angle=std::atan2(F.X*Y-F.Y*X,F.X*X+F.Y*Y);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Mint,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Mint,2.5f);
}
