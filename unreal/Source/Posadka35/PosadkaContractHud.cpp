#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaContractRun.h"

void APosadkaHud::ContractDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using PosadkaContract::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=49) return;
    const auto& V=Mode.Motel.Contract;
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
        const bool Stamp=V.Now==Phase::Stamp;
        const float Y=Footer-(Stamp || V.Now==Phase::Desk || V.Now==Phase::Choose ? 131.f:106.f);
        Box(X,Y,828,H-Y-12,Ink);
        Box(X,Y,4,H-Y-12,Mint);
        Label(*V.Who() ? UTF8_TO_TCHAR(V.Who()):TEXT("БОКС"),X+20,Y+25,16,Mint,110);
        Label(UTF8_TO_TCHAR(V.Line()),X+136,Y+25,20,Paper,671);
        if (V.Now==Phase::Desk)
        {
            Label(TEXT("1    Договор"),X+20,Y+58,18,(V.Seen&1) ? Mint:Paper,200);
            Label(TEXT("2    Футляр"),X+265,Y+58,18,(V.Seen&2) ? Mint:Paper,205);
            if (V.Public) Label(TEXT("3    Запись"),X+510,Y+58,18,V.Heard() ? Mint:Paper,220);
            if (V.Papers()) Label(V.Stamped ? TEXT("E    К подписям"):TEXT("E    Под печать"),X+20,Y+88,18,Amber,785);
        }
        else if (Stamp)
        {
            Label(V.Marked ? TEXT("Лист на месте"):V.Window() ? TEXT("E    Подложить лист"):
                V.Early ? TEXT("Слишком рано"):V.T+1.e-6>=V.End ? TEXT("Печать опустилась"):TEXT("Жди    ·    E в зелёной зоне"),
                X+20,Y+59,18,V.Window() || V.Marked ? Mint:Amber,785);
            Box(X+20,Y+89,780,8,Track);
            Box(X+20+195.f*float(V.Start),Y+86,195.f*float(V.End-V.Start),14,Mint);
            Box(X+18+195.f*float(V.Marked ? V.Pull:V.T),Y+82,4,22,Paper);
        }
        else if (V.Inspecting())
            Label(V.NextItem==Phase::Read ? TEXT("Дальше договор       1    Отменить"):
                V.NextItem==Phase::Case ? TEXT("Дальше футляр       2    Отменить"):
                V.NextItem==Phase::Tape ? TEXT("Дальше запись       3    Отменить"):
                V.Public ? TEXT("Дальше       1  Договор       2  Футляр       3  Запись"):
                TEXT("Дальше       1  Договор       2  Футляр"),X+20,Y+62,18,Mint,785);
        else if (V.Now==Phase::Miss)
            Label(V.NextItem==Phase::Stamp ? TEXT("[E    Повторить]       1    Без печати       2    К столу"):
                V.NextItem==Phase::Choose ? TEXT("E    Повторить       [1    Без печати]       2    К столу"):
                V.NextItem==Phase::Desk ? TEXT("E    Повторить       1    Без печати       [2    К столу]"):
                TEXT("E    Повторить       1    Без печати       2    К столу"),X+20,Y+62,18,Amber,785);
        else if (V.Now==Phase::Choose)
        {
            Label(TEXT("1    Позвать Царёва       2    Подписать за двоих"),X+20,Y+58,18,Mint,785);
            Label(V.Heard() ? TEXT("3    Две строки       E    К столу"):
                V.Public ? TEXT("E    К столу. Сначала послушай запись для третьего ответа."):TEXT("E    К столу"),
                X+20,Y+88,17,Paper,785);
        }
        else if (V.Now==Phase::Review)
            Label(V.Ready() ? TEXT("E    К делу       1    Передумать"):
                V.NextItem==Phase::Desk ? TEXT("[1    Передумать]"):TEXT("1    Передумать"),X+20,Y+62,19,Mint,785);
        else Label(TEXT("49    /    БЕЗ КОПИИ"),X+20,Y+62,16,Dim,785);
        Label(TEXT("R    Сначала       Backspace    К машине"),X+20,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X+20,Footer+26,16,Amber,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("49    /    БЕЗ КОПИИ"),44,Top+22,17,Mint,401);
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
    const auto Goal=PosadkaContract::Venue;
    const double Range=PosadkaContract::Distance(.01*P.X,.01*P.Y);
    const auto& Saved=Mode.ContractOrder;
    const bool AtStop=Range<=PosadkaContract::Radius,Resume=Saved.Active();
    const bool Stopped=Mode.CanPassKey(),Utug=Mode.ChapterRole();
    Label(FString::Printf(TEXT("Бокс Антона    ·    %.1f м"),Range),44,Top+51,20,Paper,453);
    Label(!Utug && Stopped ? TEXT("Tab    Передай руль Утюгу"):
        !AtStop ? TEXT("M    Карта    ·    Стрелка на цель"):
        !Stopped ? TEXT("Останови Читырку"):
        Resume ? TEXT("E    Продолжить встречу"):TEXT("E    За стол"),44,Top+81,18,Mint,453);
    if (Mode.bContractMissing)
        Label(Resume ? TEXT("Сцена недоступна. Сбрось выбор для читки."):TEXT("Сцена недоступна."),
            44,Top+109,17,Amber,453);
    else Label(Resume ? (Saved.Pick ? TEXT("Проверь решение перед выездом"):
            Saved.Stamped ? TEXT("Оттиск на листе"):TEXT("На столе остались бумаги")):
        B.BothNamed ? TEXT("У тебя есть запись с эстрады."):TEXT("Антон оставил место для одной подписи."),
        44,Top+109,17,Amber,453);
    Label(Resume ? (Stopped ? TEXT("Backspace    Сбросить выбор"):TEXT("Сбросить выбор можно на стоянке")):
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
