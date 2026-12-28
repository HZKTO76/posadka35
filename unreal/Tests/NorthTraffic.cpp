// Только диагностика, продлевать полосы 6 и 7 в игре пока нельзя.
// Из unreal, при наличии Saved
// g++ -std=c++20 -O3 -I Source/Posadka35 Tests/NorthTraffic.cpp -o Saved/NorthTraffic
// Saved/NorthTraffic Content/PosadkaData/runtime/traffic.bin > Saved/NorthTraffic.csv
// Модифицируется лишь копия в памяти. Выход 0 означает воспроизводимость
// стенда, а не готовность маршрутов. Смотрите edge_margin_m и despawn.
// Это тест Flow и Chase, без видимости UE, коллизий сцены и подвески.
#include "../Source/PosadkaBake/Private/P35NorthRoad.h"
#include "PosadkaPursuit.h"
#include <stdexcept>
#include <string_view>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>

namespace
{
using namespace PosadkaTraffic;
using PosadkaNorthRoad::Road;

void Require(bool Condition)
{
    if(!Condition) throw std::runtime_error("NorthTraffic scenario failed");
}

Point TrafficPoint(double S,int Sign)
{
    const auto P=Road.At(S);
    return {P.X-P.DY*1.30*Sign,P.Y+P.DX*1.30*Sign,8.,0.};
}

double AddLane(Route& R,bool Prefix)
{
    const double Old=R.Length;
    std::vector<Point> Extra;
    for(double S=-14.;S<Road.Length+11.;S+=.5) Extra.push_back(TrafficPoint(S,Prefix ? -1 : 1));
    if(Prefix)
    {
        std::reverse(Extra.begin(),Extra.end());
        R.Path.insert(R.Path.begin(),Extra.begin(),Extra.end());
    }
    else R.Path.insert(R.Path.end(),Extra.begin(),Extra.end());
    R.Path[0].S=0.;
    for(std::size_t I=1;I<R.Path.size();++I)
    {
        const auto& P=R.Path[I-1];
        auto& Q=R.Path[I];
        Q.S=P.S+std::hypot(Q.X-P.X,Q.Y-P.Y);
    }
    R.Length=R.Path.back().S;
    if(Prefix) for(auto& J:R.Lights) J.Gap+=R.Length-Old;
    return R.Length-Old;
}

double LocateAxis(double X,double Y)
{
    double Best=1.e10,At=0.;
    for(double S=-20.;S<Road.Length+20.;S+=2.)
    {
        const auto P=Road.At(S);
        const double D=Sq(X-P.X,Y-P.Y);
        if(D<Best) { Best=D; At=S; }
    }
    for(int K=0;K<10;++K)
    {
        const auto P=Road.At(At);
        At+=(X-P.X)*P.DX+(Y-P.Y)*P.DY;
    }
    return At;
}

struct Track
{
    int Samples=0;
    double Clearance=100.,Lateral=0.,Inside=100.,WorstAt=0.,Nominal=100.;
    // Шесть точек габарита из PosadkaTraffic, кромка профиля выпечки.
    // Контрольная линия сарая не заменяет проверки его сетки в UE.
    void Check(const Pose& Car)
    {
        const double C=std::cos(Car.Heading),S=std::sin(Car.Heading);
        for(double X:{-2.34,0.,2.34}) for(double Y:{-.95,.95})
        {
            const double U=Car.X+C*X-S*Y,V=Car.Y+S*X+C*Y;
            const double Station=LocateAxis(U,V);
            if(Station<0. || Station>Road.Length) continue;
            const auto P=Road.At(Station);
            const double Left=P.DY*(U-P.X)-P.DX*(V-P.Y);
            using namespace PosadkaBake::NorthRoad;
            const double Pinch=Left>0. ? Ease((Station-19.)/7.)*Ease((37.-Station)/7.) : 0.;
            Nominal=std::min(Nominal,2.75-.28*Pinch-std::abs(Left));
            const auto Rim=Profile(Station,std::copysign(2.75,Left),0.,0.);
            const double Edge=std::hypot(.01*Rim.Position[0]-1690.-P.X,.01*Rim.Position[1]-1170.-P.Y);
            const double Margin=Edge-std::abs(Left);
            if(Margin<Clearance) { Clearance=Margin; WorstAt=Station; }
            Lateral=std::max(Lateral,std::abs(Left));
            if(Station>25. && Station<32.) Inside=std::min(Inside,2.914-Left);
            ++Samples;
        }
    }
};

void TestTraffic(Flow& F,int Hz,int Wet,double S7,double Offset,bool Baseline)
{
    F.Slots.fill({});
    F.Remaining=0.;
    F.Counter=0;
    F.Seconds=0.;
    // Наблюдатель в 10 м от конца полосы. Для камеры UE проверяется
    // только риск исчезновения вблизи, а не попадание в кадр.
    const auto End=F.Roads[7].Path.back();
    const Occupant Player{End.X+10.,End.Y,3.141592653589793,0.,0.};
    auto& A=F.Slots[0];
    auto& B=F.Slots[1];
    A.Path=7;
    B.Path=6;
    A.S=S7+Offset;
    B.S=1.;
    for(auto* Car:{&A,&B})
    {
        Car->Car=F.Roads[Car->Path].Sample(Car->S,2);
        Car->Car.Speed=7.;
    }
    Track T;
    int Touching=0;
    double Stopped=0.;
    double LastRange=0.,Held=0.;
    for(int K=0;K<30*Hz;++K)
    {
        LastRange=std::hypot(A.Car.X-Player.X,A.Car.Y-Player.Y);
        F.Advance(1./Hz,Player,nullptr,Wet);
        Require(B.Active());
        if(!A.Active()) break;
        if((K+1)*60%Hz) continue;
        if(A.Car.Speed<.1 || B.Car.Speed<.1) Stopped+=1./std::min(Hz,60);
        Touching+=Touch(A.Car,Body(B.Car));
        T.Check(A.Car); T.Check(B.Car);
        if(A.Car.Speed<1.e-5 && F.Roads[7].Length-A.S<6.001)
        {
            Held+=1./std::min(Hz,60);
            if(Held>=.5) break;
        }
    }
    Require(T.Samples>1000 && T.Inside>0. && T.Inside<10. && T.Clearance>0.);
    Require(!Touching);
    if(Baseline) Require(!A.Active() && !Stopped && LastRange<11.);
    else Require(A.Active() && Held>=.5 && Stopped<.8 &&
        std::abs(F.Roads[7].Length-A.S-6.)<1.e-4 && LastRange<17.);
    std::cout<<"civil,"<<Hz<<','<<Wet<<",7,"<<Offset<<','<<T.Samples<<','<<T.Clearance<<','<<T.Lateral
             <<','<<T.Inside<<','<<Stopped<<','<<Touching<<','<<!A.Active()<<','<<T.WorstAt
             <<','<<T.Nominal<<','<<LastRange<<'\n';
    F.Slots.fill({});
}

void TestPatrol(Flow& F,int Hz,int Wet,double S7,double Speed)
{
    PosadkaPursuit::Chase C;
    C.SetStars(1);
    auto& A=C.Units[0];
    A.Path=7;
    A.S=S7;
    const auto& R=F.Roads[7];
    A.Car=R.Sample(A.S,6);
    A.Car.Speed=Speed;
    Track T;
    double Stopped=0.;
    int Touching=0;
    for(int K=0;K<20*Hz;++K)
    {
        const double Pos=S7+24.+Speed*(K+1.)/Hz;
        Pose Q=R.Sample(Pos,3);
        Q.Speed=Pos>=R.Length ? 0. : Speed;
        const auto Player=Body(Q);
        C.Advance(1./Hz,F,Player,nullptr,false,Wet);
        if(!A.Active() || A.S>=R.Length-6.) break;
        if((K+1)*60%Hz) continue;
        if(A.Car.Speed<.1) Stopped+=1./std::min(Hz,60);
        Touching+=Touch(A.Car,Player);
        T.Check(A.Car);
    }
    Require(T.Samples>1000 && T.Inside<10. && A.Active() && C.InSight);
    std::cout<<"patrol,"<<Hz<<','<<Wet<<",7,"<<Speed<<','<<T.Samples<<','<<T.Clearance<<','<<T.Lateral
             <<','<<T.Inside<<','<<Stopped<<','<<Touching<<','<<!A.Active()<<','<<T.WorstAt
             <<','<<T.Nominal<<",\n";
}
}

int main(int Argc,char** Argv)
{
    const bool Baseline=Argc==3 && std::string_view(Argv[2])=="--before";
    Require(Argc==2 || Baseline);
    std::ifstream Input(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    Flow F;
    Require(F.Load(Bytes.data(),Bytes.size()) && F.Roads.size()==10);
    const auto P6=F.Roads[6].Path.front(),P7=F.Roads[7].Path.back();
    Require(!F.Roads[6].Loop && !F.Roads[7].Loop);
    Require(std::hypot(P6.X+1541.262,P6.Y+1272.463)<.01 && std::hypot(P7.X+1543.070,P7.Y+1275.164)<.01);
    for(double S:{0.,Road.Length})
    {
        const auto P=Road.At(S);
        const auto Nearest=PosadkaPursuit::Locate(F,{P.X,P.Y,std::atan2(P.DY,P.DX),0.,0.});
        std::cerr<<"Stock route "<<Nearest.Path<<", gap "<<Nearest.Gap<<" m, station "<<S<<" m\n";
    }
    const auto S7=F.Roads[7].Length;
    const auto Count=F.Sites.size();
    const auto Add6=AddLane(F.Roads[6],true);
    const auto Add7=AddLane(F.Roads[7],false);
    int Rebases=0;
    for(auto& P:F.Sites) if(P.Path==6)
    {
        P.S+=Add6;
        const auto Q=F.Roads[6].At(P.S);
        Require(std::hypot(P.X-Q.X,P.Y-Q.Y)<1.e-7);
        ++Rebases;
    }
    Require(Rebases>0 && Add6>117. && Add6<119. && Add7>121. && Add7<123.);
    // Убираем случайный спавн. Две встречные гражданские машины или
    // один экипаж за видимой целью, начинающей в 24 м впереди.
    F.Sites.clear();
    std::cerr<<"Experimental lane metres "<<Add6<<' '<<Add7<<", sites rebased "<<Rebases<<" / "<<Count<<'\n';
    std::cout<<std::setprecision(9)<<"actor,hz,wet,path,start_m_or_speed_mps,points,edge_margin_m,max_side_m,shed_line_m,stopped_s,overlaps,despawn,worst_s_m,nominal_margin_m,last_range_m\n";
    for(int Hz:{30,60,120}) for(int Wet:{0,1})
    {
        for(double D:{0.,10.,20.,30.}) TestTraffic(F,Hz,Wet,S7,D,Baseline);
        for(double V:{6.,10.,14.}) TestPatrol(F,Hz,Wet,S7,V);
    }
}
