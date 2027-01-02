// «Не выключай бит». Машина остаётся под управлением игрока.
// Отрезки припева привязаны к оставшемуся расстоянию, сам маршрут свободный.
#pragma once
#include "PosadkaRiver.h"
#include "PosadkaGate.h"

namespace PosadkaBeat
{
// От ранения у трапа до пробуждения Царёва за руль отвечает Утюг.
inline constexpr bool Injury(int Page){return Page>=18 && Page<=28;}

inline constexpr PosadkaRiver::Site Bay{-260.537985,-772.749312,.012955};
inline constexpr PosadkaRiver::Site Cot{-260.574257,-769.949547,-1.557842};
struct Drive
{
    int Line=0,Answers=0;
    double T=-1.,From=-1.,To=-1.,Side=0.;
    bool Taken=false,Hit=false,Parked=false;
    double At=-1.;
    const char* LeadIn() const
    {
        return Line==0 ? "Ты помнишь, где мы писали?":
            Line==1 ? "Низко над лужами, мимо огней…":"Один ключ в замке… а второй…";
    }
    const char* Answer(int Mix) const
    {
        if (Line==0)
            return Mix==0 ? "В твоём боксе. Только ты и я.":
                Mix==2 ? "Да весь первый ряд помнит!":
                Mix==3 ? "Я за стеклом стоял. Помню.":"В боксе. В один микрофон.";
        return Line==1 ? "Два гаража, да полжизни за ней.":"Второй ключ у меня. Слышишь?";
    }
    static const char* Silence(){return "Царь? Я здесь.";}
    bool Playing() const {return T>=0.;}
    bool Window() const {return !Hit && PosadkaRiver::Visit::Inside(T,2.4,4.2);}
    bool Duet() const {return Answers>=2;}
    void Interrupt() {At=T=-1.;Hit=false;}
    static int Track(const PosadkaChapters::Reading& B)
    {
        return B.Extra(13) ? 2:B.First(13) ? (B.Choice[12]==2 ? 0:1):3;
    }
    bool Due() const
    {
        return Taken && !Playing() && Line<3 && To>=0. && To<=(Line==0 ? 730.:Line==1 ? 485.:235.);
    }
    void Observe(double X,double Y,double Fx,double Fy,double Z)
    {
        From=PosadkaRiver::Parking.Range(X,Y);
        To=Bay.Range(X,Y);
        Side=(Bay.Y-Y)*Fx-(Bay.X-X)*Fy;
        Parked=std::abs(Bay.Ahead(X,Y))<=5. && std::abs(Bay.Right(X,Y))<=1.24 &&
            Fx*std::cos(Bay.Yaw)+Fy*std::sin(Bay.Yaw)>.72 && std::abs(Z+.27)<1.5;
    }
    // В журнал идут только законченные фразы. Незаконченная звучит с начала.
    std::string Save(const PosadkaChapters::Reading& B,const std::string& Previous) const
    {
        if (B.Page!=18 || !Taken) return Previous;
        return std::string("B1/")+char('0'+Line)+char('0'+Answers)+"/"+B.Encode();
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& B,PosadkaGate::Visit& Gate,
              PosadkaDitch::Search& D,PosadkaFreight::Trip& F,PosadkaCafe::Trip& C)
    {
        if (!S.starts_with("B1/"))
        {
            if (!Gate.Load(S,B,D,F,C)) return false;
            *this={};
            return true;
        }
        PosadkaChapters::Reading Trial;
        if (S.size()<7 || S[5]!='/' || S[3]<'0' || S[3]>'3' || S[4]<'0' || S[4]>S[3] ||
            !Trial.Decode(S.substr(6)) || Trial.Page!=18) return false;
        B=Trial;Gate={};D={};F={};C={};
        *this={};Taken=true;Line=S[3]-'0';Answers=S[4]-'0';
        return true;
    }
};
}
