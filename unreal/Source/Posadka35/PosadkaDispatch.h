// Решение диспетчера задаёт участок дороги. Координату кузова меняет
// исключительно интегратор движения, в том числе при переходе между полосами.
#pragma once
#include "PosadkaTraffic.h"
#include <limits>
#include <queue>

namespace PosadkaPursuit
{
using PosadkaTraffic::Flow;
using PosadkaTraffic::Route;
using PosadkaTraffic::Pose;
using PosadkaTraffic::Occupant;
using PosadkaTraffic::Sq;
struct Track
{
    int Path=-1;
    double S=0,Gap=0,Alignment=0;
};
enum class Duty { Contact, Intercept, Cover, Search };
struct Order
{
    Duty Role=Duty::Contact;
    Track Goal;
    int Junction=0;
};
struct Turn
{
    int Path=-1;
    double Entry=0,Exit=0;
};

inline double Forward(const Route& R,double From,double To)
{
    return R.Loop ? R.Wrap(To-From) : To-From;
}

// Идентификатор из traffic.bin связывает стоп-линии на разных полосах.
// Близость осей параллельных улиц сама по себе не разрешает переход.
template<class Visit>
void Exits(const Flow& F,int Path,const PosadkaTraffic::Junction& J,Visit Each)
{
    const auto& Lane=F.Roads[Path];
    const auto P=Lane.At(J.Gap);
    const double H=Lane.Bearing(J.Gap);
    for(int I=0;I<int(F.Roads.size());++I)
    {
        if(I==Path) continue;
        const auto& R=F.Roads[I];
        for(const auto& E:R.Lights) if(E.Id && E.Id==J.Id)
        {
            const auto Q=R.At(E.Gap);
            if(Sq(Q.X-P.X,Q.Y-P.Y)>81. || (!R.Loop && E.Gap+5.>R.Length)) continue;
            Each(I,E.Gap,std::cos(R.Bearing(E.Gap)-H));
        }
    }
}

// Кратчайший направленный путь по остановочным линиям, со штрафом
// за разворот. Запоминается только первый манёвр до следующего решения.
inline Turn RouteTo(const Flow& F,int Start,double S,Track Goal)
{
    if(Goal.Path<0 || (Goal.Path==Start && Forward(F.Roads[Start],S,Goal.S)>=-2.)) return {};
    struct State
    {
        int Lane;
        double At,Cost;
        Turn First;
        bool operator<(const State& B) const { return Cost>B.Cost; }
    };
    std::priority_queue<State> Pending;
    Pending.push({Start,S,0.,{}});
    std::vector<std::vector<double>> Best(F.Roads.size());
    double Limit=std::numeric_limits<double>::infinity();
    std::vector<double> Ends(F.Roads.size(),Limit);
    Turn Result;
    while(!Pending.empty())
    {
        const auto A=Pending.top();
        Pending.pop();
        if(A.Cost>=Limit) break;
        const auto& R=F.Roads[A.Lane];
        if(A.Lane==Goal.Path)
        {
            const double D=Forward(R,A.At,Goal.S);
            if(D>=-2 && A.Cost+D<Limit) { Result=A.First; Limit=A.Cost+D; }
        }
        // Конец двухполосной дороги без светофора. За 6 м до него
        // допускаем разворот к встречной полосе той же дороги. Фактическая
        // дуга проходит через обычный интегратор и проверку стены.
        if(!R.Loop && R.Length>14.)
        {
            const double End=R.Length-6.;
            const auto P=R.At(R.Length);
            const double Cost=A.Cost+std::max(0.,End-A.At)+38.;
            for(int I=0;I<int(F.Roads.size());++I)
            {
                const auto& Back=F.Roads[I];
                if(I==A.Lane || Back.Loop || Back.Length<14.) continue;
                const auto B=Back.At(0.);
                if(Sq(P.X-B.X,P.Y-B.Y)>25. || std::cos(R.Bearing(End)-Back.Bearing(6.))>-.95) continue;
                if(Cost>=Ends[I]) continue;
                Ends[I]=Cost;
                const Turn Next=A.First.Path>=0 ? A.First : Turn{I,End,6.};
                Pending.push({I,6.,Cost,Next});
            }
        }
        auto& Scores=Best[A.Lane];
        if(Scores.empty()) Scores.resize(R.Lights.size(),Limit);
        for(std::size_t I=0;I<R.Lights.size();++I)
        {
            const auto& J=R.Lights[I];
            double D=Forward(R,A.At,J.Gap);
            if(D< -2. || (A.First.Path>=0 && D<5.)) continue;
            const double Cost=A.Cost+std::max(0.,D);
            if(Cost>=Limit || Cost>=Scores[I]) continue;
            Scores[I]=Cost;
            Exits(F,A.Lane,J,[&](int Lane,double At,double Cos)
            {
                const Turn Next=A.First.Path>=0 ? A.First : Turn{Lane,J.Gap,At};
                Pending.push({Lane,At,Cost+(Cos<-.85 ? 38. : 7.),Next});
            });
        }
    }
    return Result;
}

inline Order Assign(const Flow& F,Track Seen,const Occupant& Report,double Lost,int Rank,int OwnPath=-1)
{
    Order O;
    O.Goal=Seen;
    O.Role=Lost>0. ? Duty::Search : Rank==0 ? Duty::Contact : Rank==1 ? Duty::Intercept : Duty::Cover;
    if(Seen.Path<0) return O;
    const auto& R=F.Roads[Seen.Path];
    const double Projection=Report.Vx*std::cos(R.Bearing(Seen.S))+Report.Vy*std::sin(R.Bearing(Seen.S));
    const double Speed=std::abs(Projection);
    const double Sign=Projection< -2. ? -1. : 1.;
    if(!Rank)
    {
        O.Goal.S=R.Wrap(Seen.S+Sign*(Lost>0. ? std::min(155.,Lost*std::clamp(Speed,6.,20.)) : 0.));
        return O;
    }
    // Для перехвата и двух флангов находим развилку и её боковые ветви.
    // На узлах только с обратной полосой развилки нет.
    double Nearest=std::clamp(90.+Speed*7.,120.,265.);
    int Fork=0;
    double At=0;
    std::vector<Track> Arms;
    for(const auto& J:R.Lights)
    {
        const double D=Sign>0 ? Forward(R,Seen.S,J.Gap) : Forward(R,J.Gap,Seen.S);
        if(D<9. || D>=Nearest) continue;
        Exits(F,Seen.Path,J,[&](int Lane,double Entry,double Cos)
        {
            if(std::abs(Cos)>.93) return;
            if(Fork!=J.Id) { Arms.clear(); Nearest=D; Fork=J.Id; At=J.Gap; }
            Arms.push_back({Lane,Entry});
        });
    }
    if(Fork)
    {
        O.Junction=Fork;
        if(Rank==1 && !Lost) O.Goal={Seen.Path,R.Wrap(At+Sign*7.)};
        else if(Rank<=int(Arms.size())+int(!Lost))
        {
            O.Goal=Arms[Rank-1-int(!Lost)];
            const auto& Branch=F.Roads[O.Goal.Path];
            // Боковой дозор уже приближается по нужной улице. Вместо
            // разворота поперёк пути игрока занимаем позицию перед её устьем.
            if(!Lost && OwnPath>=0 && OwnPath!=O.Goal.Path)
            {
                const auto& Feeder=F.Roads[OwnPath];
                for(const auto& Entry:Feeder.Lights)
                {
                    const auto A=Feeder.At(Entry.Gap),B=Branch.At(O.Goal.S);
                    if(Entry.Id==Fork && Sq(A.X-B.X,A.Y-B.Y)<81. &&
                       std::cos(Feeder.Bearing(Entry.Gap)-Branch.Bearing(O.Goal.S))<-.93)
                    {
                        O.Goal={OwnPath,Feeder.Wrap(Entry.Gap-16.)};
                        return O;
                    }
                }
            }
            O.Goal.S=Branch.Wrap(O.Goal.S+ (Lost ? std::min(148.,20.+Lost*9.) : 24.));
        }
        else O.Goal={Seen.Path,R.Wrap(At+Sign*(Rank==4 ? 68. : Rank==3 ? 39. : -16.))};
    }
    else
    {
        const double D=Rank==1 ? 63. : Rank==2 ? -32. : Rank==3 ? 105. : 146.;
        O.Goal={Seen.Path,R.Wrap(Seen.S+Sign*(D+(Lost>0 ? std::min(95.,Lost*4.) : 0.)))};
    }
    return O;
}

struct Handling
{
    double Maximum,Launch,Brake,Grip,Wheelbase;
};
inline constexpr Handling Limits(int Model)
{
    // м/с, м/с² и метры. У тяжёлой Нивы ниже предел поперечного
    // ускорения, у 21106 выше тяга на скоростной прямой.
    return Model==18 ? Handling{32.,3.2,7.4,5.5,2.20} :
           Model==19 ? Handling{49.,5.3,9.1,8.0,2.49} :
                       Handling{41.,4.2,8.4,6.8,2.49};
}
}
