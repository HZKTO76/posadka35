// №77. «Лот без цены». От общей Читырки до двери номера в «Севере».
#pragma once
#include "PosadkaLotCues.h"
#include "PosadkaSuiteRun.h"
#include <array>
#include <string>
#include <string_view>

namespace PosadkaLot
{
using PosadkaChapters::Reading;
// №60 и №77 у одной гостиницы. Используем уже проверенный выезд из бокса №53.
using PosadkaSuite::Venue,PosadkaSuite::Distance,PosadkaSuite::Radius;
inline constexpr auto Route=std::to_array(PosadkaBankYard::Road::Approach);
struct Bearing {double Metres,Angle;bool OnRoute;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    const auto H=PosadkaSuite::Guide(X,Y);
    const double Dx=H.Ahead.X-X,Dy=H.Ahead.Y-Y;
    return {H.Metres,std::atan2(FX*Dy-FY*Dx,FX*Dx+FY*Dy),H.OnRoute};
}

struct Order
{
    bool Entered=false,Done=false,Muted=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==77 && Entered && Pick>=0 && Pick<=2 && (Done || (!Muted && !Pick));
    }
    // L77/ уже занят маской шести пропущенных шагов №29.
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("T77/1")+char('0'+Done)+char('0'+Muted)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("T77/"))
        {
            Reading R;
            if (!S.starts_with("T77/1") || S.size()<=9 || S[8]!='/' || S[5]<'0' || S[5]>'1' ||
                S[6]<'0' || S[6]>'1' || S[7]<'0' || S[7]>'2' || !R.Decode(S.substr(9))) return false;
            Next={true,S[5]=='1',S[6]=='1',S[7]-'0'};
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
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    bool Public=false,Family=false,Repeated=false;
    static constexpr double FirstBuzz=1.,LastBuzz=1.7;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Window() const {return Now==Phase::Buzz && !Muted && T+1.e-6>=FirstBuzz && T+1.e-6<LastBuzz;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Reveal:return 3;
        case Phase::Buzz:return 1;
        case Phase::After:return 5;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        return I>=0 && I<Parts() ? Cue(Now,I,Public,Family,Muted,Pick):Quiet;
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    Order Progress() const
    {
        // При выходе до конца признания повторяем вибрацию вместе со сценой у двери.
        return {Entered,Done,Muted && Done,Pick};
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=77) return;
        Public=B.Choice[76]==2;
        Family=B.Extra(76) && !B.SpokePrivately();
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Entered ? Phase::Entry:!Done ? Phase::Buzz:!Pick ? Phase::Choice:Phase::After);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        // Аудиодрайвер идёт по реальному времени. Не теряем 250 мс на кадре в 350 мс.
        const double Step=std::min(5.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        // Отсчёт от кадра, который уже увидел игрок. Зажатая кнопка не считается.
        if (Now==Phase::Buzz && E && !Tab && !Digit && !Muted)
        {
            if (Window()) {Muted=true;Hit=T;Early=0.;}
            else if (T<FirstBuzz) Early=.48;
        }
        // Если подвисание съело подсказку, заново подаём и сигнал, и изображение.
        // Уже принятое нажатие сохраняем. Повтор один, чтобы избежать тупика.
        const double Skipped=std::min(LastBuzz,T+Step)-std::max(FirstBuzz,T);
        if (Now==Phase::Buzz && !Muted && !Repeated && Skipped>(LastBuzz-FirstBuzz)*.5+1.e-6)
        {
            Repeated=true;T=Early=0.;return;
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && (Digit==1 || Digit==2)) {Pick=Digit;Cut(Phase::After);}
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E) {Pick=0;Cut(Phase::Choice);}
            return;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Buzz);break;
        case Phase::Buzz:Cut(Phase::Reveal);break;
        case Phase::Reveal:Done=true;Cut(Phase::Choice);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
