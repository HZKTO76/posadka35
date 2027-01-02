// №91. Вход с той же стоянки, что у звонка адвоката.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaPardonGuide.h"
#include "PosadkaDeskRun.h"

void APosadkaHud::DeskDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaDesk;
    namespace Place=PosadkaPardon;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=91) return;
    const auto& V=Mode.Motel.Desk;
    const auto& O=Mode.DeskOrder;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xa7bbc8),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        Box(26,Top,495,Warn ? 195.f:169.f,Ink);
        Label(TEXT("91    /    ОДНО СВОБОДНОЕ МЕСТО"),44,Top+22,17,Gold,454);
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
        const auto F=Mode.Car->GetActorForwardVector();
        const double X0=At.X*.01,Y0=At.Y*.01;
        const double Metres=Place::Distance(X0,Y0);
        const bool Park=Metres<=Place::Radius;
        const bool Stopped=Mode.CanPassKey(),Utug=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Октябрьская площадь    /    %.1f м"),Metres),44,Top+51,18,Paper,403);
        if (!Utug)
            Label(!Stopped ? TEXT("Остановись для передачи руля"):TEXT("Tab    Передать руль Утюгу"),
                44,Top+81,18,Mint,405);
        else Label(!Park ? TEXT("M    Вернись к стоянке на площади"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить допрос"):TEXT("E    Начать допрос"),
            44,Top+81,18,Mint,405);
        if (!Park)
        {
            // Дорога от стадиона уже пройдена. Стрелка указывает прямо на место входа.
            const double DX=Place::Venue.X-X0,DY=Place::Venue.Y-Y0;
            const double Angle=std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY);
            const FVector2D Origin(480,Top+65),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bDeskMissing ? TEXT("Проверь модели и повтори вход"):
            B.HasLawyerCall() ? TEXT("У Утюга есть запись звонка адвоката"):
            B.First(90) ? TEXT("Царёв предупредил Утюга о передаче"):
            B.PardonClock ? TEXT("Царёв узнал часы Гоши и промолчал"):
            TEXT("Царёв не предупредил друга о диске"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            TEXT("I    Журнал глав"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f);
    const float Y=Footer-(V.Now==P::Choice && V.CopyHeld && V.Rhythm ? 156.f:124.f);
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.CopyHeld ? Mint:Gold);
    if (V.Now==P::Choice && (V.PendingPick || V.PendingCopy))
    {
        // До отскока руки показываем уже принятое решение без подсказок
        // о втором ударе или кнопок, которые сейчас не принимаются.
        Label(TEXT("УТЮГ    /    ОТВЕТ ПРОКУРОРУ"),L,Y+17,16,Gold,780);
        if (V.PendingCopy) Label(TEXT("Слушаю запись звонка"),L,Y+56,18,Mint,780);
        else Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.PendingPick)),L,Y+56,18,Mint,780);
    }
    else if (V.Now==P::Choice)
    {
        Label(TEXT("УТЮГ    /    ОТВЕТ ПРОКУРОРУ"),L,Y+17,16,Gold,780);
        const auto Menu=B.OptionsNow();
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+17+I*23,18,Paper,780);
        if (V.Hint>0. && !V.CopyHeld)
            Label(TEXT("У Утюга нет записи для протокола"),L,Y+86,16,Gold,780);
        if (V.CanPlay())
            Label(TEXT("Enter    Прослушать запись звонка"),L,Y+106,16,Ice,780);
        if (V.Rhythm)
            Label(UTF8_TO_TCHAR(V.Reply.Prompt()),L,Y+(V.CopyHeld ? 133:106),17,V.Reply.Window() ? Gold:Mint,780);
    }
    else if (V.Now==P::Paper)
    {
        Label(TEXT("УТЮГ    /    ПРОТОКОЛ ДОПРОСА"),L,Y+17,16,Gold,780);
        Label(TEXT("Удерживай E одну секунду, чтобы развернуть лист к прокурору"),L,Y+45,19,Paper,780);
        Box(L,Y+71,770,8,Dim);
        if (V.Turn>0.) Box(L,Y+71,770.f*float(V.Turn),8,Mint);
        Label(TEXT("Tab    Изменить выбор"),L,Y+99,16,Ice,780);
    }
    else if (V.Ready())
    {
        Label(TEXT("ПРОКУРАТУРА    /    ДОПРОС ОКОНЧЕН"),L,Y+18,17,Gold,780);
        Label(V.Pick==3 ? TEXT("Запись приобщили к протоколу. В нём обе фамилии"):
            V.Pick==2 ? TEXT("Утюг выслушал условия без Царёва"):
            V.Matched ? TEXT("Царёв узнал стук Антона и ответ Утюга"):
            V.Starlet ? TEXT("За стеной услышали две доли из «Старлета»"):
            TEXT("Утюг ответил другу двумя ударами"),L,Y+44,19,Paper,784);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        const bool Copy=V.Now==P::Copy;
        Label(Copy ? TEXT("ЗАПИСЬ ЗВОНКА    /    ЧЕРЕМНЫХ"):
            V.Now==P::Entry ? TEXT("ПРОКУРАТУРА    /    УСЛОВИЯ"):
            V.Now==P::Answer ? TEXT("ПРОКУРАТУРА    /    ОТВЕТ"):TEXT("КОНВОЙ    /    ВЫХОД"),
            L,Y+18,16,Ice,780);
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Ilya ? TEXT("ИЛЬЯ ЧЕРЕМНЫХ"):
            Cue.Actor==X::Voice::Prosecutor ? TEXT("ПРОКУРОР"):TEXT("ЦАРЁВ"),L,Y+50,16,Gold,185);
        Label(UTF8_TO_TCHAR(Cue.Text),L+195,Y+50,19,Paper,586);
        if (Copy)
        {
            Box(L,Y+74,770,5,Dim);
            if (V.T>0.) Box(L,Y+74,770.f*float(std::min(V.T/9.,1.)),5,Mint);
            Label(TEXT("Enter    Остановить запись"),L,Y+98,16,Ice,780);
        }
        else if (V.Now==P::Exit && V.Roma)
            Label(TEXT("Рома передал Дюше, куда увезли Утюга"),L,Y+93,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
