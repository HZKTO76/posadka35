// Первый такт развязки. Воспоминание о побеге доступно до ответа Вите.
// В журнале остаётся выбор о капитане. Прерывание ничего не решает за игрока.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaBend
{
enum class Phase {Idle,Brace,Pass,Pull,Jam,Door,Corner,Done};
struct Run
{
    Phase Now=Phase::Idle;
    bool FirstUtug=false,Roma=false,Protocol=false,Answered=false,Starlet=false;
    bool Tried=false,Caught=false,Slipped=false,Blocked=false;
    double T=0.;
    bool Active() const {return Now!=Phase::Idle && Now!=Phase::Done;}
    void Begin(bool Utug,bool Warned,bool Record,bool Reply,bool Duet)
    {
        *this={};Now=Phase::Brace;
        FirstUtug=Utug;Roma=Warned;Protocol=Record;Answered=Reply;Starlet=Duet;
    }
    double Start() const {return Now==Phase::Brace ? 1.38:FirstUtug ? 1.12:1.24;}
    double End() const
    {
        if (Now==Phase::Brace) return Start()+(Roma ? .72:.52);
        return Start()+.48+(Caught ? .14:0.)+(Answered ? .12:Starlet ? .06:0.);
    }
    double Span() const {return Now==Phase::Brace ? 2.65:2.2;}
    bool Window() const
    {
        return (Now==Phase::Pull || (Now==Phase::Brace && !Tried)) &&
            T+1.e-6>=Start() && T+1.e-6<End();
    }
    const char* Action() const
    {
        switch (Now)
        {
        case Phase::Idle:return "E     Разыграть побег из конвоя";
        case Phase::Brace:
            if (Caught) return "Держишься. Вторая рука свободна.";
            if (Tried || T>=End()) return "Друг перехватил тебя за куртку.";
            return Window() ? "E     Хватай поручень!" : "E     Схватись за поручень в светлой зоне";
        case Phase::Pass:
            if (Blocked) return "Смена не удалась. Tab     Ещё раз";
            return FirstUtug ? "Tab     Перейди к Царёву" : "Tab     Перейди к Утюгу";
        case Phase::Pull:
            if (Window()) return FirstUtug ? "E     Выбей дверь!" : "E     Тяни на себя!";
            return FirstUtug ? "E     Толкни дверь в светлой зоне" : "E     Потяни скобу в светлой зоне";
        case Phase::Jam:return "Скоба сорвалась. Дождись следующего качка.";
        case Phase::Door:return "Дверь открыта. Выходите вдвоём.";
        case Phase::Corner:return "Витя бросает машину у отбойника.";
        case Phase::Done:return "E     Повторить побег";
        }
        return "";
    }
    const char* Event() const
    {
        switch (Now)
        {
        case Phase::Brace:
            if (T>=1.25) return "Витя бьёт фургон в бок. Охрана падает в проход.";
            return Roma ? "Дюша узнал маршрут от Ромы. Его машина у обочины.":
                          "Утюг замечает в зеркале знакомые фары. Витя идёт на таран.";
        case Phase::Pass:
            if (FirstUtug) return Caught ? "Утюг держит скобу. Царёв упирается ногой в дверь.":
                "Царёв подхватывает друга. Нужно открыть дверь.";
            return Caught ? "Царёв подставляет плечо. Утюг дотягивается до скобы.":
                "Утюг вытаскивает Царёва из прохода. Фургон кренится.";
        case Phase::Pull:
            if (Answered) return "Царёв показывает два пальца. Тот же сигнал, что за стеной.";
            if (Starlet) return "Как на записи в «Старлете». Две доли до вступления.";
            return FirstUtug ? "Царёв ловит момент, когда фургон качнётся наружу.":
                "Утюг ждёт, пока дверь отойдёт от перекошенной рамы.";
        case Phase::Jam:return "Перекосило раму. Царёв просовывает ремень под скобу.";
        case Phase::Door:return Slipped ? "Ремень натянулся. Дверь срывается с петли.":
            "Царёв вытаскивает друга из фургона за секунду до удара.";
        case Phase::Corner:return "Царёв отрезает путь к лесу. Утюг заходит со стороны дороги.";
        case Phase::Done:
            if (Protocol) return "Витя требует и диск, и запись. Утюг помнит номер дела.";
            if (Answered) return "Утюг дважды стучит по ограде. Царёв опускает ствол.";
            return Roma ? "Дюша на связи. Рома назвал ему точный адрес башни.":
                          "Утюг рядом. На этот раз Царёв даёт другу договорить.";
        default:return "";
        }
    }
    void Cut(Phase P){Now=P;T=0.;}
    void PassTo(bool Utug)
    {
        if (Now!=Phase::Pass) return;
        Blocked=Utug==FirstUtug;
        if (!Blocked) Cut(Phase::Pull);
    }
    // Сначала проверяется окно показанного кадра. Длинная пауза не
    // засчитывается ни за попадание, ни за пропуск обоих действий.
    int Advance(double Dt,bool E)
    {
        if (!Active() || Now==Phase::Pass || !std::isfinite(Dt) || Dt<=0.) return 0;
        const double Before=T;
        const bool Hit=Window();
        T+=std::min(.1,Dt);
        switch (Now)
        {
        case Phase::Brace:
            if (T+1.e-6>=Span()) {Cut(Phase::Pass);return 0;}
            if (Before+1.e-6<1.25 && T+1.e-6>=1.25)
            {
                // Раннее нажатие считается и в момент удара, сам удар слышен.
                if (E) Tried=true;
                return 2;
            }
            if (E && !Tried)
            {
                Tried=true;Caught=Hit;
                return Hit ? 3:5;
            }
            break;
        case Phase::Pull:
            if (E && Hit) {Cut(Phase::Door);return 4;}
            if (E || T+1.e-6>=End()) {Slipped=true;Cut(Phase::Jam);return 5;}
            break;
        case Phase::Jam:if (T+1.e-6>=1.05) Cut(Phase::Pull);break;
        case Phase::Door:if (T+1.e-6>=1.65) {Cut(Phase::Corner);return 6;}break;
        case Phase::Corner:if (T+1.e-6>=2.8) Cut(Phase::Done);break;
        default:break;
        }
        return 0;
    }
};
}
