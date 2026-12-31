// №57. Две четвёрки через закрытую штору. Сигнал принимает Утюг, ведёт Царёв.
#pragma once
#include "PosadkaBusStopRun.h"

namespace PosadkaEight
{
using PosadkaChapters::Reading;
using PosadkaBusStop::Venue;
using PosadkaBusStop::Distance;
using PosadkaBusStop::Radius;

enum class Voice {None,Tsarev,Utug,Anton};
enum class Phase {Idle,Entry,Ready,Lead,Count,Slip,Reply,Choose,Wait,Leave,Review};

struct Order
{
    Phase Resume=Phase::Idle;
    int Pick=0,Bar=0,Misses=0;
    bool Active() const {return Resume!=Phase::Idle;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        if (B.Page!=57 || Bar<0 || Bar>1 || Misses<0 || Misses>2) return false;
        switch (Resume)
        {
        case Phase::Ready:return !Pick;
        case Phase::Slip:return !Pick && Misses>0;
        case Phase::Reply:case Phase::Choose:return !Pick && Bar;
        case Phase::Wait:return Pick==1 && Bar;
        case Phase::Leave:return Pick==2 && Bar;
        case Phase::Review:return (Pick==1 || Pick==2) && Bar;
        default:return false;
        }
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("P57/")+char('A'+int(Resume))+char('0'+Pick)+char('0'+Bar)+char('0'+Misses)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("P57/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || S[4]<'A' || S[4]>'K' || !R.Decode(S.substr(9))) return false;
            Next={Phase(S[4]-'A'),S[5]-'0',S[6]-'0',S[7]-'0'};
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
    double Clock=0.,T=0.,Since=10.;
    int First=0,Pick=0,Bar=0,Hits=0,Misses=0,Last=-1,Serial=0;
    bool Broken=false,Good=false,BagLost=false,Witness=false,Help=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    int Total() const {return Now>=Phase::Reply ? 8:Bar*4+Hits;}
    int DurationMs() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Reply:case Phase::Wait:case Phase::Leave:return 6000;
        case Phase::Lead:return 2000;
        case Phase::Count:return Misses==2 ? 0:3000;
        case Phase::Slip:return 4000;
        default:return 0;
        }
    }
    bool Audible() const {return DurationMs()!=0;}
    int Part() const {return std::min(2,int((T+1.e-6)*.5));}
    double Centre() const {return .375+.75*Hits;}
    double Width() const {return Misses ? .28:.20;}
    bool Focus() const
    {
        return Now==Phase::Count && !Broken && Hits<4 &&
            (Misses==2 || std::abs(T-Centre())<=Width()+1.e-6);
    }
    Order Progress() const
    {
        if (!Active() || Now==Phase::Entry) return {};
        if (Now==Phase::Count && Broken) return {Phase::Slip,0,Bar,Misses+1};
        if (Now==Phase::Lead || Now==Phase::Count) return {Phase::Ready,0,Bar,Misses};
        return {Now,Pick,Bar,Misses};
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=57) return;
        First=B.ExitedFirst;
        BagLost=!B.First(56) && !B.First(36);
        Help=!B.First(56) && B.First(36);
        Witness=B.GuardStatement();
        if (!Saved.Valid(B)) {Cut(Phase::Entry);return;}
        Pick=Saved.Pick;Bar=Saved.Bar;Misses=Saved.Misses;
        Cut(Saved.Resume);
    }
    struct Word {Voice Actor;const char* Id;const char* Text;};
    Word Say() const
    {
        using enum Voice;
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I)
            {
                if (First==1) return {Utug,"m57_shoe","Старик туфлю вернул."};
                if (First==2) return {Utug,"m57_seat","Дед уже у окна."};
                return {Utug,"m57_both","Оба вышли."};
            }
            if (I==1) return {Tsarev,"m57_noise","Сирена глушит голос."};
            return {Utug,"m57_box","Стучи. Как в гараже."};
        case Phase::Ready:return {None,"",Bar ? "Первые четыре Утюг услышал.":"Дай Утюгу темп для прохода через зал."};
        case Phase::Lead:
            if (Misses==2) return {Tsarev,"m57_slow","Давай в своём темпе."};
            if (Bar) return {Tsarev,"m57_half","Теперь с пятой."};
            return {Tsarev,"m57_two","Две четвёрки. За мной."};
        case Phase::Count:return {None,"",Broken ? "Сирена заглушила стук.":
            Hits==4 ? "Услышал.":Misses==2 ? "По одному нажатию на удар.":"Стучи по крышке в такт."};
        case Phase::Slip:
            if (!I) return Misses==1 ? Word{Utug,"m57_hear","Шото слышно?"}:
                Word{Utug,"m57_again","Ещё раз. Помедленней."};
            return {Tsarev,"m57_here","Я тут. Не клади трубку."};
        case Phase::Reply:
            if (!I) return {Utug,"m57_cross","Восемь. Я у выхода."};
            if (I==1) return BagLost ? Word{Anton,"m57_return","Стой! Я с остатком!"}:
                Word{Anton,"m57_wait","Парни! Подождите!"};
            return Witness ? Word{Tsarev,"m57_shot","А стрелял-то он."}:
                Word{Tsarev,"m57_told","Он же нас торопил."};
        case Phase::Choose:return {None,"","Антон в глубине зала. Решает Царёв."};
        case Phase::Wait:
            if (!I) return {Utug,"m57_hurry","У нас пара секунд."};
            if (I==1) return {Tsarev,"m57_person","Антон! Давай руку!"};
            return {Anton,"m57_hand","Держи. Теперь беги!"};
        case Phase::Leave:
            if (!I) return {Utug,"m57_call","Он же нас зовёт."};
            if (I==1) return {Tsarev,"m57_friend","Я за тобой вернулся."};
            return {Utug,"m57_keys","Тогда ключи мне."};
        case Phase::Review:return {None,"",Pick==1 ? "Антон успел к машине.":"Без Антона доля меньше на 100 000 $."};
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
        case Voice::Anton:return "АНТОН";
        default:return "";
        }
    }
    void Advance(double Dt,int Option,bool Act)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Dt,.1);
        Clock+=Step;
        Since=std::min(10.,Since+Step);
        if (Now==Phase::Ready) {if (Act) Cut(Phase::Lead);return;}
        if (Now==Phase::Choose)
        {
            if (Option==1 || Option==2) {Pick=Option;Cut(Pick==1 ? Phase::Wait:Phase::Leave);}
            return;
        }
        if (Now==Phase::Count)
        {
            if (!Broken && Hits<4 && (Act || (Misses<2 && T+Step>Centre()+Width()+1.e-6)))
            {
                Last=Total();Good=Act && Focus();Since=0.;++Serial;
                if (Good) ++Hits;
                else Broken=true;
            }
            if (Misses==2 && Hits<4) return;
        }
        else if (!Audible()) return;
        T+=Step;
        if (T+1.e-6<DurationMs()*.001) return;
        switch (Now)
        {
        case Phase::Entry:case Phase::Slip:Cut(Phase::Ready);break;
        case Phase::Lead:Cut(Phase::Count);break;
        case Phase::Count:
            Hits=0;
            if (Broken) {Broken=false;++Misses;Cut(Phase::Slip);}
            else if (!Bar) {Bar=1;Cut(Phase::Count);}
            else Cut(Phase::Reply);
            break;
        case Phase::Reply:Cut(Phase::Choose);break;
        case Phase::Wait:case Phase::Leave:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
