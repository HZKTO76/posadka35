// №58. Реальные Flow и Chase, остановка и смена руля по правилам миссии.
// Траектория задана по времени. Удвоенный темп — стресс-тест, не физика ВАЗ.
// Дома перекрывают прямую видимость в плане. Нет камеры, трассировок UE,
// заграждений, реакции водителя на столкновения и силового расчёта игрока.
// EscapeChase traffic.bin escape-map.csv outputdir
#include "../Source/Posadka35/PosadkaEscape.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "../Source/Posadka35/PosadkaPursuit.h"
#include "EscapeDrive.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>

namespace
{
using namespace PosadkaPursuit;
namespace E=PosadkaEscape;
using Point=E::Point;
using Path=std::filesystem::path;

// Повернутый прямоугольник. После перехода в его локальные оси
// пересекаем интервалы параметра отрезка на обеих осях.
struct House
{
    int Key=0;
    Point Origin,U,V;
    static Point Axis(Point A,Point B)
    {
        const double X=B.X-A.X,Y=B.Y-A.Y,D=Sq(X,Y);
        assert(D>0.);
        return {X/D,Y/D};
    }
    House(Point A,Point B,Point D):Origin(A),U(Axis(A,B)),V(Axis(A,D)) {}
    bool Blocks(Point A,Point B) const
    {
        double Lo=0.,Hi=1.;
        for (Point N:{U,V})
        {
            const double P=(A.X-Origin.X)*N.X+(A.Y-Origin.Y)*N.Y;
            const double D=(B.X-A.X)*N.X+(B.Y-A.Y)*N.Y;
            if (std::abs(D)<1.e-12)
            {
                if (P<0. || P>1.) return false;
                continue;
            }
            const double T=-P/D,S=(1.-P)/D;
            Lo=std::max(Lo,std::min(T,S));
            Hi=std::min(Hi,std::max(T,S));
            if (Lo>Hi) return false;
        }
        return true;
    }
};

std::vector<House> Load(const Path& Map)
{
    std::vector<House> H;
    std::ifstream File(Map);
    std::string Line;
    int Id=0,N=0;
    std::array<Point,5> P{};
    while (std::getline(File,Line)) if (Line.starts_with("house,"))
    {
        int Key=0;
        auto& Q=P[N];
        assert(std::sscanf(Line.c_str(),"house,%d,%lf,%lf",&Key,&Q.X,&Q.Y)==3);
        if (!N) Id=Key;
        assert(Id==Key && std::isfinite(Q.X) && std::isfinite(Q.Y));
        if (++N!=5) continue;
        assert(E::Road::Distance(P[0],P[4])<1.e-5);
        const Point Centre{(P[0].X+P[2].X)*.5,(P[0].Y+P[2].Y)*.5};
        auto& Building=H.emplace_back(P[0],P[1],P[3]);
        Building.Key=Id;
        assert(Building.Blocks(Centre,Centre));
        N=0;
    }
    assert(File.eof() && !H.empty() && !N);
    const House Diamond({0.,-1.},{1.,0.},{-1.,0.});
    assert(Diamond.Blocks({-2.,0.},{2.,0.}) && Diamond.Blocks({0.,2.},{0.,-2.}));
    assert(!Diamond.Blocks({.7,.7},{.9,.8}) && !Diamond.Blocks({-2.,-1.},{-1.,-2.}));
    return H;
}

struct View
{
    const Chase& Police;
    const std::vector<House>& Blocks;
    static bool Hidden(void* Context,int I,const Occupant& Target)
    {
        const auto& V=*static_cast<View*>(Context);
        const auto& U=V.Police.Units[I].Car;
        assert(!V.Police.AtBank(I));
        for (const auto& B:V.Blocks)
            if (B.Blocks({U.X,U.Y},{Target.X,Target.Y})) return true;
        return false;
    }
};

void Sample(std::ostream& Out,double Time,const Occupant& P,const Chase& C,bool Second,bool Swap)
{
    Out<<Time<<','<<P.X<<','<<P.Y<<','<<C.Stars<<','<<C.InSight<<','
       <<(Second ? "utug":"tsarev")<<','<<Swap<<','<<C.Lost;
    for (const auto& U:C.Units)
    {
        if (U.Active()) Out<<','<<U.Car.X<<','<<U.Car.Y;
        else Out<<",,";
    }
    Out<<'\n';
}

bool Run(std::ostream& Table,std::ostream& Events,const Path& Dir,const std::vector<House>& Map,Flow F,
         int Route,int Hz,bool Wet,bool Help,int Factor)
{
    std::ofstream Trace;
    if (Hz==60 && !Wet && Help)
    {
        Trace.open(Dir/("escape-chase-"+std::to_string(Route)+(Factor==1 ? ".csv":"-fast.csv")));
        Trace<<std::fixed<<std::setprecision(3)
             <<"time_s,x_m,y_m,stars,in_sight,driver,swap,lost_s,u0_x,u0_y,u1_x,u1_y,u2_x,u2_y,u3_x,u3_y,u4_x,u4_y\n";
        assert(Trace);
    }
    Chase C;
    View V{C,Map};
    World Scene;
    Scene.Context=&V;
    Scene.Hidden=View::Hidden;
    const auto Bank=E::Road::Start;
    assert(C.StartBank(3,Help,Bank.X,Bank.Y));
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    constexpr double Wait=60.;
    const double Yard=EscapeDrive::Duration(Route,false)/Factor;
    const double Home=EscapeDrive::Duration(Route,true)/Factor;
    double Seen=-1.,Lost=-1.,Again=-1.,Swap=-1.,Clear=-1.,Finish=-1.,End=0.;
    bool Mark=false;
    const bool Diagnose=Route==2 && !Help && !Wet && Factor==2;
    const char* Reason=nullptr;
    for (int I=0;!Reason;++I)
    {
        const double T=double(I)/Hz,Dt=I ? 1./Hz:0.;
        const bool Second=Swap>=0.;
        const double Elapsed=Second ? T-Swap:T;
        const auto P=EscapeDrive::At(Route,Second,Elapsed*Factor);
        const double Speed=P.Speed*Factor;
        const Occupant Player{P.X,P.Y,P.Yaw,Speed*std::cos(P.Yaw),Speed*std::sin(P.Yaw),
                              false,Car.TrafficLength,Car.TrafficWidth};
        if (!I) F.Reset(Player);
        std::array<Occupant,Chase::Capacity> Police{};
        std::size_t N=0;
        for (const auto& U:C.Units) if (U.Active()) Police[N++]=PosadkaTraffic::Body(U.Car);
        F.Advance(Dt,Player,nullptr,Wet,{Police.data(),N});
        const bool InSight=C.InSight;
        const int Stars=C.Stars,PathBefore=C.Units[4].Path;
        // Наблюдение в Chase происходит до Move. Запоминаем положение Нивы и
        // Спорта на тот же момент. Координаты в конце строки уже после Move.
        const int Slot=Stars==5 ? 4:2;
        const auto Watch=C.Units[Slot];
        C.Advance(Dt,F,Player,nullptr,false,Wet,Scene);
        if (Diagnose)
        {
            const auto& Sport=C.Units[4];
            // Два общих отсчёта 30/60/120 и все переходы контакта и уровня.
            const bool Common=I==11*(Hz/30) || I==293*(Hz/3);
            if (Common || C.InSight!=InSight || C.Stars!=Stars || Sport.Path!=PathBefore)
            {
                Events<<Hz<<','<<T<<','<<C.Stars<<','<<C.InSight<<','<<C.Lost<<',';
                if (Watch.Active())
                {
                    const Point A{Watch.Car.X,Watch.Car.Y},B{P.X,P.Y};
                    Events<<Slot<<','<<E::Road::Distance(A,B)<<',';
                    for (const auto& H:Map) if (H.Blocks(A,B)) {Events<<H.Key;break;}
                }
                else Events<<",,";
                if (Sport.Active()) Events<<','<<Sport.Path<<','<<Sport.Car.X<<','<<Sport.Car.Y;
                else Events<<",,,";
                Events<<'\n';
                assert(Events);
            }
        }
        assert(C.Stars>=0 && C.Stars<=5 && !(C.InSight && C.Lost>0.));
        if (C.InSight && Seen<0.) Seen=T;
        const bool Hidden=E::Hidden(C.Stars,C.InSight,C.Lost);
        if (C.Stars && Hidden && Seen>=0. && Lost<0. && Clear<0.) Lost=T;
        if (C.InSight && Lost>=0. && Again<0. && Clear<0.) Again=T;
        if (!C.Stars && Clear<0.) Clear=T;
        if (!Second && T>=Yard)
        {
            assert(!Speed && E::AtYard({P.X,P.Y})==Route);
            if (Hidden) {Swap=T;Mark=true;}
            else if (T>=Yard+Wait) Reason="yard_visible";
        }
        if (Second && Elapsed>=Home)
        {
            assert(!Speed && E::Road::Distance({P.X,P.Y},E::Road::Finish)<=E::StopRadius);
            if (Finish<0.) Finish=T;
            if (!C.Stars) Reason="arrived";
            else if (Elapsed>=Home+Wait) Reason="wanted";
        }
        if (Trace.is_open() && (I%15==0 || Reason))
        {
            Sample(Trace,T,Player,C,Swap>=0.,Mark);
            Mark=false;
        }
        End=T;
    }
    if (Trace.is_open()) {Trace.close();assert(Trace);}
    Table<<Route<<','<<Hz<<','<<Wet<<','<<Help<<','<<Factor;
    for (double At:{Seen,Lost,Again,Swap,Clear,Finish,End})
    {
        Table<<',';
        if (At>=0.) Table<<At;
    }
    Table<<','<<C.Stars<<','<<Reason<<std::endl;
    assert(Table);
    // Поиск считается состоявшимся только после двух секунд без прямой
    // видимости. Старт по рации и возврат звёзд за новое нарушение не
    // подменяют повторный контакт. Завершение проверяем по месту и звёздам.
    return Seen>=0. && Lost>Seen && Again>Lost && Clear>Again &&
           Swap>=Yard && Finish>=Swap+Home && !C.Stars;
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=4) {std::fputs("EscapeChase traffic.bin escape-map.csv outputdir\n",stderr);return 2;}
    const Path Dir=Argv[3];
    std::filesystem::create_directories(Dir);
    const auto Houses=Load(Argv[2]);
    std::ifstream File(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    assert(F.Load(Bytes.data(),Bytes.size()) && PosadkaNorthLanes::Extend(F));
    std::ofstream Table(Dir/"escape-chase.csv");
    Table<<std::fixed<<std::setprecision(3)
         <<"route,hz,wet,help,factor,seen_s,lost_s,reacquired_s,swap_s,clear_s,finish_s,end_s,stars,reason\n";
    std::ofstream Events(Dir/"escape-chase-events.csv");
    Events<<std::fixed<<std::setprecision(5)
          <<"hz,time_s,stars,in_sight,lost_s,sample_slot,gap_m,blocking_house,sport_path,sport_x_m,sport_y_m\n";
    int Passed=0;
    for (int Factor:{1,2}) for (bool Help:{true,false}) for (bool Wet:{false,true})
        for (int Hz:{60,30,120}) for (int Route:{1,2})
            Passed+=Run(Table,Events,Dir,Houses,F,Route,Hz,Wet,Help,Factor);
    std::printf("%d/48 runs, %zu houses\n",Passed,Houses.size());
    return Passed==48 ? 0:1;
}
