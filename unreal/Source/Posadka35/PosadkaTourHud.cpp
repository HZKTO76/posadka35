#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaTourRun.h"

void APosadkaHud::TourDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaTour;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=62) return;
    const auto& V=Mode.Motel.Tour;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f);
        const bool Long=V.Now==P::Desk || V.Now==P::Match || V.Now==P::Decide;
        const float Y=Footer-(Long ? 118.f:91.f);
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,Gold);
        if (V.Now==P::Desk)
        {
            Label(TEXT("УТЮГ    /    Сверь афишу с ведомостью на столе"),Left+20,Y+21,18,Paper,785);
            Label(V.Seen&1 ? TEXT("1   17 мая, 20:00"):TEXT("1   Афиша"),Left+20,Y+54,17,V.Seen&1 ? Mint:Gold,215);
            Label(V.Seen&2 ? TEXT("2   Выкупили 240, прошло 0"):TEXT("2   Ведомость"),Left+250,Y+54,17,V.Seen&2 ? Mint:Gold,275);
            Label(!V.Reel ? TEXT("Нет третьего кадра"):V.Seen&4 ? TEXT("3   Дата совпала"):TEXT("3   Телефон"),
                Left+550,Y+54,17,!V.Reel ? Dim:V.Seen&4 ? Mint:Gold,245);
            Label(V.Enough() ? (V.Found ? TEXT("E    Вернуться к разговору"):TEXT("E    Сопоставить факты")):
                TEXT("Можно начать с любого документа"),Left+20,Y+88,17,Ice,785);
        }
        else if (V.Now==P::Match)
        {
            Label(TEXT("ВИКА    /    «Вчера был полный зал». Какая строка её выдаёт?"),Left+20,Y+21,18,Paper,785);
            Label(TEXT("1   Выкупили 240       2   Прошло 0       3   Начало в 20:00"),Left+20,Y+54,18,Gold,785);
            Label(TEXT("Tab    Ещё раз осмотреть стол"),Left+20,Y+88,17,Dim,785);
        }
        else if (V.Now==P::Decide)
        {
            Label(TEXT("УТЮГ    /    За окном ребята с билетами. Звать Царёва?"),Left+20,Y+21,18,Paper,785);
            Label(TEXT("1   Предупредить Царя       2   Поговорить с Викой без него"),Left+20,Y+54,18,Gold,785);
            Label(V.JointProof() ? TEXT("3   Показать видео и вместе потребовать отчёт"):V.Reel ?
                TEXT("На телефоне ещё один кадр"):TEXT("Для отчёта нужен полный дубль"),Left+20,Y+88,17,V.JointProof() ? Mint:Dim,527);
            Label(TEXT("Tab    К бумагам"),Left+575,Y+88,17,Ice,218);
        }
        else if (V.Now==P::Stamp)
        {
            Label(V.Pressed ? (V.Hit ? TEXT("Номер читается"):TEXT("Мимо поля")):TEXT("E    Печать на корешок"),
                  Left+20,Y+24,19,V.OnBeat() ? Mint:Paper,344);
            constexpr float K=280.f;
            Box(Left+390,Y+22,float(V.End)*K,5,Dim);
            Box(Left+390+float(V.Beat-V.Window)*K,Y+18,float(V.Window*2)*K,13,Mint);
            Box(Left+388+float(V.T)*K,Y+14,4,21,Gold);
            Label(TEXT("Одно нажатие в зелёной зоне. Номер нужен для возврата денег."),Left+20,Y+59,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            if (V.Ready())
                Label(V.Slip!=1 ? TEXT("Номер смазан. Можно повторить разговор и поставить печать ещё раз."):
                    V.Pick==2 ? TEXT("Номер цел. Без Царёва зрители не получат возврат."):
                    TEXT("В ДК Царёв сможет вернуть деньги и спеть с Утюгом."),Left+20,Y+22,18,Paper,785);
            else
            {
                Label(Cue.Actor==X::Voice::Vika ? TEXT("ВИКА"):Cue.Actor==X::Voice::Utug ?
                    TEXT("УТЮГ"):TEXT("ЦАРЁВ"),Left+20,Y+22,16,Gold,116);
                Label(UTF8_TO_TCHAR(Cue.Text),Left+145,Y+22,19,Paper,660);
            }
            const bool Next=V.Now==P::Warn || V.Now==P::Quiet || V.Now==P::Joint;
            Label(V.Ready() ? TEXT("E   К ДК       1   Ещё раз поставить печать       Tab   Изменить решение"):
                V.Now==P::Wrong && V.Scribble ? TEXT("Заметка Утюга    /    240 мест. 240 билетов. Совпадение? Не думаю.") :
                Next && V.Part()==2 ? TEXT("Приготовься нажать E, когда штамп опустится"):
                V.Now==P::Phone ? (V.Yard ? TEXT("КАДР 3    /    За спиной Бпанчика"):TEXT("КАДР 3    /    Отражение над фарой")):
                TEXT("62    /    ТУР ЗА ОДИН ДЕНЬ"),Left+20,Y+57,17,Mint,785);
        }
        Label(TEXT("R    С начала разговора       Backspace    Прервать"),Left+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,Left+20,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("62    /    ТУР ЗА ОДИН ДЕНЬ"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):Mode.Walker ?
            TEXT("F    Садись в Читырку"):TEXT("Tab    Передай руль Утюгу на стоянке"),44,Top+64,19,Gold,453);
        return;
    }
    const auto& O=Mode.TourOrder;
    const auto CarAt=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Guide=PosadkaSuite::Guide(.01*CarAt.X,.01*CarAt.Y);
    const bool Here=PosadkaSuite::Distance(.01*CarAt.X,.01*CarAt.Y)<=PosadkaSuite::Radius,Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Ресторан «Севера»    ·    %.1f м"),Guide.Metres),44,Top+51,20,Paper,453);
    Label(!Here ? TEXT("M    Карта    ·    К стоянке на Советской"):
        !Stopped ? TEXT("Останови Читырку"):O.Active() ? TEXT("E    Продолжить в ресторане"):
        TEXT("E    Войти в ресторан"),44,Top+81,18,Mint,453);
    Label(Mode.bTourMissing ? TEXT("Сцена недоступна. Повтори вход."):
        O.Pick ? TEXT("Проверить корешок билета"):O.Found ? TEXT("Нужен ответ Вике"):
        O.Active() ? TEXT("Осмотреть стол"):TEXT("Вика просит Утюга подписать бумаги."),
        44,Top+109,17,Mode.bTourMissing ? Gold:Paper,453);
    Label(O.Active() ? TEXT("Backspace    Сбросить осмотр"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
    if (Here) return;
    const double DX=Guide.Ahead.X-.01*CarAt.X,DY=Guide.Ahead.Y-.01*CarAt.Y;
    const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Gold,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Gold,2.5f);
}
