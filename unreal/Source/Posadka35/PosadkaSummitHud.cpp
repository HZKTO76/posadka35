// У площадки в городе и в кабине нужны разные подсказки. Две метки
// показывают положение и скорость независимо от цвета сигнала.
#include "PosadkaHud.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaPardonGuide.h"

void APosadkaHud::SummitDirection(const APosadkaMode& Mode,float Top,float W,float H)
{
    using P=PosadkaSummit::Phase;
    if (Mode.Chapters.Book.Page!=93 || Mode.Chapters.Open) return;
    const auto& V=Mode.Motel.Summit;
    const auto Color=[](unsigned Hex)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    };
    const auto Ink=Color(0x0f1921),Paper=Color(0xfffaf1),Warm=Color(0xffc27a);
    const auto Dim=Color(0xa9bdcc),Signal=Color(0x84efcf),Track=Color(0x415764);
    if (V.AtLegacy()) return;
    if (V.AtYears())
    {
        if (V.YearsTime()<2.6)
        {
            Box(28,H-99,285,56,Ink);
            Label(TEXT("ДВА ГОДА СПУСТЯ"),48,H-81,20,Paper,245);
        }
        return;
    }
    if (V.AtStairs() || V.AtApart() || V.AtBog() || V.AtTape()) return; // Действие после ответа идёт без панели выбора.
    if (!V.Active())
    {
        Box(26,Top,498,151,Ink);
        Label(TEXT("РАЗВЯЗКА    /    ДВА ОГНЯ"),44,Top+23,18,Warm,454);
        if (!IsValid(Mode.Car) || Mode.Variant!=PosadkaLineup::Torp || Mode.Pursuit.Stars ||
            Mode.Car->TyreState().Overturned || IsValid(Mode.Walker))
        {
            Label(Mode.Pursuit.Stars ? TEXT("Сначала уйди от погони"):
                IsValid(Mode.Car) && Mode.Car->TyreState().Overturned ? TEXT("Поставь машину на колёса"):
                TEXT("Вернись за руль Читырки"),44,Top+65,18,Paper,454);
            return;
        }
        const auto At=Mode.Car->GetActorLocation();
        const double M=PosadkaPardon::Distance(.01*At.X,.01*At.Y);
        Label(FString::Printf(TEXT("Октябрьская площадь    /    %.1f м"),M),44,Top+54,17,Paper,454);
        Label(M>PosadkaPardon::Radius ? TEXT("Вернись на стоянку у площади"):
            !Mode.CanPassKey() ? TEXT("Останови Читырку"):
            Mode.Story.Lead==PosadkaStory::Hero::Utyug ? TEXT("E    К оцеплению     Tab    К Царёву"):
            TEXT("E    Лететь к башне Гоши"),44,Top+86,19,Signal,454);
        Label(Mode.bSummitMissing ? TEXT("Проверь модели. Доступен журнал."):
            TEXT("I    К финальному решению"),44,Top+124,16,Dim,454);
        return;
    }
    const float Width=FMath::Min(W-66.f,748.f),X=(W-Width)*.5f;
    if (V.AtStay())
    {
        if (V.StayTime()<2.6)
        {
            Box(X-14,H-105,Width+28,92,Ink);
            Label(TEXT("МЕСЯЦ СПУСТЯ    /    ХАРОВСК"),X+8,H-91,16,Dim,Width-16);
            if (V.CanShare())
            {
                Label(V.Known ? TEXT("E    Отправить маршрут Роме    /    Пропусти, чтобы уехать молча"):
                    TEXT("E    Оставить маршрут в боксе    /    Пропусти, чтобы уехать молча"),
                    X+8,H-62,17,Paper,Width-16);
                const float Left=float((V.Lock-V.T)/(V.Lock-V.Ring))*(Width-16);
                if (Left>=1.f) Box(X+8,H-28,Left,3,Warm);
            }
            else if (V.ShareRun)
                Label(V.Known ? TEXT("Утюг    /    Отправлю Роме") : TEXT("Утюг    /    Оставлю адрес в боксе"),
                    X+8,H-62,17,Signal,Width-16);
        }
        return;
    }
    if (V.AtShore())
    {
        if (V.Now!=P::Shore || V.T<V.Offer()-1.e-6 || V.T>V.Deadline+1.e-6) return;
        const float Y=H-78.f;
        Box(X-14,Y,Width+28,66,Ink);
        Label(V.Knocked ? TEXT("Утюг    /    Два удара по настилу") :
            V.Answered ? TEXT("Утюг    /    E    Дать знак, как тогда через стену") :
            TEXT("Утюг    /    E    Дать знак Царёву    /    Пропусти, чтобы затаиться"),
            X+8,Y+18,17,V.Knocked ? Signal:Paper,Width-16);
        if (!V.Knocked)
        {
            Box(X+8,Y+49,Width-16,3,Track);
            const float Left=(Width-16)*float(std::clamp((V.Deadline-V.T)/(V.Deadline-V.Offer()),0.,1.));
            if (Left>=1.f) Box(X+8,Y+49,Left,3,Warm);
        }
        return;
    }
    if (V.AtWave())
    {
        if (V.WaveTime()>=2.42) return;
        const float Y=H-86.f,Span=Width-44.f;
        Box(X-14,Y,Width+28,76,Ink);
        const bool Good=!V.TriedBeat && V.OnWaveBeat();
        const auto* Hint=V.Rhythm ? TEXT("В такт. Вместе!"):
            V.TriedBeat || V.T>1.98 ? TEXT("Не в такт. Догоняй Царёва"):
            Good ? TEXT("E    Сейчас!"):TEXT("Утюг    /    E в такт, чтобы двинуться вместе");
        Label(Hint,X+17,Y+20,18,V.Rhythm || Good ? Signal:Paper,Width-34);
        const float Edge=X+22.f;
        Box(Edge,Y+53,Span,4,Track);
        Box(Edge+Span*1.32f/2.42f,Y+50,Span*.66f/2.42f,10,Signal);
        Box(Edge+Span*float(V.T/2.42)-4,Y+46,8,18,Good ? Paper:Warm);
        return;
    }
    if (V.Now==P::Select || V.Now==P::Confirm)
    {
        const bool Confirm=V.Now==P::Confirm;
        const auto Choices=V.Options();
        const float Height=V.CanCopy() ? 171.f:V.CanFeed() ? 146.f:Confirm || V.SwitchBack() ? 115.f:90.f+27.f*Choices.size();
        const float TopY=H-Height;
        Box(X-14,TopY,Width+28,Height,Ink);
        Label(V.DealMade ? TEXT("У БАШНИ    /    Витя ждёт диск"):TEXT("НА МОСТУ    /    Кубена"),
            X,TopY+19,18,Warm,Width);
        if (V.SwitchBack())
            Label(V.Blocked ? TEXT("Tab    Повтори передачу хода Царёву"):
                TEXT("Tab    Дальше решает Царёв. Передай ему ход."),X,TopY+54,19,Paper,Width);
        else if (Confirm)
        {
            Label(FString(UTF8_TO_TCHAR(PosadkaChapters::Prompt(Choices[V.Pick-1]))),X,TopY+48,18,Paper,Width);
            if (V.CanFeed())
                Label(!V.Feed ? TEXT("E    Передать звук с площади в бокс"):
                    V.Known ? TEXT("Идёт запись. Рома на связи.    E    Отключить"):
                    TEXT("Идёт запись в боксе.    E    Отключить"),X,TopY+76,17,V.Feed ? Signal:Paper,Width);
            if (V.CanCopy())
            {
                Label(!V.CopyTape ? TEXT("«Сторона Б»    /    Запись из зала останется в боксе"):
                    V.DuoCredit ? TEXT("«Сторона Б»    /    БПАН выпустит демо. Две подписи — Царёв и Утюг"):
                    TEXT("«Сторона Б»    /    БПАН выпустит демо. Одна подпись — Царёв"),
                    X,TopY+76,17,V.CopyTape ? Signal:Paper,Width);
                Label(V.CopyTape ? TEXT("E    Оставить кассету в боксе"):
                    TEXT("E    Разрешить БПАН выпустить демо"),X,TopY+104,17,Paper,Width);
            }
            Label(TEXT("Enter    Решиться      Backspace    Передумать      I    Журнал"),
                X,H-27,16,V.CanAgree() ? Signal:Dim,Width);
            return;
        }
        else
        {
            Label(V.Split ? TEXT("Царёв    /    Каждый за себя"):TEXT("Утюг    /    Ответь Царёву"),
                X,TopY+45,16,Signal,Width);
            for (int I=0;I<int(Choices.size());++I)
            {
                const float Line=TopY+71+27*I;
                Label(FString::Printf(TEXT("%d"),I+1),X,Line,18,Signal,28.f);
                Label(FString(UTF8_TO_TCHAR(PosadkaChapters::Prompt(Choices[I]))),X+32,Line,17,Paper,Width-32);
            }
        }
        Label(TEXT("R    Повторить встречу       I    Журнал       Backspace    Выйти"),X,H-18,15,Dim,Width);
        return;
    }
    const bool Hover=V.Now==P::Hold,Listen=V.Now==P::Listen;
    const bool Clock=V.Now==P::Chime,Offer=V.Now==P::Choice;
    const float Y=H-(Hover || Listen || Clock || Offer ? 132.f:96.f);
    Box(X-14,Y,Width+28,H-Y,Ink);
    if (Hover || Listen || Clock || Offer)
    {
        const auto Marker=[&](float At,float Center,float Range,float Height,bool Good)
        {
            const float Span=Width-141;
            const float Edge=X+131;
            Box(Edge,Height,Span,4,Track);
            Box(Edge+(Center-Range)*Span,Height-3,Range*Span*2,10,Signal);
            Box(Edge+std::clamp(At,0.f,1.f)*Span-4,Height-7,8,18,Good ? Paper:Warm);
        };
        if (Offer)
        {
            Label(V.Tries ? TEXT("Утюг    /    Гоша заметил. Дождись нового боя"):
                TEXT("Утюг    /    Отвлеки Гошу, пока Царёв берёт диск"),X,Y+18,19,Warm,Width);
            Label(TEXT("1    Кивнуть Царёву на третьем ударе часов"),X,Y+52,18,Paper,Width);
            Label(V.Protocol ? TEXT("2    Напомнить про протокол"):
                V.Phone ? TEXT("2    Рассказать о звонке адвоката"):
                V.CanDistract() ? TEXT("2    Заговорить о треке"):
                TEXT("Третий удар запаздывает. Следи за меткой."),X,Y+83,17,Dim,Width);
        }
        else if (Clock)
        {
            Label(V.Signal ? TEXT("Царёв понял сигнал"):V.Pressed ? TEXT("Мимо. Дождись следующей попытки"):
                V.OnSignal() ? TEXT("E    Кивни сейчас!"):TEXT("E    Кивни на третьем ударе"),X,Y+18,20,Signal,Width);
            Label(TEXT("Часы"),X,Y+54,17,Paper,119);
            Marker(float(V.T/3.),.55f,float(V.SignalWidth()/3.),Y+52,V.OnSignal());
            Label(V.Phone ? TEXT("Утюг узнал бой часов из звонка"):
                TEXT("Два коротких. Пауза. Третий."),X,Y+83,17,Dim,Width);
        }
        else if (Hover)
        {
            Label(V.Ready() ? TEXT("E    Посадить вертолёт"):TEXT("1   Влево     2   Вправо     Отпусти клавишу до центра"),
                X,Y+18,19,V.Ready() ? Signal:Paper,Width);
            Label(TEXT("Снос"),X,Y+53,16,Paper,119);
            Label(TEXT("Скорость"),X,Y+82,16,Paper,119);
            Marker(.5f+float(V.Offset/680.),.5f,42.f/680.f,Y+51,std::abs(V.Offset)<=42.);
            Marker(.5f+float(V.Speed/350.),.5f,48.f/350.f,Y+80,std::abs(V.Speed)<=48.);
        }
        else
        {
            Label(V.OnBeat() ? TEXT("E    Сейчас!"):V.Taps ? TEXT("Ещё один удар в такт"):
                V.Misses ? TEXT("Повтори два удара по метке"):TEXT("E    Дважды в такт. Следи за светлой полосой"),
                X,Y+18,19,V.OnBeat() ? Signal:Paper,Width);
            Label(V.Taps ? TEXT("2    /    2"):TEXT("1    /    2"),X,Y+54,17,Paper,119);
            Marker(float(V.T/3.),float(V.BeatAt()/3.),float(V.Width()/3.),Y+52,V.OnBeat());
            Label(V.Known && !V.Taps ? TEXT("3    Рома откроет по старому коду"):
                TEXT("Утюг    /    Условный стук"),X,Y+82,17,Dim,Width);
        }
    }
    else if (V.Now==P::Relay)
    {
        Label(V.Blocked ? TEXT("Tab    Попробуй ещё раз"):TEXT("Tab    Передай ход Утюгу"),X,Y+26,20,Signal,Width);
        Label(TEXT("Царёв даст отсчёт. Утюг подаст сигнал."),X,Y+49,16,Paper,Width);
    }
    else if (V.Speak().Actor>=0)
    {
        const auto& L=V.Speak();
        Label(L.Actor==0 ? TEXT("ЦАРЁВ"):L.Actor==1 ? TEXT("УТЮГ"):
              L.Actor==5 ? TEXT("ВИТЯ    /    ГРОМКАЯ СВЯЗЬ"):L.Actor==4 ? TEXT("ГОША"):L.Actor==2 ? TEXT("ДЮША    /    РАЦИЯ"):TEXT("РОМА    /    РАЦИЯ"),X,Y+18,16,Warm,Width);
        Label(FString(UTF8_TO_TCHAR(L.Text)),X,Y+49,20,Paper,Width);
    }
    Label(V.LastScene() ? TEXT("R    Повторить встречу       I    Журнал       Backspace    Выйти"):
        TEXT("R    Повторить вылет       I    Журнал       Backspace    Выйти"),X,H-18,15,Dim,Width);
}
