// №92. Очная встреча после побега. Состояние дубля живёт до записи
// решения о Вите. Само чтение старых журналов не зависит от сцены.
#pragma once
#include "PosadkaClashRun.h"

namespace PosadkaTerms
{
enum Word {Quiet,Keys,Free,Catch,Bar,Tracks,Disc,Cost,Both,Protocol,ProtocolEcho,Roma,RomaEcho,Anton,AntonEcho,News,NewsEcho,Beat,Starlet,Wait,Count,Deal,Proof,Stay,After,Bridge,Crew,Last,CountWords};
struct Line {const char* Key;int Actor;const char* Text;int Limit;};
inline constexpr Line Lines[]{
    {"",-1,"",0},
    {"m92_keys",0,"Ключи на капот. Медленно.",2400},
    {"m92_free",2,"Я вам дверь открыл.",1900},
    {"m92_catch",1,"А я его за куртку поймал.",2400},
    {"m92_bar",1,"Это я дверь открыл.",1900},
    {"m92_tracks",0,"Следы торможения где, капитан?",2800},
    {"m92_disc",2,"У Гоши диск. Отдашь мне — уйдёте.",3100},
    {"m92_cost",0,"И сколько из нас уйдёт?",2300},
    {"m92_both",2,"Двое. Машину у башни оставлю.",2800},
    {"m92_protocol",1,"Номер дела у меня. Обе фамилии.",2900},
    {"m92_protocolecho",2,"Убери бумагу. Там мой голос.",2700},
    {"m92_roma",0,"Рома назвал место ещё до удара.",2900},
    {"m92_romaecho",2,"Значит, Дюша уже у вертолёта.",2800},
    {"m92_anton",1,"Антон знал про диск. Ты его убил.",3100},
    {"m92_antonecho",2,"Он и под конец молчал.",2200},
    {"m92_news",0,"Кто на камеру назвал нас убийцами?",3200},
    {"m92_newsecho",2,"Я и сниму с вас это дело.",2400},
    {"m92_beat",1,"Два удара. Помнишь, Царь?",2400},
    {"m92_starlet",1,"Помнишь наш первый мешап?",2400},
    {"m92_wait",1,"Я рядом. Решай, Царь.",2100},
    {"m92_count",0,"Раз. Два. Вдвоём.",1900},
    {"m92_deal",0,"По рукам. Сначала выведешь обоих.",3100},
    {"m92_proof",1,"Номер дела я оставлю себе.",2500},
    {"m92_stay",1,"Царь, я ему не верю.",2000},
    {"m92_after",1,"Царь… Ты меня слышишь?",2200},
    {"m92_bridge",0,"Дюша, поднимай борт.",2200},
    {"m92_crew",0,"Читырку не трогай. У неё два ключа.",3300},
    {"m92_last",0,"Он сам за нас всё решил.",2300},
};
static_assert(std::size(Lines)==CountWords);

enum class Scene {Off,Walk,Offer,Listen,Reply,Choose,Confirm,Result,End};
struct Take
{
    PosadkaClash::Take Start;
    Scene Now=Scene::Off;
    double T=0.,Clock=0.;
    int BeatIndex=0,Pending=0,Pick=0;
    bool Asked=false,Protocol=false,Roma=false,Answered=false,FirstUtug=false,Ticket=false;
    bool Active() const {return Now!=Scene::Off;}
    double ResultAge() const {return !Pick ? -1.:Now==Scene::End ? 7.:T;}
    void Begin(const PosadkaClash::Take& V,const PosadkaChapters::Reading& B)
    {
        *this={};
        if (!V.Active() || V.Game.Now!=PosadkaBend::Phase::Done || B.Page!=92) return;
        Start=V;Now=Scene::Walk;
        Protocol=B.Extra(91);Roma=B.Extra(86);Answered=B.Answered;
        Ticket=!B.First(79);FirstUtug=V.Game.FirstUtug;
    }
    Word Question() const {return Protocol ? Word::Protocol:Roma ? Word::Roma:Ticket ? Anton:News;}
    Word Current() const
    {
        switch (Now)
        {
        case Scene::Walk:return T+1.e-6>=3.65 && T+1.e-6<3.65+.001*Lines[Keys].Limit ? Keys:Quiet;
        case Scene::Offer:
            switch (BeatIndex)
            {
            case 0:return Free;
            case 1:return FirstUtug ? Tracks:Start.Game.Caught ? Bar:Catch;
            case 2:return Disc;
            case 3:return Cost;
            default:return Both;
            }
        case Scene::Listen:
            if (BeatIndex==0) return Question();
            return Protocol ? ProtocolEcho:Roma ? RomaEcho:Ticket ? AntonEcho:NewsEcho;
        case Scene::Reply:
            if (BeatIndex>0) return Count;
            return Answered ? Beat:Start.Game.Starlet ? Starlet:Wait;
        case Scene::Result:
            if (Pick==1)
            {
                if (T+1.e-6<3.5) return Deal;
                return Protocol ? Proof:Asked ? Stay:Crew;
            }
            if (T+1.e-6<1.84) return Quiet;
            if (T+1.e-6<4.14) return After;
            return Asked && Ticket && !Protocol && !Roma ? Last:Bridge;
        default:return Quiet;
        }
    }
    double Elapsed() const
    {
        if (Now==Scene::Walk) return T-3.65;
        if (Now!=Scene::Result) return T;
        if (Pick==1) return T+1.e-6<3.5 ? T:T-3.5;
        return T+1.e-6<4.14 ? T-1.84:T-4.14;
    }
    const Line& Cue() const {return Lines[Current()];}
    int Speaker() const {return Elapsed()+1.e-6<Cue().Limit*.001 ? Cue().Actor:-1;}
    float Voice() const
    {
        if (Speaker()<0) return 0.f;
        const double S=Elapsed(),D=Cue().Limit*.001-S;
        return float(std::clamp(10.*std::min(S,D-.14),0.,1.)*
            std::max(0.,.43+.27*std::sin(27.*S)+.16*std::sin(16.7*S)+.095*std::cos(51.*S)));
    }
    void Cut(Scene Next){Now=Next;T=0.;BeatIndex=0;}
    void Advance(double Dt,int Choice=0,bool Enter=false,bool Back=false)
    {
        if (!Active() || Now==Scene::End || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Dt,.1);
        const int Ms=Cue().Limit;
        T+=Step;Clock+=Step;
        switch (Now)
        {
        case Scene::Walk:if (T+1.e-6>=7.) Cut(Scene::Offer);break;
        case Scene::Offer:case Scene::Listen:case Scene::Reply:
            if (T+1.e-6>=Ms*.001+.24)
            {
                T=0.;++BeatIndex;
                if (Now==Scene::Offer && BeatIndex==5) Cut(Scene::Reply);
                else if (Now!=Scene::Offer && BeatIndex==(Now==Scene::Reply && !Answered ? 1:2))
                    Cut(Scene::Choose);
            }
            break;
        case Scene::Choose:
            if (Choice==3 && !Asked) {Asked=true;Cut(Scene::Listen);}
            else if (Choice==1 || Choice==2) {Pending=Choice;Cut(Scene::Confirm);}
            break;
        case Scene::Confirm:
            if (Back) {Pending=0;Cut(Scene::Choose);}
            else if (Enter && T>=.32) {Pick=Pending;Cut(Scene::Result);}
            break;
        case Scene::Result:if (T+1.e-6>=7.) Cut(Scene::End);break;
        default:break;
        }
    }
};
}
