// g++ -std=c++20 -O3 -I Source/Posadka35 PatrolMeet.cpp -o /tmp/meet
// /tmp/meet Content/PosadkaData/runtime/traffic.bin 60
// No UE sweeps or other traffic. Paired Flow/Chase updates in game order.
// © OpenStreetMap contributors, ODbL 1.0.
#include "PosadkaPursuit.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaTraffic;

double Partner(const Route& Back,Point P)
{
    double Min=1.e9,S=0.;
    for(std::size_t I=1;I<Back.Path.size();++I)
    {
        const auto& A=Back.Path[I-1];
        const auto& B=Back.Path[I];
        const double L=B.S-A.S;
        const double X=P.X-A.X,Y=P.Y-A.Y,U=(B.X-A.X)/L,V=(B.Y-A.Y)/L;
        const double T=std::clamp(X*U+Y*V,0.,L);
        const double D=Sq(X-U*T,Y-V*T);
        if(D<Min) {Min=D; S=A.S+T;}
    }
    if(Min<3. || Min>21. || S<45. || S+45.>=Back.Length) throw std::runtime_error("review traffic.bin");
    return S;
}

bool Pass(Flow& F,int Hz,int Path,double S,int Wet,int Unit,int Start)
{
    using PosadkaPursuit::Chase;
    const auto& R=F.Roads[Path];
    const auto& Back=F.Roads[Path^1];
    const auto Goal=Body(R.Sample(S+44.,3));
    const double Other=Partner(Back,R.At(S));
    F.Slots.fill({});
    F.Seconds=F.Remaining=0.;
    F.Counter=0;
    auto& A=F.Slots[0];
    A.Path=Path^1;
    A.S=Other-Start;
    A.Car=Back.Sample(A.S,4);
    A.Car.Speed=std::min(8.,Back.At(A.S).Limit);
    A.Next=Back.Near(A.S);
    Chase C;
    C.SetStars(Unit+1);
    auto& B=C.Units[Unit];
    B.Path=Path;
    B.S=S-28.;
    B.Car=R.Sample(B.S,Chase::Model(Unit)==18 ? 1 : 6);
    B.Car.Speed=8.;
    double Gap=1000.,End=0.,Braked=0.,Wait=0.,Longest=0.,Closest=1.e6;
    int Touching=0,Reverse=0,PathChange=0;
    for(int K=1;K<=20*Hz;++K)
    {
        const Occupant Snapshot[]={Body(B.Car)};
        F.Advance(1./Hz,Goal,nullptr,Wet,Snapshot);
        C.Advance(1./Hz,F,Goal,nullptr,false,Wet);
        if(!A.Active() || !B.Active() || B.Path!=Path) { PathChange=1; break; }
        if((K*60)%Hz) continue;
        const auto P=Body(A.Car);
        const double X=P.X-B.Car.X,Y=P.Y-B.Car.Y;
        Closest=std::min(Closest,std::hypot(X,Y));
        const double C0=std::cos(B.Car.Heading),S0=std::sin(B.Car.Heading);
        const double C1=std::cos(P.Heading),S1=std::sin(P.Heading);
        const double U=std::abs(C0*C1+S0*S1),V=std::abs(C0*S1-S0*C1);
        const double L=P.HalfLength*(1.+U)+P.HalfWidth*V,W=P.HalfWidth*(1.+U)+P.HalfLength*V;
        const double D=std::max({std::abs(X*C0+Y*S0)-L,std::abs(X*C1+Y*S1)-L,
                        std::abs(Y*C0-X*S0)-W,std::abs(Y*C1-X*S1)-W});
        Gap=std::min(Gap,D);
        const bool Overlap=Touch(B.Car,P);
        if(Overlap!=(D<0.)) throw std::runtime_error("bad SAT");
        Touching+=Overlap;
        Reverse+=B.Reverse>0.;
        const double Dt=1./std::min(Hz,60);
        if(A.Car.Speed<.2 || B.Car.Speed<.2) Braked+=Dt;
        Wait=A.Car.Speed<.2 && B.Car.Speed<.2 ? Wait+Dt : 0.;
        Longest=std::max(Longest,Wait);
        if(A.S>=Other+8. && B.S>=S+8.) {End=double(K)/Hz; break;}
    }
    std::cout<<Hz<<','<<Path<<','<<S<<','<<Other<<','<<Chase::Model(Unit)<<','<<Wet<<','<<Start<<','
        <<Gap<<','<<Closest<<','<<Braked<<','<<Longest<<','<<Reverse<<','<<Touching<<','<<PathChange<<','<<End<<'\n';
    return End>0. && !Touching && !PathChange;
}
}

int main(int Argc,char** Argv)
{
    if(Argc!=3) return 1;
    std::ifstream Input(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    const int Hz=std::stoi(Argv[2]);
    Flow F;
    if(!F.Load(Bytes.data(),Bytes.size()) || F.Roads.size()!=10 || (Hz!=30 && Hz!=60 && Hz!=120)) return 1;
    F.Sites.clear();
    std::cout<<std::setprecision(9)<<"hz,path,s_m,opposite_s_m,model,wet,civil_lead_m,gap_m,closest_m,"
        "either_stop_s,both_stop_s,reverse,touch,path_changed,finish_s\n";
    int Fail=0;
    struct Case { int Index; double S; };
    for(const auto& [Path,S]: std::array<Case,5>{{{9,2356.},{9,2134.},{7,3871.5},{8,1745.5},{5,1394.5}}})
    for(int Wet:{0,1}) for(int Unit:{0,2,4}) for(int Start:{9,14,19,24,29,34})
        Fail+=!Pass(F,Hz,Path,S,Wet,Unit,Start);
    std::cerr<<"failed "<<Fail<<"/180\n";
    return Fail ? 1 : 0;
}
