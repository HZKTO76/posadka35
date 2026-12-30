// «Копирка». Лицевая сторона заказа и два направления скользящего света.
// Семь снимков заранее загружены в UFS. В DrawHUD нет доступа к файлам.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaWaybill.h"
#include "Engine/Texture2D.h"

void APosadkaHud::DrawWaybill(const APosadkaMode& Mode,float W,float H)
{
    using Slip=PosadkaStory::Waybill;
    const auto& Paper=Mode.Order;
    if (!Paper.Open()) return;
    const float X=(W-1280.f)*.5f,Y=(H-720.f)*.5f;
    const bool Turned=Paper.Reverse(),Done=Paper.Step==Slip::Phase::Proof;
    const bool Pinned=Paper.Step==Slip::Phase::Pass;
    const FLinearColor Ground(.006f,.009f,.011f),Panel(.015f,.023f,.027f),Border(.075f,.094f,.095f);
    const FLinearColor Ivory(.91f,.87f,.77f),Sub(.47f,.53f,.5f),Gold(.99f,.56f,.14f);
    const FLinearColor Good(.28f,.84f,.6f),Bad(1.f,.33f,.18f);
    const auto Bar=[&](float L,float T,float Width,float Height,FLinearColor Color)
    {
        Box(X+L,Y+T,Width,Height,Color);
    };
    const auto TextAt=[&](const FString& Words,float L,float T,float Size,float MaxWidth,FLinearColor Color)
    {
        Label(Words,X+L,Y+T,Size,Color,MaxWidth);
    };
    const auto Sheet=[&](int Index,float Alpha,bool Layer)
    {
        if (Alpha<=0 || !Mode.WaybillFrames.IsValidIndex(Index)) return;
        auto* Frame=Mode.WaybillFrames[Index].Get();
        if (!IsValid(Frame)) return;
        DrawTexture(Frame,(X+44)*Unit,(Y+120)*Unit,780*Unit,438*Unit,0,0,1,1,
            FLinearColor(1.f,1.f,1.f,Alpha),Layer ? BLEND_Translucent:BLEND_Opaque);
    };
    Box(0,0,W,H,Ground);
    Bar(44,68,1192,1,Border);
    Bar(44,25,5,23,Gold);
    TextAt(TEXT("ХАРОВСК     /     АВТОЗАПЧАСТИ"),66,36,20,396,Ivory);
    TextAt(TEXT("R    Заново"),883,36,17,116,Sub);
    TextAt(TEXT("Backspace    Пропустить"),1018,36,17,218,Sub);
    TextAt(Turned ? TEXT("02    /    ЦАРЁВ     ·     СЛЕД НА ОБОРОТЕ") :
                    TEXT("01    /    УТЮГ     ·     АРХИВ НАКЛАДНЫХ"),44,94,17,542,Gold);
    TextAt(Turned ? FString(TEXT("№ 186    /    ОБОРОТ")) :
                    FString::Printf(TEXT("ЛИСТ     %02d   /   04"),Paper.Index+1),636,94,16,188,Sub);

    Bar(43,119,782,440,Border);
    Sheet(Turned ? 4:Paper.Index,1.f,false);
    if (Turned) Sheet(Paper.Angle<0 ? 5:6,float(Paper.Contrast()),true);

    // Короткое подтверждение затвора не меняет контраста самого отпечатка.
    if (Paper.Shutter>0.)
    {
        const float Span=float(32.+42.*Paper.Shutter/.16);
        for (float Left:{44.f,824.f-Span})
        {
            Bar(Left,116,Span,3,Good);
            Bar(Left,559,Span,3,Good);
        }
    }

    Bar(854,120,382,438,Panel);
    Bar(854,120,382,3,Turned ? Good:Gold);
    if (!Turned)
    {
        TextAt(TEXT("ИЗ ТЕТРАДИ ЦАРЁВА"),880,159,16,330,Sub);
        TextAt(TEXT("«На Читырку»"),880,206,30,330,Ivory);
        Bar(880,241,330,1,Border);
        const auto Row=[&](float T,const FString& Field,const FString& Value)
        {
            TextAt(Field,880,T,17,132,Sub);
            TextAt(Value,1026,T,21,181,Ivory);
        };
        Row(277,TEXT("Машина"),TEXT("ВАЗ 2114"));
        Row(327,TEXT("Покрытие"),TEXT("Эмаль"));
        Row(377,TEXT("Цвет"),TEXT("665   Космос"));
        Row(427,TEXT("Объём"),TEXT("2 литра"));
        Bar(880,467,330,1,Border);
        TextAt(Pinned ? TEXT("Заказ найден     /     № 186") : Paper.Mismatch ?
            TEXT("Заказ отличается") : TEXT("Сверь все четыре поля"),880,510,20,330,
            Pinned ? Good:Paper.Mismatch ? Bad:Gold);
        for (int I=0;I<4;++I) Bar(44+I*197.f,576,189,4,I==Paper.Index ? (Pinned ? Good:Gold):Border);
    }
    else
    {
        TextAt(TEXT("ИЗ АРХИВА УТЮГА"),880,159,16,330,Sub);
        TextAt(TEXT("Копия для Каспера"),880,206,26,330,Ivory);
        Bar(880,241,330,1,Border);
        const auto Trace=[&](int Bit,float Top,const FString& Title,const FString& Result)
        {
            const bool Seen=(Paper.Marks&Bit)!=0;
            const bool Ready=!Seen && Paper.Lit()==Bit;
            TextAt(Title,880,Top,16,330,Seen ? Good:Sub);
            TextAt(Seen ? Result:Ready ? FString(TEXT("В фокусе")):FString(TEXT("Нет снимка")),
                   880,Top+36,22,330,Seen ? Ivory:Ready ? Gold:Sub);
        };
        Trace(1,277,TEXT("ПОЛУЧАТЕЛЬ    /    МЕСТО"),TEXT("Гром    ·    киоск"));
        Trace(2,379,TEXT("ДОСТАВКА    /    ФУРГОН"),TEXT("00:12    ·    Х 713"));
        Bar(880,467,330,1,Border);
        if (Done) TextAt(TEXT("Снимки готовы    ·    2 из 2"),880,510,21,330,Good);
        else
        {
            TextAt(Paper.Progress>0. ? TEXT("Снимаю…") : TEXT("Выдержка    /    0,5 с"),880,502,18,330,Sub);
            Bar(880,529,330,3,Border);
            if (Paper.Progress>0.) Bar(880,529,float(330.*Paper.Progress/Slip::Exposure),3,Gold);
        }
        Bar(44,577,780,2,Border);
        for (int J=0;J<=20;++J) Bar(44+J*38.9f,571,2,J%5==0 ? 14:7,Border);
        Bar(44+385*float(Paper.Angle+1.),570,10,16,Paper.Lit() ? Good:Gold);
    }

    Bar(44,611,1192,1,Border);
    TextAt(UTF8_TO_TCHAR(Paper.Hint()),44,656,21,808,
        Paper.Refused || Paper.Mismatch ? Bad:Ivory);
    TextAt(Paper.Release ? TEXT("E     Отпустить") : Done ? TEXT("E     Взять копию") : Pinned ? TEXT("Tab     Передать Царёву") :
        Turned ? TEXT("←  →    Свет       E    Снять") : TEXT("←  →    Листать       E    Сверить"),
        880,656,20,356,Done ? Good:Gold);
}

// В споре о краске складываем половины двух снимков по сгибу листа.
// При сбое чтения в профиле остаётся расшифровка обеих отметок.
void APosadkaHud::DrawWaybillProof(const APosadkaMode& Mode,float Right,float Top)
{
    const float X=Right-556;
    const FLinearColor Paper(.91f,.87f,.77f),Gold(.99f,.56f,.14f);
    const auto& Frames=Mode.WaybillFrames;
    const bool Both=Frames.Num()==2 && IsValid(Frames[0].Get()) && IsValid(Frames[1].Get());
    Box(X,Top,532,Both ? 338:84,FLinearColor(.015f,.023f,.027f));
    Label(TEXT("ЦАРЁВ    /    № 186     ·     ОБОРОТ"),X+18,Top+20,17,Gold,496);
    if (!Both)
    {
        Label(TEXT("Гром    ·    киоск    /    00:12    ·    Х 713"),X+18,Top+58,21,Paper,496);
        return;
    }
    for (int I=0;I<2;++I)
        DrawTexture(Frames[I].Get(),(X+6+260*I)*Unit,(Top+40)*Unit,260*Unit,292*Unit,
            I*.5f,0,.5f,1,FLinearColor(1,1,1),BLEND_Opaque);
}
