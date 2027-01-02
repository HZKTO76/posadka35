// №43 «За стенкой». Две записи и монтаж Царёва. Порядок каналов свободный.
#pragma once
#include "PosadkaLetterRun.h"
#include "PosadkaWallTiming.h"

namespace PosadkaWall
{
using PosadkaChapters::Reading;
using Foley::Event;
namespace Road=PosadkaMothersYard::Road;
using PosadkaMothersYard::Distance;
enum class Phase {Idle,Arrival,Select,Listen,Miss,Voices,Choose,Copy,Walk,Preview,Review};
enum class Voice {None,Tsarev,Utug,Viper,Dyusha};
struct Order
{
    int Mask=0,Pick=0;
    bool Active() const {return Mask!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==43 && ((Mask>=1 && Mask<=3 && !Pick) || (Mask==7 && Pick>=0 && Pick<=2));
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("X43/")+char('0'+Mask)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("X43/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || !R.Decode(S.substr(7))) return false;
            Next={S[4]-'0',S[5]-'0'};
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
    PosadkaChapters::RetryLine Retry;
    int Channel=0;
    double T=0.,Clock=0.,Pressed=0.;
    bool Hit=false,Assist=false,Fire=false,Read=false,Truth=false;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Listening() const {return Now==Phase::Listen;}
    bool Marked(int I) const {return I>=1 && I<=3 && (Mask&(1<<(I-1)));}
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Listen:return Channel==3 ? Event::Difference:Channel==2 ? Event::Pipe:Event::Wall;
        case Phase::Miss:return Event::Miss;
        case Phase::Voices:return Event::Voices;
        case Phase::Preview:case Phase::Copy:return Pick==2 ? Event::Edit:Event::Full;
        case Phase::Walk:return Event::Walk;
        default:return Event::Arrival;
        }
    }
    bool Audible() const {return Active() && Now!=Phase::Select && Now!=Phase::Choose && Now!=Phase::Review;}
    double CueTime() const {return Foley::CueMs(Sound())*.001;}
    bool Window() const
    {
        const double D=T+1.e-6-CueTime();
        return Listening() && !Hit && (Assist || (D>=-.20 && D<.30));
    }
    void Cut(Phase P){Now=P;T=0.;Hit=false;Pressed=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=43) return;
        Truth=B.HonestWithMom();Read=B.Extra(42);Fire=B.Extra(34);
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Copy:Mask==7 ? Phase::Voices:Mask ? Phase::Select:Phase::Arrival);
    }
    int Part() const
    {
        if (Now==Phase::Voices) return std::min(3,int((T+1.e-6)/2.));
        if (Now==Phase::Arrival || Now==Phase::Copy || Now==Phase::Preview) return T+1.e-6>=2.;
        if (Now==Phase::Walk) return T+1.e-6>=1.6;
        return 0;
    }
    Voice Speaker() const
    {
        switch (Now)
        {
        case Phase::Arrival:return Part() ? Voice::Tsarev:Voice::Utug;
        case Phase::Voices:return Part()==0 ? Voice::Viper:Part()==1 ? Voice::Dyusha:
            Part()==2 ? Voice::Tsarev:Voice::Utug;
        case Phase::Miss:return Voice::Utug;
        case Phase::Preview:return !Part() ? Voice::Viper:Pick==2 ? Voice::None:Voice::Dyusha;
        case Phase::Copy:return Part() ? Voice::Utug:Voice::Tsarev;
        case Phase::Walk:return Part() ? Voice::Tsarev:Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Viper:return "ВАЙПЕР";
        case Voice::Dyusha:return "ДЮША";
        default:return "";
        }
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Arrival:return Part() ? "Я писал у стены. Сведём, как треки.":
            Fire && Read ? "Опять этот фургон. Я записал трубу.":Truth ?
            "Мама пустила за бокс. С трубы писал.":"Меня к трубе пустила. А про вахту зря я.";
        case Phase::Select:return Mask==3 ? "Обе метки есть. Вычти шум трубы из записи у стены.":
            !Mask ? "Найди спад компрессора на обеих записях.":
            Mask==1 ? "Стена готова. Найди тот же спад у трубы.":"Труба готова. Найди тот же спад у стены.";
        case Phase::Listen:
            // В режиме помощи звук идёт по часам дорожки даже до нажатия E.
            if (Channel==3 && (Assist || Hit) && T+1.e-6>=CueTime())
            {
                if (T+1.e-6>=5.) return Hit ? "Спад отмечен.":"Оба звука на записи. Подтверди метку.";
                if (T+1.e-6<3.34) return "Мотор стих. Слушай.";
                return T+1.e-6<4.22 ? "Справа звякнули ключи.":"Слева ответили железом.";
            }
            return Hit ? "Спад отмечен." :
            Channel==3 ? "Приглуши мотор перед звоном ключей.":"Поставь метку, когда стихнет компрессор.";
        case Phase::Miss:return "Давай придержу. Слушай, как он сдувается.";
        case Phase::Voices:return Part()==0 ? "С неё за охрану. Потом ворота открою.":
            Part()==1 ? "Вайпер, я за свой бокс уже отдал.":Part()==2 ?
            "Стой. Второй — Дюша. Тоже платит.":"Маме дать послушать? Она его знает.";
        case Phase::Preview:return !Part() ? "С неё за охрану. Потом ворота открою.":
            Pick==2 ? "В копии на месте второго голоса пауза.":"Вайпер, я за свой бокс уже отдал.";
        case Phase::Choose:return "Оригинал останется у Царёва. Что передать Утюгу?";
        case Phase::Copy:return Pick==1 ? (Part() ? "Сначала спрошу Дюшу.":"Держи весь дубль. Не выкладывай.") :
            (Part() ? "Оставь паузу. Сам доскажет.":"Тут только Вайпер. Дюшу вырезал.");
        case Phase::Walk:return Part() ? "Я у ворот. Два коротких, если что.":"За ключами я сам.";
        case Phase::Review:return Pick==1 ? "Утюг получил полный дубль.":"В копии для Утюга осталась только угроза.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Select && Key>=1 && Key<=(Mask==3 ? 3:2))
        {
            Channel=Key;Assist=false;Cut(Phase::Listen);return;
        }
        if (Listening() && E && !Hit)
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            Hit=true;Pressed=T;
        }
        if (Now==Phase::Miss)
        {
            using Line=PosadkaChapters::RetryLine;
            const auto Next=Retry.Read(T+std::min(.1,Dt),Key,E,true,Line::WorkshopMs);
            if (Next==Line::Action::Change) {Assist=false;Cut(Phase::Select);return;}
            if (Next!=Line::Action::None) {Assist=Next==Line::Action::Assist;Cut(Phase::Listen);return;}
        }
        if (Now==Phase::Choose && Key==3) {Cut(Phase::Voices);return;}
        if (Now==Phase::Choose && (Key==1 || Key==2)) {Pick=Key;Cut(Phase::Copy);return;}
        if (Now==Phase::Review && Key==2) {Cut(Phase::Preview);return;}
        if (Now==Phase::Review && Key==1) {Pick=0;Cut(Phase::Choose);return;}
        const double Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Arrival && At>=4.) Cut(Phase::Select);
        else if (Listening())
        {
            if (!Hit && !Assist && At>=CueTime()+.30) Cut(Phase::Miss);
            else if (Hit && At>=5. && At>=Pressed+.75)
            {
                Mask|=1<<(Channel-1);Assist=false;Cut(Mask==7 ? Phase::Voices:Phase::Select);
            }
        }
        else if (Now==Phase::Voices && At>=8.) Cut(Phase::Choose);
        else if (Now==Phase::Copy && At>=4.) Cut(Phase::Walk);
        else if (Now==Phase::Walk && At>=3.2) Cut(Phase::Review);
        else if (Now==Phase::Preview && At>=4.) Cut(Phase::Review);
    }
};
}
