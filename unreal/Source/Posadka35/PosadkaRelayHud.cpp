#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaRelayRun.h"

void APosadkaHud::RelayDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaRelay;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=71) return;
    const auto& V=Mode.Motel.Relay;
    const auto& O=Mode.RelayOrder;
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
        Label(TEXT("71    /    СЛИШКОМ ГРОМКО"),44,Top+22,17,Gold,454);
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
        Label(FString::Printf(TEXT("Проходная «Сосен»    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться к пульту"):TEXT("E    Войти в проходную"):
            G.OnRoute ? TEXT("M    Карта аэродрома"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bRelayMissing ? TEXT("Проверь обоих героев и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            G.Metres>570. ? TEXT("Развернись налево и выезжай по ряду"):TEXT("Проверь связь с Утюгом у ангара"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Dial)
    {
        Label(TEXT("ЦАРЁВ    /    Поймай два стука Утюга"),L,Y+20,19,Gold,783);
        Label(TEXT("1    Боксы               2    Перрон               3    Склад"),L,Y+54,18,Paper,783);
        Label(V.Code==1 ? TEXT("Утюг кивнул на боксы"):V.Code==2 ?
            TEXT("Слышно, как на перроне заводят мотор"):TEXT("Утюг показал на ворота склада"),L,Y+88,17,Ice,783);
    }
    else if (V.Now==P::Listen)
    {
        const bool Clear=V.Band==V.Code;
        Label(V.Auto ? TEXT("Утюг настраивает приёмник"):!Clear ? TEXT("E    Прервать приём помех"):
            V.Window() ? TEXT("E    Ответить сейчас"):
            TEXT("E    Подтвердить связь после двух стуков"),L,Y+20,19,V.Window() ? Mint:Paper,783);
        Box(L,Y+55,780,4,Dim);
        if (Clear)
        {
            for (float Mark:{1.f,1.4f})
                Box(L+Mark*260.f-2,Y+48,4,18,V.T+1.e-6>=Mark ? Ice:Dim);
            Box(L+416,Y+50,104,14,Mint);
        }
        Box(L+float(V.T)*260.f-2,Y+43,4,28,Paper);
        Label(!Clear ? (V.Band<V.Code ? TEXT("Помехи    /    Попробуй канал выше"):TEXT("Помехи    /    Попробуй канал ниже")):
            V.T>=1.4-1.e-6 ? TEXT("Два стука    /    Утюг на связи"):V.T>=1.-1.e-6 ?
                TEXT("Один стук"):TEXT("Слушай эфир"),L,Y+89,17,Ice,783);
    }
    else if (V.CanRetry())
    {
        Label(TEXT("Ответ не прошёл"),L,Y+20,19,Gold,783);
        Label(TEXT("E    Выбрать канал ещё раз"),L,Y+54,18,Paper,783);
        Label(TEXT("Tab    Попросить Утюга настроить связь"),L,Y+88,17,Ice,783);
    }
    else if (V.Now==P::Choose)
    {
        Label(TEXT("АНТОН    /    Утюг, летишь со мной"),L,Y+20,19,Gold,783);
        Label(TEXT("1    Перебить и самому поговорить с Антоном"),L,Y+54,18,Paper,783);
        Label(TEXT("2    Дать другу ответить и записать пробу Бпанчика"),L,Y+88,18,Paper,783);
    }
    else if (V.Ready())
    {
        Label(V.Pick==1 ? TEXT("ЦАРЁВ    /    Антон вышел из эфира"):TEXT("УТЮГ    /    Первый дубль записан"),L,Y+20,19,Gold,783);
        Label(V.Stub ? TEXT("Утюг узнал номер рейса по талону"):V.Assisted ?
            TEXT("Утюг передал канал диспетчеру"):TEXT("Царёв запомнил канал для оклика"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Сменить решение"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Anton ? TEXT("АНТОН"):
            Cue.Actor==X::Voice::Bpanchik ? TEXT("БПАНЧИК"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(Cue.Actor==X::Voice::Anton || Cue.Actor==X::Voice::Bpanchik ?
            TEXT("РАЦИЯ    /    Ангар"):V.Now==P::Answer && V.Pick==2 ?
            TEXT("ИДЁТ ЗАПИСЬ    /    Телефон Утюга"):TEXT("СОСНЫ    /    Проходная"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в проходной       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
