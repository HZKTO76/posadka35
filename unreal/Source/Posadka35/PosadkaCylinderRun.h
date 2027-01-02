// №61 «Восемь цилиндров». Два пробных круга по одному маршруту.
// Утюг снимает проходы по команде Царёва. Скорость сама по себе очков не даёт.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaCylinderCues.h"
#include "PosadkaCylinderRoad.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <span>
#include <string>
#include <string_view>

namespace PosadkaCylinder
{
using Point=Road::Point;
using Reading=PosadkaChapters::Reading;
inline constexpr auto Home=Road::Loop[0];
inline constexpr double Radius=2.8,Width=8.,Window=13.,Slow=14.,Fast=42.;
inline double Gap(Point A,Point B=Home){return std::hypot(A.X-B.X,A.Y-B.Y);}
struct Order
{
    // -1 означает, что проезда ещё не было. Ноль — проехал, но без удачных дублей.
    int Own=-1,Rent=-1;
    bool operator==(const Order&) const=default;
    bool Active() const {return Own>=0 || Rent>=0;}
    bool Both() const {return Own>=0 && Rent>=0;}
    int Mask(int Pick) const {return Pick==1 ? Own:Rent;}
    int Frames(int Pick) const {return std::popcount(unsigned(std::max(0,Mask(Pick))));}
    void Keep(int Pick,int Bits)
    {
        // Сравниваются цельные дубли. Склеивать три разных круга нельзя.
        if ((Pick!=1 && Pick!=2) || Bits<0 || Bits>7) return;
        auto& Slot=Pick==1 ? Own:Rent;
        if (Slot<0 || std::popcount(unsigned(Bits))>Frames(Pick)) Slot=Bits;
    }
    bool Valid(const Reading& B) const
    {
        return B.Page==61 && Active() && Own>=-1 && Own<=7 && Rent>=-1 && Rent<=7;
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("C61/")+char('1'+Own)+char('1'+Rent)+"/"+B.Encode();
    }
    template<class Prior,class... Older>
    bool Load(std::string_view S,Reading& B,Prior& P,Older&... Rest)
    {
        Order Next;
        if (S.starts_with("C61/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || !R.Decode(S.substr(7))) return false;
            Next={S[4]-'1',S[5]-'1'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};

inline constexpr auto Size=std::size(Road::Loop);
inline const auto& Arc()
{
    static const auto Lengths=[]()
    {
        std::array<double,Size> S{};
        for (std::size_t I=1;I<Size;++I) S[I]=S[I-1]+Gap(Road::Loop[I-1],Road::Loop[I]);
        return S;
    }();
    return Lengths;
}

inline Point Along(double S)
{
    const auto& A=Arc();
    if (!(S>0.) || S>=A.back()) return Home;
    const auto I=std::size_t(std::upper_bound(A.begin(),A.end(),S)-A.begin());
    const auto P=Road::Loop[I-1],Q=Road::Loop[I];
    const double T=(S-A[I-1])/(A[I]-A[I-1]);
    return {P.X+(Q.X-P.X)*T,P.Y+(Q.Y-P.Y)*T};
}

enum class Cue {None,Roll,Kept,Missed,SlowDown,SpeedUp,Outside,Lost,Parked};
struct Run
{
    int Pick=0,Shot=0,Seen=0,Good=0;
    bool Desk=false,Compare=false,Failed=false,Blooper=false;
    // Только для текущего дубля. При загрузке остаются два лучших круга.
    bool ReturnFailed=false,Reconsider=false,BadPending=false;
    Event Playing=Event::None;
    double Left=0.;
    Point Last{};
    double S=0.,Flash=0.,FrameKmh=0.;
    Cue LastCue=Cue::None;
    bool Running() const {return Pick==1 || Pick==2;}
    bool Finish() const {return Running() && Arc().back()-S<=5.;}
    int Next() const {return std::popcount(unsigned(Seen));}
    double ToGo() const {return Arc().back()-S;}
    double Until() const {return Next()==3 ? ToGo():Arc().back()*(Next()+1)*.25-S;}
    bool Framed() const {return Running() && Next()<3 && std::abs(Until())<=Window;}
    bool SpeedOK() const {return FrameKmh>=Slow && FrameKmh<=Fast;}
    Point Aim() const {return Running() ? Along(S+12.):Home;}
    void Notice(Cue C){LastCue=C;Flash=1.5;}
    void Start(int Which,Point P)
    {
        if ((Which!=1 && Which!=2) || !(Gap(P)<=Radius)) return;
        *this={};Pick=Which;Last=P;Notice(Cue::Roll);
    }
    void Abort(){*this={};Notice(Cue::Lost);}
    void OffRoad()
    {
        const auto Previous=Playing;
        const auto Remaining=Left;
        Abort();
        if (Remaining>0.)
        {
            Playing=Previous;Left=Remaining;BadPending=true;
        }
    }
    // Разворачиваем кольцо по длине. На старте нельзя взять ближайший участок финиша,
    // срезать квартал или зачесть возвращение к гостинице по встречной полосе.
    void Observe(double Dt,Point P,double Kmh,bool Press)
    {
        if (!std::isfinite(Dt) || Dt<=0.) return;
        Flash=std::max(0.,Flash-Dt);
        if (!Running()) return;
        const auto& A=Arc();
        const double Hop=Gap(P,Last);
        if (!std::isfinite(Kmh) || !(Hop<=72.*std::min(.25,Dt)+.65))
        {
            OffRoad();return;
        }
        Last=P;
        double Best=Width,At=S;
        const double Reach=std::max(12.,Hop*1.8);
        bool Found=false;
        for (std::size_t I=1;I<Size;++I)
        {
            if (A[I]<S-Reach || A[I-1]>S+Reach) continue;
            const auto X=Road::Loop[I-1],Y=Road::Loop[I];
            const double Dx=Y.X-X.X,Dy=Y.Y-X.Y,L=A[I]-A[I-1];
            if (L<1.e-5) continue;
            const double U=std::clamp(((P.X-X.X)*Dx+(P.Y-X.Y)*Dy)/(L*L),0.,1.);
            const double D=Gap(P,{X.X+U*Dx,X.Y+U*Dy});
            const double M=A[I-1]+L*U;
            if (std::abs(M-S)<=Reach && D<=Best) {Best=D;At=M;Found=true;}
        }
        if (!Found) {OffRoad();return;}
        // После проверки непрерывности пути оцениваем E в показанном кадре.
        // Следующий шаг может уже вывести машину за зону или за предел 42 км/ч.
        if (Press && Next()<3)
        {
            if (!Framed()) Notice(Cue::Outside);
            else if (!SpeedOK()) Notice(FrameKmh<Slow ? Cue::SpeedUp:Cue::SlowDown);
            else
            {
                const int Bit=1<<Next();
                Good|=Bit;Seen|=Bit;Notice(Cue::Kept);
            }
        }
        S=At;FrameKmh=Kmh;
        while (Next()<3 && Until() < -Window) {Seen|=1<<Next();Notice(Cue::Missed);}
    }
    bool Park(Point P,Order& O)
    {
        if (!Finish() || !(Gap(P)<=Radius)) return false;
        O.Keep(Pick,Good);*this={};Notice(Cue::Parked);return true;
    }
};
}
