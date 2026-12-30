// «Знакомый звон». Ход бегунка и подсветка берутся из самого звонка,
// поэтому можно сыграть ответ и без звука. Часы показывают время Харовска.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaFamiliar.h"

void APosadkaHud::FamiliarDirection(const APosadkaMode& Mode,float Top)
{
    using PosadkaFamiliar::Phase;
    const auto& V=Mode.Familiar;
    const auto& B=Mode.Chapters.Book;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Frame=Color(0x334550),Ink=Color(0x081621),Ribbon=Color(0x102834);
    const auto Mint=Color(0x76e5ca),Paper=Color(0xfffaf1),Gold=Color(0xffc672),Dim=Color(0xb2c2cf);
    const bool Warn=!Mode.ChapterWarning.IsEmpty();
    const float Foot=V.Active() ? 194.f:145.f;
    const float Span=Foot+(Warn ? 52.f:23.f);
    Box(26,Top,472,Span,Frame);
    Box(28,Top+2,468,Span-4,Ink);
    Box(28,Top+2,468,39,Ribbon);
    Label(TEXT("32   /   ЗНАКОМЫЙ ЗВОН"),46,Top+22,17,Mint,295);
    const int Minutes=Mode.Weather.Read().Clock();
    Label(FString::Printf(TEXT("%02d:%02d"),Minutes/60,Minutes%60),383,Top+22,16,Paper,60);
    for (int I=0;I<4;++I)
    {
        const float Height=5.f+I*4.f;
        Box(449.f+I*8.f,Top+30-Height,5,Height,V.Now==Phase::Miss && I ? Frame:Mint);
    }
    Label(UTF8_TO_TCHAR(V.Line(B)),46,Top+65,21,Paper,432);
    Box(46,Top+Foot-19,432,1,Frame);
    Label(V.Active() ? TEXT("Backspace    Завершить без записи"):TEXT("I    Читка на стоянке"),
          46,Top+Foot,16,Dim,432);
    if (Warn) Label(Mode.ChapterWarning,46,Top+Foot+26,16,Gold,432);
    const auto Key=[&](const FString& Code,const FString& Hint,float Y)
    {
        Box(46,Top+Y-12,38,24,Ribbon);
        Label(Code,Code.Len()==1 ? 60.f:51.f,Top+Y,17,Mint,30);
        Label(Hint,96,Top+Y,18,Paper,382);
    };
    if (!V.Active())
    {
        const bool CarReady=IsValid(Mode.Car) && Mode.Variant==PosadkaLineup::Torp;
        if (CarReady && !Mode.Walker && Mode.CanPassKey())
            Key(TEXT("E"),TEXT("Взять трубку"),102);
        else
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                  !CarReady ? TEXT("В гараже выбери Читырку"):
                  Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                  Mode.Walker ? TEXT("F    Садись в Читырку"):TEXT("Останови Читырку у обочины"),
                  46,Top+102,18,Gold,432);
    }
    else if (V.Now==Phase::Ring)
    {
        Label(TEXT("Входящий    /    Данк, «Старлет»"),46,Top+101,17,Mint,432);
        const float Pulse=float(.5+.5*std::sin(V.T*11.));
        for (int I=0;I<5;++I)
        {
            const float Height=6.f+Pulse*(24.f-8.f*std::abs(I-2));
            Box(48.f+I*8.f,Top+140-Height*.5f,4,Height,Mint);
        }
        Label(TEXT("Услышь паузу на четвёртом шаге"),101,Top+140,18,Paper,377);
    }
    else if (V.Now==Phase::Listen || V.Now==Phase::Answer)
    {
        const bool Lit=V.Lit();
        Label(Lit ? TEXT("E    СЕЙЧАС"):V.Now==Phase::Listen ?
              TEXT("Нажми E на пропущенном шаге"):TEXT("Нажми E на третьем стуке"),
              46,Top+103,Lit ? 22:18,Lit ? Gold:Mint,432);
        const double End=V.Cue()+V.Radius;
        const float Gate=float(432.*(V.Cue()-V.Radius)/End);
        const float Tick=46.f+float(432.*std::clamp(V.T/End,0.,1.));
        Box(46,Top+137,432,10,Frame);
        Box(46+Gate,Top+137,432-Gate,10,Lit ? Gold:Mint);
        Box(Tick-2,Top+130,4,24,Paper);
    }
    else if (V.Now==Phase::Pass || V.Now==Phase::Miss)
    {
        if (V.Now==Phase::Pass)
            Key(TEXT("Tab"),V.First==1 ? TEXT("Передать руль Утюгу"):TEXT("Передать руль Царёву"),106);
        else
            Key(TEXT("E"),TEXT("Повторить фрагмент"),106);
        Key(TEXT("1"),TEXT("Обойтись без ответа вдвоём"),144);
    }
    else if (V.Now==Phase::Decide)
    {
        for (int I=1;I<=B.OptionsNow().Count();++I)
            Key(FString::FromInt(I),UTF8_TO_TCHAR(V.Option(B,I)),99.f+31.f*(I-1));
    }
    else if (V.Now==Phase::Reply)
    {
        if (V.Ready()) Key(TEXT("E"),TEXT("Подтвердить и ехать в мотель"),106);
        else Label(TEXT("Дослушай ответ…"),46,Top+106,18,Mint,432);
        Key(TEXT("1"),TEXT("Сменить план"),144);
    }
}
