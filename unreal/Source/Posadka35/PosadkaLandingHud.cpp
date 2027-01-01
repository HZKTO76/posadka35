// №89. И дорожный указатель, и карта ведут в карман у ворот стадиона.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaLandingGuide.h"
#include "PosadkaLandingRun.h"

void APosadkaHud::LandingDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaLanding;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=89) return;
    const auto& V=Mode.Motel.Landing;
    const auto& O=Mode.LandingOrder;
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
        Label(TEXT("89    /    СОБАЧИЙ СЛУХ"),44,Top+22,17,Gold,454);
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
        const bool Friend=O.WantsFriend();
        Label(FString::Printf(TEXT("Стоянка у стадиона    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        if (Utug!=Friend)
            Label(!Stopped ? TEXT("Остановись для передачи руля"):
                Friend ? TEXT("Tab    Передать руль Утюгу"):TEXT("Tab    Передать руль Царёву"),
                44,Top+81,18,Mint,405);
        else Label(!Park ? G.OnRoute ? TEXT("M    К воротам стадиона"):TEXT("M    Вернись на маршрут"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить на пристани"):TEXT("E    На речную пристань"),
            44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bLandingMissing ? TEXT("Проверь модели и повтори вход"):
            B.Extra(87) ? TEXT("Рокко откликается на два свистка"):
            B.First(87) ? TEXT("Рокко помнит голос Царёва"):
            B.First(88) ? TEXT("Второй катер идёт за вами"):
            B.PortWitness ? TEXT("Дежурный с третьего причала на связи"):
            TEXT("Рокко всё ещё боится громких звуков"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            TEXT("Иди за Рокко до груза"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    const bool Ready=(V.Now==P::Trail && V.AtCargo()) || (V.Now==P::Aim && V.Window());
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,Ready ? Mint:Gold);
    if (V.Now==P::Trail)
    {
        Label(TEXT("УТЮГ    /    ИДИ ЗА РОККО"),L,Y+18,16,Ice,390);
        Label(TEXT("1    Вперёд       2    Назад"),L+490,Y+18,16,Paper,290);
        Label(V.AtCargo() ? TEXT("E    Осмотреть груз"):
            V.Hint>0. ? TEXT("Рано. Остановись у груза на жёлтой отметке"):
            V.Metres<X::Cargo-X::Margin ? TEXT("Удерживай 1, пока не дойдёшь до жёлтой отметки"):
            V.Metres>X::Cargo+X::Margin ? TEXT("Прошёл мимо. Удерживай 2, чтобы вернуться"):
            TEXT("Отпусти клавиши и остановись у груза"),
            L,Y+46,19,Ready ? Mint:V.Hint>0. ? Gold:Paper,780);
        const auto At=[&](double M){return L+10.f+760.f*float(M/X::Reach);};
        Box(L+10,Y+73,760,4,Dim);
        Box(At(X::Cargo-X::Margin),Y+69,At(X::Cargo+X::Margin)-At(X::Cargo-X::Margin),12,Ready ? Mint:Gold);
        Box(At(V.Metres)-2,Y+62,4,26,Paper);
        Label(FString::Printf(TEXT("Утюг    %.2f м       Скорость    %.2f м/с"),V.Metres,std::abs(V.Speed)),
            L,Y+99,16,Paper,460);
        Label(FString::Printf(TEXT("Груз    %.1f м"),X::Cargo),L+580,Y+99,16,Ready ? Mint:Gold,200);
    }
    else if (V.Now==P::Signal)
    {
        Label(TEXT("УТЮГ    /    СИГНАЛ С ПРИЧАЛА"),L,Y+19,16,Ice,780);
        Label(TEXT("Tab    Переключиться на Царёва"),L,Y+55,22,Mint,780);
        Label(TEXT("Двое погибли. Шкипер и Рокко в воде"),L,Y+91,17,Paper,780);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ЦАРЁВ    /    КОМУ БРОСИТЬ КРУГ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+18+I*26,18,Paper,494);
        Label(V.Radio() ? TEXT("Дежурный на связи"):
            V.Signal==3 ? TEXT("Рокко узнаёт два свистка"):
            V.Signal==1 ? TEXT("Пёс узнаёт голос Царёва"):
            V.Crew ? TEXT("Второй катер рядом"):TEXT("Помощи с берега нет"),L+508,Y+44,16,Gold,272);
        if (V.Crew && V.Signal!=2) Label(TEXT("Второй катер рядом"),L+508,Y+70,16,Dim,272);
    }
    else if (V.Now==P::Aim)
    {
        Label(TEXT("ЦАРЁВ    /    СПАСАТЕЛЬНЫЙ КРУГ"),L,Y+18,16,Ice,396);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L+408,Y+18,16,Dim,372);
        Label(V.Window() ? TEXT("E    Бросить круг сейчас!"):
            V.Hint>0. ? TEXT("Мимо. Дождись следующей волны и попробуй ещё раз"):
            TEXT("Нажми E, когда бегунок войдёт в жёлтую зону"),
            L,Y+46,20,Ready ? Mint:V.Hint>0. ? Gold:Paper,780);
        const auto At=[&](double T){return L+10.f+760.f*float(T/X::Seconds);};
        Box(L+10,Y+73,760,4,Dim);
        Box(At(X::Open),Y+69,At(X::Close)-At(X::Open),12,Ready ? Mint:Gold);
        Box(At(V.Cycle())-2,Y+62,4,26,Paper);
        Label(TEXT("Tab    Изменить выбор"),L,Y+99,16,Ice,780);
    }
    else if (V.Ready())
    {
        Label(TEXT("РЕЧНАЯ ПРИСТАНЬ    /    ГРУЗ У КОМАНДЫ"),L,Y+18,17,Gold,780);
        Label(V.Pick==1 ? TEXT("Шкипер в больнице. На зеркале висит ошейник Рокко"):
            V.Pick==2 ? TEXT("Рокко ждёт шкипера у воды до самого утра"):
            V.Radio() ? TEXT("Дежурный осветил трап. Оба на берегу"):
            TEXT("Шкипер и Рокко вместе вернулись на берег"),L,Y+44,19,Paper,784);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):TEXT("ЦАРЁВ"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(V.Now==P::Entry ? TEXT("РЕЧНАЯ ПРИСТАНЬ"):V.Now==P::Found ? TEXT("НАСТИЛ У ГРУЗА"):
            V.Now==P::Distress ? TEXT("ЧЕЛОВЕК В ВОДЕ"):TEXT("У ТРАПА"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
