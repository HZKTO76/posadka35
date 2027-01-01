// №87. И дорожный указатель, и карта ведут в карман у ворот стадиона.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaRoccoRoad.h"
#include "PosadkaRoccoRun.h"

void APosadkaHud::RoccoDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaRocco;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=87) return;
    const auto& V=Mode.Motel.Rocco;
    const auto& O=Mode.RoccoOrder;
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
        Label(TEXT("87    /    РОККО, КО МНЕ"),44,Top+22,17,Gold,454);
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
        Label(FString::Printf(TEXT("Показ у стадиона    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        Label(!Utug ? Stopped ? TEXT("Tab    Передать руль Утюгу"):TEXT("Остановись и передай руль Утюгу"):
            !Park ? G.OnRoute ? TEXT("M    К воротам стадиона"):TEXT("M    Вернись на маршрут"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить с Рокко"):TEXT("E    Подойти к Рокко"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bRoccoMissing ? TEXT("Проверь модели и повтори вход"):
            B.Extra(86) ? TEXT("Рома вернулся к башне за Утюгом"):
            B.First(86) ? TEXT("У башни Рома вернул Утюгу Читырку"):
            TEXT("Ключи остались у друзей"),44,Top+114,17,Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            B.RoofSignal ? TEXT("Утюг помнит два свистка с крыши"):
            TEXT("Рокко боится салюта"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        Label(V.Retried ? TEXT("ВТОРАЯ ПОПЫТКА    /    РОККО"):
            V.Repeated ? TEXT("ПОВТОР    /    РОККО"):TEXT("УТЮГ    /    МЕЖДУ ЗАЛПАМИ"),L,Y+19,16,Dim,540);
        Label(V.Pair() ? V.Again() ? TEXT("СВИСТОК    2 / 2"):TEXT("СВИСТОК    1 / 2"):
            V.Pick==1 ? TEXT("СТАРОЕ ДЕМО"):TEXT("КАРАБИН"),L+580,Y+19,16,Ice,198);
        Label(V.Matched ? V.Pair() ? TEXT("Рокко услышал оба свистка"):
                V.Pick==1 ? TEXT("Рокко узнал голос Царёва"):TEXT("Поводок пристёгнут"):
            V.Failed() ? !V.Retried ? TEXT("Мимо. Tab    Попробовать ещё раз"):TEXT("Рокко побежал к выходу"):
            V.Window() ? V.Pair() ? V.Again() ? TEXT("E    Второй свисток!"):TEXT("E    Первый свисток!"):
                V.Pick==1 ? TEXT("E    Останови плёнку!"):TEXT("E    Пристегни поводок!"):
            V.Early>0. ? TEXT("Рано. Дождись метки"):
            V.Pair() ? V.Again() ? TEXT("Ещё раз нажми E на второй метке"):TEXT("На каждой из двух меток нажми E"):
            TEXT("Нажми E на жёлтой метке между залпами"),L,Y+49,21,V.Matched || V.Window() ? Mint:Paper,780);

        // Обе паузы видны с самого начала. Первая отметка остаётся на шкале,
        // пока курсор идёт ко второй. На промахе не обещаем второй свисток.
        const auto At=[&](double T){return L+770.f*float(T/X::ListenSeconds);};
        Box(L,Y+87,770,4,Dim);
        for (int I=0;I<(V.Pair() ? 2:1);++I)
        {
            auto Beat=V;
            Beat.Hit=I ? 0.:-1.;
            const float A=At(Beat.First()),Z=At(Beat.Last());
            const double Hit=I ? V.Second:V.Hit;
            const bool Current=V.Window() && V.Again()==bool(I);
            Box(A,Y+83,Z-A,12,Hit>=0. || Current ? Mint:V.Failed() ? Dim:Gold);
            if (Hit>=0.) Box(At(Hit)-3,Y+70,6,9,Mint);
        }
        const double Mark=V.Matched ? V.Pair() ? V.Second:V.Hit:V.T;
        Box(At(Mark)-1,Y+74,2,29,V.Matched || V.Window() ? Mint:Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("УТЮГ    /    КАК УВЕСТИ РОККО С ПОКАЗА"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),L,Y+18+I*26,18,Paper,546);
        Label(TEXT("Старое демо"),L+568,Y+44,16,Dim,212);
        Label(TEXT("Карабин"),L+568,Y+70,16,Dim,212);
        if (Menu.Count()==3) Label(TEXT("Два свистка"),L+568,Y+96,16,Dim,212);
    }
    else if (V.Ready())
    {
        Label(!V.Matched ? TEXT("РОККО    /    У ВЫХОДА"):V.Pair() ? TEXT("РОККО    /    НА СИДЕНЬЕ"):
            V.Pick==1 ? TEXT("РОККО    /    РЯДОМ С УТЮГОМ"):TEXT("РОККО    /    НА ПОВОДКЕ"),L,Y+18,17,Gold,780);
        Label(!V.Matched ? TEXT("Рокко испугался салюта. Утюг поспешил за ним"):
            V.Pair() ? TEXT("На второй свисток Рокко сам прыгнул в машину"):
            V.Pick==1 ? TEXT("Рокко узнал голос Царёва на старом демо"):
            TEXT("Утюг пристегнул поводок и повёл Рокко к воротам"),L,Y+44,19,Paper,784);
        Label(UTF8_TO_TCHAR(B.OptionsNow().Label(V.Result())),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            TEXT("РОМА"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(Cue.Actor==X::Voice::Utug ? TEXT("У ВОРОТ СТАДИОНА"):
            V.Now==P::Source && V.Pick==1 && V.Part()==2 ? TEXT("СТАРОЕ ДЕМО"):
            TEXT("ПО ТЕЛЕФОНУ"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
