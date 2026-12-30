// «Два ключа». Состояние истории хранится отдельно от профилей машин.
// Время планов, ввод QTE и фаза камеры не попадают в контрольную точку.
#pragma once
#include "PosadkaStoryCue.h"
#include "PosadkaStationLens.h"
#include "PosadkaStoryLens.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace PosadkaStory
{
enum class Job : uint8_t { Missed, Kept, Broken };
enum class Hero { Tsarev,Utyug };
enum class Stop : uint8_t { Start, Projector, Parts, Shop, Station, Paint, Square, Garage, End };
enum class Ending : uint8_t { Pending, Premiere, TsarevAlone, UtyugAlone, SecondTake };
enum class Phase { Travel, Scene, Choice, Brake, Finished };

struct Input
{
    double Metres=0.,GarageMetres=0.,SpeedKmh=0.;
    bool Press=false,Skip=false,Handbrake=false;
    int Pick=0;
    NumberView Plate=NumberView::Hidden;
    bool Tripod=false,TripodHeld=false;
};

struct Campaign
{
    Hero Lead=Hero::Tsarev,StationDriver=Hero::Tsarev;
    Stop Place=Stop::Start;
    Ending Final=Ending::Pending;
    Phase Mode=Phase::Travel;
    bool Film=false,Together=false,Caught=false,Negative=false,SecondPass=false;
    Job Mix=Job::Missed,Keys=Job::Missed;
    bool Compared=false,Live=false,Legacy=false,Receipt=false;
    Cue Brake;
    double Time=0.,Focus=0.;
    NumberView Framing=NumberView::Hidden;
    bool LostSight=false;
    // Съёмка с места использует тот же жест пассажира. Подъём и выдержка
    // остаются в текущем дубле, загрузка возвращает к выбору подхода.
    bool Tripod=false,TripodArmed=false;
    static constexpr double TripodLift=.46,TripodExposure=.70;

    static Hero Other(Hero Who) { return Who==Hero::Tsarev ? Hero::Utyug : Hero::Tsarev; }
    Hero Partner() const { return Other(Lead); }
    static constexpr double Radius(Stop At)
    {
        return At==Stop::Shop ? 45. : At==Stop::Station ? 55. : 35.;
    }
    double Radius() const { return Radius(Place); }
    static bool PhotoSpeed(double Kmh)
    {
        // Обе границы включены после перевода из м/с и см/с.
        return Kmh>=6.-1.e-7 && Kmh<=30.+1.e-7;
    }
    bool CanStart() const
    {
        return (Place!=Stop::Projector || Lead==Hero::Tsarev) && (Place!=Stop::Parts || Lead==Hero::Utyug);
    }
    bool Swap(double SpeedKmh,bool AtCar,bool Clear)
    {
        if (!Clear || !AtCar || !(SpeedKmh>=0. && SpeedKmh<1.) ||
            (Mode!=Phase::Travel && Mode!=Phase::Finished)) return false;
        TripodArmed=false;
        Lead=Partner();
        return true;
    }

    template<class TakeControl>
    bool Transfer(double SpeedKmh,bool AtCar,bool Clear,TakeControl Possess)
    {
        Campaign Next=*this;
        if (!Next.Swap(SpeedKmh,AtCar,Clear) || !Possess()) return false;
        TripodArmed=false;
        Lead=Next.Lead;
        return true;
    }

    // У малярки переснимает тот, кто держал камеру. Водителя следующего
    // заезда запоминаем только по его исходу, как при первом посещении.
    bool Retake()
    {
        if (Mode!=Phase::Travel || Place!=Stop::Paint || Lead==StationDriver) return false;
        StationDriver=Hero::Tsarev;
        SecondPass=true;
        Caught=false;
        return Go(Stop::Station);
    }

    bool Framed() const { return Mode==Phase::Scene || Mode==Phase::Choice; }
    bool Clue() const { return Place==Stop::Square && Film && Together && Caught && !Negative; }
    int Choices() const { return 2; }
    double Duration() const { return Place==Stop::End && !Legacy ? 32.:12.; }

    // Гром собирает ложное признание из рэп-куплета. Исходник защищает
    // Царёва от подмены, трезвый сменщик не даёт использовать фургон.
    // Улики и свидетель дают друзьям время вмешаться до эфира.
    bool WitnessStopsLive() const { return Live && ReceiptRescues(); }
    Ending Resolve(int Pick) const
    {
        const bool Private=Pick==1;
        if (Negative && Compared && Mix==Job::Kept && Keys==Job::Kept && Private)
            return Ending::SecondTake;
        if (Pick==2 && ReceiptRescues()) return Ending::Premiere;
        const bool Cut=Mix==Job::Broken && Keys!=Job::Kept;
        const bool Van=Keys==Job::Broken && Mix!=Job::Kept;
        const bool Heard=Together || Caught;
        const bool Backed=Together && Caught;
        // При двух предательствах за спиной друга одного разговора
        // мало. Важен и первый выбор — чью версию проверяли в ту ночь.
        if (Backed || (Private && (Heard || !Cut || !Van))) return Ending::Premiere;
        if (Cut && (!Van || Film)) return Ending::TsarevAlone;
        if (Van) return Ending::UtyugAlone;
        return Ending::Premiere;
    }
    bool Tragedy() const
    {
        return !Legacy && (Final==Ending::TsarevAlone || Final==Ending::UtyugAlone);
    }

    // Контрольная точка перед заездом не позволяет получить исход за счёт
    // загрузки между сигналом и проверкой фактической скорости автомобиля.
    std::array<uint8_t,8> Encode() const
    {
        const auto Flags=uint8_t(int(Film)+2*Together+4*Caught+8*Negative+
                                 16*int(Lead)+32*int(StationDriver)+64*SecondPass);
        // Не расширяем профиль. В v2 два исхода заданий занимают старшие
        // биты точки. Сверка, эфир и копия накладной — биты 3–5 финала.
        const uint8_t At=uint8_t(int(Place)+16*int(Mix)+64*int(Keys));
        const uint8_t End=uint8_t(int(Final)+8*Compared+16*Live+32*Receipt);
        const bool Extended=Receipt || Compared || Mix!=Job::Missed || Keys!=Job::Missed ||
                            (Place==Stop::End && !Legacy);
        return {'P','3','5',uint8_t(Extended ? 2:1),At,Flags,End,
                uint8_t(73+11*At+17*Flags+31*End)};
    }

    bool Decode(const uint8_t* Data,std::size_t Count)
    {
        if (!Data || Count!=8 || (Data[3]!=1 && Data[3]!=2)) return false;
        const bool V2=Data[3]==2;
        const int At=V2 ? Data[4]&15 : Data[4];
        const int End=V2 ? Data[6]&7 : Data[6];
        if (At>int(Stop::End) || End>int(Ending::SecondTake)) return false;
        Campaign C;
        C.Place=Stop(At);
        C.Legacy=!V2 && C.Place==Stop::End;
        if (V2)
        {
            C.Mix=Job((Data[4]>>4)&3);
            C.Keys=Job(Data[4]>>6);
            C.Compared=Data[6]&8;
            C.Live=Data[6]&16;
            C.Receipt=Data[6]&32;
            if (C.Mix>Job::Broken || C.Keys>Job::Broken ||
                (C.Mix!=Job::Missed && C.Place<Stop::Shop) ||
                (C.Keys!=Job::Missed && C.Place<Stop::Station) ||
                (C.Live && C.Place!=Stop::End)) return false;
        }
        C.Film=Data[5]&1;
        C.Together=Data[5]&2;
        C.Caught=Data[5]&4;
        C.Negative=Data[5]&8;
        C.Final=Ending(End);
        C.Lead=Data[5]&16 ? Hero::Utyug : Hero::Tsarev;
        C.StationDriver=Data[5]&32 ? Hero::Utyug : Hero::Tsarev;
        C.SecondPass=Data[5]&64;
        if ((C.SecondPass && C.Place!=Stop::Station) ||
            (C.Place<Stop::Paint && C.StationDriver!=Hero::Tsarev)) return false;
        const auto Bytes=C.Encode();
        if (!std::equal(Bytes.begin(),Bytes.end(),Data)) return false;
        if ((C.Place==Stop::End)!=(C.Final!=Ending::Pending) ||
            (C.Place==Stop::Start && C.Film) || (C.Place==Stop::Projector && !C.Film) ||
            (C.Place==Stop::Parts && C.Film) || (C.Place<Stop::Station && C.Together) ||
            (C.Place<Stop::Square && C.Caught) || C.Place==Stop::Garage ||
            (C.Negative && !(C.Film && C.Together && C.Caught)) ||
            (C.Final==Ending::SecondTake && !C.Negative) ||
            (C.Compared && (!C.Film || C.Place<Stop::Shop)) ||
            (C.Receipt && (C.Film || C.Place<Stop::Shop)) ||
            (V2 && C.Place==Stop::End && C.Final!=C.Resolve(C.Live ? 2:1))) return false;
        C.Interrupt();
        *this=C;
        return true;
    }

    // Возвращает true ровно в момент записи новой контрольной точки.
    bool Advance(double Dt,const Input& In)
    {
        if (!std::isfinite(Dt) || Dt<=0.) return false;
        switch (Mode)
        {
        case Phase::Finished:
            if (In.Press) Roll(); // повтор эпилога, без перезаписи
            break;
        case Phase::Travel:
            if (!(In.Metres>=0. && In.SpeedKmh>=0.)) break;
            if (Place==Stop::Station)
            {
                if (In.Metres<=Radius() && In.Press && In.SpeedKmh<1.)
                    return WithoutPhoto(); // очередь, авария или решение не ждать такси
                // Удержанием E до зоны перехвата выбираем засаду вместо
                // автозапуска ручника. После загрузки нужен новый нажим.
                TripodArmed=(TripodArmed || In.Tripod) && In.TripodHeld && !In.Skip && In.Metres<=110.;
                const bool Still=TripodArmed && In.SpeedKmh<1.;
                if ((In.Plate==NumberView::Front || In.Plate==NumberView::Rear) &&
                    In.Metres<=Radius() && (Still || (!TripodArmed && PhotoSpeed(In.SpeedKmh))))
                {
                    TripodArmed=false;
                    Tripod=Still;
                    Framing=In.Plate;
                    Time=Focus=0.;
                    Brake.Reset(SecondPass);
                    Mode=Phase::Brake;
                }
                break;
            }
            if (In.Press && In.SpeedKmh<1.)
            {
                if (Clue() && In.GarageMetres>=0. && In.GarageMetres<=Radius(Stop::Garage))
                {
                    Place=Stop::Garage;
                    Roll();
                }
                else if (CanStart() && (Place==Stop::Start || In.Metres<=Radius())) Roll();
            }
            break;
        case Phase::Brake:
        {
            if (Tripod)
            {
                if (In.Skip || !In.TripodHeld || Time>=6.-1.e-7 ||
                    !(In.Metres>=0. && In.Metres<=Radius() && In.SpeedKmh>=0. && In.SpeedKmh<1.))
                {
                    Interrupt();
                    return false;
                }
                // Считаем только часть кадра после подъёма телефона. Чужая
                // машина в кадре или другая сторона такси обнуляют выдержку.
                const double Step=std::min(Dt,.1);
                Time+=Step;
                if (In.Plate==Framing && Framing!=NumberView::Hidden)
                    Focus+=std::clamp(Time-TripodLift,0.,Step);
                else Focus=0.;
                if (Focus+1.e-7<TripodExposure) return false;
                Caught=true;
                return Go(Stop::Square);
            }
            if (In.Skip) return WithoutPhoto();
            // Нельзя зачесть прежний ракурс после обгона или перекрытия номерной рамки.
            Focus=In.Plate==Framing && Framing!=NumberView::Hidden ? Focus+std::min(Dt,.1):0.;
            const auto Result=Brake.Advance(Dt,In.Handbrake);
            if (Result==Outcome::Miss || (Result==Outcome::Success && !(In.Metres>=0. && In.Metres<=65.)))
                return Focus>0. ? Go(Stop::Paint):WithoutPhoto();
            if (Result==Outcome::Success)
            {
                Time+=Dt;
                if (Focus>=.15-1.e-7 && In.SpeedKmh>=0. && In.SpeedKmh<1.) { Caught=true; return Go(Stop::Square); }
                if (Time>=2.9) return Focus<.15 ? WithoutPhoto():Go(Stop::Paint);
            }
            break;
        }
        case Phase::Scene:
            Time+=Dt;
            // На 30/60 Гц сумма шагов иногда на несколько триллионных
            // меньше границы плана. Камера, субтитры и лицо читают одни часы.
            if (const double CutAt=4.*std::ceil(Time/4.); CutAt-Time<1.e-9)
                Time=CutAt;
            if (Time+1.e-6<Duration() && !In.Skip) break;
            Time=Duration();
            if (Place==Stop::Start || Place==Stop::Shop || Place==Stop::Square) Mode=Phase::Choice;
            else if (Place==Stop::End) Mode=Phase::Finished;
            else if (Place==Stop::Garage) { Negative=true; return Go(Stop::Square); }
            else if (Place==Stop::Paint) return Go(Stop::Square);
            else return Go(Stop::Shop);
            break;
        case Phase::Choice:
            if (In.Pick<1 || In.Pick>Choices()) break;
            if (Place==Stop::Start)
            {
                Film=In.Pick==1;
                return Go(Film ? Stop::Projector : Stop::Parts);
            }
            if (Place==Stop::Shop) { Together=In.Pick==1; return Go(Stop::Station); }
            Live=In.Pick==2;
            Final=Resolve(In.Pick);
            Place=Stop::End;
            Roll();
            return true;
        }
        return false;
    }
    // При смене машины или погоне заново подъехать к месту сцены.
    void Interrupt()
    {
        if (Place==Stop::Garage) Place=Stop::Square;
        if (Place==Stop::Projector) Compared=false;
        Mode=Place==Stop::End ? Phase::Finished : Phase::Travel;
        Time=Focus=0.;
        Tripod=TripodArmed=false;
        LostSight=false;
        Framing=NumberView::Hidden;
        Brake.Reset(SecondPass);
    }

private:
    bool ReceiptRescues() const
    {
        // Каспер узнаёт фургон по накладной, пока Гром успел только
        // навредить одному из друзей. С мастером, сменщиком или фото
        // этот исход и раньше обходился без трагедии.
        return Receipt && !Film && Together && !Caught &&
            ((Mix==Job::Broken && Keys==Job::Missed) || (Keys==Job::Broken && Mix==Job::Missed));
    }
    bool WithoutPhoto()
    {
        Go(Stop::Paint);
        LostSight=true;
        return true;
    }
    void Roll() { Time=0.; Mode=Phase::Scene; }
    bool Go(Stop Next)
    {
        if (Place==Stop::Station)
        {
            StationDriver=Lead;
            SecondPass=false;
        }
        Place=Next;
        Interrupt();
        return true;
    }
};
}
