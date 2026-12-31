#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaCargoRun.h"

void APosadkaHud::CargoDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaCargo;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=72) return;
    const auto& V=Mode.Motel.Cargo;
    const auto& O=Mode.CargoOrder;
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
        Label(TEXT("72    /    ЧЕМОДАН НА ДВОИХ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        const bool Tsarev=Mode.Story.Lead==PosadkaStory::Hero::Tsarev;
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || Tsarev)
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                IsValid(Mode.Walker) ? TEXT("Вернись за руль Читырки"):
                TEXT("На стоянке передай руль Утюгу   /   Tab"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        Label(FString::Printf(TEXT("Ангар «Сосен»    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться к чемодану"):TEXT("E    Войти в ангар"):
            G.OnRoute ? TEXT("M    Карта аэродрома"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bCargoMissing ? TEXT("Проверь модель Утюга и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            G.Metres>570. ? TEXT("Развернись налево и выезжай по ряду"):TEXT("Антон ждёт у проходной"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Choose)
    {
        Label(TEXT("УТЮГ    /    Где оставить буксировочный трос БПАН?"),L,Y+20,19,Gold,783);
        Label(TEXT("1    Отдать механику. Если выберется, поможет у воды"),L,Y+54,18,Paper,783);
        Label(TEXT("2    Оставить у причала для Царёва"),L,Y+88,18,Paper,783);
    }
    else if (V.Now==P::Locks || V.Now==P::Latch)
    {
        Label(V.Side==1 ? TEXT("Утюг защёлкивает левый замок"):V.Side==2 ?
            TEXT("Утюг защёлкивает правый замок"):TEXT("Закрой оба замка по очереди"),L,Y+20,19,Gold,783);
        Label(V.Mask&1 ? TEXT("Левый замок закрыт"):TEXT("1    Левый замок"),L,Y+54,18,V.Mask&1 ? Mint:Paper,783);
        Label(V.Mask&2 ? TEXT("Правый замок закрыт"):TEXT("2    Правый замок"),L,Y+88,18,V.Mask&2 ? Mint:Paper,783);
    }
    else if (V.Now==P::Standby || V.Now==P::Call)
    {
        Label(V.Now==P::Standby ? TEXT("E    Выйти в эфир. По сигналу ещё раз нажми E"):
            V.Window() ? TEXT("E    Сейчас! Предупреди Бпанчика"):TEXT("Дождись сигнала"),L,Y+20,19,V.Window() ? Mint:Paper,783);
        const float Scale=780.f/float(PosadkaChapters::CueEnd),Edge=Scale*float(V.Start());
        Box(L,Y+55,780,4,Dim);
        Box(L+Edge,Y+50,780-Edge,14,Mint);
        if (V.Now==P::Call) Box(L+Scale*float(V.T)-2,Y+43,4,28,Paper);
        Label(V.Stub ? TEXT("Талон с номером рейса    /    Утюг узнал самолёт"):
            V.Tuned ? TEXT("Царёв уже нашёл частоту Бпанчика"):TEXT("Утюг ищет частоту. Под крылом остался механик"),L,Y+89,17,Ice,783);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("Бпанчик увёл механика"):TEXT("Ответа от механика нет"),L,Y+20,19,Gold,783);
        Label(V.Strap==2 ? TEXT("Трос ждёт Царёва у причала"):V.Pick==1 ?
            TEXT("Механик забрал трос к лодкам"):TEXT("Трос остался в ангаре"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Повторить оклик"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Anton ? TEXT("АНТОН"):
            Cue.Actor==X::Voice::Bpanchik ? TEXT("БПАНЧИК"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(Cue.Actor==X::Voice::Tsarev || Cue.Actor==X::Voice::Bpanchik ?
            TEXT("РАЦИЯ    /    Общий канал"):V.Now==P::After && !V.Part() ?
            (V.Pick==1 ? TEXT("ОКЛИК    /    Вовремя"):TEXT("ОКЛИК    /    Мотор заглушил голос")):
            TEXT("СОСНЫ    /    Ангар"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в ангаре       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
