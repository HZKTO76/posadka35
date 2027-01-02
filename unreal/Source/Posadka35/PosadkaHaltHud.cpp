#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHaltRun.h"
#include "PosadkaHaltSound.h"

void APosadkaHud::HaltDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaHalt;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=79) return;
    const auto& V=Mode.Motel.Halt;
    const auto& O=Mode.HaltOrder;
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
        Label(TEXT("79    /    НИЧЕГО НЕ СКАЗАЛ"),44,Top+22,17,Gold,454);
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
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const double Distance=X::Distance(.01*At.X,.01*At.Y);
        const bool Park=Distance<=X::Radius,Stopped=Mode.CanPassKey();
        Label(FString::Printf(TEXT("Седьмая будка    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        Label(Park ? !Stopped ? TEXT("Останови Читырку"):
            O.Done ? TEXT("E    Вернуться к Антону"):TEXT("E    Войти в будку"):
            G.OnRoute ? TEXT("M    Карта пути к переезду"):TEXT("M    Вернись на маршрут"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        const bool Call=B.RailMark && !O.Active() && Distance>=X::CallDistance;
        if (Call && !Mode.bHaltMissing)
        {
            Label(Stopped ? TEXT("3    Вызвать врача и остаться с Антоном"):
                TEXT("Остановись, чтобы вызвать врача с дороги"),44,Top+114,17,Stopped ? Mint:Paper,454);
            Label(FString::Printf(TEXT("Звони, пока до будки не меньше %.0f м"),X::CallDistance),
                44,Top+143,16,Dim,454);
            return;
        }
        Label(Mode.bHaltMissing ? TEXT("Проверь модели героев и повтори вход"):
            V.Speaker.Active() ? (V.Speaker.Answered() ? TEXT("Громкая связь    /    Вызов принят"):
                TEXT("Громкая связь    /    Вызываю врача")):
            O.Called ? TEXT("Врач уже в пути"):O.Done ? TEXT("Антона уже подняли на койку"):
            Park ? TEXT("Поднимите Антона вместе"):TEXT("Пустораменская. За путями направо"),
            44,Top+114,17,Paper,454);
        Label(O.Active() ? !Stopped ? TEXT("Для сброса останови машину"):
            O.Called ? TEXT("Backspace    Сбросить звонок и начать заново"):
            TEXT("Backspace    Начать заново"):
            Stopped ? TEXT("Tab    Передать руль напарнику"):TEXT("Сменить водителя можно на стоянке"),
            44,Top+143,16,Dim,454);
        return;
    }

    // В паузе не перекрываем руки Антона ни кнопками, ни подсказкой
    // до второго прикосновения. Момент берём из той же дорожки, что звук.
    if (V.Now==P::Listen)
    {
        if (V.Pick==3 && V.T*1000.+.001>=X::Foley::SecondTapMs)
            Label(TEXT("Два удара в ладонь"),W*.5f,H-46,18,Paper,420,true);
        return;
    }
    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-120.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Lift)
    {
        const auto At=[&](double T){return L+766.f*float(T/X::LiftSeconds);};
        const auto A=At(X::Take::FirstGap),Z=At(X::Take::LastGap);
        const bool Late=V.T+1.e-6>=X::Take::LastGap;
        Label(V.Repeated ? TEXT("ПОВТОР    /    ПОДЪЁМ"):TEXT("ПОДНИМИТЕ АНТОНА ВМЕСТЕ"),
            L,Y+19,16,Dim,780);
        Label(V.Caught ? TEXT("Держите вместе"):
            V.Window() ? TEXT("E    Поднять на выдохе"):
            Late ? TEXT("Утюг подхватил Антона"):
            V.Early>0. ? TEXT("Рано. Нажми E ещё раз на выдохе"):
            TEXT("На выдохе нажми E"),L,Y+49,21,V.Caught || V.Window() ? Mint:Paper,780);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,V.Window() || V.Caught ? Mint:Gold);
        Box(Z,Y+87,At(X::LiftSeconds)-Z,4,Dim);
        if (V.Caught && V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,Mint);
        Box(At(V.T)-1,Y+74,2,29,Paper);
    }
    else if (V.Now==P::Choice)
    {
        // Третья возможность была только в дороге.
        const auto Menu=B.OptionsNow();
        Label(TEXT("АНТОН НА КОЙКЕ"),L,Y+21,16,Ice,780);
        for (int I=1;I<=2;++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+21+I*32,19,Paper,782);
    }
    else if (V.Ready())
    {
        Label(TEXT("ПЕРВЫЙ ПОКАЗ    /    МЕСТО 2"),L,Y+18,17,Gold,780);
        Label(V.Called ? TEXT("Антон дважды стукнул в ладонь Утюга"):
            V.Pick==1 ? TEXT("Врач вернул Царёву билет Антона"):
            TEXT("Друзья остались с Антоном до конца"),L,Y+44,19,Paper,784);
        Label(V.Caught ? TEXT("Корешок цел. В аппаратную можно пройти вдвоём"):
            TEXT("Корешок порван. Вдвоём в аппаратную не пустят"),L,Y+70,17,Ice,784);
        Label(V.Called ? TEXT("E    Подтвердить"):
            TEXT("E    Подтвердить       Tab    Вернуться к выбору"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(TEXT("ПУТЕВАЯ БУДКА    /    № 7"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
