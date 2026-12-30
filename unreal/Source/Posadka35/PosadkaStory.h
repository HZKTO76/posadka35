// «Два ключа». Состояние истории хранится отдельно от профилей машин.
// Время планов, ввод QTE и фаза камеры не попадают в контрольную точку.
#pragma once
#include "PosadkaStoryCue.h"
#include "PosadkaStationLens.h"
#include "PosadkaStoryLens.h"
#include <array>
#include <cstdint>

namespace PosadkaStory
{
enum class Hero { Tsarev,Utyug };
enum class Stop : uint8_t { Start, Projector, Parts, Shop, Station, Paint, Square, Garage, End };
enum class Ending : uint8_t { Pending, Premiere, Evidence, Sale, SecondTake };
enum class Phase { Travel, Scene, Choice, Brake, Finished };

struct Input
{
    double Metres=0.,GarageMetres=0.,SpeedKmh=0.;
    bool Press=false,Skip=false,Handbrake=false;
    int Pick=0;
    NumberView Plate=NumberView::Hidden;
};

struct Campaign
{
    Hero Lead=Hero::Tsarev,StationDriver=Hero::Tsarev;
    Stop Place=Stop::Start;
    Ending Final=Ending::Pending;
    Phase Mode=Phase::Travel;
    bool Film=false,Together=false,Caught=false,Negative=false,SecondPass=false;
    Cue Brake;
    double Time=0.,Focus=0.;
    NumberView Framing=NumberView::Hidden;
    bool LostSight=false;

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
        Lead=Partner();
        return true;
    }

    template<class TakeControl>
    bool Transfer(double SpeedKmh,bool AtCar,bool Clear,TakeControl Possess)
    {
        Campaign Next=*this;
        if (!Next.Swap(SpeedKmh,AtCar,Clear) || !Possess()) return false;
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
    int Choices() const { return Place==Stop::Square ? 3+int(Negative) : 2; }

    // Контрольная точка перед заездом не позволяет получить исход за счёт
    // загрузки между сигналом и проверкой фактической скорости автомобиля.
    std::array<uint8_t,8> Encode() const
    {
        const auto Flags=uint8_t(int(Film)+2*Together+4*Caught+8*Negative+
                                 16*int(Lead)+32*int(StationDriver)+64*SecondPass);
        return {'P','3','5',1,uint8_t(Place),Flags,uint8_t(Final),
                uint8_t(73+11*int(Place)+17*Flags+31*int(Final))};
    }

    bool Decode(const uint8_t* Data,std::size_t Count)
    {
        if (!Data || Count!=8 || Data[4]>int(Stop::End) || Data[6]>int(Ending::SecondTake)) return false;
        Campaign C;
        C.Place=Stop(Data[4]);
        C.Film=Data[5]&1;
        C.Together=Data[5]&2;
        C.Caught=Data[5]&4;
        C.Negative=Data[5]&8;
        C.Final=Ending(Data[6]);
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
            (C.Final==Ending::SecondTake && !C.Negative)) return false;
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
                if (In.Plate!=NumberView::Hidden && In.Metres<=Radius() && PhotoSpeed(In.SpeedKmh))
                {
                    Framing=In.Plate;
                    Focus=0.;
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
            if (Time+1.e-6<12. && !In.Skip) break;
            Time=12.;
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
            Final=Ending(In.Pick);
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
        Mode=Place==Stop::End ? Phase::Finished : Phase::Travel;
        Time=Focus=0.;
        LostSight=false;
        Framing=NumberView::Hidden;
        Brake.Reset(SecondPass);
    }

private:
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
