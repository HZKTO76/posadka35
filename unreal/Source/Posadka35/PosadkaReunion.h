// «Пока тебя не было». Счётчик только игрового времени, координаты в сантиметрах.
// Встреча не передаёт управление сама и ничего не записывает в кампанию.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaReunion
{
struct Moment
{
    int Beat=-1;
    bool Utug=false,Pair=false;
    double Seconds=0.;
    const char* Opening=nullptr;
    const char* Answer=nullptr;
    bool Active() const {return Beat>=0;}
    bool Reply() const {return Pair && Seconds>=3.-1.e-6;}
    bool SpeakerUtug() const {return Reply() ? !Utug:Utug;}
    const char* Words() const {return Reply() ? Answer:Opening;}
};

struct Situation
{
    bool Present=false;  // два пешехода при безопасной свободной игре
    bool Clear=false;    // видимость на уровне глаз
    bool Switched=false; // только после успешного Possess
    bool Cancel=false;
    bool Utug=false;
    bool Rain=false;
    bool Night=false;
    bool ByCar=false;
    double Gap=0.;
};

inline Moment Choose(const Situation& S,int Beat)
{
    Moment M{Beat,S.Utug,S.Clear && S.Gap<=500.};
    switch (Beat)
    {
    case 0:
        if (S.Night)
        {
            M.Opening=S.Utug ? "Последний на Вологду ушёл.": "Гудок с моста слышно. Уже полночь?";
            M.Answer=S.Utug ? "А ты кого провожал?" : "Маневровый. Он тут всю ночь.";
        }
        else
        {
            M.Opening=S.Utug ? "Пекарня уже второй противень вынесла.": "На вокзале опять часы отстают.";
            M.Answer=S.Utug ? "И сколько ты уже съел?" : "А ты куда-то торопишься?";
        }
        break;
    case 1:
        if (S.Rain)
        {
            M.Opening=S.Utug ? "Руки ледяные. А обещали к обеду ясно.": "Перчатки на батарее. В гараже.";
            M.Answer=S.Utug ? "В прогнозе не сказали, к чьему." : "Я запасные под сиденье кинул.";
        }
        else
        {
            M.Opening=S.Utug ? "Каспер научил греть руки без варежек.": "У Кубены чай по-прежнему в стекле.";
            M.Answer=S.Utug ? "С него ещё урок, как окна оттирать." : "С подстаканником? Завернём.";
        }
        break;
    case 2:
        if (S.ByCar)
        {
            M.Opening=S.Utug ? "Всё. Запаска больше не гремит.": "Вот зачем я один таскал эти диски…";
            M.Answer=S.Utug ? "Ты ей колыбельную спел?" : "Я бы помог. Ты бы позвал.";
        }
        else
        {
            M.Opening=S.Utug ? "Дотащил баян до ДК. До сих пор звон в ухе.": "Соседка попросила стол подвинуть.";
            M.Answer=S.Utug ? "Ты же за нотами ходил." : "И на какой этаж?";
        }
        break;
    default:
        if (S.Rain)
        {
            M.Opening=S.Utug ? "Под берёзой капает сильнее, чем с неба.": "Одну лужу обошёл. Вторая догнала.";
            M.Answer=S.Utug ? "Пойдём под козырёк." : "Говорил же, тут автобус ходит.";
        }
        else
        {
            M.Opening=S.Utug ? "Муку, что ли, у мельницы грузили?": "Три минуты в боксе. Опять весь в мелу.";
            M.Answer=S.Utug ? "Следы от пирожка. Вон ещё один." : "Сзади ещё. Повернись.";
        }
        break;
    }
    if (!M.Pair) M.Answer=nullptr;
    return M;
}

class Life
{
    double Apart=0.,Grace=0.;
    int Previous=-1;
    Moment Scene;
public:
    static constexpr double Threshold=90.,Window=30.;
    const Moment& Now() const {return Scene;}
    void Interrupt() {Scene={};}
    void Leave() {Apart=Grace=0.; Interrupt();}
    void Tick(double Dt,const Situation& S,unsigned Draw)
    {
        const double Step=std::isfinite(Dt) ? std::clamp(Dt,0.,.125):0.;
        if (!S.Present || !std::isfinite(S.Gap) || S.Gap<0.)
        {
            Leave();
            return;
        }
        if (Scene.Active())
        {
            Scene.Seconds+=Step;
            if (S.Cancel || S.Switched || Scene.Utug!=S.Utug ||
                (Scene.Pair && (!S.Clear || S.Gap>600.)) ||
                Scene.Seconds>=(Scene.Pair ? 6.:3.)-1.e-6) Interrupt();
            return;
        }
        const bool OutOfSight=!S.Clear;
        if (OutOfSight)
        {
            Apart=std::min(Threshold,Apart+Step);
            if (Apart>=Threshold-1.e-6) Grace=Window;
        }
        else
        {
            Apart=0.;
            Grace=std::max(0.,Grace-Step);
        }
        if (!S.Switched) return;
        const bool Ready=Grace>1.e-6 && !S.Cancel && S.Gap>=100. && S.Gap<=3000.;
        Apart=Grace=0.;
        if (!Ready) return;
        // Дождь, стоянка и ночь повышают шанс подходящей зарисовки.
        int Pool[8]={0,1,2,3};
        int Count=4;
        if (S.Rain) { Pool[Count++]=1; Pool[Count++]=3; }
        if (S.ByCar) Pool[Count++]=2;
        if (S.Night) Pool[Count++]=0;
        int N=0;
        for (int I=0;I<Count;++I) if (Pool[I]!=Previous) Pool[N++]=Pool[I];
        Previous=Pool[Draw%unsigned(N)];
        Scene=Choose(S,Previous);
    }
};
}
