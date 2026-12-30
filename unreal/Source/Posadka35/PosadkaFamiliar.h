// №32. Данк не может говорить. Узнаём пропуск в записи, отвечаем вдвоём.
// Смена водителя всегда проходит через PassKey. До подтверждения исхода
// звонок можно повторить, не меняя решения в книге.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaStepsTiming.h"

namespace PosadkaFamiliar
{
using PosadkaChapters::Reading;
enum class Phase { Idle,Ring,Listen,Pass,Answer,Miss,Decide,Reply };
enum class Exit { Front,Locked,Bus,Laundry,Wheels,Kitchen,Ramp };

inline Exit Way(const Reading& B)
{
    if (B.HornExit()) return Exit::Bus;
    if (B.Laundry()) return Exit::Laundry;
    if (B.FairKey) return Exit::Wheels;
    if (B.SoundCheck()) return Exit::Kitchen;
    if (B.Relay32) return Exit::Ramp;
    return B.HornCut() && B.Choice[32]==2 ? Exit::Locked:Exit::Front;
}

struct Call
{
    Phase Now=Phase::Idle;
    double T=0.;
    int First=1,Pick=0;
    static constexpr double Radius=.22,ReplyDelay=1.5;
    bool Relay=false,Retry=false;
    bool Ready() const {return Now==Phase::Reply && T+.000001>=ReplyDelay;}
    unsigned Late=0;
    bool Active() const {return Now!=Phase::Idle;}
    void Cut(Phase Next)
    {
        if (Next==Phase::Miss) Retry=Now==Phase::Answer;
        Now=Next;T=0.;
    }
    // Четвёртый шаг выпал из плёнки. У Данка в ответ два коротких,
    // через такой же интервал напарник должен дать третий.
    double Cue() const {return Now==Phase::Answer ? 1.004:.001*PosadkaSteps::FootMs(3,Late);}
    bool Lit() const
    {
        return (Now==Phase::Listen || Now==Phase::Answer) &&
            T+.000001>=Cue()-Radius && T+.000001<Cue()+Radius;
    }
    void Tick(double Dt,bool Tap)
    {
        if (Now==Phase::Listen || Now==Phase::Answer)
        {
            if (Tap)
            {
                if (!Lit()) Cut(Phase::Miss);
                else if (Now==Phase::Listen) Cut(Phase::Pass);
                else {Relay=true;Cut(Phase::Decide);}
                return;
            }
            if (T+.000001>=Cue()+Radius) {Cut(Phase::Miss);return;}
        }
        if (std::isfinite(Dt) && Dt>0.) T+=Dt;
        if (Now==Phase::Ring && T+.000001>=2.) Cut(Phase::Listen);
    }
    // Доступность прачечной зависит от выбора в этом самом разговоре.
    Reading Preview(const Reading& B,int I) const
    {
        auto After=B;
        if (B.Page==32 && After.Record(I,true)) After.Relay32=Relay;
        return After;
    }
    const char* Option(const Reading& B,int I) const
    {
        if (I==2 && B.HornCut())
            return B.Choice[31]==2 ? "Два гудка. Калитка заперта":"Два гудка автобусу БПАН";
        switch (Way(Preview(B,I)))
        {
        case Exit::Laundry: return "Утюг наберёт Леру. Прачечная";
        case Exit::Wheels: return "Ключ кассира. Пустить стук колёс";
        case Exit::Kitchen: return "Пустить сирену через аппаратную";
        case Exit::Ramp: return "Попросить Данка открыть пандус";
        default: return "Предупредить Данка. Ехать к крыльцу";
        }
    }
    const char* Line(const Reading& B) const
    {
        switch (Now)
        {
        case Phase::Idle: return "Данк  ·  «Старлет»";
        case Phase::Ring: return First==1 ? "Царёв   Утюг, стой. Данк звонит.":"Утюг   Брат, тут Данк. Слышь?";
        case Phase::Listen: return T<1.68 ? "Царёв   Это ж мой куплет со сходки.":"Царёв   На четыре он уберёт звук.";
        case Phase::Pass: return First==1 ? "Царёв   Давай, брат. Как у кофейни.":"Утюг   Царь, дальше твоя партия.";
        case Phase::Answer: return First==1 ? "Утюг   Два его. Третий мой.":"Царёв   Два его. Третий мой.";
        case Phase::Miss: return Retry ? "Данк повторил два коротких. Ещё раз?":"Утюг   Сбились. Я записал, ещё раз?";
        case Phase::Decide: return Relay ? "Данк   Узнал вас! Маски во дворе.":"Царёв   Налёт отменяется. В мотель!";
        case Phase::Reply:
            switch (Way(Preview(B,Pick)))
            {
            case Exit::Laundry: return "Лера   Мама ждёт вас у прачечной.";
            case Exit::Bus: return "Вики   Вижу автобус. Веду людей.";
            case Exit::Wheels: return "Утюг   Ключ у меня. Встретим на кухне.";
            case Exit::Kitchen: return "Вики   Давай сирену. Вывожу на кухню.";
            case Exit::Ramp: return "Данк   Слышу своих. Открыл пандус.";
            case Exit::Locked: return "Вики   Замок! Встречу у крыльца.";
            case Exit::Front: return "Данк   Жду у крыльца. Живее!";
            }
        }
        return "";
    }
};
}
