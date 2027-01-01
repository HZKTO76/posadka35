// №88. И дорожный указатель, и карта ведут в карман у ворот стадиона.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaRotorGuide.h"
#include "PosadkaRotorRun.h"

void APosadkaHud::RotorDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaRotor;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=88) return;
    const auto& V=Mode.Motel.Rotor;
    const auto& O=Mode.RotorOrder;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x10161e),Gold=Color(0xf4c88a);
    const auto Dim=Color(0xa7bbc8),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (!V.Active())
    {
        Box(26,Top,495,Warn ? 195.f:169.f,Ink);
        Label(TEXT("88    /    ВЕРТУШКА"),44,Top+22,17,Gold,454);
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
        const auto G=X::Guide(X0,Y0,F.X,F.Y);
        const bool Park=X::Distance(X0,Y0)<=X::Radius;
        const bool Stopped=Mode.CanPassKey(),Utug=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Поле у стадиона    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        Label(Utug ? Stopped ? TEXT("Tab    Передать руль Царёву"):TEXT("Остановись и передай руль Царёву"):
            !Park ? G.OnRoute ? TEXT("M    К воротам стадиона"):TEXT("M    Вернись на маршрут"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить полёт"):TEXT("E    На поле к вертолёту"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bRotorMissing ? TEXT("Проверь модели и повтори вход"):
            B.Extra(87) ? TEXT("Рокко откликается на два свистка"):
            B.First(87) ? TEXT("Рокко узнал голос Царёва на демо"):
            TEXT("Рокко ещё не успокоился после салюта"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            TEXT("Забери Утюга и Рокко у ворот"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Locked() ? Mint:Gold);
    if (V.Now==P::Hover)
    {
        // Trim после отпускания гасит скорость как exp(-4t). Второй маркер
        // показывает место остановки с учётом выбега и границ сцены.
        const double Stop=std::clamp(V.Offset+.25*V.Speed,-X::Reach,X::Reach);
        const auto At=[&](double M){return L+390.f+380.f*float(M/X::Reach);};
        Label(TEXT("КУБЕНА    /    1    Влево      2    Вправо"),L,Y+18,16,Ice,418);
        Label(FString::Printf(TEXT("Створ ±%.2f м       %.2f / %.2f с"),X::Margin,V.Steady,X::Hold),
            L+430,Y+18,16,V.Locked() ? Mint:Paper,350);
        Label(V.Locked() ? TEXT("Створ удержан. E    Выйти на связь с Ромой"):
            V.Hint>0. ? TEXT("Рано. Совмести метку со створом и отпусти обе клавиши"):
            Stop>X::Margin ? TEXT("Удерживай 1, пока голубая метка не войдёт в створ"):
            Stop<-X::Margin ? TEXT("Удерживай 2, пока голубая метка не войдёт в створ"):
            TEXT("Отпусти обе клавиши и дождись остановки в створе"),
            L,Y+45,19,V.Locked() ? Mint:V.Hint>0. ? Gold:Paper,780);
        Box(L+10,Y+73,760,4,Dim);
        Box(At(-X::Margin),Y+69,At(X::Margin)-At(-X::Margin),12,V.Locked() ? Mint:Gold);
        Box(At(V.Offset)-2,Y+62,4,23,Paper);
        Box(At(Stop)-5,Y+85,10,6,Ice);
        Label(FString::Printf(TEXT("Борт    %+.2f м"),V.Offset),L,Y+99,16,Paper,275);
        Label(FString::Printf(TEXT("С учётом выбега    %+.2f м"),Stop),L+482,Y+99,16,Ice,298);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ЦАРЁВ    /    ВТОРОЙ КАТЕР ЗАГЛОХ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+18+I*27,18,Paper,476);
        Label(TEXT("Дождаться второго катера"),L+490,Y+45,16,Dim,290);
        Label(TEXT("Уйти под берег сейчас"),L+490,Y+72,16,Dim,290);
        Label(TEXT("Решение повлияет на встречу у пристани"),L,Y+99,16,Gold,780);
    }
    else if (V.Ready())
    {
        Label(V.Smooth ? TEXT("КУБЕНА    /    ТОЧНО В СТВОРЕ"):TEXT("КУБЕНА    /    СВЯЗЬ УСТАНОВЛЕНА"),
            L,Y+18,17,Gold,780);
        Label(V.Pick==1 ? TEXT("Второй катер завёлся. Рома идёт за вами"):
            TEXT("Царёв уводит вертолёт под берег, не дожидаясь катера"),L,Y+44,19,Paper,784);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            TEXT("РОМА"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Roma ? TEXT("ПО РАЦИИ"):
            V.Now==P::Entry ? Cue.Actor==X::Voice::Utug ? TEXT("ПО ТЕЛЕФОНУ"):TEXT("НА ПОЛЕ"):
            TEXT("В КАБИНЕ"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
