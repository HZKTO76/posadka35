// Из unreal — c++ -std=c++20 -O2 Tests/TrafficEnds.cpp -o Saved/TrafficEnds
// Saved/TrafficEnds Content/PosadkaData/runtime/traffic.bin --trace Saved/J21.csv > Saved/TrafficEnds.csv
// --before проверяет старое поведение бинарника, собранного со старым PosadkaTraffic.h.
// Стенд Flow в метрах UE. Без рендера, видимости камеры, Chaos и подвески.
#include "../Source/Posadka35/PosadkaTraffic.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaTraffic;

void Check(bool Ok,const char* Reason)
{
    if (!Ok) throw std::runtime_error(Reason);
}

int Active(const Flow& F)
{
    return int(std::count_if(F.Slots.begin(),F.Slots.end(),[](const Agent& A){return A.Active();}));
}

// Отсекаем ровно последние 530 м. За этой границей и на кольцах
// дополнительный лимит на одну полосу не должен применяться.
void CheckPopulation(const Flow& Base,int Lane,bool Before)
{
    const auto& R=Base.Roads[Lane];
    const auto Try=[&](double SiteGap,double LastGap)
    {
        auto F=Base;
        const double S=R.Length-SiteGap;
        const auto Site=R.At(S);
        F.Sites.clear();
        F.Sites.push_back({Lane,S,Site.X,Site.Y});
        int K=0;
        for (double D:{335.,365.,395.,LastGap})
        {
            auto& A=F.Slots[K++];
            A.Path=Lane;
            A.S=R.Length-D;
            A.Car=R.Sample(A.S,1);
        }
        const Occupant Viewer{Site.X,Site.Y+60.,0.,0.,0.};
        F.Populate(Viewer,nullptr,true);
        return Active(F);
    };
    const int Limit=(Before || R.Loop) ? 5 : 4;
    Check(Try(529.75,425.)==Limit && Try(530.25,425.)==5 &&
          Try(455.,529.75)==Limit && Try(455.,530.25)==5,"single-lane refill boundary");
}

struct Record
{
    int Peak=0,Removed=0,Overlaps=0,Live=0,Stopped=0,Downstream=0;
    double Brake=0.,Follower=0.,Accel=0.,NearestRemoval=1e6;
    double Gap=-1.,X=0.,Y=0.,Junction=1e6,BlockedTravel=0.,Restart=0.;

    void Output(std::string_view Scenario,int Lane,int Hz,int Wet,int Count,bool Before) const
    {
        std::cout<<(Before ? "before" : "after")<<','<<Scenario<<','<<Lane<<','<<Hz<<','<<Wet<<','<<Count
            <<','<<Peak<<','<<Removed<<','<<(Removed ? NearestRemoval : -1.)<<','<<Live<<','<<Stopped
            <<','<<Gap<<','<<X<<','<<Y<<','<<(Live ? Junction : -1.)<<','<<Downstream<<','<<Overlaps
            <<','<<Brake<<','<<Follower<<','<<Accel<<','<<BlockedTravel<<','<<Restart<<'\n';
    }

    void Compare(const Record& Other) const
    {
        // Пики ускорений измеряются за один кадр, при 30 Гц это два шага Flow.
        Check(Peak==Other.Peak && Removed==Other.Removed && Live==Other.Live && Stopped==Other.Stopped &&
            Downstream==Other.Downstream && std::abs(Gap-Other.Gap)<.0001 &&
            std::hypot(X-Other.X,Y-Other.Y)<.0001 && std::abs(Junction-Other.Junction)<.0001,
            "different terminal state across frame rates");
    }
};

Record Run(const Flow& Base,int Lane,int Hz,int Wet,int Count,std::string_view Kind,bool Before,std::ostream* Trace)
{
    auto F=Base;
    const auto& R=F.Roads[Lane];
    const bool Populate=Kind=="populate",Block=Kind=="restart";
    const auto End=R.Sample(R.Length,1);
    const Occupant Viewer{End.X-std::sin(End.Heading)*9.,End.Y+std::cos(End.Heading)*9.,End.Heading,0.,0.};
    // В только что заполненной полосе не мешаем случайные поездки с контрольной колонной.
    if (Populate)
    {
        std::erase_if(F.Sites,[Lane](const Flow::Site& Site){return Site.Path!=Lane;});
        F.Reset(Viewer);
        Check(Active(F)>0,"no civilian spawned at the endpoint");
    }
    else
    {
        F.Sites.clear();
        for (int K=0;K<Count;++K)
        {
            auto& A=F.Slots[K];
            A.Path=Lane;
            A.S=R.Length-(R.Loop ? 8. : 60.+18.*K);
            A.Car=R.Sample(A.S,K%5+1);
            A.Car.Speed=R.At(A.S).Limit*(1.-.16*Wet);
            A.Next=R.Near(A.S);
        }
    }
    const Occupant Obstacle=Body(R.Sample(R.Length-6.,1));
    Record M;
    M.Peak=Active(F);
    const auto Step=[&](bool Blocked)
    {
        const auto Prev=F.Slots;
        const double Start=F.Seconds;
        F.Advance(1./Hz,Viewer,nullptr,Wet,Blocked ? std::span(&Obstacle,1) : std::span<const Occupant>{});
        const double Dt=F.Seconds-Start;
        if (Dt<=0.) return;
        M.Peak=std::max(M.Peak,Active(F));
        for (int K=0;K<Flow::Capacity;++K)
        {
            const auto& A=F.Slots[K];
            const auto& P=Prev[K];
            if (P.Active() && (!A.Active() || A.Car.Distance<P.Car.Distance-1e-8))
            {
                ++M.Removed;
                M.NearestRemoval=std::min(M.NearestRemoval,std::hypot(P.Car.X-Viewer.X,P.Car.Y-Viewer.Y));
                if (!A.Active()) continue;
            }
            if (!A.Active()) continue;
            Check(A.Path==Lane && std::isfinite(A.S+A.Car.X+A.Car.Y+A.Car.Speed+A.Car.Heading) &&
                A.Car.Speed>=0. && A.S>=0. && A.S<=R.Length,"invalid path or pose");
            if (P.Active() && A.Car.Distance>=P.Car.Distance-1e-8)
            {
                const double Acc=(A.Car.Speed-P.Car.Speed)/Dt;
                M.Accel=std::max(M.Accel,Acc);
                double& Decel=K ? M.Follower : M.Brake;
                Decel=std::max(Decel,-Acc);
                Check(std::hypot(A.Car.X-P.Car.X,A.Car.Y-P.Car.Y)<.01+Dt*std::max(A.Car.Speed,P.Car.Speed),
                      "jump in a continuous trip");
            }
            if (Touch(A.Car,Viewer) || (Blocked && Touch(A.Car,Obstacle))) ++M.Overlaps;
            for (int J=0;J<K;++J)
                if (F.Slots[J].Active() && Touch(A.Car,Body(F.Slots[J].Car))) ++M.Overlaps;
        }
    };
    auto& Head=F.Slots[0];
    double Held=0.;
    if (Block)
    {
        for (int T=0;T<15*Hz;++T) Step(true);
        Held=Head.S;
        Check(Head.Active() && Head.Car.Brake && Head.Car.Speed<.01 &&
              std::abs(R.Length-Held-12.25)<.10,"failed to stop behind temporary obstacle");
        for (int T=0;T<3*Hz;++T) Step(true);
        M.BlockedTravel=Head.S-Held;
        Check(Head.Active() && std::abs(M.BlockedTravel)<.0001,"moved before obstacle was removed");
    }
    // За 60 секунд успевает остановиться и девятая машина колонны.
    const int Seconds=R.Loop ? 4 : Populate ? 60 : 45;
    for (int T=0;T<=Seconds*Hz;++T)
    {
        if (Trace && Lane==5 && Hz==60 && !Wet && Count==9 && T%6==0)
            for (int I=0;I<Count;++I)
            {
                const auto& A=F.Slots[I];
                if (A.Active())
                    *Trace<<T/60.<<','<<I<<','<<A.S-R.Lights.back().Gap<<','<<R.Length-A.S<<','
                          <<A.Car.X<<','<<A.Car.Y<<','<<A.Car.Heading<<','<<A.Car.Speed<<','<<A.Car.Brake<<'\n';
            }
        if (T<Seconds*Hz) Step(false);
    }
    if (Block && Head.Active()) M.Restart=Head.S-Held;
    for (const auto& A:F.Slots) if (A.Active())
    {
        ++M.Live;
        if (A.Car.Speed<.01 && A.Car.Brake) ++M.Stopped;
        const double Gap=R.Length-A.S;
        if (M.Gap<0. || Gap<M.Gap) { M.Gap=Gap; M.X=A.Car.X; M.Y=A.Car.Y; }
        M.Junction=std::min(M.Junction,std::abs(A.S-R.Lights.back().Gap));
        M.Downstream+=A.S>R.Lights.back().Gap;
    }
    Check(!M.Overlaps,"overlap with another traffic car, obstacle or player");
    if (R.Loop)
        Check(Head.Active() && !M.Removed && Head.S<120. && Head.Car.Distance>10. && Head.Car.Speed>.1,
              "loop did not cross its seam");
    else if (Before)
        Check(M.Removed>0 && M.NearestRemoval<11. && (Populate || !M.Live),
              "--before requires the old implementation");
    else
    {
        Check(!M.Removed && M.Live==(Populate ? M.Peak : Count),"visible end-of-lane removal");
        Check(M.Live==M.Stopped && std::abs(M.Gap-6.)<.01,"queue failed to stop at the end");
        Check(M.Junction>=8.-.01,"queue blocks the last junction");
        if (Populate) Check(M.Peak==4,"refill exceeds terminal capacity or never fills");
        if (Lane==5 && Count>4)
        {
            Check(M.Downstream==4 && std::abs(M.Junction-8.6)<.05,"wrong split around J21");
            // Стенд освобождает одно место за узлом. За 20 с пройдёт ровно один ожидающий.
            const auto Downstream=[&]()
            {
                return std::count_if(F.Slots.begin(),F.Slots.end(),[&](const Agent& A)
                    {return A.Active() && A.S>R.Lights.back().Gap;});
            };
            Head={};
            Check(Downstream()==3,"unexpected terminal queue order");
            for (int T=0;T<20*Hz;++T) Step(false);
            Check(Downstream()==4 && F.Slots[4].S>R.Lights.back().Gap+17.85 &&
                  !M.Overlaps && !M.Removed,"J21 did not resume safely");
        }
        if (Block) Check(M.Restart>6.1 && M.Restart<6.4,"no restart after obstacle was removed");
        Check(M.Accel<=2.301,"instant acceleration");
        Check(M.Brake<=7.401-1.4*Wet && M.Follower<=7.401-1.4*Wet,"stopping speed snapped to zero");
        if (!Populate && !Block)
            Check(M.Brake<=3.351-1.1*Wet,"leader exceeded normal braking at the endpoint");
    }
    // Не вычищаем припаркованную машину раньше штатного радиуса.
    F.Sites.clear();
    if (!Before && !R.Loop && !Populate && Count==1)
    {
        const Occupant Near{Head.Car.X+264.75,Head.Car.Y,0.,0.,0.};
        F.Advance(Flow::Tick,Near,nullptr,Wet);
        Check(Head.Active(),"removed before 265 m");
        const Occupant Far{Head.Car.X+265.25,Head.Car.Y,0.,0.,0.};
        F.Advance(Flow::Tick,Far,nullptr,Wet);
        Check(!Head.Active(),"still present beyond 265 m");
    }
    F.Advance(Flow::Tick,{End.X+700.,End.Y,0.,0.,0.},nullptr,Wet);
    Check(Active(F)==0,"stale agents after leaving the area");
    return M;
}
}

int main(int Argc,char** Argv)
{
    bool Before=false;
    std::string File,TraceName;
    for (int I=1;I<Argc;++I)
        if (std::string_view(Argv[I])=="--before") Before=true;
        else if (std::string_view(Argv[I])=="--trace" && I+1<Argc) TraceName=Argv[++I];
        else if (File.empty()) File=Argv[I];
        else return 2;
    if (File.empty()) File="Content/PosadkaData/runtime/traffic.bin";
    std::ofstream Trace;
    if (!TraceName.empty())
    {
        Trace.open(TraceName);
        if (!Trace) return 2;
        Trace<<std::setprecision(10)<<"seconds,slot,from_j21_m,to_end_m,x_m,y_m,yaw_rad,speed_mps,brake\n";
    }
    std::ifstream In(File,std::ios::binary);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    Flow Base;
    if (!Base.Load(Bytes.data(),Bytes.size()) || Base.Roads.size()!=10) return 2;
    std::cout<<"version,scenario,lane,hz,wet,seed_cars,peak,removed_nearby,closest_removal_m,live,stopped,"
                "end_gap_m,head_x,head_y,last_junction_gap_m,downstream,overlaps,slot0_decel_mps2,"
                "other_decel_mps2,max_accel_mps2,blocked_travel_m,restart_m\n"<<std::setprecision(9);
    for (int Lane=0;Lane<10;++Lane) for (int Wet:{0,1})
    {
        const auto& R=Base.Roads[Lane];
        if (R.Loop!=(Lane>=8) || R.Lights.empty() || (Lane==5 && R.Lights.back().Id!=21)) return 2;
        try { if (!Wet) CheckPopulation(Base,Lane,Before); }
        catch (const std::exception& E)
        {
            std::cerr<<"lane="<<Lane<<" "<<E.what()<<'\n';
            return 1;
        }
        const auto Test=[&](std::string_view Name,int Count)
        {
            Record Ref;
            for (int Hz:{60,30,120})
            {
                try
                {
                    const Record M=Run(Base,Lane,Hz,Wet,Count,Name,Before,Trace.is_open() ? &Trace : nullptr);
                    if (Hz==60) Ref=M;
                    else M.Compare(Ref);
                    M.Output(Name,Lane,Hz,Wet,Count,Before);
                }
                catch (const std::exception& E)
                {
                    std::cerr<<Name<<" lane="<<Lane<<" wet="<<Wet<<" Hz="<<Hz<<" count="<<Count
                             <<" "<<E.what()<<'\n';
                    return false;
                }
            }
            return true;
        };
        if (R.Loop) { if (!Test("loop",1)) return 1; continue; }
        for (int N:{1,4,5,Flow::Capacity}) if (!Test("queue",N)) return 1;
        if (!Test("restart",1) || !Test("populate",0)) return 1;
    }
    if (Trace.is_open()) { Trace.close(); if (!Trace) return 2; }
}
