// №81 «До границы района». ДПС видит машину только через штатный Chase.
// Журнал хранит состояние дороги, без перемещения машины и самих экипажей.
#pragma once
#include "PosadkaLineCues.h"
#include "PosadkaLineRoad.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace PosadkaLine
{
using PosadkaChapters::Reading;
constexpr double ForkRange=12.,StopRange=9.,Deadline=60.;
inline double Gap(Node A,Node B){return std::hypot(A.X-B.X,A.Y-B.Y);}
inline bool Clear(int Stars,bool Seen,double Lost)
{
    return Stars==0 || (!Seen && std::isfinite(Lost) && Lost>=2.);
}
// Допустимый темп в тесном проезде. Учитывается и текущая посадка.
// Это оценка водителя для последующей реплики, без фиктивного удара.
inline int Pace(const Reading& B,double Ground)
{
    const int Base=Ground<85. ? 7:Ground<135. ? 12:18;
    return Base+(B.LetterIntact ? 7:0)+(B.First(53) ? 4:0);
}
enum class Pass {None,Early,Swap,Clean,Scrape,Box,Layby};
struct Order
{
    int Pick=0,Stars=0;
    bool Partner=false,Started=false;
    Pass Result=Pass::None;
    // Между развилкой и постом. После проезда исход уже записан в Result.
    bool Closed=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Pick!=0;}
    bool Past() const {return Result!=Pass::None;}
    bool Through() const {return Past() && Result!=Pass::Layby;}
    Node Anchor() const {return Past() ? Gate(Pick):Start;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=81 || Pick<1 || Pick>B.OptionsNow().Count() || Stars<0 || Stars>5) return false;
        if (Closed) return Started && Pick==1 && B.ExitOrder && !Past();
        if (!Started) return !Stars && !Past();
        switch (Result)
        {
            case Pass::None:return true;
            case Pass::Early:return Pick==1 && B.ExitOrder;
            case Pass::Layby:case Pass::Swap:return Pick==1;
            case Pass::Clean:case Pass::Scrape:return Pick==2;
            case Pass::Box:return Pick==3;
        }
        return false;
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("LN81/")+char('0'+Pick)+char('0'+Stars)+char('0'+Partner)+
            char('0'+Started)+(Closed ? 'C':char('0'+int(Result)))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order N;
        if (S.starts_with("LN81/"))
        {
            Reading R;
            if (S.size()<=11 || S[10]!='/' || S[7]<'0' || S[7]>'1' || S[8]<'0' || S[8]>'1' ||
                (S[9]!='C' && (S[9]<'0' || S[9]>'6')) || !R.Decode(S.substr(11))) return false;
            N={S[5]-'0',S[6]-'0',S[7]=='1',S[8]=='1',S[9]=='C' ? Pass::None:Pass(S[9]-'0'),S[9]=='C'};
            if (!N.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=N;return true;
    }
};

struct Run
{
    bool Live=false,Turned=false,Answered=false,Settled=false;
    Beat Playing=Beat::None,Next=Beat::None;
    double Time=0.,Elapsed=0.,Tap=-1.,Retry=0.;
    bool Pending(const Order& O) const {return O.Active() && !Live && (!O.Past() || O.Stars);}
    Node Target(const Order& O) const
    {
        if (!O.Active() || Pending(O)) return O.Anchor();
        return O.Past() ? Venue:Turned ? Gate(O.Pick):Turn(O.Pick);
    }
    bool Shortcut(const Reading& B) const {return B.ExitOrder && Elapsed+1.e-6<Deadline;}
    bool Speaking() const {return Playing!=Beat::None;}
    int Slot() const
    {
        return std::clamp(int((Time+1.e-6)/SlotSeconds),0,std::max(0,Parts(Playing)-1));
    }
    void Speak(Beat Part){Playing=Part;Time=0.;}
    void Offer(Beat Part)
    {
        if (!Speaking()) Speak(Part);
        else Next=Part;
    }
    void Advance(double Dt,double SpeechDt)
    {
        if (!std::isfinite(Dt) || Dt<=0.) return;
        if (Turned) Elapsed+=Dt;
        Retry=std::max(0.,Retry-Dt);
        if (!Speaking()) return;
        Time+=SpeechDt;
        if (Time+1.e-6<Parts(Playing)*SlotSeconds) return;
        if (Playing==Beat::Call) Answered=true;
        Speak(Next);Next=Beat::None;
    }
    // Бокс Мамы открывается ключом. Дежурному нужны два коротких сигнала.
    // Отец Бпанчика отвечает парой стуков, игрок даёт третий на паузе.
    static double First(const Reading& B){return B.FatherRow() ? .96:.18;}
    static double Last(const Reading& B){return B.FatherRow() ? 1.52:.86;}
    bool Window(const Reading& B) const {return Tap+1.e-6>=First(B) && Tap+1.e-6<Last(B);}
    bool Signal(const Reading& B,bool E,double Dt)
    {
        // На E смотрим на уже показанную полосу. Сдвигать её перед оценкой
        // нельзя даже в длинном кадре. При спорном вводе отсчёт продолжается.
        if (!E && Tap>=0. && std::isfinite(Dt) && Dt>0.) Tap+=Dt;
        if (Tap+1.e-6>=Last(B)) {Tap=-1.;Retry=.65;}
        if (!E) return false;
        if (!B.FatherRow() && !B.Extra(45)) return true;
        if (Tap<0.) {Tap=0.;Retry=0.;return false;}
        const bool Good=Window(B);
        Tap=-1.;Retry=Good ? 0.:.65;
        return Good;
    }
};
inline auto Directions(const Run& V,const Order& O,Node At)
{
    const Node Goal=V.Target(O);
    if (!O.Active() || V.Pending(O)) return PosadkaStreetGuide::Hint<Node>{Goal,Gap(At,Goal),false};
    auto Path=Route(O.Pick);
    // За пропущенным поворотом указываем обратно к нему, а не сразу к кафе.
    for (size_t I=0;I<Path.size();++I)
        if (Gap(Path[I],Goal)<.01) {Path=Path.first(I+1);break;}
    return PosadkaStreetGuide::Guide(Path,At.X,At.Y);
}
}
