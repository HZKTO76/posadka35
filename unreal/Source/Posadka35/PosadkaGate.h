// Зачёт рейса, отправление последнего автобуса и встреча у ворот.
// Позиция парковочного кармана в метрах карты Харовска, см. GateRoute.py.
#pragma once
#include "PosadkaGateTake.h"
#include "PosadkaDitch.h"

namespace PosadkaGate
{
enum class Desk { Closed,Pay,Check,Disputed,Ticket };
struct Visit
{
    Desk Menu=Desk::Closed;
    Take Scene;
    int Handoff=0; // №8 закончена только после реальной передачи роли
    bool Missed=false,NoStage=false;
    double Travel=-1.,Bay=1.e6;
    static constexpr double BayX=385.55,BayY=387.17;
    double Ahead=0.,Right=0.;
    void Aim(double X,double Y,double FX,double FY)
    {
        Ahead=(BayX-X)*FX+(BayY-Y)*FY;
        Right=(BayY-Y)*FX-(BayX-X)*FY;
    }
    const char* Side() const
    {
        if (std::abs(Right)<.38*std::abs(Ahead)) return Ahead>=0. ? "Впереди":"Позади";
        return Right>0. ? "Справа":"Слева";
    }
    static constexpr double Limit=55.;
    bool Boarding() const {return !Missed && Travel>=0. && Bay<=6.;}
    // Замер идёт до остановки у перрона. Уход с дороги не продлевает рейс.
    bool Ride(double Dt,double MapDistance,double X,double Y)
    {
        Bay=std::hypot(X-BayX,Y-BayY);
        if (Missed || (Menu==Desk::Ticket && Boarding())) return false;
        if (Travel<0.)
        {
            if (MapDistance>=0. && MapDistance<=300.) Travel=0.;
            return false;
        }
        if (Dt>0. && std::isfinite(Dt)) Travel+=std::min(.1,Dt);
        if (Travel+1.e-6<Limit) return false;
        Travel=Limit;
        Missed=true;
        return true;
    }
    static const char* Point(int N)
    {
        return N==6 ? "леспром":N==7 ? "привокзал":"полиция";
    }
    // После выхода с игры пробуем подъезд заново. Состоявшийся отъезд и
    // встреча сохраняются. Никаких сериализованных указателей на актёров.
    std::string Save(const PosadkaChapters::Reading& B,const PosadkaDitch::Search& D,
                     const PosadkaFreight::Trip& F,const PosadkaCafe::Trip& C) const
    {
        if (B.Page==7 && Missed) return "G1/1/"+B.Encode();
        if (B.Page==8 && Handoff) return std::string("G1/")+char('0'+Handoff)+"/"+B.Encode();
        return D.Save(B,F,C);
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& B,PosadkaDitch::Search& D,
              PosadkaFreight::Trip& F,PosadkaCafe::Trip& C)
    {
        if (!S.starts_with("G1/"))
        {
            if (!D.Load(S,B,F,C)) return false;
            *this={};
            return true;
        }
        PosadkaChapters::Reading Trial;
        if (S.size()<5 || S[4]!='/' || S[3]<'1' || S[3]>'3' || !Trial.Decode(S.substr(5)) ||
            Trial.Page!=(S[3]=='1' ? 7:8)) return false;
        B=Trial;
        D={}; F={}; C={}; *this={};
        if (S[3]=='1') { Missed=true; Travel=Limit; }
        else Handoff=S[3]-'0';
        return true;
    }
};
}
