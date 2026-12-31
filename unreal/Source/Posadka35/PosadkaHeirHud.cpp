#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHeirRun.h"

void APosadkaHud::HeirDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    namespace X=PosadkaHeir;
    using P=X::Phase;
    if (Mode.Chapters.Book.Page!=65) return;
    const auto& V=Mode.Motel.Heir;
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Paper=Color(0xfffaf1),Ink=Color(0x0c151e),Gold=Color(0xf4c87a);
    const auto Dim=Color(0xb2c3ce),Ice=Color(0x93dbff),Mint=Color(0x80e5c5);
    if (V.Active())
    {
        const float Left=(W-828.f)*.5f,Footer=H-36.f-(Warn ? 26.f:0.f),Y=Footer-119.f;
        const float X0=Left+20.f;
        Box(Left,Y,828,H-Y-12,Ink);
        Box(Left,Y,4,H-Y-12,V.Now==P::Play ? Mint:Gold);
        if (V.Now==P::Desk)
        {
            Label(TEXT("ДИКТОФОН     /     До смеха"),X0,Y+20,18,Paper,740);
            Label(TEXT("E    Включить запись. На зелёной метке снова нажми E"),X0,Y+54,19,Gold,785);
            Label(V.Missed ? TEXT("1    Попросить Утюга поймать момент"):
                  V.Heard ? TEXT("Tab    Вернуться к выбору. Первый дубль сохранён"):
                  TEXT("Послушай, что слышно перед смехом"),X0,Y+88,17,Ice,785);
        }
        else if (V.Now==P::Play)
        {
            Label(TEXT("ДИКТОФОН"),X0,Y+21,18,Paper,234);
            Label(V.Hit ? TEXT("Назад на секунду"):V.Pressed ? TEXT("Мимо метки"):
                V.Assist ? TEXT("Утюг подхватит"):TEXT("E    Вернуть на секунду"),
                X0+245,Y+21,18,V.Window() ? Mint:Gold,530);
            constexpr float Scale=156.f;
            const float Start=Left+37.f;
            Box(Start,Y+52,Scale*float(2*X::Seconds),4,Dim);
            Box(Start+Scale*float(V.Beat()-V.Margin),Y+47,Scale*float(2*V.Margin),14,V.Hit ? Ice:Mint);
            Box(Start-2+Scale*float(V.T),Y+42,4,24,Gold);
            Label((V.T>=.4 && V.T<1.15) || (V.Hit && V.T>=4.) ? TEXT("[Два коротких смешка]"):
                V.Hit && V.T>=3.30 ? TEXT("[Короткий вдох у микрофона]"):TEXT("Запись из гостиницы"),
                X0,Y+88,18,Paper,785);
        }
        else if (V.Now==P::Choose)
        {
            Label(TEXT("1   Оставить Роме голос       2   Забрать запись"),X0,Y+20,19,Paper,785);
            Label(V.Copy==3 ? TEXT("3   Сверить время и оставить копию без лиц"):
                V.Copy==2 ? TEXT("На полном диске видна Виктория. Можешь оставить только звук."):
                TEXT("У Ромы будет только звук, без лиц и меток времени."),X0,Y+54,18,V.Copy==3 ? Mint:Dim,785);
            Label(TEXT("Tab    Ещё раз послушать вдох"),X0,Y+88,17,Gold,785);
        }
        else if (V.Ready())
        {
            Label(V.Pick==3 ? TEXT("Сверенная копия у Ромы"):V.Pick==2 ?
                TEXT("Запись осталась у Царёва"):TEXT("Рома получил звук"),X0,Y+20,19,Paper,785);
            Label(TEXT("E    Подтвердить      Tab    Изменить решение"),X0,Y+54,18,Mint,785);
            Label(TEXT("После встречи вернись в Читырку и передай руль Утюгу"),X0,Y+88,17,Ice,785);
        }
        else
        {
            const auto Cue=V.Say();
            Label(Cue.Actor==X::Voice::Roma ? TEXT("РОМА"):Cue.Actor==X::Voice::Utug ?
                TEXT("УТЮГ"):Cue.Actor==X::Voice::Anton ? TEXT("АНТОН"):TEXT("ЦАРЁВ"),
                X0,Y+24,16,Gold,100);
            Label(UTF8_TO_TCHAR(Cue.Text),X0+107,Y+24,19,Paper,675);
            Label(V.Now==P::Miss ? (V.Heard ? TEXT("Прежний дубль сохранён"):
                TEXT("Ещё раз. Утюг может помочь.")):V.Now==P::Call ? TEXT("Входящий    /    Антон"):
                TEXT("65    /    НАСЛЕДНИК"),X0,Y+69,17,Mint,785);
        }
        Label(TEXT("R    Начать встречу заново       Backspace    Прервать"),X0,Footer,16,Dim,785);
        if (Warn) Label(Mode.ChapterWarning,X0,Footer+26,16,Gold,785);
        return;
    }
    Box(26,Top,495,Warn ? 194.f:166.f,Ink);
    Label(TEXT("65    /    НАСЛЕДНИК"),44,Top+22,17,Gold,401);
    if (Warn) Label(Mode.ChapterWarning,44,Top+170,16,Gold,453);
    if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
        Mode.Car->TyreState().Overturned || !Mode.ChapterRole())
    {
        Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
            !IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp ? TEXT("В гараже выбери Читырку"):
            Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
            TEXT("Рома ждёт Царёва. Tab за рулём на стоянке"),44,Top+61,18,Paper,453);
        return;
    }
    const auto Bearing=[&](float Y,double Angle,FLinearColor Tint)
    {
        const FVector2D Origin(480,Y+23),Dir(std::sin(Angle),-std::cos(Angle)),Wing(-Dir.Y,Dir.X);
        const auto Head=Origin+Dir*14.;
        Line(Origin-Dir*12.,Head,Tint,2.5f);
        for (double Side:{-1.,1.}) Line(Head,Origin+Dir*3.+Wing*(Side*7.),Tint,2.5f);
    };
    const auto At=Mode.Car->GetActorLocation();
    const bool Park=X::Distance(.01*At.X,.01*At.Y)<=X::Radius;
    const auto& O=Mode.HeirOrder;
    if (IsValid(Mode.Walker))
    {
        const auto Pos=Mode.Walker->GetActorLocation();
        const bool Near=X::AtBank(.01*Pos.X,.01*Pos.Y);
        Label(FString::Printf(TEXT("Рома    ·    %.1f м"),X::Foot(.01*Pos.X,.01*Pos.Y)),44,Top+51,19,Paper,453);
        Label(!Park ? TEXT("Вернись и поставь Читырку у съезда"):
            !Near ? TEXT("Иди вдоль моста по земле"):
            !Mode.CanEnterStarlet() ? TEXT("Остановись рядом с Ромой"):
            O.Active() ? TEXT("E    Продолжить разговор"):TEXT("E    Дать Роме послушать"),44,Top+81,18,Mint,453);
        Label(Mode.bHeirMissing ? TEXT("Сцена недоступна. Повтори вход."):
            TEXT("M    Место встречи на карте"),44,Top+112,17,Dim,453);
        if (!Park || Near) return;
        const auto F=Mode.Walker->GetActorForwardVector();
        const double DX=X::Meet.X-.01*Pos.X,DY=X::Meet.Y-.01*Pos.Y;
        Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
        return;
    }
    const auto G=X::Guide(.01*At.X,.01*At.Y);
    Label(FString::Printf(TEXT("Съезд к Кубене    ·    %.1f м"),G.Metres),44,Top+51,19,Paper,453);
    Label(!Park ? TEXT("M    Карта    ·    До моста"):
        Mode.CanPassKey() ? TEXT("F    Выйти у съезда"):TEXT("Останови Читырку"),44,Top+81,18,Mint,453);
    Label(Mode.HeirBump.Left>0. ? TEXT("Утюг   /   Узбагойся. На стыке чиркнем!"):
        TEXT("Рома ждёт на берегу слева от настила."),44,Top+109,17,Mode.HeirBump.Left>0. ? Gold:Paper,453);
    Label(O.Active() ? TEXT("Backspace    На стоянке сбросить встречу"):TEXT("I    Читка"),44,Top+138,16,Dim,453);
    if (!Park)
    {
        const auto F=Mode.Car->GetActorForwardVector();
        const double DX=G.Ahead.X-.01*At.X,DY=G.Ahead.Y-.01*At.Y;
        Bearing(Top,std::atan2(F.X*DY-F.Y*DX,F.X*DX+F.Y*DY),Gold);
    }
}
