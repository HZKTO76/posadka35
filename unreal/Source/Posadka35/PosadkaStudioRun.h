// №51. За разными каналами сидят разные герои. Передача наушников
// не меняет водителя Читырки, оставленной у ДК.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSpotRoad.h"
#include "PosadkaStudioGuide.h"
#include <algorithm>
#include <cmath>

namespace PosadkaStudio
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSpot::Road::DK;
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

enum class Phase {Idle,Entry,Desk,Listen,Cue,Miss,Mix,Choose,Answer,Review};
enum class Voice {None,Tsarev,Utug,Vika,Victoria};

struct Order
{
    int Heard=0;
    bool Friend=false,Assisted=false,Mixed=false;
    int Pick=0;
    bool Active() const {return Heard!=0;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        return B.Page==51 && Heard>=1 && Heard<=3 && (Heard==3 || (!Mixed && !Assisted)) &&
            Pick>=0 && (!Pick || (Mixed && Pick<=B.OptionsNow().Count()));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("S51/")+char('0'+Heard)+char('0'+Friend)+char('0'+Assisted)+
            char('0'+Mixed)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S51/"))
        {
            Reading R;
            if (S.size()<11 || S[9]!='/' || S.substr(5,3).find_first_not_of("01")!=std::string_view::npos ||
                !R.Decode(S.substr(10))) return false;
            Next={S[4]-'0',S[5]=='1',S[6]=='1',S[7]=='1',S[8]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,FromCard=-1.;
    // Только для показа, без изменения S51. Кисти используют общий ход часов.
    double TransferStart=-1.;
    bool TransferFrom=false;
    static constexpr double TransferLength=2.6;
    static constexpr double ReachDelay=.12;
    Phase NextChannel=Phase::Idle;
    bool Passing() const {return TransferStart>=0. && Clock-TransferStart+1.e-6<TransferLength;}
    bool Handling() const
    {
        return Now==Phase::Desk && Passing() && Clock-TransferStart+1.e-6>=ReachDelay;
    }
    void Pass()
    {
        NextChannel=Phase::Idle;
        if (!Passing())
        {
            TransferFrom=Friend;
            TransferStart=Clock;
        }
        else if (Clock-TransferStart+1.e-6<ReachDelay) TransferStart=-1.;
        Friend=!Friend;
    }
    void StartChannel(Phase Work)
    {
        TransferStart=-1.;
        NextChannel=Phase::Idle;
        if (Work==Phase::Mix) Assisted=true;
        Cut(Work);
    }
    // Обе руки заняты. До начала движения можно сразу перейти к каналу.
    // После захвата запоминаем одну команду. Отсчёт QTE пойдёт только на пульте.
    void AtDesk(double Step,int Key,bool E,bool Switch)
    {
        if (Switch) Pass();
        const auto Work=Key==1 && Heard==3 ? Phase::Cue:
            Key==2 && Heard==3 ? Phase::Mix:E ? Phase::Listen:Phase::Idle;
        if (Work!=Phase::Idle)
        {
            if (!Passing() || Clock-TransferStart+1.e-6<ReachDelay) {StartChannel(Work);return;}
            NextChannel=Work;
        }
        Clock+=Step;T+=Step;
        if (TransferStart<0. || Passing()) return;
        if (TransferFrom==Friend)
        {
            // Tab в середине движения возвращает предмет, когда обе руки освободятся.
            TransferFrom=!Friend;
            TransferStart=Clock;
        }
        else if (NextChannel!=Phase::Idle) StartChannel(NextChannel);
        else TransferStart=-1.;
    }
    int Deal=1;
    bool Coin=false,PassPhones=false,Reconsider=false;
    Phase Again=Phase::Idle;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=4.;}
    bool Audible() const {return Active() && Now!=Phase::Desk && Now!=Phase::Choose;}
    bool Apology() const {return Deal==2;}
    int Bit() const {return Friend ? 2:1;}
    Order Progress() const {return Heard ? static_cast<const Order&>(*this):Order{};}
    void Cut(Phase P){Now=P;T=0.;PassPhones=Reconsider=false;Again=Phase::Idle;}
    void Begin(const Reading& B,const Order& Saved,bool DriverFriend=false)
    {
        *this={};
        if (B.Page!=51) return;
        Deal=B.Choice[50];Coin=B.CoinTake;
        Friend=DriverFriend;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Answer:Mixed ? Phase::Choose:Heard ? Phase::Desk:Phase::Entry);
    }
    int Part() const
    {
        const int Count=Now==Phase::Entry || Now==Phase::Mix || Now==Phase::Answer ? 4:
            Now==Phase::Listen || Now==Phase::Review ? 2:1;
        return std::min(Count-1,int(std::min(8.,T+1.e-6)*.5));
    }
    double Fader(bool Channel) const
    {
        if (Now!=Phase::Mix && (Now!=Phase::Listen || Channel!=Friend)) return 0.;
        const auto Ramp=[](double X){X=std::clamp(X/.55,0.,1.);return X*X*(3.-2.*X);};
        return Ramp(T-.4)*(1.-Ramp(T-(Now==Phase::Mix ? 4.1:2.9)));
    }
    double Width() const {return Assisted ? .68:.24;}
    bool InRange(double At) const {return std::abs(At-2.)<=Width()+1.e-6;}
    struct Word {Voice Actor;const char* Id;const char* Text;};
    Word Say() const
    {
        using enum Voice;
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I) return Deal==2 ? Word{Utug,"m51_alone","А извиняться будешь наедине?"}:
                Deal==3 ? Word{Utug,"m51_live","Весь двор у приёмников."}:Word{Utug,"m51_key","Ключи на пульт не клади."};
            if (I==1) return Deal==2 ? Word{Tsarev,"m51_stay","Постой. Не уходи пока."}:
                Word{Tsarev,"m51_two","Два джингла. Одна кассета."};
            if (I==2) return {Victoria,"m51_booth","Виктория. Слышу вас обоих."};
            return {Tsarev,"m51_split","Пустим по одному."};
        case Phase::Listen:
            if (!I) return {None,"",Friend ? "Канал 2    /    Гараж БПАН":"Канал 1    /    Царёв"};
            if (!Friend) return {Tsarev,"m51_voice","Тут мой куплет. Слушай хвост."};
            return Coin ? Word{Utug,"m51_coin","Слышишь пятак? Наш, с ворот."}:
                Word{Utug,"m51_gate","Это наши ворота скрипят."};
        case Phase::Desk:return {None,"",Friend ? "Утюг    /    Шумы гаража":"Царёв    /    Дорожка с концерта"};
        case Phase::Cue:return {None,"",InRange(T) ? "Своди сейчас!":"Введи второй канал по сигналу."};
        case Phase::Miss:return {Victoria,"m51_late","Ещё раз. Я подскажу."};
        case Phase::Mix:
            if (I<2) return {None,"","Обе дорожки    /    Контрольная запись"};
            if (I==2) return {Vika,"m51_offer","Антон заплатит вдвое."};
            return {Vika,"m51_one","Если в титрах один Царёв."};
        case Phase::Choose:return {None,"","Виктория открыла микрофон. Чьи имена назвать?"};
        case Phase::Answer:
            if (!I) return Pick==3 ? Word{Tsarev,"m51_sorry","Утюг, я зря тебя обвинил."}:
                Pick==2 ? Word{Tsarev,"m51_mine","Пиши одного. Царёв."}:Word{Tsarev,"m51_all","Царёв и весь гараж БПАН."};
            if (I==1) return Pick==3 ? Word{Utug,"m51_heard","Слышал, брат. Давай вместе."}:
                Pick==2 ? Word{Utug,"m51_cut","Тогда наш канал я сниму."}:Word{Utug,"m51_first","С воротами мы в первый раз."};
            if (I==2) return {Victoria,"m51_share","Диск прочту. Хочу долю."};
            return Pick==3 ? Word{Tsarev,"m51_names","В титрах Утюг и весь БПАН."}:Word{Tsarev,"m51_price","А второе условие?"};
        case Phase::Review:
            if (Ready()) return {None,"",Pick==2 ? "В титрах только Царёв.":"Запись подписали вместе."};
            if (!I) return {Victoria,"m51_stop","Люди в опасности — я даю отбой."};
            return Pick==2 ? Word{Utug,"m51_solo","Дальше пой один."}:
                Word{Utug,"m51_agree","Договорились. Я за ключами."};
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
        case Voice::Victoria:return "ВИКТОРИЯ";
        default:return "";
        }
    }
    void Advance(double Dt,int KeyNumber,bool E,bool Switch=false,bool AudioHold=false)
    {
        // При доигрывании речи часы могут стоять ровно один или несколько кадров.
        // Принимаем команду в очередь, оставляя время реплики без изменений.
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        if (Now==Phase::Desk)
        {
            AtDesk(std::min(.1,Dt),KeyNumber,E,Switch);
            return;
        }
        else if (Now==Phase::Listen && Switch) PassPhones=!PassPhones;
        else if (Now==Phase::Miss)
        {
            if (KeyNumber==1) Again=Phase::Cue;
            if (KeyNumber==2) Again=Phase::Mix;
        }
        else if (Now==Phase::Cue && E)
        {
            if (InRange(T)) Cut(Phase::Mix);
            else {Assisted=true;Cut(Phase::Miss);}
            return;
        }
        else if (Now==Phase::Choose)
        {
            if (Switch) {Mixed=false;Pass();FromCard=Clock;Cut(Phase::Desk);return;}
            if (KeyNumber>=1 && KeyNumber<=(Apology() ? 3:2)) {Pick=KeyNumber;Cut(Phase::Answer);return;}
            if (E) {Cut(Phase::Mix);return;}
        }
        else if (Now==Phase::Review && KeyNumber==1) Reconsider=true;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Entry && At>=8.) Cut(Phase::Desk);
        else if (Now==Phase::Listen && At>=4.)
        {
            Heard|=Bit();
            // Наушники переходят после последнего слова, водитель остаётся за рулём.
            if (PassPhones) Pass();
            Cut(Phase::Desk);
        }
        else if (Ready() && Reconsider) {Pick=0;Cut(Phase::Choose);}
        else if (Now==Phase::Cue && At>=3.) {Assisted=true;Cut(Phase::Miss);}
        else if (Now==Phase::Miss && At>=2.) Cut(Again==Phase::Idle ? Phase::Desk:Again);
        else if (Now==Phase::Mix && At>=8.) {Mixed=true;Cut(Phase::Choose);}
        else if (Now==Phase::Answer && At>=8.) Cut(Phase::Review);
    }
};
}
