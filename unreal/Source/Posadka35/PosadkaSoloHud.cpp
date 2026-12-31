#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaSoloRun.h"

void APosadkaHud::SoloDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaSolo;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=63) return;
    const auto& V=Mode.Motel.Solo;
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
        const float Y=Footer-118.f;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,Gold);
        if (V.Now==P::Choose)
        {
            Label(TEXT("ЦАРЁВ    /    Зал уже платил за вчерашний концерт. Как поступим?"),Left+20,Y+21,18,Paper,785);
            Label(TEXT("1    Продать билеты (+100 000)       2    Впустить всех бесплатно"),Left+20,Y+54,18,Gold,785);
            Label(V.Refund() ? TEXT("3    Вернуть деньги и спеть вдвоём"):!V.Told ?
                TEXT("Для возврата нужно было предупредить Царя заранее"):
                TEXT("Касса не разобрала номер на корешке"),Left+20,Y+88,17,V.Refund() ? Mint:Dim,785);
        }
        else if (V.Now==P::Live)
        {
            Label(V.Assist ? TEXT("Утюг ведёт. Вступления автоматические"):V.Hits==3 ? TEXT("Есть! Слушай зал"):
                V.Hits==0 ? TEXT("E    Дай вступление"):V.Hits==2 ? TEXT("E    Вступи на последней метке"):
                V.Pick==3 ? TEXT("Tab    Передай куплет Утюгу"):
                TEXT("Tab    Передай куплет Утюгу       E    Продолжай соло"),Left+20,Y+21,19,V.Window() ? Mint:Paper,785);
            constexpr float K=104.f;
            const float Start=Left+38.f;
            Box(Start,Y+52,float(V.LiveDuration)*K,4,Dim);
            for (int I=0;I<3;++I)
                Box(Start+float(V.Beat(I)-V.Margin)*K,Y+47,float(V.Margin*2)*K,14,I<V.Hits ? Ice:Mint);
            Box(Start-2+float(V.T)*K,Y+42,4,24,Gold);
            Label(V.Shared ? TEXT("Поёте вдвоём"):V.Hits>1 ? TEXT("Царь один у микрофона"):V.Assist ?
                TEXT("Утюг возьмёт второй акцент"):TEXT("Одно нажатие в каждой зелёной зоне"),Left+20,Y+88,17,Ice,785);
        }
        else if (V.Now==P::Retry || V.Ready())
        {
            Label(!V.Ready() ? TEXT("Сбились с ритма. Зал ждёт ещё один заход."):
                V.Shared ? TEXT("ЦАРЁВ И УТЮГ    /    Дуэт"):TEXT("ЦАРЁВ    /    Соло"),Left+20,Y+21,18,Paper,785);
            Label(!V.Ready() ? TEXT("E    Повторить       1    Доверить вступления Утюгу"):
                TEXT("E    К Виктории       1    Переиграть куплет"),Left+20,Y+54,18,Gold,785);
            Label(TEXT("2    Изменить решение у кассы"),Left+20,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Actor==X::Voice::Victoria ? TEXT("ВИКТОРИЯ"):Cue.Actor==X::Voice::Utug ?
                TEXT("УТЮГ"):TEXT("ЦАРЁВ"),Left+20,Y+22,16,Gold,116);
            Label(UTF8_TO_TCHAR(Cue.Text),Left+145,Y+22,19,Paper,660);
            Label(V.Now==P::Miss && V.Waiting ? TEXT("ЛЁХА, РЯД 2    /    Нас тут два Ждуна. Я и Утюг.") :
                V.Now==P::Count ? (V.Assist ? TEXT("Утюг сам даст вступления"):
                V.Pick==3 ? TEXT("Приготовься    /    E      Tab      E"):
                TEXT("Приготовься    /    E      Tab или E      E")):
                TEXT("63    /    СОЛЬНЫЙ ВЫХОД"),Left+20,Y+67,17,Mint,785);
        }
        Label(TEXT("R    С начала концерта       Backspace    Прервать"),Left+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,Left+20,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("63    /    СОЛЬНЫЙ ВЫХОД"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Walker ||
        Mode.Pursuit.Stars || Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):Mode.Walker ?
            TEXT("F    Садись в Читырку"):TEXT("Tab    Передай руль Царёву на стоянке"),44,Top+64,19,Gold,453);
        return;
    }
    const auto& O=Mode.SoloOrder;
    const auto CarAt=Mode.Car->GetActorLocation(),F=Mode.Car->GetActorForwardVector();
    const auto Guide=PosadkaSolo::Guide(.01*CarAt.X,.01*CarAt.Y);
    const bool Here=PosadkaSolo::Distance(.01*CarAt.X,.01*CarAt.Y)<=PosadkaSolo::Radius,Stopped=Mode.CanPassKey();
    Label(FString::Printf(TEXT("Сцена у ДК    ·    %.1f м"),Guide.Metres),44,Top+51,20,Paper,453);
    Label(!Here ? TEXT("M    Карта    ·    К ДК на Энергетиков"):
        !Stopped ? TEXT("Останови Читырку"):O.Active() ? TEXT("E    Продолжить концерт"):
        TEXT("E    Выйти на сцену"),44,Top+81,18,Mint,453);
    Label(Mode.bSoloMissing ? TEXT("Сцена недоступна. Повтори вход."):
        O.Passed ? TEXT("Дослушать куплет и звонок Виктории"):
        O.Active() ? TEXT("Вступить после отсчёта"):TEXT("В зале зрители со вчерашними билетами."),
        44,Top+109,17,Mode.bSoloMissing ? Gold:Paper,453);
    Label(O.Active() ? TEXT("Backspace    Сбросить концерт"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
    if (Here) return;
    const double DX=Guide.Ahead.X-.01*CarAt.X,DY=Guide.Ahead.Y-.01*CarAt.Y;
    const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
    const FVector2D Origin(480,Top+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
    const auto Head=Origin+Dir*14.;
    Line(Origin-Dir*12.,Head,Gold,2.5f);
    for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Gold,2.5f);
}
