#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaApronRun.h"

void APosadkaHud::ApronDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaApron;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=73) return;
    const auto& V=Mode.Motel.Apron;
    const auto& O=Mode.ApronOrder;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xa7bbc8),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        Box(26,Top,495,Warn ? 192.f:166.f,Ink);
        Label(TEXT("73    /    МУЗЫКУ ВЫКЛЮЧИ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        const bool Tsarev=Mode.Story.Lead==PosadkaStory::Hero::Tsarev;
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || !Tsarev)
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                IsValid(Mode.Walker) ? TEXT("Вернись за руль Читырки"):
                TEXT("На стоянке передай руль Царёву   /   Tab"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        Label(FString::Printf(TEXT("Перрон «Сосен»    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться к пульту"):TEXT("E    Войти на перрон"):
            G.OnRoute ? TEXT("M    Карта аэродрома"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bApronMissing ? TEXT("Проверь модель Царёва и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            G.Metres>570. ? TEXT("Развернись налево и выезжай по ряду"):TEXT("Бпанчик вызывает тебя по рации"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Standby || V.Now==P::Signal)
    {
        Label(V.Now==P::Standby ? TEXT("E    Проверить наушники. По сигналу ещё раз нажми E"):
            V.Window() ? TEXT("E    Выключи музыку сейчас!"):V.T>=X::LightOff ?
            TEXT("Голос тонет в музыке"):TEXT("Следи за лампой у пульта"),L,Y+20,19,V.Window() ? Mint:Paper,783);
        constexpr float Scale=780.f/float(X::Seconds);
        Box(L,Y+55,780,4,Dim);
        Box(L+Scale*float(X::LightOn),Y+50,Scale*float(X::LightOff-X::LightOn),14,Mint);
        if (V.Now==P::Signal) Box(L+Scale*float(V.T)-2,Y+43,4,28,Paper);
        Label(TEXT("ЦАРЁВ    /    Не пропусти слова Бпанчика"),L,Y+89,17,Ice,783);
    }
    else if (V.Now==P::Guide || V.Now==P::Turn)
    {
        Label(V.Now==P::Turn ? TEXT("Царёв разворачивает стрелку"):V.Side ?
            TEXT("Проход закрыт. Разверни стрелку"):TEXT("Покажи людям выход с перрона"),L,Y+20,19,Gold,783);
        Label(TEXT("1    Налево, к механику                  2    Направо, к калитке"),L,Y+54,18,Paper,783);
        Label(V.Mechanic ? TEXT("УТЮГ    /    «Влево! Механик машет!»"):
            TEXT("УТЮГ    /    «Справа калитка цела!»"),L,Y+88,17,Ice,783);
    }
    else if (V.Now==P::Choose)
    {
        Label(V.City ? TEXT("Зрители в городе. Выведи бригаду"):
            TEXT("На стоянке остались отец с дочкой"),L,Y+20,19,Gold,783);
        Label(V.City ? TEXT("E    Вывести своих за сетку"):TEXT("1    Вернуться с Утюгом за зрителями"),L,Y+54,18,Paper,783);
        Label(V.Convoy() ? (V.Notice==1 ? TEXT("2    Вызвать колонну БПАН по рации"):
            TEXT("2    Отправить точку сбора в чат")):V.City ? TEXT("Утюг успеет к Антону"):
            TEXT("Канал сбора неизвестен. Идти придётся самим"),L,Y+88,17,Ice,783);
    }
    else if (V.Ready())
    {
        Label(V.Pick==2 ? TEXT("Колонна забрала людей. Утюг раньше добрался до борта"):
            V.City ? TEXT("Бригада за сеткой"):TEXT("Вы с Утюгом вернулись за зрителями"),L,Y+20,19,Gold,783);
        Label(V.Mute==1 ? TEXT("Царёв обещал передать отцу слова Бпанчика"):
            TEXT("Последние слова заглушила музыка"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Вернуться к спасению людей"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Bpanchik ? TEXT("БПАНЧИК"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(Cue.Actor==X::Voice::Utug || Cue.Actor==X::Voice::Bpanchik ?
            TEXT("РАЦИЯ    /    Общий канал"):TEXT("СОСНЫ    /    Перрон"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала на перроне       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
