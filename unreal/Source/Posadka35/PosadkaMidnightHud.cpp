#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaMidnightRun.h"

void APosadkaHud::MidnightDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaMidnight;
    using P=X::Phase;
    const auto& B=Mode.Chapters.Book;
    if (B.Page!=70) return;
    const auto& V=Mode.Motel.Midnight;
    const auto& O=Mode.MidnightOrder;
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
        Label(TEXT("70    /    ЗАЯВКИ ДО ПОЛУНОЧИ"),44,Top+22,17,Gold,454);
        if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
        const bool Tsarev=Mode.Story.Lead==PosadkaStory::Hero::Tsarev;
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker) || Tsarev!=O.Tsarev)
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
                Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                IsValid(Mode.Walker) ? TEXT("Вернись за руль Читырки"):
                O.Tsarev ? TEXT("На стоянке передай руль Царёву   /   Tab"):
                TEXT("На стоянке передай руль Утюгу   /   Tab"),44,Top+69,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const auto F=Mode.Car->GetActorForwardVector();
        const auto G=X::Guide(.01*At.X,.01*At.Y,F.X,F.Y);
        const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
        Label(FString::Printf(TEXT("Гараж БПАН    /    %.1f м"),G.Metres),44,Top+52,18,Paper,403);
        Label(Park ? !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            O.Active() ? TEXT("E    Вернуться к пульту"):TEXT("E    Войти в бокс"):
            G.OnRoute ? TEXT("M    Карта гаражного ряда"):TEXT("M    Вернись на маршрут"),44,Top+84,18,Mint,405);
        if (!Park)
        {
            const FVector2D Origin(480,Top+65),Dir(std::sin(G.Angle),-std::cos(G.Angle)),Wing(-Dir.Y,Dir.X);
            const auto Tip=Origin+Dir*14.;
            Line(Origin-Dir*12.,Tip,Ice,2.5f);
            for (double Side:{-1.,1.}) Line(Tip,Origin+Dir*3.+Wing*(Side*7.),Ice,2.5f);
        }
        Label(Mode.bMidnightMissing ? TEXT("Проверь обоих героев и повтори вход"):
            O.Active() ? TEXT("Backspace    На стоянке начать заново"):
            TEXT("Утюг сверит заявки, Царёв выйдет в эфир"),44,Top+124,16,Dim,451);
        return;
    }

    const float L=(W-788.f)*.5f,Footer=H-(Warn ? 62.f:36.f),Y=Footer-119.f;
    Box(L-20,Y,828,H-Y-12,Ink);
    Box(L-20,Y,4,H-Y-12,V.Window() ? Mint:Gold);
    const auto City=V.Club!=1 ? TEXT("Клуб БПАН    /    свой зал"):
        V.Warned ? TEXT("ДК    /    платит Бпанчик"):TEXT("ДК    /    из общака 50 000");
    if (V.Now==P::Desk)
    {
        Label(TEXT("УТЮГ    /    Сверь заявки и кассу"),L,Y+20,19,Gold,783);
        Label(V.Seen&1 ? TEXT("1    Телефон    /    прочитано"):TEXT("1    Телефон    /    кто едет в Сосны?"),L,Y+54,18,V.Seen&1 ? Dim:Paper,783);
        Label(V.Seen&2 ? TEXT("2    Тетрадь    /    проверено"):TEXT("2    Тетрадь    /    кто платит за зал?"),L,Y+88,18,V.Seen&2 ? Dim:Paper,783);
    }
    else if (V.Now==P::Switch || V.Now==P::Choose || V.Ready())
    {
        const bool Hand=V.Now==P::Switch;
        Label(Hand ? TEXT("УТЮГ    /    Оба варианта на столе"):V.Ready() ?
            V.Sent==3 ? TEXT("ЦАРЁВ    /    Запись для чата"):TEXT("ЦАРЁВ    /    Объявление в эфире"):
            TEXT("ЦАРЁВ    /    Где провести показ?"),L,Y+20,19,Gold,783);
        if (V.Now==P::Choose)
        {
            Label(V.Club!=1 ? TEXT("1    Перенести в свой клуб"):
                V.Warned ? TEXT("1    В ДК за счёт Бпанчика"):TEXT("1    Снять ДК за 50 000 из общака"),L,Y+54,18,Paper,783);
            Label(TEXT("2    Оставить у полосы и закончить раньше"),L,Y+88,18,Paper,783);
        }
        else
        {
            Label(V.Pick==2 ? TEXT("У ангара останутся зрители"):City,L,Y+54,18,Paper,783);
            Label(Hand && Mode.bMidnightMissing ? TEXT("Tab    Повторить передачу на стоянке"):
                Hand ? TEXT("Tab    Передать управление Царёву"):
                TEXT("E    Подтвердить       Tab    Сменить решение"),L,Y+88,18,Mint,783);
        }
    }
    else if (V.Now==P::Count)
    {
        Label(V.Auto ? TEXT("Утюг держит кнопку"):V.Window() ? TEXT("E    Сейчас!"):
            TEXT("E    Включить микрофон на третью вспышку"),L,Y+21,19,V.Window() ? Mint:Paper,783);
        Box(L,Y+55,780,4,Dim);
        for (int I=1;I<3;++I) Box(L+I*130.f-2,Y+48,4,18,Ice);
        Box(L+float(V.Target()-.2)*260.f,Y+50,104,14,Mint);
        Box(L+float(V.T)*260.f-2,Y+43,4,28,Paper);
        Label(TEXT("Tab    Отправить голосовое в чат вместо эфира"),L,Y+93,17,Ice,783);
    }
    else if (V.CanRetry())
    {
        Label(TEXT("Микрофон закрыт. Зрители пока не слышат."),L,Y+20,19,Gold,783);
        Label(TEXT("E    Ещё раз       3    Попросить Утюга помочь"),L,Y+54,18,Paper,783);
        Label(TEXT("Tab    Записать голосовое"),L,Y+88,17,Ice,783);
    }
    else
    {
        const auto Cue=V.Say();
        Label(Cue.Silent ? TEXT("ЗВУК"):Cue.Actor==X::Voice::Utug ? TEXT("УТЮГ"):
            Cue.Actor==X::Voice::Bpanchik ? TEXT("БПАНЧИК"):TEXT("ЦАРЁВ"),L,Y+26,16,Gold,128);
        Label(UTF8_TO_TCHAR(Cue.Text),L+140,Y+26,19,Paper,638);
        Label(V.Now==P::Broadcast ? (V.Sent==3 ? TEXT("ЗАПИСЬ    /    Чат БПАН"):TEXT("ЭФИР    /    Харовск")):
            Cue.Actor==X::Voice::Bpanchik ? TEXT("ГРОМКАЯ СВЯЗЬ"):TEXT("БОКС 35    /    До полуночи"),L,Y+69,17,Ice,780);
    }
    Label(TEXT("R    С начала в гараже       Backspace    Прервать"),L,Footer,16,Dim,785);
    if (Warn) Label(Mode.ChapterWarning,L,Footer+26,16,Gold,785);
}
