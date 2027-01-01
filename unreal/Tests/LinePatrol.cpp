// №81. Запускаем дорожный поток, экипажи и ленту на реальных полосах.
// ВАЗ-2114 едет по траектории LineRoad.py. Физика удара, повреждения,
// рельеф под постом и разворот камеры требуют проверки в UE.
// После LineRoad.py, из unreal/:
// python3 -B Tests/LinePatrol.py Content/PosadkaData Saved/Line Saved/Line
// c++ -std=c++20 -O2 Tests/LinePatrol.cpp -o Saved/Line/LinePatrol
// Saved/Line/LinePatrol Content/PosadkaData/runtime/traffic.bin Saved/Line Saved/Line
// Сравнение (comparison=1) проверяет остановку у открытого створа вместо
// смены на стоянке у кафе и более быстрый проезд двора (16 вместо 10 км/ч).
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include "../Source/Posadka35/PosadkaLineRun.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>

namespace
{
using namespace PosadkaPursuit;
using Path=std::filesystem::path;
using Point=PosadkaReel::Node;

struct Sample {double T,X,Y,Speed,Yaw;};

std::vector<Sample> Driver(const Path& Track)
{
    std::ifstream Input(Track);
    std::string Row;
    std::vector<Sample> Samples;
    assert(std::getline(Input,Row) && Row.starts_with("t,x,y,speed,heading"));
    while (std::getline(Input,Row))
    {
        Sample A;
        assert(std::sscanf(Row.c_str(),"%lf,%lf,%lf,%lf,%lf",&A.T,&A.X,&A.Y,&A.Speed,&A.Yaw)==5);
        assert(std::isfinite(A.Speed) && std::isfinite(A.Yaw) && std::isfinite(A.X) && std::isfinite(A.Y));
        if (!Samples.empty()) assert(A.T>Samples.back().T && A.T<=Samples.back().T+1./120.+1.e-7);
        Samples.push_back(A);
    }
    assert(Input.eof() && Samples.size()>120 && Samples.front().T==0. && Samples.back().Speed==0.);
    assert(std::hypot(Samples.front().X-PosadkaReel::Venue.X,Samples.front().Y-PosadkaReel::Venue.Y)<.001);
    return Samples;
}

// По положению ближайшей выборки рассчитываем ограничение скорости
// перед воротами. Траекторию не срезаем, разгон до 1,6, торможение 2,8 м/с².
constexpr int CruiseKmh=30;
double Retiming(std::vector<Sample>& Samples,int Route,bool Stop,bool Hurry,bool Cautious)
{
    const auto Gate=PosadkaLine::Gate(Route);
    auto Gap=[&](const Sample& P){return std::hypot(P.X-Gate.X,P.Y-Gate.Y);};
    const auto K=std::min_element(Samples.begin(),Samples.end(),
        [&](const Sample& A,const Sample& B){return Gap(A)<Gap(B);});
    assert(K!=Samples.begin() && K!=Samples.end()-1 && Gap(*K)<PosadkaLine::StopRange);
    if (!Stop && Route==1 && !Cautious) return K->T;
    const double Speed=Stop ? 0.:(Hurry ? 16.:10.)/3.6;
    auto Arc=[](const Sample& A,const Sample& B){return std::hypot(A.X-B.X,A.Y-B.Y);};
    // Отдельный дубль объездной. Заранее тормозим к развилке и далее
    // ограничиваем скорость водителя. Параметры погони не меняются.
    if (Cautious)
    {
        assert(Route==1 && !Stop && !Hurry);
        const auto Turn=PosadkaLine::Turn(Route);
        for (auto& P:Samples)
            if (P.Y<=Turn.Y) P.Speed=std::min(P.Speed,CruiseKmh/3.6);
        for (auto I=Samples.end()-1;I!=Samples.begin();--I)
        {
            auto& A=*(I-1);
            A.Speed=std::min(A.Speed,std::sqrt(I->Speed*I->Speed+5.6*Arc(A,*I)));
        }
    }
    double Length=0.;
    for (auto I=K;!Cautious && I!=Samples.begin();)
    {
        if (I!=K) Length+=Arc(*I,*(I+1));
        I->Speed=std::min(I->Speed,std::sqrt(Speed*Speed+5.6*std::max(0.,Length-(Stop ? 0.:10.))));
        --I;
    }
    Length=0.;
    for (auto I=K+1;!Cautious && I!=Samples.end();++I)
    {
        Length+=Arc(*I,*(I-1));
        I->Speed=std::min(I->Speed,std::sqrt(Speed*Speed+3.2*std::max(0.,Length-(Stop ? 0.:10.))));
    }
    for (auto I=Samples.begin()+1;I!=Samples.end();++I)
    {
        const auto& P=*(I-1);
        assert(P.Speed+I->Speed>0.);
        I->T=P.T+2.*Arc(P,*I)/(P.Speed+I->Speed);
    }
    return K->T;
}

Sample At(const std::vector<Sample>& Track,double Time)
{
    if (Time>=Track.back().T) return Track.back();
    const auto It=std::upper_bound(Track.begin(),Track.end(),Time,
        [](double T,const Sample& S){return T<S.T;});
    const auto& A=*(It-1);
    const auto& B=*It;
    const double U=(Time-A.T)/(B.T-A.T);
    assert(U>=0. && U<=1.);
    return {Time,A.X+U*(B.X-A.X),A.Y+U*(B.Y-A.Y),A.Speed+U*(B.Speed-A.Speed),
            A.Yaw+U*std::remainder(B.Yaw-A.Yaw,6.283185307179586)};
}

// Прямоугольники OSM в координатах UE. Отсечение луча по двум осям дома.
struct House
{
    Point Origin,U,V;
    double MinX,MaxX,MinY,MaxY;
    bool Blocks(Point A,Point B) const
    {
        if (std::max(A.X,B.X)<MinX || std::min(A.X,B.X)>MaxX ||
            std::max(A.Y,B.Y)<MinY || std::min(A.Y,B.Y)>MaxY) return false;
        double Lo=0.,Hi=1.;
        for (auto N:{U,V})
        {
            const double P=(A.X-Origin.X)*N.X+(A.Y-Origin.Y)*N.Y;
            const double D=(B.X-A.X)*N.X+(B.Y-A.Y)*N.Y;
            if (std::abs(D)<1.e-10)
            {
                if (P<0. || P>1.) return false;
            }
            else
            {
                const double T=-P/D,Q=(1.-P)/D;
                Lo=std::max(Lo,std::min(T,Q)); Hi=std::min(Hi,std::max(T,Q));
                if (Lo>Hi) return false;
            }
        }
        return true;
    }
};

std::vector<House> Buildings(const Path& Map)
{
    std::ifstream File(Map);
    std::string Row;
    std::vector<House> Houses;
    Point P[5];
    int N=0;
    while (std::getline(File,Row)) if (Row.starts_with("house,"))
    {
        assert(std::sscanf(Row.c_str(),"house,%*d,%lf,%lf",&P[N].X,&P[N].Y)==2);
        if (++N!=5) continue;
        const auto Axis=[&](int I)
        {
            const double X=P[I].X-P[0].X,Y=P[I].Y-P[0].Y,D=Sq(X,Y);
            assert(D>0.);
            return Point{X/D,Y/D};
        };
        House H{P[0],Axis(1),Axis(3),P[0].X,P[0].X,P[0].Y,P[0].Y};
        for (auto A:P)
        {
            H.MinX=std::min(H.MinX,A.X); H.MaxX=std::max(H.MaxX,A.X);
            H.MinY=std::min(H.MinY,A.Y); H.MaxY=std::max(H.MaxY,A.Y);
        }
        const Point Centre{(P[0].X+P[2].X)*.5,(P[0].Y+P[2].Y)*.5};
        assert(P[4].X==P[0].X && P[4].Y==P[0].Y && H.Blocks(Centre,Centre));
        Houses.push_back(H);N=0;
    }
    assert(File.eof() && !Houses.empty() && !N);
    return Houses;
}

struct View
{
    const Chase& C;
    const std::vector<House>& Houses;
    PosadkaRoadblock::Block& Block;
    Occupant Player{};
    int Hidden=0;
    bool Obstructed(Point A,Point B) const
    {
        return std::any_of(Houses.begin(),Houses.end(),[&](const House& H){return H.Blocks(A,B);});
    }
    World Scene()
    {
        World W;
        W.Context=this;
        W.Hidden=[](void* Context,int I,const Occupant& Target)
        {
            auto& V=*static_cast<View*>(Context);
            const auto& U=V.C.Units[I].Car;
            const bool Covered=V.Obstructed({U.X,U.Y},{Target.X,Target.Y});
            V.Hidden+=Covered;
            return Covered;
        };
        W.Blocked=[](void* Context,int,const Pose& From,const Pose& To)
        {
            const auto& V=*static_cast<View*>(Context);
            return V.Block.Barrier(From,To) || V.Obstructed({From.X,From.Y},{To.X,To.Y});
        };
        W.Guide=[](void* Context,const Pose& Car,Pose& Aim,double& Goal,double Wet)
        { static_cast<View*>(Context)->Block.Guide(Car,Aim,Goal,Wet); };
        // Горизонтальный сектор обзора с запасом, камера за машиной.
        W.OnCamera=[](void* Context,const Pose& Place)
        {
            const auto& P=static_cast<View*>(Context)->Player;
            const double C0=std::cos(P.Heading),S0=std::sin(P.Heading);
            const double X=Place.X-P.X+6.*C0,Y=Place.Y-P.Y+6.*S0;
            return X*C0+Y*S0>.60*std::hypot(X,Y);
        };
        return W;
    }
};

void Run(const Path& Out,std::ostream& Table,Flow F,const std::vector<House>& Houses,
         std::vector<Sample> Track,int Route,int Stars,int Hz,bool Wet,bool Rushed,bool Cautious=false)
{
    Chase C;
    PosadkaRoadblock::Block Block;
    View V{C,Houses,Block};
    const World Scene=V.Scene();
    const bool Swap=Route==1 && Stars==3;
    const bool StopAtGate=(Swap && Rushed) || Route==3;
    assert(PosadkaLine::Distance(Track.back().X,Track.back().Y)<=PosadkaLine::Radius);
    const double GateTime=Retiming(Track,Route,StopAtGate,Rushed,Cautious);
    const auto Fork=PosadkaLine::Turn(Route),Gate=PosadkaLine::Gate(Route);
    const auto Size=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::ofstream Trace;
    if (!Wet && Hz==60 && !Rushed)
    {
        Trace.open(Out/(Cautious ? "line-patrol-pace-trace.csv":"line-patrol-"+std::to_string(Route)+"-"+std::to_string(Stars)+".csv"));
        Trace<<std::fixed<<std::setprecision(3)
             <<"time_s,x_m,y_m,stars,in_sight,lost_s,u0_x,u0_y,u1_x,u1_y,u2_x,u2_y,u3_x,u3_y,u4_x,u4_y,block_x,block_y,reach,started,through,kmh\n";
    }
    double Seen=-1.,Search=-1.,Again=-1.,Clear=-1.,End=0.;
    int MaxStars=0,Most=0,Posts=0,Throws=0,Proximity=0,NewCalls=0;
    double Turn=-1.,Near=-1.,Finish=-1.,Pass=-1.,Speed=-1.,RunTime=0.,Safe=0.;
    bool Stopped=false;
    int Pins=0,CivilFrames=0,BarrierFrames=0;
    for (int I=0;I<=(Track.back().T+125.)*Hz;++I)
    {
        const double T=double(I)/Hz,Dt=I ? 1./Hz:0.;
        if (!Stopped) RunTime+=Dt;
        if (StopAtGate && Pass<0. && RunTime>=GateTime)
        {
            RunTime=GateTime;Stopped=true;
        }
        const auto D=At(Track,RunTime);
        if (Turn<0. && PosadkaLine::Gap({D.X,D.Y},Fork)<=PosadkaLine::ForkRange)
        {
            Turn=T;
            // Как в TickLine, до развилки не сбрасываем самостоятельный розыск.
            if (!C.Stars)
            {
                assert(C.StartBank(Stars,false,Fork.X,Fork.Y));
                C.CycleStars(Scene);
                assert(C.Stars==Stars && !C.AtBank(1));
            }
            else if (C.Stars<Stars) C.SetStars(Stars);
        }
        const double Cs=std::cos(D.Yaw),Sn=std::sin(D.Yaw);
        auto& P=V.Player;
        P={D.X,D.Y,D.Yaw,D.Speed*Cs,D.Speed*Sn,false,Size.TrafficLength,Size.TrafficWidth};
        if (!I) F.Reset(P);
        std::array<Occupant,Chase::Capacity> Cars{};
        std::size_t N=0;
        for (const auto& U:C.Units) if (U.Active()) Cars[N++]=PosadkaTraffic::Body(U.Car);
        F.Advance(Dt,P,nullptr,Wet,{Cars.data(),N});
        if (Cautious && std::any_of(F.Slots.begin(),F.Slots.end(),
            [&](const auto& A){return A.Active() && PosadkaTraffic::Touch(A.Car,P);})) ++CivilFrames;
        const int Prior=C.Stars;
        const auto Last=C.Last;
        const bool Report=C.Report;
        C.Advance(Dt,F,P,nullptr,false,Wet,Scene);
        assert(C.Stars>=0 && C.Stars<=5 && !(C.InSight && C.Lost>0.));
        if (C.Stars && !C.InSight && Report && Prior)
            assert(Last.X==C.Last.X && Last.Y==C.Last.Y && Last.Vx==C.Last.Vx && Last.Vy==C.Last.Vy);
        if (!Prior && C.Stars && Clear>=0.) ++NewCalls;
        bool Contact=false;
        for (const auto& U:C.Units) if (U.Active())
        {
            assert(std::isfinite(U.Car.X) && std::isfinite(U.Car.Y) && !C.AtBank(1));
            Contact|=PosadkaTraffic::Touch(U.Car,P);
        }
        Proximity+=Contact;
        const bool Active=Block.Active(),Throwing=Block.Throw>0.;
        Block.Advance(Dt,F,C,P,[&](const Pose& Q)
        { return C.InSight && !V.Obstructed({P.X,P.Y},{Q.X,Q.Y}); },Wet);
        if (Block.Active())
        {
            Block.SlowTraffic(F);
            if (Cautious)
            {
                // Barrier проверяет нарастание перекрытия. Сравнение
                // с позой заведомо за пределами поста даёт статическую пробу.
                Pose Far=Block.Origin;Far.X+=20.;
                if (Block.Barrier(Far,{P.X,P.Y,P.Heading})) ++BarrierFrames;
            }
            // В плоскости дороги все четыре шины прижаты. Попадание
            // отмечаем, на заданную кинематику оно не влияет.
            for (int J=0;J<4;++J)
            {
                const double X=J<2 ? 1.295:-1.175,Y=(J%2 ? 1.:-1.)*(J<2 ? .707212:.710060);
                const double DX=P.X+X*Cs-Y*Sn-Block.Origin.X,DY=P.Y+Y*Cs+X*Sn-Block.Origin.Y;
                const double A=std::cos(Block.Origin.Heading),B=std::sin(Block.Origin.Heading);
                if (Block.Crossed(J,{A*DX+B*DY,A*DY-B*DX,true})) Pins|=1<<J;
            }
            if (!Active)
            {
                ++Posts;
                assert(Block.Distance+1.e-5>=PosadkaRoadblock::Warning(D.Speed,Wet));
            }
            if (!Throwing && Block.Throw>0.) ++Throws;
        }
        if (Turn<0.)
        {
            assert(!C.Stars);
            if (Trace.is_open() && I%15==0)
                Trace<<T<<','<<P.X<<','<<P.Y<<','<<C.Stars<<','<<C.InSight<<','<<C.Lost
                     <<",,,,,,,,,,,,,,0,0,"<<D.Speed*3.6<<'\n';
            continue;
        }
        if (Near<0. && PosadkaLine::Gap({D.X,D.Y},Gate)<=(Route==3 ? PosadkaLine::Radius:PosadkaLine::StopRange))
        {
            Near=T;Speed=D.Speed*3.6;
            if (!StopAtGate && !Swap)
            {
                assert(Route==2 ? Speed<=20.:Near-Turn<PosadkaLine::Deadline);
                Pass=T;
            }
        }
        if (Stopped)
        {
            assert(D.Speed==0. && Near>=0.);
            Safe=PosadkaLine::Clear(C.Stars,C.InSight,C.Lost) ? Safe+Dt:0.;
            if (Safe>=(Route==1 ? .4:1.65)) {Pass=T;Stopped=false;}
        }
        Most=std::max(Most,C.Count());
        MaxStars=std::max(MaxStars,C.Stars);
        if (C.InSight && Seen<0.) Seen=T;
        if (C.Stars && Seen>=0. && C.Lost>=2. && Search<0. && Clear<0.) Search=T;
        if (C.InSight && Search>=0. && Again<0. && Clear<0.) Again=T;
        if (!C.Stars && Clear<0.) Clear=T;
        End=T;
        if (RunTime>=Track.back().T && Finish<0.) Finish=T;
        // Без снимка можно смениться после створа на первой безопасной стоянке.
        if (Finish>=0. && Swap && Pass<0. && T-Finish>=.4 && PosadkaLine::Clear(C.Stars,C.InSight,C.Lost))
            Pass=T;
        const bool Stop=(Finish>=0. && ((!C.Stars && Pass>=0.) || T-Finish>=60.)) || (Stopped && T-Near>60.);
        if (Trace.is_open() && (I%15==0 || Stop || Prior!=C.Stars || T==Turn || T==Near || T==Pass))
        {
            Trace<<T<<','<<P.X<<','<<P.Y<<','<<C.Stars<<','<<C.InSight<<','<<C.Lost;
            for (const auto& U:C.Units)
            {
                if (U.Active()) Trace<<','<<U.Car.X<<','<<U.Car.Y;
                else Trace<<",,";
            }
            if (Block.Active()) Trace<<','<<Block.Origin.X<<','<<Block.Origin.Y<<','<<Block.Reach;
            else Trace<<",,,";
            Trace<<",1,"<<int(Pass>=0.)<<','<<D.Speed*3.6<<'\n';
        }
        if (Stop) break;
    }
    assert(Most>0 && Turn>=0. && Near>Turn && (Pass<0. || (Finish>=0. && End>=Pass)));
    if (Trace.is_open()) {Trace.close();assert(Trace);}
    assert(Seen>=Turn && Seen<=Near && MaxStars>=Stars);
    if (!Rushed) assert(Seen<Search && Search<Clear && !C.Stars && Pass>=Near && Finish>0.);
    if (Cautious)
    {
        assert(Swap && !Proximity && !Pins && !BarrierFrames);
        Table<<CruiseKmh<<','<<CivilFrames<<','<<BarrierFrames<<',';
    }
    Table<<Route<<','<<Stars<<','<<Hz<<','<<Wet<<','<<Most<<','<<MaxStars<<','<<Posts<<','<<Throws
         <<','<<Proximity<<','<<V.Hidden<<','<<Pins<<','<<NewCalls;
    for (double Event:{Turn,Seen,Search,Again,Clear,Near,Speed,Pass,Finish,End})
    {
        Table<<',';
        if (Event>=0.) Table<<Event;
    }
    Table<<','<<C.Stars<<','<<Rushed<<','<<(Stopped ? "gate_visible":C.Stars ? "wanted":"clear")<<std::endl;
    assert(Table);
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=4) {std::fputs("LinePatrol traffic.bin track_directory output_directory\n",stderr);return 2;}
    const Path Tracks=Argv[2],Out=Argv[3];
    const auto Houses=Buildings(Out/"line-map.csv");
    std::ifstream File(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    assert(F.Load(Bytes.data(),Bytes.size()) && PosadkaNorthLanes::Extend(F));
    const char* Header="route,start_stars,hz,wet,max_units,max_stars,posts,throws,overlap_frames,blocked_rays,wheel_mask,new_calls,"
           "turn_s,seen_s,search_s,again_s,first_clear_s,gate_s,gate_kmh,pass_s,arrival_s,end_s,end_stars,comparison,status\n";
    std::ofstream Table(Out/"line-patrol.csv"),Pace(Out/"line-patrol-pace.csv");
    Table<<std::fixed<<std::setprecision(3)<<Header;
    Pace<<std::fixed<<std::setprecision(3)<<"cruise_kmh,civil_frames,barrier_frames,"<<Header;
    for (int Route:{1,2,3})
    {
        const auto PathIn=Tracks/("track"+std::to_string(Route)+".csv");
        const auto Track=Driver(PathIn);
        for (bool Wet:{false,true}) for (int Hz:{60,30,120}) for (int Stars:{2,3})
        {
            if (Stars==3 || Route==1) Run(Out,Table,F,Houses,Track,Route,Stars,Hz,Wet,false);
            if (Stars==3 && Route==1) Run(Out,Pace,F,Houses,Track,Route,Stars,Hz,Wet,false,true);
            if (Stars==3 && Route<3) Run(Out,Table,F,Houses,Track,Route,Stars,Hz,Wet,true);
        }
    }
    std::printf("LinePatrol: 36 runs + 6 speed checks, %zu buildings\n",Houses.size());
}
