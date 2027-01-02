#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaSilenceRun.h"
#include "PosadkaSilenceSound.h"

void APosadkaHud::SilenceDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaSilence;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=76) return;
    const auto& V=Mode.Motel.Silence;
    const auto& O=Mode.SilenceOrder;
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
        Label(TEXT("76    /    ТИШИНА В ЭФИРЕ"),44,Top+22,17,Gold,454);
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
        Label(FString::Printf(TEXT("Гараж БПАН    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться за пульт"):TEXT("E    Встать за пульт"):
            G.OnRoute ? TEXT("M    Карта пути к гаражу"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bSilenceMissing ? TEXT("Проверь модели героев и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            B.First(74) ? TEXT("Утюг ждёт у пульта"):TEXT("Помоги Утюгу снять куртку"),44,Top+124,16,Dim,451);
        return;
    }

    const bool Listening=V.Now==P::Listen,OnMotor=V.Monitor==V.Motor;
    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,Listening && OnMotor ? Mint:Gold);
    if (Listening)
    {
        // Дублируем оба источника текстом. Импульсы светодиода и звук берут
        // одно и то же время от смены дорожки, даже если звук отключён.
        const auto Dark=Color(0x263544);
        for (int Track=1;Track<=2;++Track)
        {
            const bool Selected=V.Monitor==Track,Motor=V.Motor==Track;
            const bool Lit=Selected && (Motor || X::Foley::Keys(int(V.T*1000.+1.e-6)));
            const float At=L+(Track-1)*399.f;
            Box(At,Y+10,381,33,Selected ? Dark:Ink);
            Box(At+9,Y+21,Lit ? 16.f:10.f,10,Lit ? Mint:Dim);
            Label(FString::Printf(TEXT("%d    %s"),Track,Motor ? TEXT("Гул мотора"):TEXT("Стук ключей")),
                At+36,Y+26,17,Selected ? Paper:Dim,202);
            if (Selected) Label(TEXT("В наушниках"),At+251,Y+26,15,Ice,124);
        }
        // Успеть попасть в такт можно и после ошибки с E. Показываем все 370 мс.
        const bool WrongTrack=V.Warning>0. && !V.MarkWindow();
        Label(WrongTrack ? TEXT("Ключи оставь. Приглуши мотор"):
            !V.Monitor ? TEXT("Выбери дорожку в наушниках") :
            OnMotor ? TEXT("Удерживай E, пока гул не стихнет"):
            V.Marked ? TEXT("Третий удар отмечен. Переключись на мотор"):
            V.MarkWindow() ? TEXT("3    Запомнить удар сейчас"):
            V.Miss>0. ? TEXT("Мимо. Ещё круг или переключись на мотор"):
            TEXT("3    Отметить третий удар или перейти на мотор"),
            L,Y+64,18,WrongTrack ? Gold:V.MarkWindow() ? Mint:Paper,564);
        Label(FString::Printf(TEXT("Мотор    %.0f %%"),100.*(1.-V.Fade)),L+624,Y+64,17,Ice,160);
        Box(L,Y+91,780,4,Dim);
        Box(L+780.f*float(1.-V.Fade)-5,Y+83,10,20,OnMotor ? Mint:Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Options=B.OptionsNow();
        const bool Both=B.BothTakes();
        for (int I=1;I<=Options.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Options.Label(I))),
                L,Y+(Both ? 10+(I-1)*27:21+(I-1)*34),18,I==3 ? Ice:Paper,783);
        if (Both) Label(TEXT("E    Передать отцу последние слова сына наедине"),L,Y+91,18,Mint,783);
    }
    else if (V.Ready())
    {
        Label(!V.Marked ? TEXT("Запись Бпанчика"):
            V.Pick==2 ? TEXT("Запись сняли с эфира"):
            TEXT("Отец Бпанчика узнал стук ключей"),L,Y+20,19,Gold,783);
        Label(V.Pick==1 ? TEXT("Мама Бпанчика разрешила оставить голос в треке"):
            V.Pick==2 ? TEXT("Отец попросил убрать запись. Утюг выключил колонки"):
            V.MixWithFather() ? TEXT("Отец запишет концовку трека вместе с вами"):
            TEXT("Царёв передал отцу последние слова сына наедине"),L,Y+54,18,Ice,783);
        Label(TEXT("E    Подтвердить       Tab    Вернуться к выбору"),L,Y+88,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::None ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ?
            TEXT("УТЮГ"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(V.Now==P::Entry ? TEXT("ГАРАЖ БПАН    /    Две дорожки с показа"):
            V.Now==P::Quiet ? TEXT("ГАРАЖ БПАН    /    Стук ключей"):
            TEXT("ГАРАЖ БПАН    /    В память о Бпанчике"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в гараже       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
