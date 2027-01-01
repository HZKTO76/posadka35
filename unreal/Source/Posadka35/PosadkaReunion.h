// «Пока тебя не было». Счётчик только игрового времени, координаты в сантиметрах.
// Встреча не передаёт управление сама и ничего не записывает в кампанию.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaReunion
{
inline double SoloSeconds(int Beat,double Entry)
{
    return Beat>=4 ? std::max(3.,5.-Entry):3.;
}

enum class Aside { None,StationClock,WetShoes,ClubBass,ShopTreat,GarageJack,StationTicket,BridgeCatch,SquareDog };

struct Moment
{
    int Beat=-1;
    bool Utug=false,Pair=false;
    double Seconds=0.;
    const char* Opening=nullptr;
    const char* Answer=nullptr;
    double Entry=0.; // сколько секунд жеста уже прошло к моменту передачи
    bool DroppedCar=false;
    Aside Detail=Aside::None;
    bool Active() const {return Beat>=0;}
    double Duration() const {return Pair ? 6.:SoloSeconds(Beat,Entry);}
    bool Reply() const {return Pair && Seconds>=3.-1.e-6;}
    bool SpeakerUtug() const {return Reply() ? !Utug:Utug;}
    const char* Words() const {return Reply() ? Answer:Opening;}
};

enum class Place { Street, Club, Shop, Station, Garage, Bridge, Square };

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
    Place Near=Place::Street;
    bool FreeCity=false;
};

struct Activity
{
    Situation Start;
    int Beat=-1;
    double Elapsed=0.;
    bool Playing() const {return Beat>=0 && Elapsed<(Beat>=4 ? 5.:3.)-1.e-6;}
};

// Одна и та же привязка к месту для ожидания и нового жеста при встрече.
// Из шести занятий всегда доступны хотя бы три даже после исключений.
inline int PickActivity(const Situation& S,int Last,int Prior,unsigned Choice)
{
    // Песню у ДК, часы у вокзала и капли под дождём замечают чаще.
    const int Weights[]={1+3*int(S.Near==Place::Station)+int(S.Night),
        1+3*int(S.Near==Place::Shop)+int(S.Rain),
        1+3*int(S.Near==Place::Garage)+int(S.ByCar),1+int(S.Rain)+
        3*int(S.Near==Place::Bridge && !S.Rain && !S.Utug && S.ByCar),
        1+4*int(S.Near==Place::Club),4*int(S.Rain)};
    int Total=0;
    for (int I=0;I<6;++I) if (I!=Last && I!=Prior) Total+=Weights[I];
    int Draw=int(Choice%unsigned(Total));
    for (int I=0;I<6;++I)
    {
        if (I==Last || I==Prior) continue;
        Draw-=Weights[I];
        if (Draw<0) return I;
    }
    return -1;
}

inline Moment Choose(const Situation& S,int Beat)
{
    Moment M{Beat,S.Utug,S.Clear && S.Gap<=500.};
    switch (Beat)
    {
    case 0:
        if (S.Near==Place::Station)
        {
            M.Opening=S.Utug ? "Сверил часы с вокзалом. Две минуты в запасе." : "Вокзальные встали. Опять без четверти.";
            M.Answer=S.Utug ? "Отдай одну. Я со вчера опаздываю." : "Успеем. Тут ещё даже не объявили.";
        }
        else if (S.Night)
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
        if (S.Near==Place::Shop)
        {
            M.Opening=S.Utug ? "У Кубены пахнет корицей. С утра держусь." : "Знаешь, чем тут руки грели до нас?";
            M.Answer=S.Utug ? "Один тебе. Второй Касперу оставь." : "Стаканом чая за десять копеек?";
        }
        else if (S.Rain)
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
        if (M.Pair && S.Near==Place::Garage && S.Night && S.ByCar && S.Utug)
        {
            M.DroppedCar=true;
            M.Opening="Царёв, ты спишь? Мы тут всё уронили.";
            M.Answer="Читырку тоже? Ниже уже некуда.";
        }
        else if (S.Near==Place::Garage)
        {
            M.Opening=S.Utug ? "Пружину на воротах надо бы подтянуть." : "Плечом поддел. Ворота опять просели.";
            M.Answer=S.Utug ? "Подержу. Только ключ у тебя." : "Вечером вдвоём петли поправим.";
        }
        else if (S.ByCar)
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
    case 4:
        if (S.Near==Place::Club)
        {
            M.Opening=S.Utug ? "Слышишь? В ДК опять мимо доли." : "Я эту сбивку со школы помню.";
            M.Answer=S.Utug ? "Зайди, покажи им как." : "Ты ж тогда за кулисами стоял!";
        }
        else
        {
            M.Opening=S.Utug ? "Вот так у нас печка на второй стучит." : "Раз, два… Дальше бас вступает.";
            M.Answer=S.Utug ? "На третьей целый оркестр." : "Дай угадаю. Опять тот диск?";
        }
        break;
    case 5:
        M.Opening=S.Utug ? "Ну вот. Зря я голову сушил." : "Капля за шиворот. Метко.";
        M.Answer=S.Utug ? "Полотенце в багажнике." : "Капюшон для красоты пришили?";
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

// Первая реплика нового действия может закончить историю предыдущего.
// Герой ещё помнит, что делал несколько секунд назад. После длинной
// паузы подходит обычная реплика, как и при смене погоды.
inline Moment FollowUp(const Situation& S,int Beat,const Activity& Last)
{
    auto M=Choose(S,Beat);
    if (Last.Elapsed>=SoloSeconds(Last.Beat,0.)+6.-1.e-6 || S.Rain!=Last.Start.Rain) return M;
    const auto Say=[&](const char* First,const char* Reply)
    {
        M.DroppedCar=false;
        M.Opening=First;
        if (M.Pair) M.Answer=Reply;
    };
    if (S.Near==Place::Station && Last.Beat==0 && Beat==1)
    {
        if (S.Utug) Say("Чай остыл, пока вагоны считал.","Ты опять со второго начал?");
        else Say("Пока ждал, часы два раза завёл.","Они ж у тебя на батарейке.");
    }
    else if (S.Near==Place::Club && Last.Beat==4 && Beat==2)
    {
        if (S.Utug) Say("Плечо гудит в такт. Колонку заносил.","Ты ж говорил, что ты там диджей.");
        else Say("Бас вернули. Спину бы ещё вернуть.","Тебе ж тележку у входа оставили!");
    }
    else if (S.Near==Place::Shop && Last.Beat==1 && Beat==3)
    {
        if (S.Utug) Say("Каспер просил без соуса. Весь на мне.","Скажи, что взял удар на себя.");
        else Say("Крошки на груди. Спалился я.","Каспер уже третью булку ищет.");
    }
    else if (S.Near==Place::Garage && Last.Beat==2 && Beat==3)
    {
        if (S.Utug) Say("Ворота поддались. Петля вся в мазуте.","Теперь и ты. Зато в цвет машины.");
        else Say("Ржавчину с ворот на себя собрал.","Ещё два раза и можно красить.");
    }
    else if (Last.Beat==5 && S.Rain && Beat==3)
    {
        if (S.Utug) Say("Всё. За шиворот уже не помещается.","Подставь второй карман.");
        else Say("Только высох. И опять насквозь.","Могу газету дать. Вчерашнюю.");
    }
    else if (S.Near==Place::Station && Last.Beat==0 && Beat==4)
    {
        if (S.Utug) Say("Слышишь? Тук-тук. Пауза. Тук-тук.","У тебя и товарняк в такт идёт.");
        else Say("Под этот стук я в детстве засыпал.","А я ждал, когда опять застучит.");
    }
    else if (S.Near==Place::Club && Last.Beat==4 && Beat==0)
    {
        if (S.Utug) Say("За полчаса третий раз эту ставят.","Я там на повтор нажал. Случайно.");
        else Say("До конца песни ещё минута.","Ну и стой. Я припев дослушаю.");
    }
    else if (S.Near==Place::Shop && Last.Beat==3 && Beat==0)
    {
        if (S.Utug) Say("Каспер десять минут как «выхожу».","Он из очереди вышел. В соседнюю.");
        else Say("Сколько шаурму делают? Я весь замёрз.","Его уже позвали. Он нам ещё две взял.");
    }
    else if (S.Near==Place::Garage && Last.Beat==3 && Beat==1)
    {
        if (S.Utug) Say("Руки отмыл. Теперь куртку бы.","Я ж тебе робу на гвозде оставил.");
        else Say("Стёр с куртки. Теперь ладонь чёрная.","Погоди. У меня паста с песком есть.");
    }
    else if ((S.Near==Place::Street || S.Near==Place::Square) && Last.Beat==2 && Beat==0 && S.ByCar && Last.Start.ByCar)
    {
        if (S.Utug) Say("Семь минут ключ на тринадцать искал.","А в кармане тогда что звенит?");
        else Say("Полчаса под машиной. Спина колом.","У нас же в багажнике картонка была.");
    }
    else if ((S.Near==Place::Street || S.Near==Place::Square) && Last.Beat==1 && Beat==0 && S.Night && Last.Start.Night)
    {
        if (S.Utug) Say("Я ж на пять минут вышел. Уже темно.","Мама с балкона ещё не звала?");
        else Say("Мелким я по фонарям домой уходил.","А у нас один мигал. Я ждал, пока сгорит.");
    }
    return M;
}

class Life
{
    double Apart=0.,Grace=0.;
    int Previous=-1;
    Moment Scene;
    bool StationHeard=false,RainHeard=false,ClubHeard=false,ShopHeard=false,JackHeard=false,TicketHeard=false,CatchHeard=false,SquareHeard=false;
    bool AtClub(const Situation& S) const
    {
        return !ClubHeard && S.FreeCity && S.Near==Place::Club && S.ByCar;
    }
    // Парные реплики только на встрече. Смена погоды и положение машины
    // проверяются заново в момент Tab. Одиночный жест не расходует реплику.
    void LocalExchange(const Situation& S)
    {
        if (!Scene.Pair) return;
        if (Scene.Utug)
        {
            // Утюг уже поднял левое запястье. На случайном жесте с нуля
            // и когда рука опускается оставляем обычный разговор о поезде.
            if (!TicketHeard && S.FreeCity && S.Near==Place::Station && S.ByCar &&
                !S.Night && !S.Rain && Scene.Beat==0 && Scene.Entry>=.5-1.e-6 && Scene.Entry<=2.+1.e-6)
            {
                Scene.Opening="До поезда полминуты. Я — скорость!";
                Scene.Answer="Ты дату глянь. Билет на завтра.";
                Scene.Detail=Aside::StationTicket;
                TicketHeard=true;
            }
            // Дневной показ «пневмы» подхватывает жест рукой у плеча.
            // Ночью остаётся прежний заход про «уронили Читырку».
            if (!JackHeard && S.FreeCity && S.Near==Place::Garage && Scene.Beat==2 &&
                S.ByCar && !S.Night && !S.Rain && !Scene.DroppedCar)
            {
                Scene.Opening="Вжух! И у нас пневма.";
                Scene.Answer="Домкрат верни, волшебник.";
                Scene.Detail=Aside::GarageJack;
                JackHeard=true;
            }
            return;
        }
        // Один и тот же жест стряхивает с рукава капли у моста или опилки на площади.
        const bool Sleeve=S.FreeCity && S.ByCar && !S.Rain && Scene.Beat==3 &&
            Scene.Entry>=.35-1.e-6 && Scene.Entry<=1.95+1.e-6;
        if (Sleeve && !SquareHeard && S.Near==Place::Square)
        {
            Scene.Opening="На фанере для полки морда пса!";
            Scene.Answer="Дратути! Уши-то не отпили.";
            Scene.Detail=Aside::SquareDog;
            SquareHeard=true;
        }
        else if (Sleeve && !CatchHeard && S.Near==Place::Bridge)
        {
            Scene.Opening="Я наш колпак из Кубены выудил!";
            Scene.Answer="Рыба моей мечты! На тринадцать?";
            Scene.Detail=Aside::BridgeCatch;
            CatchHeard=true;
        }
        else if (!StationHeard && Scene.Beat==0 && S.Near==Place::Station && S.ByCar)
        {
            Scene.Opening="Часы в Читырке сошлись с вокзальными.";
            Scene.Answer="Вот это поворот! Там тоже встали?";
            Scene.Detail=Aside::StationClock;
            StationHeard=true;
        }
        else if (!RainHeard && Scene.Beat==5 && S.Near==Place::Garage && S.Rain)
        {
            Scene.Opening="Утюг, тебе там нормально?";
            Scene.Answer="Норма-а-ально. У меня в кедах Кубена.";
            Scene.Detail=Aside::WetShoes;
            RainHeard=true;
        }
        else if (!ShopHeard && Scene.Beat==1 && S.FreeCity && S.Near==Place::Shop && S.ByCar)
        {
            Scene.Opening="Каспер взял две шаурмы. Одну нам.";
            Scene.Answer="Ничоси! Это точно наш Каспер?";
            Scene.Detail=Aside::ShopTreat;
            ShopHeard=true;
        }
        else if (Scene.Beat==4 && AtClub(S))
        {
            // Царёв отбивает такт у Читырки. История о басе и замке
            // багажника не меняет состояние машины. Один раз за сессию.
            Scene.Opening="Бас на двойке, а багажник сам открылся.";
            Scene.Answer="Как тебе такое, Илон Маск?";
            Scene.Detail=Aside::ClubBass;
            ClubHeard=true;
        }
    }
public:
    static constexpr double Threshold=90.,Window=30.;
    const Moment& Now() const {return Scene;}
    int Last() const {return Previous;}
    void Interrupt() {Scene={};}
    void Leave() {Apart=Grace=0.; Interrupt();}
    void Tick(double Dt,const Situation& S,unsigned Draw,const Activity* Lived=nullptr)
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
                Scene.Seconds>=Scene.Duration()-1.e-6) Interrupt();
            return;
        }
        // После встречи новая короткая потеря видимости не останавливает
        // часы. Полностью обновить окно можно лишь после новой разлуки.
        Grace=std::max(0.,Grace-Step);
        if (!S.Clear)
        {
            Apart=std::min(Threshold,Apart+Step);
            if (Apart>=Threshold-1.e-6) Grace=Window;
        }
        else Apart=0.;
        if (!S.Switched) return;
        const bool Ready=Grace>1.e-6 && !S.Cancel && S.Gap>=100. && S.Gap<=3000.;
        Apart=Grace=0.;
        if (!Ready) return;
        // Место и погода относятся к поступку, слышимость ответа — к встрече.
        if (Lived && Lived->Beat>=0 && Lived->Beat<6 && Lived->Beat!=Previous &&
            Lived->Start.Utug==S.Utug)
        {
            if (Lived->Playing())
            {
                auto Context=Lived->Start;
                Context.Clear=S.Clear;
                Context.Gap=S.Gap;
                Previous=Lived->Beat;
                Scene=Choose(Context,Previous);
                Scene.Entry=Lived->Elapsed;
            }
            else
            {
                // В паузе начинаем новый жест со своей репликой. Напарник
                // остался на месте, но дождь или освещение могли измениться.
                auto Context=S;
                Context.Near=Lived->Start.Near;
                Previous=PickActivity(Context,Previous,Lived->Beat,Draw);
                Scene=FollowUp(Context,Previous,*Lived);
            }
            if (Lived->Start.Near==S.Near && (S.Near!=Place::Bridge || !Lived->Start.Rain) &&
                (S.Near!=Place::Square || (Lived->Start.ByCar && !Lived->Start.Rain))) LocalExchange(S);
            return;
        }
        // Дождь, стоянка и ночь повышают шанс подходящей зарисовки.
        int Pool[9]={0,1,2,3};
        int Count=4;
        if (S.Rain) { Pool[Count++]=1; Pool[Count++]=3; }
        if (S.ByCar) Pool[Count++]=2;
        if (S.Night) Pool[Count++]=0;
        // Даже если напарник шёл следом и не успел начать занятие сам.
        if (!RainHeard && !S.Utug && S.Near==Place::Garage && S.Rain && S.Clear && S.Gap<=500.)
            Pool[Count++]=5;
        else if (!S.Utug && S.Clear && S.Gap<=500. && AtClub(S))
            Pool[Count++]=4;
        int N=0;
        for (int I=0;I<Count;++I) if (Pool[I]!=Previous) Pool[N++]=Pool[I];
        Previous=Pool[Draw%unsigned(N)];
        Scene=Choose(S,Previous);
        LocalExchange(S);
    }
};
}
