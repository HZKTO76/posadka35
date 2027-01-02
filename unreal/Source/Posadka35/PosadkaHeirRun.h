// №65. Выбор передаваемой записи фиксируется только после звонка.
#pragma once
#include "PosadkaHeirCues.h"
#include "PosadkaHeirGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaHeir
{
using PosadkaChapters::Reading;
// Рома стоит на берегу в 68 см от края настила. Запуск с моста исключён.
inline bool AtBank(double X,double Y){return Foot(X,Y)<=1.55 && Y>=Meet.Y-.45;}
enum class Phase {Idle,Entry,Desk,Play,Miss,Found,Choose,Copying,Call,Review};

// Одна реплика за подход к мосту. При смене водителя и погоне умолкает.
struct Approach
{
    double Left=0.;
    bool Shown=false;
    void Step(double Dt,double X,double Y,double SpeedX)
    {
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        Left=std::max(0.,Left-std::min(.1,Dt));
        if (!Shown && X>=-286. && X<=-254. && SpeedX< -22./3.6 &&
            std::abs(Y-(-312.05+.06457*(X+315.18)))<4. && Guide(X,Y).OnRoute)
        {
            Shown=true;Left=2.4;
        }
    }
};
struct Order
{
    bool Heard=false,Help=false;
    int Pick=0;
    bool Missed=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Heard || Missed;}
    bool Valid(const Reading& B) const
    {
        return B.Page==65 && Heard!=Missed && (!Help || Heard) &&
            (!Pick || (Heard && Pick>=1 && Pick<=B.OptionsNow().Count()));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("H65/")+char('0'+Heard)+char('0'+Help)+char('0'+Pick)+
            char('0'+Missed)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("H65/"))
        {
            Reading R;
            if (S.size()<=9 || S[8]!='/' || S.substr(4,4).find_first_not_of("0123")!=S.npos ||
                S[4]>'1' || S[5]>'1' || S[7]>'1' || !R.Decode(S.substr(9))) return false;
            Next={S[4]=='1',S[5]=='1',S[6]-'0',S[7]=='1'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};

struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Lock=-1.;
    int Copy=0;
    bool Hit=false,Assist=false,Pressed=false;
    static constexpr double Margin=.23;
    static constexpr double Beat(){return Seconds;}
    bool Window() const {return Now==Phase::Play && !Pressed && std::abs(T-Beat())<=Margin+1.e-6;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=65) return;
        Copy=B.CinemaCopy;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Copying:Heard ? Phase::Choose:Missed ? Phase::Desk:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Call:return 3;
        case Phase::Play:case Phase::Copying:return 2;
        case Phase::Found:return 4;
        case Phase::Miss:return 1;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        constexpr Word None{Voice::None,"","",true};
        if (I<0 || I>=Parts()) return None;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I ? 3+I:Copy];
        case Phase::Miss:return Sheet[6];
        case Phase::Found:return Sheet[7+I];
        case Phase::Copying:return Pick>=1 && Pick<=3 ? Sheet[11+(Pick-1)*2+I]:None;
        case Phase::Call:return Sheet[17+I];
        default:return None;
        }
    }
    bool Audible() const {return T+1.e-6<Seconds*Parts() && Say(Part()).Actor!=Voice::None;}
    Word Say() const {return Say(Audible() ? Part():-1);}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        const bool Back=Tab && !Digit && !E;
        if (Ready())
        {
            if (Back) {Pick=0;Cut(Phase::Choose);}
            return;
        }
        if (Now==Phase::Choose)
        {
            if (Back) Cut(Phase::Desk);
            else if (!Tab && !E && Digit>=1 && Digit<=(Copy==3 ? 3:2))
            {
                Pick=Digit;Cut(Phase::Copying);
            }
            return;
        }
        if (Now==Phase::Desk)
        {
            if (Back && Heard) Cut(Phase::Choose);
            else if (!Tab && ((E && !Digit) || (!E && Digit==1 && Missed)))
            {
                Hit=Pressed=false;Assist=!E;Lock=-1.;Cut(Phase::Play);
            }
            return;
        }
        // Окно относится к уже показанному положению курсора.
        // Lock задаёт начало звука на новом кадре после чтения кнопки.
        const bool Lit=Window();
        T=std::min(T+Step,Seconds*Parts());
        if (Now==Phase::Play && !Pressed)
        {
            if (Assist && T+1.e-6>=Beat()) {Hit=Pressed=true;Lock=Beat();}
            else if (!Assist && (E || Tab))
            {
                Hit=E && !Tab && !Digit && Lit;
                Pressed=true;
                if (Hit) Lock=T;
            }
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:case Phase::Miss:Cut(Phase::Desk);break;
        case Phase::Play:
            if (Hit)
            {
                Heard=true;Missed=false;Help=Assist;
            }
            else if (!Heard) Missed=true;
            Cut(Hit ? Phase::Found:Phase::Miss);break;
        case Phase::Found:Cut(Phase::Choose);break;
        case Phase::Copying:Cut(Phase::Call);break;
        case Phase::Call:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
