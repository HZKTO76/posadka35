// c++ -std=c++20 -O2 -ISource/Posadka35 Tests/NorthStream.cpp -o Saved/NorthStream
// Saved/NorthStream Content/PosadkaData/runtime/traffic.bin [--before] > Saved/NorthStream.csv
// Оси улиц © OpenStreetMap contributors, ODbL 1.0. Flow без Chaos и видимости UE.
#include "PosadkaNorthLanes.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
namespace
{
using namespace PosadkaTraffic;
void Check(bool Ok,const char* Why) { if(!Ok) throw std::runtime_error(Why); }
constexpr double Missing=1.e6;
double Value(double V) { return V==Missing ? -1. : V; }
int Count(const Flow& F)
{
    return int(std::count_if(F.Slots.begin(),F.Slots.end(),[](const Agent& A){return A.Active();}));
}

struct Stats
{
    int Start=0,Peak=0,Added=0,Forward=0,Removed=0,Contacts=0,Blocked=0,Wrecks=0,Meet=0;
    int Last[2]{},Moving[2]{},Stopped[2]{},Seeds[2]{},Fresh[2]{};
    double LastMotion=0.,Gap=Missing,Tail=-1.,Clear=Missing;
    double Init=Missing,Spawn=Missing,Front=Missing,Lost=Missing,Brake=0.,Distance[2]{};
};

Stats Run(Flow F,const Occupant& Player,int Hz,int Wet,double First6,double Last7)
{
    const auto New=[&](const Agent& A)
    { return (A.Path==6 && A.S<First6) || (A.Path==7 && A.S>Last7); };
    const auto Range=[&](const Pose& P){return std::hypot(P.X-Player.X,P.Y-Player.Y);};
    Stats M;
    F.Reset(Player);
    M.Start=M.Peak=Count(F);
    for(const auto& A:F.Slots) if(A.Active())
    {
        M.Init=std::min(M.Init,Range(A.Car));
        if(New(A)) ++M.Seeds[A.Path-6];
    }
    for(int T=0;T<90*Hz;++T)
    {
        const auto Prev=F.Slots;
        const double Start=F.Seconds;
        F.Advance(1./Hz,Player,nullptr,Wet);
        const double Dt=F.Seconds-Start;
        if(Dt<=0.) continue;
        M.Peak=std::max(M.Peak,Count(F));
        for(int I=0;I<Flow::Capacity;++I)
        {
            const auto& A=F.Slots[I];
            const auto& B=Prev[I];
            const bool Same=A.Active() && A.Path==B.Path && A.Car.Distance>=B.Car.Distance;
            if(B.Active() && !Same)
            {
                ++M.Removed;
                M.Lost=std::min(M.Lost,Range(B.Car));
            }
            if(!A.Active()) continue;
            const auto& P=A.Car;
            if(!Same)
            {
                ++M.Added;
                const double D=Range(P);
                M.Spawn=std::min(M.Spawn,D);
                if((P.X-Player.X)*std::cos(Player.Heading)+(P.Y-Player.Y)*std::sin(Player.Heading)>.95*D)
                {
                    ++M.Forward;
                    M.Front=std::min(M.Front,D);
                }
            }
            M.Blocked+=Touch(P,Player);
            M.Wrecks+=P.Wreck;
            for(int J=0;J<I;++J) if(F.Slots[J].Active())
            {
                const auto& C=F.Slots[J];
                M.Contacts+=Touch(P,Body(C.Car));
                if(Same && New(A) && New(C) && A.Path!=C.Path && Prev[J].Path==C.Path)
                {
                    // Момент смены знака продольного интервала на встречном разъезде.
                    const auto Along=[](const Pose& X,const Pose& Y)
                    {return (Y.X-X.X)*std::cos(X.Heading)+(Y.Y-X.Y)*std::sin(X.Heading);};
                    if(Sq(P.X-C.Car.X,P.Y-C.Car.Y)<16. && Along(B.Car,Prev[J].Car)>0. && Along(P,C.Car)<=0.) ++M.Meet;
                }
            }
            if(!New(A)) continue;
            const int K=A.Path-6;
            if(P.Speed>.1) M.LastMotion=F.Seconds;
            if(!Same) ++M.Fresh[K];
            if(Same)
            {
                M.Brake=std::max(M.Brake,(B.Car.Speed-P.Speed)/Dt);
                M.Distance[K]+=P.Distance-B.Car.Distance;
            }
        }
    }
    for(const auto& A:F.Slots) if(New(A))
    {
        const int K=A.Path-6;
        ++M.Last[K];
        if(A.Car.Speed<.1)
        {
            ++M.Stopped[K];
            if(K==1)
            {
                const double D=F.Roads[7].Length-A.S;
                M.Gap=std::min(M.Gap,D);
                M.Tail=std::max(M.Tail,D);
                // Прогоняем встречный габарит 4,68 × 1,90 м мимо очереди.
                for(double S=0.;S<First6;S+=.1)
                {
                    const auto P=F.Roads[6].Sample(S,1);
                    const auto& Q=A.Car;
                    if(Sq(P.X-Q.X,P.Y-Q.Y)>36.) continue;
                    const double C=std::abs(std::cos(P.Heading-Q.Heading));
                    const double U=std::abs(std::sin(P.Heading-Q.Heading));
                    double Sep=-100.;
                    for(double H:{P.Heading,Q.Heading})
                    {
                        const double X=P.X-Q.X,Y=P.Y-Q.Y;
                        Sep=std::max({Sep,std::abs(X*std::cos(H)+Y*std::sin(H))-2.34*(1.+C)-.95*U,
                                     std::abs(Y*std::cos(H)-X*std::sin(H))-.95*(1.+C)-2.34*U});
                    }
                    M.Clear=std::min(M.Clear,Sep);
                }
            }
        }
        else ++M.Moving[K];
    }
    // При 30 Гц предыдущий кадр может быть на один шаг старше проверки удаления.
    Check(M.Init>=18. && M.Spawn>=148. && M.Lost>=265.-14.*Flow::Tick,"close spawn or despawn");
    Check(!M.Contacts && !M.Blocked && !M.Wrecks,"collision");
    return M;
}
}

int main(int Argc,char** Argv)
{
    const bool Before=Argc==3 && std::string_view(Argv[2])=="--before";
    if(Argc!=2 && !Before) return 2;
    std::ifstream File(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(File),{});
    Flow F;
    Check(F.Load(Data.data(),Data.size()) && F.Roads.size()==10,"traffic.bin");
    const auto Base=F;
    Check(PosadkaNorthLanes::Extend(F),"extension");
    Check(F.Sites.size()==Base.Sites.size()+7 && F.Sites.back().Path==6 &&
          std::abs(F.Sites.back().S-17.)<1.e-8,"entry from 207");
    const double First6=F.Roads[6].Length-Base.Roads[6].Length, Last7=Base.Roads[7].Length;
    std::cout<<std::setprecision(9)<<"state,lane,from_207_m,hz,wet,start,peak,added,front_added,removed,reset_m,spawn_m,front_m,"
        "remove_m,travel6_m,travel7_m,meetings,moving6,moving7,stop6,stop7,touches,player_touches,wrecks,decel_mps2,"
        "seed6,seed7,added6,added7,idle_tail_s,head7_m,tail7_m,queue_clearance_m\n";
    for(int Id:{6,7}) for(double D:{270.,226.,180.,88.,18.}) for(int Wet:{0,1})
    {
        const auto& R=F.Roads[Id];
        const auto View=R.Sample(Id==6 ? D : R.Length-D,1);
        // На неровности водитель остановился в полосе. Остальные наблюдают справа.
        const double Side=D==88. ? 0. : 4.;
        const Occupant Player{View.X-Side*std::sin(View.Heading),View.Y+Side*std::cos(View.Heading),View.Heading,0.,0.};
        Stats Ref;
        for(int Hz:{60,30,120})
        {
            const auto M=Run(Before ? Base : F,Player,Hz,Wet,Before ? 0. : First6,Last7);
            std::cout<<(Before ? "before" : "after")<<','<<Id<<','<<D<<','<<Hz<<','<<Wet<<','<<M.Start<<','<<M.Peak<<','<<M.Added<<','<<M.Forward<<','<<M.Removed
                <<','<<Value(M.Init)<<','<<Value(M.Spawn)<<','<<Value(M.Front)<<','<<Value(M.Lost)<<','<<M.Distance[0]<<','<<M.Distance[1]<<','<<M.Meet
                <<','<<M.Moving[0]<<','<<M.Moving[1]<<','<<M.Stopped[0]<<','<<M.Stopped[1]<<','<<M.Contacts<<','<<M.Blocked<<','<<M.Wrecks<<','<<M.Brake
                <<','<<M.Seeds[0]<<','<<M.Seeds[1]<<','<<M.Fresh[0]<<','<<M.Fresh[1]
                <<','<<std::max(0.,90.-M.LastMotion)<<','<<Value(M.Gap)<<','<<M.Tail<<','<<Value(M.Clear)<<'\n';
            if(!Before)
            {
                const double Gap=Id==7 && D==88. ? 94.25 : 6.;
                Check(M.Clear>.2 && M.Clear<Missing && std::abs(M.Gap-Gap)<.01 &&
                      M.Stopped[1]<=4 && M.Tail<=Gap+18.76,"queue or passing clearance");
                Check(M.Seeds[0]+M.Seeds[1]>0 && M.Distance[0]>0. && M.Distance[1]>0. &&
                      M.Meet>0 && M.Brake<=7.401-1.4*Wet,"no flow, meetings or harsh stop");
            }
            if(Hz==60) Ref=M;
            else Check(M.Start==Ref.Start && M.Peak==Ref.Peak && M.Added==Ref.Added && M.Removed==Ref.Removed &&
                M.Meet==Ref.Meet && M.Last[0]==Ref.Last[0] && M.Last[1]==Ref.Last[1] && M.Stopped[0]==Ref.Stopped[0] && M.Stopped[1]==Ref.Stopped[1],"frame rate");
        }
    }
}
