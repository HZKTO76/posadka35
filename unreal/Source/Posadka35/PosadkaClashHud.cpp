// №92. Во время передачи героя оставляем только его сигнал и действие.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaPardonGuide.h"

void APosadkaHud::ClashDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    if (Mode.Chapters.Book.Page!=92 || Mode.Chapters.Open) return;
    using P=PosadkaBend::Phase;
    const auto& V=Mode.Motel.Clash;
    const auto& G=V.Game;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb1c3ce),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        const bool Warn=!Mode.ChapterWarning.IsEmpty();
        Box(26,Top,495,Warn ? 195.f:169.f,Ink);
        Label(TEXT("92    /    ПОБЕГ ИЗ КОНВОЯ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+173,16,Gold,453);
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker))
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                TEXT("Вернись за руль Читырки"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const double M=PosadkaPardon::Distance(.01*At.X,.01*At.Y);
        Label(FString::Printf(TEXT("Октябрьская площадь    /    %.1f м"),M),44,Top+51,18,Paper,454);
        Label(M>PosadkaPardon::Radius ? TEXT("M    Найди стоянку на площади"):
            !Mode.CanPassKey() ? TEXT("Останови Читырку"):TEXT("E    Разыграть нападение Вити"),44,Top+83,18,Mint,454);
        Label(Mode.bClashMissing ? TEXT("Проверь модели и повтори вход"):
            Mode.Story.Lead==PosadkaStory::Hero::Utyug ? TEXT("Утюг держит поручень. Царёв бьёт в дверь."):
                TEXT("Царёв держит поручень. Утюг тянет скобу."),44,Top+114,17,Paper,454);
        Label(TEXT("I    Журнал глав"),44,Top+143,16,Dim,454);
        return;
    }
    const float Width=FMath::Min(W-64.f,730.f),L=.5f*(W-Width);
    if (Mode.Motel.Terms.Active())
    {
        using S=PosadkaTerms::Scene;
        const auto& Q=Mode.Motel.Terms;
        if (Q.Now==S::Choose)
        {
            const float Y=H-(Q.Asked ? 100.f:132.f);
            Box(L-14,Y,Width+28,H-Y,Ink);
            Label(TEXT("1    Принять сделку"),L,Y+17,19,Mint,Width);
            Label(TEXT("2    Застрелить Витю"),L,Y+47,19,Gold,Width);
            if (!Q.Asked)
                Label(Q.Protocol ? TEXT("3    Показать номер дела"):
                    Q.Roma ? TEXT("3    Проверить, что знает Рома"):
                    Q.Ticket ? TEXT("3    Спросить про Антона"):TEXT("3    Напомнить про новости"),
                    L,Y+77,19,Paper,Width);
            Label(TEXT("R    Повторить разговор      I    Журнал      Backspace    Выйти"),L,H-20,15,Dim,Width);
        }
        else if (Q.Now==S::Confirm)
        {
            Box(L-14,H-86,Width+28,86,Ink);
            Label(Q.Pending==1 ? TEXT("Enter    Подтвердить сделку"):TEXT("Enter    Выстрелить в Витю"),
                L,H-61,21,Gold,Width);
            Label(TEXT("Backspace    Передумать"),L,H-25,17,Paper,Width);
        }
        else if (Q.Speaker()>=0)
        {
            Box(L-14,H-78,Width+28,78,Ink);
            Label(Q.Speaker()==2 ? TEXT("ВИТЯ"):Q.Speaker()==1 ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),
                L,H-57,16,Gold,Width);
            Label(FString(UTF8_TO_TCHAR(Q.Cue().Text)),L,H-25,21,Paper,Width);
        }
        return;
    }
    const bool Gauge=(G.Now==P::Brace && !G.Tried && G.T<G.End()) || G.Now==P::Pull;
    const float Y=H-(Gauge ? 100.f:82.f);
    Box(L-14,Y,Width+28, H-Y,Ink);
    const auto Action=G.Now==P::Idle ? TEXT("Слева догоняет машина Вити"):
        G.Now==P::Done ? TEXT("Витя остановился. Решение за вами."):
        G.Now==P::Pass && !V.Transfer() ? TEXT("Дождись остановки автозака"):
        G.Now==P::Corner ? TEXT("Витя остановился слева от фургона."):nullptr;
    Label(V.WantsFriend() ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),L,Y+19,15,Gold,112);
    const FString Prompt=Action ? FString(Action):FString(UTF8_TO_TCHAR(G.Action()));
    Label(Prompt,L+114,Y+19,18,G.Window() ? Mint:Paper,Width-116);
    if (Gauge)
    {
        const double Scale=Width/G.Span();
        Box(L,Y+42,Width,6,Color(0x384957));
        Box(L+float(Scale*G.Start()),Y+42,float(Scale*(G.End()-G.Start())),6,Mint);
        Box(L+float(Scale*G.T)-2,Y+38,4,14,Paper);
    }
    Label(TEXT("R    Повторить       I    Журнал       Backspace    Выйти"),L,H-23,15,Dim,Width);
}
