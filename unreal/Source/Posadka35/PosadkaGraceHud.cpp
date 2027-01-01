// №85. Выезд от моста к башне. Окно остановки магнитофона зависит от способа поиска.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaGraceRun.h"

void APosadkaHud::GraceDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaGrace;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=85) return;
    const auto& V=Mode.Motel.Grace;
    const auto& O=Mode.GraceOrder;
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
        Label(TEXT("85    /    БАРСКАЯ МИЛОСТЬ"),44,Top+22,17,Gold,454);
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
        const bool Stopped=Mode.CanPassKey(),Partner=Mode.Story.Lead==PosadkaStory::Hero::Utyug;
        Label(FString::Printf(TEXT("Башня у «Севера»    /    %.1f м"),G.Metres),44,Top+51,18,Paper,403);
        if (!Park && G.Reverse)
            Label(G.BackMetres<.15 ? FString(TEXT("Остановись перед поворотом")):
                FString::Printf(TEXT("Сдай назад    ·    %.1f м"),G.BackMetres),44,Top+81,18,Gold,405);
        else Label(!Park ? G.OnRoute ? TEXT("M    На Советскую"):TEXT("M    Вернись на маршрут"):
            Partner ? Stopped ? TEXT("Tab    Передать руль Царёву"):TEXT("Остановись и передай руль Царёву"):
            !Stopped ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Продолжить разговор"):TEXT("E    Подняться в пентхаус"),44,Top+81,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        const bool Seam=G.OnRoute && X::ApproachSeam(X0,Y0,F.X,F.Y);
        const bool Fast=Seam && Mode.Car->GetVelocity().Size()*.036>22.5;
        Label(Mode.bGraceMissing ? TEXT("Проверь модели героев и повтори вход"):
            Seam ? (Fast ? TEXT("Стык на Ворошилова. Сбавь до 22 км/ч"):TEXT("Стык на Ворошилова. До 22 км/ч")):
            G.Reverse ? TEXT("Проверь, свободно ли сзади"):
            O.Heard ? O.Matched ? TEXT("На ленте есть голос Гоши"):TEXT("Лента пустая"):
            Park ? TEXT("Царёв спросит Гошу об условиях"):
            TEXT("Стоянка у гостиницы на Советской"),44,Top+114,17,Fast ? Gold:Paper,454);
        Label(O.Active() ? Stopped ? TEXT("Backspace    Начать заново"):TEXT("Для сброса останови машину"):
            B.PortWitness ? TEXT("Дежурный с причала слышал договор"):
            B.First(84) ? TEXT("Утюг записал признание Бати"):
            TEXT("Слово против слова. Едем к Гоше"),44,Top+143,16,Dim,454);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-124.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    if (V.Now==P::Listen)
    {
        const auto At=[&](double T){return L+766.f*float(T/X::ListenSeconds);};
        const auto A=At(V.First()),Z=At(V.Last());
        Label(V.Retried ? TEXT("ВТОРАЯ ПОПЫТКА    /    ПРАВАЯ КАТУШКА"):
            V.Repeated ? TEXT("ПОВТОР    /    ПРАВАЯ КАТУШКА"):
            TEXT("ЦАРЁВ    /    ПРАВАЯ КАТУШКА"),L,Y+19,16,Dim,780);
        Label(V.Matched ? TEXT("Есть. Слушай, Утюг"):
            V.Window() ? TEXT("E    Стоп! Метка у стрелки"):
            V.CanRetry() ? TEXT("Мимо. Tab    Перемотать ещё раз"):
            V.Hit>=0. || V.T+1.e-6>=V.Last() ? TEXT("Мимо. Слышен только шум ленты"):
            V.Early>0. ? TEXT("Рано. Дождись жёлтой метки"):
            TEXT("Нажми E, когда жёлтая метка дойдёт до стрелки"),L,Y+49,21,V.Matched || V.Window() ? Mint:Paper,780);
        Box(L,Y+87,A-L,4,Dim);
        Box(A,Y+83,Z-A,12,Gold);
        Box(Z,Y+87,At(X::ListenSeconds)-Z,4,Dim);
        if (V.Hit>=0.) Box(At(V.Hit)-3,Y+70,6,9,V.Matched ? Mint:Ice);
        Box(At(V.Hit>=0. ? V.Hit:V.T)-1,Y+74,2,29,V.Matched || V.Window() ? Mint:Paper);
    }
    else if (V.Now==P::Choice)
    {
        const auto Menu=B.OptionsNow();
        Label(TEXT("ЦАРЁВ    /    КАК ПРОВЕРИТЬ ГОШУ"),L,Y+18,16,Ice,780);
        for (int I=1;I<=Menu.Count();++I)
            Label(FString::Printf(TEXT("%d    %s"),I,UTF8_TO_TCHAR(Menu.Label(I))),
                L,Y+18+I*26,18,Paper,780);
    }
    else if (V.Ready())
    {
        Label(V.Matched ? TEXT("НА ПЛЁНКЕ    /    ГОША ХОЧЕТ ОСТАВИТЬ УТЮГА У СЕБЯ"):
            TEXT("ПЛЁНКА    /    ГОЛОСА НЕ РАЗОБРАТЬ"),L,Y+18,17,Gold,780);
        Label(TEXT("Гоша обещал снять розыск с обоих в обмен на груз"),L,Y+44,19,Paper,784);
        Label(V.Matched ? TEXT("Передай Роме ключи и предупреди его о Гоше"):
            TEXT("На крыше кто-то есть"),L,Y+70,17,Ice,784);
        Label(TEXT("E    Подтвердить       Tab    Изменить выбор"),L,Y+97,18,Mint,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):Cue.Actor==X::Voice::Tsarev ? TEXT("ЦАРЁВ"):
            Cue.Actor==X::Voice::Batya ? TEXT("БАТЯ"):TEXT("ГОША"),L,Y+30,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+30,19,Paper,638);
        Label(V.Now==P::After && V.Matched && V.Part()==0 ? TEXT("ЗАПИСЬ НА ЛЕНТЕ"):
            TEXT("ПЕНТХАУС ГОШИ"),L,Y+74,16,Dim,780);
    }
    Label(TEXT("R    Повторить с начала       Backspace    Пауза"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
