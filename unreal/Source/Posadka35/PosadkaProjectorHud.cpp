// «Два ключа». Просмотровый стол в ДК. Все координаты, кроме UV, в единицах HUD.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaProjector.h"
#include "PosadkaSideJob.h"
#include "PosadkaDraft.h"
#include <cmath>
#include "Engine/Texture2D.h"

void APosadkaHud::DrawProjector(const APosadkaMode& Mode,float W,float H)
{
    using Phase=PosadkaStory::Projector::Phase;
    const auto& Reel=Mode.Reel;
    if (!Reel.Open()) return;
    const bool Second=Reel.SecondRole();
    const bool Pass=Reel.Step==Phase::Pass;
    const bool Found=Reel.Step==Phase::Found;
    const bool Compare=Found || Reel.Step==Phase::Align;
    // Unit сохраняет минимум 1280x720. На широком экране прибор остаётся в центре.
    const float X=(W-1280.f)*.5f,Y=(H-720.f)*.5f;
    const FLinearColor Back(.005f,.006f,.008f),Matte(.011f,.013f,.016f);
    const FLinearColor Metal(.070f,.067f,.057f),Muted(.45f,.43f,.37f);
    const FLinearColor Gold(.87f,.54f,.18f),Paper(.89f,.84f,.72f);
    const FLinearColor Lit(.96f,.75f,.35f),Black(.001f,.001f,.001f);
    const auto Bar=[&](float L,float T,float Width,float Height,FLinearColor Color)
    {
        Box(X+L,Y+T,Width,Height,Color);
    };
    const auto Type=[&](const FString& S,float L,float T,float Size,FLinearColor Color,
                        float Width,bool Center=false)
    {
        Label(S,X+L,Y+T,Size,Color,Width,Center);
    };
    const auto Photo=[&](int Index,float L,float T,float Width,bool Crop=false,bool Overlay=false)
    {
        const float Height=Width*9.f/16.f;
        if (!Mode.ProjectorFrames.IsValidIndex(Index) || !IsValid(Mode.ProjectorFrames[Index].Get()))
        {
            if (!Overlay) Type(TEXT("Нет кадра"),L+Width*.5f,T+Height*.5f,17,Muted,Width-8,true);
            return;
        }
        // Окно 512x288. Полный ход каретки ±100 px оставляет обе копии в пределах JPEG.
        const float U=Crop ? (326.f+(Overlay ? float(Reel.Shift):0.f))/960.f:0.f;
        const float V=Crop ? (Overlay ? 100.f:99.f)/540.f:0.f;
        DrawTexture(Mode.ProjectorFrames[Index].Get(),(X+L)*Unit,(Y+T)*Unit,Width*Unit,Height*Unit,
                    U,V,Crop ? 512.f/960.f:1.f,Crop ? 288.f/540.f:1.f,
                    FLinearColor(1.f,1.f,1.f,Overlay ? .5f:1.f),Overlay ? BLEND_Translucent:BLEND_Opaque);
    };
    const auto Number=[](int Index){return FString::Printf(TEXT("%02d"),Index%4+1);};
    const auto Border=[&](float L,float T,float Width,FLinearColor Color)
    {
        Bar(L-4,T-4,Width+8,Width*9.f/16.f+8,Color);
        Bar(L-3,T-3,Width+6,Width*9.f/16.f+6,Black);
    };

    Box(0,0,W,H,Back);
    Bar(40,65,1200,1,Metal);
    Bar(40,27,6,23,Gold);
    Type(TEXT("ДК ХАРОВСКА"),61,38,21,Paper,182);
    Type(TEXT("16 ММ    /    ПРОСМОТР"),251,38,16,Muted,260);
    Type(TEXT("R    К началу катушки"),785,38,17,Muted,207);
    Type(TEXT("Backspace    Пропустить"),1011,38,17,Muted,228);

    if (Compare)
    {
        Border(200,92,880,Reel.Aligned() ? Lit:Metal);
        Photo(Reel.Pinned,200,92,880,true);
        Photo(Reel.Index,200,92,880,true,true);
        Type(TEXT("НАЛОЖЕНИЕ"),41,109,16,Gold,145);
        Type(TEXT("А   /   ")+Number(Reel.Pinned),41,145,20,Paper,139);
        Type(TEXT("Б   /   ")+Number(Reel.Index),41,176,20,Paper,139);
        Type(TEXT("УТЮГ"),1107,109,17,Gold,132);
        Type(Reel.Aligned() ? TEXT("Совпало"):TEXT("Сдвиг"),1107,146,20,Paper,129);
        Type(Found ? TEXT("Ещё раз E"):Reel.Aligned() ? TEXT("Удерживай E"):TEXT("Стрелки"),
             1107,177,16,Muted,130);
        // Риски показывают движение каретки. Совпадение выдаёт сама вмятина.
        for (int I=-20;I<=20;++I)
            Bar(639+I*11,610,2,I%5 ? 5:10,Metal);
        Bar(638-float(Reel.Shift)*2.2f,605,4,18,Reel.Aligned() ? Lit:Gold);
        Bar(200,637,880,3,Metal);
        if (Reel.Lock>0.) Bar(200,637,880.f*float(Reel.Lock),3,Lit);
    }
    else
    {
        Bar(40,82,1200,406,Matte);
        if (Second)
        {
            Type(TEXT("А    /    Царёв    /    закреплён ")+Number(Reel.Pinned),60,105,18,Muted,550);
            Type(TEXT("Б    /    Утюг    /    кадр ")+Number(Reel.Index),652,105,18,Lit,550);
            Border(60,135,568,Metal);
            Border(652,135,568,Gold);
            Photo(Reel.Pinned,60,135,568);
            Photo(Reel.Index,652,135,568);
        }
        else
        {
            Border(288,87,704,Pass ? Lit:Metal);
            Photo(Reel.Index,288,87,704);
            Type(TEXT("КАТУШКА А"),65,115,17,Gold,180);
            Type(TEXT("Царёв"),65,154,28,Paper,180);
            Type(Pass ? TEXT("Закреплён"):TEXT("Кадр"),1027,115,17,Muted,185);
            Type(Number(Reel.Index)+TEXT("   /   04"),1027,154,24,Pass ? Lit:Paper,178);
            // Метки по краям окна не перекрывают эмульсию.
            for (int I=-4;I<=4;++I)
            {
                const float Tick=I ? 10.f:24.f;
                Bar(268-Tick,284+I*15,Tick,2,I ? Metal:Gold);
                Bar(1012,284+I*15,Tick,2,I ? Metal:Gold);
            }
        }
        Bar(306,509,668,116,Matte);
        for (int I=0;I<36;++I)
        {
            Bar(319+I*18,514,9,5,Metal);
            Bar(319+I*18,615,9,5,Metal);
        }
        for (int I=0;I<4;++I)
        {
            const int Index=I+(Second ? 4:0);
            const float L=322+I*162;
            if (Index==Reel.Index) Bar(L-3,522,156,90,Lit);
            Photo(Index,L,525,150);
        }
        Type(Second ? TEXT("КАТУШКА Б"):TEXT("КАТУШКА А"),57,551,16,Muted,210);
        Type(Pass ? TEXT("Tab    Передать ключ"):TEXT("Стрелки    Листать"),57,584,19,Paper,236);
        if (Second)
        {
            Type(TEXT("E    Сверить"),1000,551,19,Lit,225);
            Type(TEXT("Tab    К первой катушке"),1000,584,17,Muted,229);
        }
        else
            Type(Pass ? TEXT("Кадр закреплён"):TEXT("E    Закрепить"),1000,567,19,Lit,218);
    }
    Type(UTF8_TO_TCHAR(Reel.Prompt()),640,674,25,Paper,1170,true);
}

// Помощь друзьям. Выбор и действие разделены, чтобы до удержания E
// можно было прочитать обе развилки и передумать.
void APosadkaHud::DrawSideJob(const APosadkaMode& Mode,float W,float H)
{
    using Job=PosadkaStory::Job;
    const auto& Task=Mode.Errand;
    if (!Task.Open()) return;
    const bool Mix=Task.IsMix();
    const float X=(W-1280.f)*.5f,Y=(H-720.f)*.5f;
    const FLinearColor Back(.005f,.008f,.013f),Card(.011f,.017f,.025f);
    const FLinearColor Paper(.89f,.89f,.85f),Muted(.41f,.47f,.52f),Metal(.053f,.070f,.082f);
    const FLinearColor Accent=Mix ? FLinearColor(.14f,.81f,.85f):FLinearColor(.98f,.54f,.13f);
    const FLinearColor Selected=Mix ? FLinearColor(.011f,.048f,.056f):FLinearColor(.055f,.033f,.014f);
    const auto Bar=[&](float L,float T,float Width,float Height,FLinearColor Color)
    {
        Box(X+L,Y+T,Width,Height,Color);
    };
    const auto Type=[&](const FString& S,float L,float T,float Size,FLinearColor Color,
                        float Width,bool Center=false)
    {
        Label(S,X+L,Y+T,Size,Color,Width,Center);
    };
    Box(0,0,W,H,Back);
    Bar(72,45,7,24,Accent);
    Type(TEXT("БПАН   /   ХАРОВСК"),96,57,21,Paper,236);
    Type(Mix ? TEXT("ЦАРЁВ    /    ПОРУЧЕНИЕ"):TEXT("УТЮГ    /    ПОРУЧЕНИЕ"),345,57,18,Muted,275);
    Type(TEXT("Backspace    Уйти без решения"),885,57,19,Muted,322);
    Bar(72,87,1136,1,Metal);
    Type(UTF8_TO_TCHAR(Task.Title()),72,164,49,Paper,846);
    Type(UTF8_TO_TCHAR(Task.Line()),74,228,24,Muted,845);

    // Знак на карточке — кассета с катушками или ключ от фургона.
    const auto Stroke=[&](float A,float B,float C,float D,FLinearColor Color,float Thickness=2.f)
    {
        Line({X+A,Y+B},{X+C,Y+D},Color,Thickness);
    };
    const auto Ring=[&](float L,float T,float R,FLinearColor Color)
    {
        const int Segments=R<10.f ? 16:32;
        float A=L+R,B=T;
        for (int I=1;I<=Segments;++I)
        {
            const float Angle=6.2831853f*I/Segments;
            const float C=L+std::cos(Angle)*R,D=T+std::sin(Angle)*R;
            Stroke(A,B,C,D,Color);
            A=C; B=D;
        }
    };
    if (Mix)
    {
        Bar(996,126,194,121,Metal);
        Bar(998,128,190,117,Card);
        Bar(1008,137,170,14,Accent);
        Bar(1008,156,170,51,Back);
        for (float L : {1045.f,1141.f})
        {
            Ring(L,181,19,Muted);
            Ring(L,181,9,Accent);
        }
        Bar(1074,178,38,6,Metal);
        for (int I=0;I<7;++I) Bar(1074+I*6,175,2,4,Muted);
        Stroke(1028,246,1035,219,Muted);
        Stroke(1035,219,1151,219,Muted);
        Stroke(1151,219,1158,246,Muted);
        for (float L : {1048.f,1138.f}) Ring(L,233,4,Muted);
    }
    else
    {
        Ring(1039,185,44,Accent);
        Ring(1028,185,11,Muted);
        Bar(1080,170,105,2,Accent);
        Bar(1080,173,6,21,Back);
        Bar(1080,194,26,2,Accent);
        Bar(1093,180,74,2,Muted);
        Stroke(1185,171,1199,185,Accent);
        Stroke(1199,185,1189,195,Accent);
        Stroke(1189,195,1179,195,Accent);
        Stroke(1179,195,1171,187,Accent);
        Stroke(1171,187,1163,195,Accent);
        Stroke(1163,195,1146,195,Accent);
        Stroke(1146,195,1138,203,Accent);
        Stroke(1138,203,1120,203,Accent);
        Stroke(1120,203,1112,195,Accent);
        Stroke(1112,195,1106,195,Accent);
        Stroke(1017,187,990,214,Muted);
        Stroke(990,214,978,214,Muted);
    }

    for (int I=1;I<=2;++I)
    {
        const bool Active=Task.Choice==(I==1 ? Job::Kept:Job::Broken);
        const float T=292.f+(I-1)*135.f;
        Bar(72,T,1136,118,Active ? Selected:Card);
        Bar(72,T,4,118,Active ? Accent:Metal);
        Bar(102,T+34,50,50,Active ? Accent:Metal);
        if (!Active) Bar(104,T+36,46,46,Card);
        Type(I==1 ? TEXT("1"):TEXT("2"),127,T+59,27,Active ? Back:Paper,40,true);
        Type(UTF8_TO_TCHAR(Task.Option(I)),180,T+40,29,Active ? Accent:Paper,791);
        Type(UTF8_TO_TCHAR(Task.Consequence(I)),180,T+80,21,Muted,985);
        if (Active)
            Type(Task.Waiting() ? TEXT("ЖДЁМ СМЕНЩИКА"):TEXT("ВЫБРАНО"),990,T+40,16,Accent,191);
    }
    Bar(72,588,1136,4,Metal);
    if (Task.Progress>0.) Bar(72,588,1136.f*float(Task.Progress),4,Accent);
    Type(UTF8_TO_TCHAR(Task.Prompt()),640,644,25,Paper,1136,true);
}

// Черновик принадлежит Царёву. Смена водителя меняет только подпись
// в верхнем поле. Нити и метки на обложке неподвижны во время чтения.
void APosadkaHud::DrawDraft(const APosadkaMode& Mode,float W,float H)
{
    const auto Notes=PosadkaStory::Draft(Mode.Story);
    const float X=(W-1280.f)*.5f,Y=(H-720.f)*.5f;
    const FLinearColor Back(.003f,.004f,.006f),Cover(.018f,.026f,.031f);
    const FLinearColor Shadow(.002f,.002f,.003f),Spine(.010f,.015f,.018f);
    const FLinearColor Seam(.118f,.097f,.065f),Rule(.061f,.072f,.076f);
    const FLinearColor Gold(.79f,.505f,.211f),Thread(.095f,.112f,.116f);
    const FLinearColor Paper(.906f,.866f,.742f),Ash(.53f,.54f,.49f);
    const auto Bar=[&](float L,float T,float Width,float Height,FLinearColor Color)
    {
        Box(X+L,Y+T,Width,Height,Color);
    };
    Box(0,0,W,H,Back);
    // Корешок с утяжкой, торец блока и тканевая закладка.
    Bar(113,75,1078,560,Shadow);
    Bar(106,62,1072,560,Spine);
    Bar(131,68,1043,550,Seam);
    Bar(131,613,1043,1,Rule);
    Bar(105,60,1062,550,Rule);
    Bar(106,61,1060,548,Cover);
    Bar(106,61,27,548,Spine);
    Bar(109,61,2,548,Cover);
    Bar(131,61,1,548,Shadow);
    Bar(134,61,2,548,Rule);
    for (int I=0;I<44;++I)
        Bar(151,74+12*I,1,7,Thread);
    for (int I=0;I<34;++I)
    {
        const float L=168+(I*187)%940;
        const float T=75+(I*113)%512;
        Bar(L,T,8+(I*7)%28,1,I%3 ? FLinearColor(.022f,.031f,.036f):Spine);
    }
    Bar(1086,60,38,91,Spine);
    Bar(1084,60,37,88,FLinearColor(.263f,.052f,.027f));
    Bar(1087,60,2,88,FLinearColor(.374f,.093f,.041f));
    Bar(1117,60,1,88,FLinearColor(.167f,.031f,.009f));

    Label(TEXT("Царёв / Черновики"),X+206,Y+121,25,Gold,402);
    Label(FString(TEXT("За рулём    /    "))+UTF8_TO_TCHAR(PosadkaStory::Name(Mode.Story.Lead)),
          X+794,Y+121,21,Ash,250);
    Label(UTF8_TO_TCHAR(PosadkaStory::Chapter(Mode.Story)),X+206,Y+164,18,Ash,884);
    Label(UTF8_TO_TCHAR(Notes[0]),X+205,Y+212,49,Paper,884);
    for (int I=1;I<=3;++I)
    {
        const float Row=229.f+I*89.f;
        Label(FString::Printf(TEXT("%02d"),I),X+207,Y+Row,21,Gold,43);
        Label(UTF8_TO_TCHAR(Notes[I]),X+270,Y+Row,29,Paper,824);
        Bar(206,Row+34,888,1,Rule);
    }
    Label(TEXT("Отпустите I"),X+640,Y+665,21,Ash,360,true);
}
