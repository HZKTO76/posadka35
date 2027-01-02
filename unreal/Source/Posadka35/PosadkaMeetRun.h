// №67 «Ниже некуда». Выставочный контур, без изменения настройки машины в профиле.
#pragma once
#include "PosadkaMeetCues.h"
#include "PosadkaMeetGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaMeet
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Dial,Miss,Mark,Choose,Answer,Kin,Review};

// В журнал попадают устойчивые результаты. Не записываем каждое нажатие клапана.
struct Order
{
    bool Entered=false,Missed=false,Marked=false,Measured=false,Assist=false;
    int Height=0,Pick=0;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        if (!Entered || B.Page!=67 || Pick<0 || Pick>3) return false;
        if (!Marked) return !Measured && !Assist && !Height && !Pick;
        if (Measured ? Height!=45 && Height!=50:Height!=0) return false;
        if (Assist && (!Missed || Height!=45)) return false;
        return (Pick!=2 || Measured) && (Pick!=3 || B.CrewLift());
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        const int State=!Marked ? 0:!Measured ? 1:Height==45 ? 2:3;
        return std::string("M67/")+char('0'+State)+char('0'+Missed)+char('0'+Assist)+
               char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("M67/"))
        {
            Reading R;
            if (S.size()<=9 || S[8]!='/' || S.substr(4,4).find_first_not_of("0123")!=S.npos ||
                S[5]>'1' || S[6]>'1' || !R.Decode(S.substr(9))) return false;
            Next={true,S[5]=='1',S[4]!='0',S[4]>='2',S[6]=='1',
                  S[4]=='3' ? 50:S[4]=='2' ? 45:0,S[7]-'0'};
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
    int Target=0,Error=0;
    bool Lift=false,Told=false,AutoValve=false,Hasty=false;
    double Drop=0.,Speed=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    void Cut(Phase P){Now=P;T=0.;}
    Order Progress() const {return *this;}
    double DropMm() const {return Drop;}
    bool Still() const {return std::abs(Drop-Target)<.4 && std::abs(Speed)<2.;}
    bool Window() const {return Still() && Target>=45 && Target<=50;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=67) return;
        Told=B.First(66);Lift=B.CrewLift();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Target=Height;Drop=Height;AutoValve=Assist;
        Cut(Pick ? Phase::Answer:Marked ? Phase::Mark:Entered ? Phase::Dial:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Kin:return 4;
        case Phase::Miss:return 1;
        case Phase::Mark:case Phase::Answer:return 3;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        constexpr Word None{Voice::None,"",""};
        if (I<0 || I>=Parts()) return None;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I ? I+1:int(!Told)];
        case Phase::Miss:return Sheet[4+std::clamp(Error,1,3)];
        case Phase::Mark:return Sheet[I==0 ? (!Measured ? 10:Assist ? 9:8):I==1 ? 11:Lift ? 12:13];
        case Phase::Answer:return Pick>=1 && Pick<=3 ? Sheet[14+3*(Pick-1)+I]:None;
        case Phase::Kin:return Sheet[23+I];
        default:return None;
        }
    }
    bool Audible() const {return T+1.e-6<Seconds*Parts() && Say(Part()).Actor!=Voice::None;}
    Word Say() const {return Say(Audible() ? Part():-1);}

    // Точное решение для критически затухающей подвески на интервале между
    // импульсами. При смене направления сохраняется скорость кузова (мм/с).
    void Settle(double Dt)
    {
        constexpr double Rate=8.;
        const double D=Drop-Target,B=Speed+Rate*D,K=std::exp(-Rate*Dt);
        Drop=Target+(D+B*Dt)*K;
        Speed=(Speed-Rate*B*Dt)*K;
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        // Замер снимается по положению и скорости кузова в кадре с подсказкой.
        const bool WasStill=Still(),Lit=Window();
        Clock+=Step;Settle(Step);
        const bool Back=Tab && !E && !Digit;
        if (Now==Phase::Dial)
        {
            T+=Step;
            if (Back)
            {
                Target=0;Marked=true;Cut(Phase::Mark);
            }
            else if (!Tab && !E)
            {
                if (Digit==1 || Digit==2)
                {
                    Target=std::clamp(Target+(Digit==1 ? 5:-5),0,55);
                    AutoValve=false;
                }
                if (Digit==3 && Missed) {Target=45;AutoValve=true;}
            }
            else if (!Tab && E && !Digit)
            {
                if (Lit)
                {
                    Height=Target;Marked=Measured=true;Assist=AutoValve;Cut(Phase::Mark);
                }
                else
                {
                    Hasty=!Missed && !WasStill;Missed=true;Error=!WasStill ? 3:Target<45 ? 1:2;Cut(Phase::Miss);
                }
            }
            return;
        }
        if (Now==Phase::Choose)
        {
            if (Back)
            {
                Marked=Measured=Assist=AutoValve=false;Height=0;Cut(Phase::Dial);
            }
            else if (!Tab && !E && (Digit==1 || (Digit==2 && Measured) || (Digit==3 && Lift)))
            {
                Pick=Digit;Cut(Phase::Answer);
            }
            return;
        }
        if (Ready())
        {
            if (Back) {Pick=0;Cut(Phase::Choose);}
            return;
        }
        T=std::min(T+Step,Seconds*Parts());
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Dial);break;
        case Phase::Miss:Hasty=false;Error=0;Cut(Phase::Dial);break;
        case Phase::Mark:Cut(Phase::Choose);break;
        case Phase::Answer:Cut(Phase::Kin);break;
        case Phase::Kin:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
