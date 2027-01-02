// №60. На стойке ключи получают оба героя. Ночью отвечает Утюг.
#pragma once
#include "PosadkaSuiteCues.h"
#include "PosadkaBankYardRoad.h"
#include "PosadkaStreetGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
namespace PosadkaSuite
{
using PosadkaChapters::Reading;
// Для вымышленного «Севера» берём проверенный карман на Советской.
// С №59 Читырка выходит из того же бокса, что в начале №53.
inline constexpr auto Venue=PosadkaBankYard::Road::Fork;
inline constexpr double Radius=2.8;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}
inline auto Guide(double X,double Y)
{
    using namespace PosadkaBankYard::Road;
    return PosadkaStreetGuide::Guide(Approach,X,Y,std::hypot(X-Start.X,Y-Start.Y)<20. ? 6.:12.);
}
enum class Phase {Idle,Entry,Desk,Wrong,Card,Choose,Answer,Night,Signal,Support,Review};
struct Order
{
    int Seen=0,Pick=0;
    bool Utug=false;
    int Reply=0; // 0 — нет ответа, 1 — два удара, 2 — дать другу отдохнуть.
    // После прерывания водитель может смениться. Очередь у стойки сохраняется.
    bool Swapped=false;
    bool UtugDrives() const {return Swapped ? Utug:!Utug;}
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==60 && Seen>=1 && Seen<=3 && Pick>=0 && Pick<=2 &&
            (!Pick || Seen==3) && Reply>=0 && Reply<=2 && (!Reply || Pick) &&
            (Seen==3 || Utug==(Seen==1));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("S60/")+char('0'+Seen)+char('0'+Pick)+char((Swapped ? 'A':'0')+Utug)+char('0'+Reply)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S60/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || !R.Decode(S.substr(9))) return false;
            const bool Changed=S[6]=='A' || S[6]=='B';
            if (!Changed && S[6]!='0' && S[6]!='1') return false;
            Next={S[4]-'0',S[5]-'0',S[6]=='1' || S[6]=='B',S[7]-'0',Changed};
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
    double T=0.,Clock=0.;
    int Club=1;
    bool Echo=false,Helped=false,Tapping=false,Miss=false;
    // Просьба пересмотреть ответ действует в текущем дубле. При загрузке
    // заново играем сохранённый ответ, не записывая состояние кнопки.
    bool ReturnToChoice=false,RepeatNight=false;
    static constexpr double Beat=.8,Window=.19;
    bool Active() const {return Now!=Phase::Idle;}
    bool InRoom() const {return Now>=Phase::Night;}
    bool OnBeat() const {return Tapping && std::abs(T-Beat)<=Window+1.e-6;}
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry: case Phase::Answer: case Phase::Night: case Phase::Support:return 3;
        case Phase::Wrong: case Phase::Card: case Phase::Review:return 2;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/2.4),0,std::max(0,Parts()-1));}
    bool Audible() const {return Parts()>0 && T+1.e-6<Parts()*2.4;}
    bool Ready() const {return Now==Phase::Review && !Audible();}
    Order Progress() const {return Seen ? static_cast<const Order&>(*this):Order{};}
    void Cut(Phase P){Now=P;T=0.;Tapping=Miss=ReturnToChoice=RepeatNight=false;}
    void Begin(const Reading& B,const Order& Saved,bool Friend=false)
    {
        *this={};
        if (B.Page!=60) return;
        Club=B.Choice[59];Echo=B.DawnEcho;Utug=Friend;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Helped=Reply==1;
        Cut(Reply ? Phase::Support:Pick ? Phase::Answer:Seen==3 ? Phase::Choose:Seen ? Phase::Desk:Phase::Entry);
    }
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return {Voice::None,"",""};
        switch (Now)
        {
        case Phase::Entry:return Sheet[I==2 ? 1+std::clamp(Club,1,3):I];
        case Phase::Wrong:return Sheet[(Utug ? 7:5)+I];
        case Phase::Card:return Sheet[(Utug ? 11:9)+I];
        case Phase::Answer:return Sheet[(Pick==2 ? 16:13)+I];
        case Phase::Night:return Sheet[(Pick==2 ? 22:19)+I];
        case Phase::Support:
            if (!Helped) return Sheet[(Pick==2 ? 36:29)+I];
            return Sheet[(Pick==2 ? 32:25)+(I==2 ? 3:I==1 && !Echo ? 2:I)];
        case Phase::Review:return Sheet[(Pick==2 ? 43:39)+(Helped ? 0:2)+I];
        default:return {Voice::None,"",""};
        }
    }
    Word Say() const {return Say(Audible() ? Part():-1);}
    // The file and its 2.4 s slot start at zero. Only the spoken caption
    // and articulation wait for both knocks on the headboard.
    double SpeechLead() const
    {
        return Now==Phase::Support && Helped && Pick==1 && !Part() ? .9:0.;
    }
    bool Knocking() const {return T+1.e-6<SpeechLead();}
    void Advance(double Dt,int Number,bool E,bool Switch=false,bool AudioHold=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        if (Now==Phase::Desk)
        {
            if (Number==1 || Number==2) Cut(Number==(Utug ? 2:1) ? Phase::Card:Phase::Wrong);
            return;
        }
        if (Now==Phase::Choose)
        {
            if (Number==1 || Number==2) {Pick=Number;Cut(Phase::Answer);}
            return;
        }
        if (Now==Phase::Signal)
        {
            if (Number==1) {Cut(Phase::Night);return;}
            if (Number==2) {Reply=2;Helped=false;Cut(Phase::Support);return;}
            if (!Tapping)
            {
                if (E) {Tapping=true;T=0.;Miss=false;}
                return;
            }
            if (E && OnBeat()) {Helped=true;Reply=1;Cut(Phase::Support);return;}
            T+=Step;
            if (E || T>Beat+Window+1.e-6) {Tapping=false;Miss=true;T=0.;}
            return;
        }
        if (Now==Phase::Review && (Switch || Number==1))
        {
            ReturnToChoice=Switch;RepeatNight=!Switch;
        }
        T=std::min(T+Step,Parts()*2.4);
        if (Audible()) return;
        if (Ready() && (ReturnToChoice || RepeatNight))
        {
            Reply=0;Helped=false;
            if (ReturnToChoice) {Pick=0;Cut(Phase::Choose);}
            else Cut(Phase::Night);
            return;
        }
        switch (Now)
        {
        case Phase::Entry:case Phase::Wrong:Cut(Phase::Desk);break;
        case Phase::Card:
            Seen|=Utug ? 2:1;
            if (Seen!=3) Utug=!Utug;
            Cut(Seen==3 ? Phase::Choose:Phase::Desk);
            break;
        case Phase::Answer:Cut(Phase::Night);break;
        case Phase::Night:Cut(Phase::Signal);break;
        case Phase::Support:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
