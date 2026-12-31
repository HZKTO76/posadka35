// №58 «Город слышит». Точки в локальных метрах UE. Контакт определяет только ДПС.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaEscapeCues.h"
#include "PosadkaEscapeRoad.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaEscape
{
using Road::Point;
using PosadkaChapters::Reading;
inline constexpr double BlindSeconds=2.,StopRadius=4.;

// В файл не попадают уже исчезнувшие экипажи и положение машины.
// Незаконченный розыск возобновляется с последней стоянки, только по E.
struct Order
{
    int Route=0,Stars=0;
    bool Swapped=false;
    bool Active() const {return Route==1 || Route==2;}
    Point Anchor() const {return Swapped ? Road::Yard(Route):Road::Start;}
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Active() || B.Page!=58 || Stars<0 || Stars>5) return Prior;
        return std::string("D58/")+char('0'+Route)+char('0'+Stars)+char('0'+int(Swapped))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("D58/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || S[4]<'1' || S[4]>'2' || S[5]<'0' || S[5]>'5' ||
                (S[6]!='0' && S[6]!='1') || !R.Decode(S.substr(8)) || R.Page!=58) return false;
            Next={S[4]-'0',S[5]-'0',S[6]=='1'};
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

inline bool Hidden(int Stars,bool Seen,double Lost)
{
    return !Stars || (!Seen && std::isfinite(Lost) && Lost>=BlindSeconds);
}
inline int AtYard(Point P)
{
    for (int I:{1,2}) if (Road::Distance(Road::Yard(I),P)<=Road::Radius) return I;
    return 0;
}
struct Run
{
    Event Playing=Event::None;
    double Time=0.;
    bool Live=false,Introduced=false,HadSight=false,Searching=false,Close=false,Arrived=false;
    bool Speaking() const {return Playing!=Event::None;}
    void Speak(Event E) {Playing=E;Time=0.;}
    void Start(const Order& O,const Reading& B)
    {
        *this={};
        Live=true;Introduced=O.Swapped || !O.Stars;
        if (!O.Swapped && O.Stars) Speak(B.First(57) ? Event::Start:Event::Keys);
    }
    void Tick(double Dt,const Order& O,const Reading& B)
    {
        if (!std::isfinite(Dt) || Dt<=0. || !Speaking()) return;
        Time+=std::min(Dt,.25);
        if (Time+1.e-6<.001*DurationMs) return;
        if ((Playing==Event::Start || Playing==Event::Keys) && !Introduced && !O.Swapped && O.Stars)
        {
            Introduced=true;
            Speak(B.GuardStatement() ? Event::Witness:Event::All);
        }
        else Speak(Event::None);
    }
    void Observe(const Order& O,Point At,bool Seen,double Lost)
    {
        const bool Near=!O.Swapped && Hidden(O.Stars,Seen,Lost) && (Road::Distance(At,Road::Yard(1))<17. ||
            Road::Distance(At,Road::Yard(2))<17.);
        const bool Blind=O.Stars && Hidden(O.Stars,Seen,Lost);
        if (!Speaking())
        {
            if (Seen && Searching) Speak(Event::Found);
            else if (Near && !Close) Speak(Event::Near);
            else if (Blind && HadSight && !Searching) Speak(Event::Lost);
        }
        HadSight|=Seen;
        if (Seen || !O.Stars) Searching=false;
        else if (Blind) Searching=true;
        Close=Near;
    }
    bool Pending(const Order& O) const {return O.Active() && O.Stars && !Live;}
    Point Goal(const Order& O) const
    {
        if (!O.Active() || Pending(O)) return O.Anchor();
        return O.Swapped ? Road::Finish:Road::Yard(O.Route);
    }
    PosadkaStreetGuide::Hint<Point> Guide(const Order& O,Point At) const
    {
        const Point Aim=Goal(O);
        const double D=Road::Distance(At,Aim);
        if (D<15. || !O.Active() || Pending(O)) return {Aim,D,false};
        return PosadkaStreetGuide::Guide(Road::Path(O.Route,O.Swapped),At.X,At.Y);
    }
};
}
