// №54. Школьный рейс у «Рубежа». Царёв отвечает за решение, Утюг за камеру.
#pragma once
#include "PosadkaBankYardRoad.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>

namespace PosadkaBusStop
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaBankYard::Road::Finish;
inline constexpr double Radius=4.;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

enum class Voice {None,Tsarev,Utug,Kasper,Anton,Vika};
enum class Phase {Idle,Entry,Observe,Check,Choose,Answer,Signal,Miss,Depart,Review};

// Сохраняем завершённые действия. Звонок и отъезд при загрузке идут с начала
// своего плана, окно фокуса открывается заново. Выплата только в книге глав.
struct Order
{
    Phase Resume=Phase::Idle;
    int Pick=0,Misses=0;
    bool Active() const {return Resume!=Phase::Idle;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        if (B.Page!=54 || Pick<0 || Pick>B.OptionsNow().Count() || Misses<0 || Misses>2) return false;
        switch (Resume)
        {
        case Phase::Observe:case Phase::Choose:return !Pick && !Misses;
        case Phase::Answer:return Pick>0 && !Misses;
        case Phase::Signal:return Pick>1;
        case Phase::Depart:case Phase::Review:return Pick>0 && !Misses;
        default:return false;
        }
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("B54/")+char('0'+int(Resume))+char('0'+Pick)+char('0'+Misses)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("B54/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || S[4]<'0' || S[4]>'9' || !R.Decode(S.substr(8))) return false;
            Next={Phase(S[4]-'0'),S[5]-'0',S[6]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Pick=0,Misses=0;
    bool Call=false,Seal=false,Detour=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Paid() const {return Pick==3 || (Pick==2 && Detour);}
    bool Third() const {return Call || Seal;}
    int DurationMs() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Answer:return 6000;
        case Phase::Check:return 4000;
        case Phase::Miss:return 2000;
        case Phase::Depart:return 8000;
        default:return 0;
        }
    }
    int Part() const {return std::min(3,int((T+1.e-6)*.5));}
    bool Audible() const {return DurationMs()>0;}
    double Departure() const {return Ready() ? 8.:Now==Phase::Depart ? T:0.;}
    double Open() const {return Pick==3 ? .65:1.;}
    double Close() const {return Open()+(Misses==0 ? 1.2:1.8);}
    bool Focus() const {return Now==Phase::Signal && (Misses>=2 || (T+1.e-6>=Open() && T<=Close()+1.e-6));}
    Order Progress() const
    {
        if (Now==Phase::Entry || !Active()) return {};
        return {Now==Phase::Miss ? Phase::Signal:Now==Phase::Check ? Phase::Observe:Now,Pick,Misses};
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=54) return;
        Call=B.BusCall();Seal=B.Waiver;Detour=B.Choice[53]==2;
        if (Saved.Valid(B)){Pick=Saved.Pick;Misses=Saved.Misses;Cut(Saved.Resume);}
        else Cut(Phase::Entry);
    }
    struct Word {Voice Actor;const char* Id;const char* Text;};
    Word Say() const
    {
        using enum Voice;
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I) return Call ? Word{Utug,"m54_right","Каспер был прав."}:Word{Utug,"m54_bus","Смотри. Школьный."};
            if (I==1) return {Vika,"m54_meter","Я включила счётчик."};
            return {Tsarev,"m54_kids","Пока дети здесь, стоим."};
        case Phase::Observe:return {None,"",Call ? "Сообщение Каспера":Seal ? "Лист из бардачка":"Громкая связь"};
        case Phase::Check:
            if (Call) return !I ? Word{Kasper,"m54_time","В шестнадцать тридцать пять."}:
                Word{Utug,"m54_screen","График на экране."};
            if (Seal) return !I ? Word{Utug,"m54_seal","Помнишь эту печать?"}:
                Word{Tsarev,"m54_clause","Простой за счёт Антона."};
            return !I ? Word{Vika,"m54_fine","Минус пятьдесят тысяч."}:
                Word{Utug,"m54_share","Это весь наш звук."};
        case Phase::Choose:return {None,"","Кто оплатит ожидание?"};
        case Phase::Answer:
            if (Pick==1)
            {
                if (!I) return {Tsarev,"m54_pay","Вычти из моей доли."};
                if (I==1) return {Utug,"m54_ours","Из нашей, брат."};
                return {Tsarev,"m54_mono","Опять пишемся в моно."};
            }
            if (Pick==2)
            {
                if (!I) return {Tsarev,"m54_shift","Антон, сдвинь начало."};
                if (I==1) return Detour ? Word{Anton,"m54_late","Уже перенёс. Вы где?"}:
                    Word{Anton,"m54_early","Рано вы. Простой ваш."};
                return {Utug,"m54_stamp","Снимем номер рейса."};
            }
            if (Call)
            {
                if (!I) return {Tsarev,"m54_ask","Каспер, скинь им график."};
                if (I==1) return {Kasper,"m54_sent","Уже у Вики."};
                return {Vika,"m54_check","Пришлите номер рейса."};
            }
            if (!I) return {Tsarev,"m54_paper","Вика, проверь договор."};
            if (I==1) return {Vika,"m54_seen","Вижу. Оттиск его."};
            return {Utug,"m54_attach","Приложим снимок."};
        case Phase::Signal:return {None,"",Focus() ? "Рейс в фокусе":"Поймай табличку в фокус"};
        case Phase::Miss:return {Utug,"m54_blur","Смазал. Давай ещё."};
        case Phase::Depart:
            if (!I) return {None,"",""};
            if (I==1) return Paid() ? Word{Vika,"m54_whole","Ладно. Доля целая."}:
                Word{Vika,"m54_debit","Я вычла пятьдесят."};
            if (I==2) return {Utug,"m54_sample","Дверь в тон хлопнула."};
            return {Tsarev,"m54_hook","Поставлю перед куплетом."};
        case Phase::Review:return {None,"",Paid() ? "Автобус уехал. Доля целая.":"Автобус уехал. Из доли вычтут 50 тысяч."};
        default:return {None,"",""};
        }
    }
    Voice Speaker() const {return Say().Actor;}
    const char* Key() const {return Say().Id;}
    const char* Line() const {return Say().Text;}
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Vika:return "ВИКА";
        case Voice::Kasper:return "КАСПЕР";
        case Voice::Anton:return "АНТОН";
        default:return "";
        }
    }
    void Advance(double Dt,int Option,bool Act,bool Switch=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Dt,.1);
        Clock+=Step;
        if (Now==Phase::Observe) {if (Act) Cut(Phase::Check);return;}
        if (Now==Phase::Choose)
        {
            if (Switch) Cut(Phase::Check);
            else if (Option>=1 && Option<=(Third() ? 3:2)) {Pick=Option;Cut(Phase::Answer);}
            return;
        }
        if (Now==Phase::Signal)
        {
            if (Switch) {Pick=Misses=0;Cut(Phase::Choose);return;}
            if (Act && Focus()) {Misses=0;Cut(Phase::Depart);return;}
            T=std::min(4.,T+Step);
            if (Act || (Misses<2 && T>Close()+1.e-6)) {++Misses;Cut(Phase::Miss);}
            return;
        }
        if (!Audible()) return;
        T+=Step;
        if (T+1.e-6<DurationMs()*.001) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Observe);break;
        case Phase::Check:Cut(Phase::Choose);break;
        case Phase::Answer:Cut(Pick==1 ? Phase::Depart:Phase::Signal);break;
        case Phase::Miss:Cut(Phase::Signal);break;
        case Phase::Depart:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
