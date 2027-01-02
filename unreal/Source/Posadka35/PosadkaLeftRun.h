// №68 «Левый канал». На пульте остаются только прослушанные до конца дорожки.
#pragma once
#include "PosadkaLeftCues.h"
#include "PosadkaLeftGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaLeft
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Desk,Listen,Choose,Verse,Beat,Reply,Review};
inline int Input(const Reading& B)
{
    // На сходке микрофоны переключились на победителя, бокс или машину у черты.
    return B.First(67) ? 3:B.Extra(67) ? 2:1;
}

struct Order
{
    bool Entered=false;
    int Heard=0,Track=0,Pick=0;
    bool Sent=false,Missed=false,Assist=false,DoorMix=false;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        if (!Entered || B.Page!=68 || Heard<0 || Heard>7 || Track<0 || Track>3 ||
            Pick<0 || Pick>B.OptionsNow().Count()) return false;
        if (!Track ? Heard!=0:!(Heard&(1<<(Track-1)))) return false;
        if (DoorMix && (Pick!=3 || !B.Extra(12) || !B.Extra(67))) return false;
        if (!Pick) return !Sent && !Missed && !Assist;
        if (Track!=Input(B) || (Assist && !(Sent && Missed))) return false;
        return Pick!=2 || (!Missed && !Assist);
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("L68/")+char('0'+Heard)+char('0'+Track)+(DoorMix ? 'Z':char('0'+Pick))+
            char('0'+Sent)+char('0'+Missed)+char('0'+Assist)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("L68/"))
        {
            Reading R;
            if (S.size()<=11 || S[10]!='/' || S.substr(4,2).find_first_not_of("01234567")!=S.npos ||
                (S[6]!='Z' && (S[6]<'0' || S[6]>'3')) ||
                S.substr(7,3).find_first_not_of("01")!=S.npos || !R.Decode(S.substr(11))) return false;
            Next={true,S[4]-'0',S[5]-'0',S[6]=='Z' ? 3:S[6]-'0',S[7]=='1',S[8]=='1',S[9]=='1',S[6]=='Z'};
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
    int Match=1,Result=1,Playing=0;
    // Прослушивание локально. Сохраняем выбор только при отправке в сведение.
    bool Both=false,Preview=false;
    bool Told=false,Bell=false,Gate=false,Auto=false,Early=false,Rejected=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Found() const {return Track==Match;}
    static constexpr double Punch=1.6,Tolerance=.18;
    bool Window() const {return Now==Phase::Beat && std::abs(T-Punch)<=Tolerance+1.e-6;}
    void Cut(Phase P){Now=P;T=0.;Rejected=Preview=false;}
    Order Progress() const {return *this;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=68) return;
        Told=B.First(66);Result=B.Choice[67];Match=Input(B);
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Both=B.Extra(12) && B.Extra(67);
        Bell=B.Extra(12) && !DoorMix;Gate=!Bell && B.Extra(67);
        Playing=Track;
        Cut(Sent ? Phase::Reply:Pick ? Phase::Verse:Entered ? Phase::Desk:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Verse:return 3;
        case Phase::Listen:return 2;
        case Phase::Reply:return 4;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I ? I+1:int(!Told)];
        case Phase::Listen:
            if (Playing==Match)
                return I ? Sheet[5+Result]:Stream(Result==1 ? "m67_reply":Result==2 ? "m67_thanks":"m67_gate");
            if (Playing==Match%3+1) return I ? Sheet[4]:Stream("m67_line");
            return I ? Sheet[5]:Stream("m67_cousin");
        case Phase::Verse:
            if (Pick==3) return I==2 ? (Bell ? Chime:Doors):Sheet[I==0 ? 15:Bell ? 16:17];
            return Sheet[(Pick==2 ? 12:9)+I];
        case Phase::Reply:
            if (Pick==2) return Sheet[I==3 ? (Told ? 24:25):21+I];
            return I ? Sheet[17+I]:Roof;
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        const bool WasLit=Window();
        Clock+=Step;T+=Step;
        const bool Back=Tab && !E && !Digit;
        const bool Ok=E && !Tab && !Digit;
        const bool Number=Digit>=1 && Digit<=3 && !E && !Tab;
        switch (Now)
        {
        case Phase::Desk:
            if (Number) {Playing=Digit;Cut(Phase::Listen);}
            else if (Ok && Found()) Cut(Phase::Choose);
            else if (Ok) Rejected=true;
            return;
        case Phase::Choose:
            if (Back) Cut(Phase::Desk);
            else if (Ok && Both)
            {
                Bell=!Bell;Gate=!Gate;Preview=true;T=0.;
            }
            else if (Number && (Digit!=3 || Bell || Gate))
            {
                DoorMix=Digit==3 && Both && Gate;
                Pick=Digit;Cut(Phase::Verse);
            }
            return;
        case Phase::Beat:
        {
            if (Back) {Pick=0;DoorMix=Missed=Auto=Early=false;Cut(Phase::Choose);return;}
            if (Number && Digit==3 && Missed) Auto=true;
            // Помощь на самой доле. После неё ждём следующую, вручную доступно всё окно.
            const bool OnBeat=T-Step+1.e-6<Punch && T+1.e-6>=Punch;
            // Нажатие с последнего показанного зелёного кадра читается на следующем тике.
            if ((Auto && OnBeat) || (Ok && WasLit))
            {
                Assist=Auto && OnBeat;Sent=true;Cut(Phase::Reply);
            }
            else if (T+1.e-6>=Seconds)
            {
                Missed=true;Early=false;Cut(Phase::Beat);
            }
            else if (Ok)
            {
                Missed=true;Early=T<Punch;Rejected=true;
            }
            // С первой зелёной метки подсказка «Рано» уже не нужна.
            if (Window() || Auto) Rejected=false;
            return;
        }
        case Phase::Review:
            if (Back) {Pick=0;DoorMix=Sent=Missed=Assist=Auto=Early=false;Cut(Phase::Choose);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Desk);break;
        case Phase::Listen:Track=Playing;Heard|=1<<(Track-1);Cut(Phase::Desk);break;
        case Phase::Verse:Sent=Pick==2;Cut(Sent ? Phase::Reply:Phase::Beat);break;
        case Phase::Reply:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
