// №28. До первых петухов. Дорога остаётся в живом городе.
// В журнале сохраняются остановки, а не промежуточные кадры разговора.
#pragma once
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace PosadkaDawn
{
using PosadkaChapters::Reading;
enum class Phase { Closed,Offer,Outbound,Collect,Home,Knock,ParcelShot,Bird,Question,Reply,Ask,Count,Answer,Verse,Review };
struct Take
{
    Phase Now=Phase::Closed;
    int Route=0,Notes=0;
    double T=0.,Clock=0.,Spare=0.,Wait=0.;
    bool Hidden=false,Voice=false,Hurt=false,Missed=false,Silent=false;
    bool Active() const {return Now!=Phase::Closed;}
    bool Inside() const {return Now>=Phase::Knock;}
    bool Ready() const {return Now==Phase::Review;}
    bool Duet() const {return Notes==2 && !Missed && !Silent;}
    int Choice() const {return std::min(3,Route);}
    int Destination() const {return Now>=Phase::Home ? 2:Route;}
    static int Crew(const Reading& B){return B.FoundryRide() ? 3:B.PharmacyRide() ? 4:0;}
    void Cut(Phase P){Now=P;T=0.;}
    bool Choose(const Reading& B,int Pick)
    {
        if (B.Page!=28 || Pick<1 || Pick>B.OptionsNow().Count()) return false;
        *this={};
        Route=Pick==3 ? Crew(B):Pick;
        Hidden=B.Choice[24]==2;
        Voice=B.Extra(24);
        Hurt=!B.First(21);
        Cut(Route==2 ? Phase::Home:Phase::Outbound);
        return true;
    }
    void Room()
    {
        Notes=0;Missed=Silent=false;
        Clock=Spare=Wait=0.;
        Cut(Phase::Knock);
    }
    // Оба окна полуоткрыты. Слишком ранний удар не превращаем в попадание
    // при следующем обновлении, удержание не даёт вторую долю.
    static constexpr double Start(int I){return .45+.75*I;}
    static constexpr double End(int I){return .95+.75*I;}
    bool Window() const
    {
        return Now==Phase::Count && !Missed && Notes<2 &&
            T>=Start(Notes)-1.e-7 && T<End(Notes)-1.e-7;
    }
    void Advance(double Dt,int Pick,bool Act)
    {
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        Wait=std::max(0.,Wait-std::min(.1,Dt));
        if (!Inside()) return;
        if (Now==Phase::Ask && (Pick==1 || Pick==2))
        {
            Silent=Pick==2;
            Cut(Silent ? Phase::Answer:Phase::Count);
        }
        else if (Now==Phase::Count && Act && Notes<2 && !Missed)
        {
            if (Window()) ++Notes;
            else Missed=true;
        }
        constexpr double Step=1./120.;
        Spare+=std::min(.1,Dt);
        while (Spare>=Step-1.e-8)
        {
            Spare-=Step;
            Clock+=Step;T+=Step;
            if (Now==Phase::Count && Notes<2 && T>=End(Notes)-1.e-7) Missed=true;
            const bool Next=T>=Duration()-1.e-7;
            if (Next && Now!=Phase::Ask && Now!=Phase::Review) Cut(Phase(int(Now)+1));
        }
    }
    double Duration() const
    {
        switch (Now)
        {
        case Phase::Knock:return 2.5;
        case Phase::ParcelShot:return 3.;
        case Phase::Bird:return 2.5;
        case Phase::Question:return 3.;
        case Phase::Reply:return 3.5;
        case Phase::Count:return 2.;
        case Phase::Answer:return 2.5;
        case Phase::Verse:return 3.5;
        default:return 0.;
        }
    }
    // По номеру встречи проверяем владельца посылки. В пути не запираем
    // карту, ремонт или обычную физику машины.
    int Seal() const {return Route==1 ? 2:Route==3 ? 1:3;}
    const char* Address() const
    {
        switch (Destination())
        {
        case 1:return "Дежурное окно";
        case 3:return "Проходная литейки";
        case 4:return "Попутка БПАН";
        default:return "Мотель «Старлет»";
        }
    }
    const char* Hint() const
    {
        return Route==1 ? "Вики просила показать чек ночной смены.":
            Route==3 ? "Ищи клеймо с бронзовой птицы.":
            "Водитель привёз коробку от динамиков.";
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (B.Page!=28 || !Route) return Prior;
        return std::string("N28/")+char('0'+Route)+(Now>=Phase::Home ? '1':'0')+"/"+B.Encode();
    }
    template<class Past,class... Others>
    bool Load(std::string_view S,Reading& B,Past& Previous,Others&... Rest)
    {
        Take Next;
        if (S.starts_with("N28/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || (S[5]!='0' && S[5]!='1') || !R.Decode(S.substr(7))) return false;
            const int Id=S[4]-'0';
            if (Id<1 || Id>4 || !Next.Choose(R,std::min(Id,3)) || Id!=Next.Route ||
                (Id==2 && S[5]!='1')) return false;
            if (S[5]=='1') Next.Cut(Phase::Home);
            B=R;Previous={};((Rest={}),...);
        }
        else if (!Previous.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};
inline bool Friend(const Take& V)
{
    return V.Now==Phase::Knock || V.Now==Phase::ParcelShot || V.Now==Phase::Reply || V.Now==Phase::Answer;
}
inline const char* Line(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Knock:return "Свои. Я обещал вернуться.";
    case Phase::ParcelShot:
        switch (V.Route)
        {
        case 1:return "Через два посёлка. Успел до пересменки.";
        case 2:return "Данк доставил. Отдал всё, что было.";
        case 3:return "Литейка передала. Прочтёшь, что написали?";
        default:return "БПАН. Вместо баса сегодня вот что.";
        }
    case Phase::Bird:return V.Hidden ? "Вики, а это из его сумки?":V.Voice ?
        "Я твоё голосовое три раза слушал.":"Вики, это та самая птица.";
    case Phase::Question:return V.Hidden ? "Ты давно знал? Мы же договорились.":
        V.Route==3 ? "«Второй куплет за тобой». А если не встану?":"Я боялся, что ты за мной не вернёшься.";
    case Phase::Reply:return V.Hidden ? "С той ночи. Думал, уберегу. Прости меня.":
        V.Route==3 ? "Тогда запишем лёжа. Ты мне брат, а не солист.":"Куда я без тебя? Мы ещё припев не свели.";
    case Phase::Answer:return V.Silent ? "Ладно. До утра я здесь.":V.Duet() ?
        "Как на репетиции. Теперь вступай.":"Сбился. Давай я пока просто посижу.";
    case Phase::Verse:return V.Silent ? "Подвинь стул поближе. Спасибо, брат.":
        V.Duet() ? "Пока ты стучишь, я знаю, где мой дом.":"Я и твой сбитый ритм узнаю. Останься.";
    default:return "";
    }
}
}
