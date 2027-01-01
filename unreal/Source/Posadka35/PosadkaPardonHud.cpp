// №90. От стадиона к окну на Октябрьской площади.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaPardonGuide.h"
#include "PosadkaPardonRun.h"

void APosadkaHud::PardonDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaPardon;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=90) return;
    const auto& V=Mode.Motel.Pardon;
    const auto& O=Mode.PardonOrder;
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
        Label(TEXT("90    /    ЗВОНОК БЕЗ СИРЕН"),44,Top+22,17,Gold,454);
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
        Label(FString::Printf(TEXT("Октябрьская площадь    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        if (Utug!=Friend)
            Label(!Stopped ? TEXT("Остановись для передачи руля"):
                Friend ? TEXT("Tab    Передать руль Утюгу"):TEXT("Tab    Передать руль Царёву"),
                44,Top+81,18,Mint,405);
        else Label(!Park ? G.OnRoute ? TEXT("M    К Октябрьской площади"):TEXT("M    Вернись на маршрут"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить сцену"):TEXT("E    Ответить адвокату"),
            44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        const int Shore=X::Shore(B);
        Label(Mode.bPardonMissing ? TEXT("Проверь модели и повтори вход"):
            Shore==1 ? TEXT("На зеркале висит ошейник Рокко"):
            Shore==2 ? TEXT("Рокко всё ещё ждёт шкипера"):
            Shore==4 ? TEXT("Дежурный осветил трап. Оба на берегу"):
            TEXT("Шкипер и Рокко выбрались на берег"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            TEXT("I    Журнал глав"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Heard ? Mint:Gold);
    if (V.Now==P::Scan)
    {
        Label(TEXT("ЦАРЁВ    /    ЗАПИСЬ ЗВОНКА"),L,Y+18,16,Ice,465);
        Label(FString::Printf(TEXT("ФРАГМЕНТ    %d / 3"),V.Sample+1),L+578,Y+18,16,Gold,202);
        Label(V.Hint>0. && V.Sample==2 ? TEXT("Совпадение? Не думаю. Это звонок с перрона"):
            V.Hint>0. ? TEXT("Не совпало. Дослушай до третьего удара и попробуй снова"):
            TEXT("Узнал бой часов? Нажми E после третьего удара"),
            L,Y+46,19,V.Hint>0. ? Gold:Paper,780);
        // Три дорожки по три секунды. При повторе метка идёт с начала
        // выбранного отрывка. Нужный фрагмент заранее не выделяется.
        for (int I=0;I<3;++I)
            Box(L+260.f*I,Y+73,250,5,I==V.Sample ? Ice:Dim);
        const double U=std::fmod(V.T+1.e-6,X::Seconds)/X::Seconds;
        // Не подсказываем ответ наперёд. По мере звучания открываем
        // форму волны. После первого оборота оставляем её на экране.
        const int Seen=int(std::min(1.,V.T/X::Seconds)*V.Peaks.size());
        for (int I=0;I<Seen;++I)
        {
            const float Ht=V.Peaks[I]*10.f;
            if (Ht>0.f) Box(L+260.f*V.Sample+5+4.f*I,Y+72-Ht,3,6+2*Ht,Ice);
        }
        Box(L+260.f*V.Sample+250.f*float(U)-2,Y+62,4,26,Paper);
        Label(TEXT("1    Предыдущий        2    Следующий        3    Пропустить"),L,Y+99,16,Ice,780);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ЦАРЁВ    /    ПЕРЕДАЧА ДИСКА"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+18+I*27,18,Paper,780);
        Label(V.Heard ? TEXT("В записи адвоката слышны часы Гоши"):
            TEXT("Адвокат обещает помилование обоим"),L,Y+99,16,V.Heard ? Mint:Gold,780);
    }
    else if (V.Now==P::Pass)
    {
        Label(TEXT("ЦАРЁВ    /    У ОКНА"),L,Y+18,16,Ice,290);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L+322,Y+18,16,Dim,458);
        Label(TEXT("Удерживай E одну секунду, чтобы передать диск"),L,Y+46,20,Paper,780);
        Box(L,Y+71,770,8,Dim);
        if (V.Held>0.) Box(L,Y+71,770.f*float(V.Held),8,Mint);
        Label(TEXT("Tab    Изменить выбор"),L,Y+99,16,Ice,780);
    }
    else if (V.Now==P::Switch)
    {
        Label(TEXT("ОКТЯБРЬСКАЯ ПЛОЩАДЬ    /    ПЕНТХАУС"),L,Y+19,16,Ice,780);
        Label(TEXT("Tab    Переключиться на Утюга"),L,Y+55,22,Mint,780);
        Label(TEXT("Гоша забрал диск. Царёва задержали"),L,Y+91,17,Paper,780);
    }
    else if (V.Ready())
    {
        Label(TEXT("ПЕНТХАУС    /    ОБОИХ ЗАДЕРЖАЛИ"),L,Y+18,17,Gold,780);
        Label(V.Roma ? TEXT("Рома знает, куда увезли Утюга, и сообщит Дюше"):
            V.Pick==2 ? TEXT("Утюг так и не дождался звонка Царёва"):
            V.Heard ? TEXT("Утюг сохранил запись разговора с адвокатом"):
            TEXT("Утюг знал, что Царёв отдаст диск на площади"),L,Y+44,19,Paper,784);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Pick)),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Ilya ? TEXT("ИЛЬЯ ЧЕРЕМНЫХ"):
            Cue.Actor==X::Voice::Gosha ? TEXT("ГОША"):Cue.Actor==X::Voice::Officer ? TEXT("ПОЛИЦИЯ"):
            TEXT("ЦАРЁВ"),L,Y+30,16,Gold,185);
        Label(UTF8_TO_TCHAR(Cue.Text),L+195,Y+30,19,Paper,586);
        Label(V.Now==P::Call && V.Part()>0 ? TEXT("ЗВОНОК АДВОКАТА"):
            V.Now==P::Clue ? TEXT("ЗАПИСЬ ЗВОНКА"):
            V.Now==P::Message ? V.Pick==1 ? TEXT("ЗВОНОК УТЮГУ"):TEXT("ГОЛОСОВОЕ СООБЩЕНИЕ"):
            V.Now==P::Raid ? TEXT("ПЕНТХАУС"):TEXT("ОКТЯБРЬСКАЯ ПЛОЩАДЬ"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
