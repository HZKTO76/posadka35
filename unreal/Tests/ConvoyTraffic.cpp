// №47. Дорожный поток из P35T и ведущий из Trip. Читырка следует кинематически
// в 13 метрах позади. Подавайте путь к runtime/traffic.bin первым аргументом.
#include "../Source/Posadka35/PosadkaConvoyTraffic.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

namespace C=PosadkaConvoy;
namespace T=PosadkaTraffic;

static T::Occupant Follower(double At,double Speed)
{
    auto B=C::Cab(std::max(0.,At-13.),Speed);
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    B.HalfLength=Car.TrafficLength;
    B.HalfWidth=Car.TrafficWidth;
    if (At<13.)
    {
        B.X=std::lerp(C::Road::Ready.X,B.X,At/13.);
        B.Y=std::lerp(C::Road::Ready.Y,B.Y,At/13.);
    }
    return B;
}

// Расстояние по реальной полосе от её начала до проекции кармана.
static double Along(const T::Route& R,const T::Occupant& Van,bool Opposite)
{
    double Best=1.e9,At=0.;
    for (size_t I=1;I<R.Path.size();++I)
    {
        const auto A=R.Path[I-1],B=R.Path[I];
        const double S=std::clamp(A.S+((Van.X-A.X)*(B.X-A.X)+(Van.Y-A.Y)*(B.Y-A.Y))/(B.S-A.S),A.S,B.S);
        const auto P=R.At(S);
        const double D=T::Sq(P.X-Van.X,P.Y-Van.Y);
        if (D<Best) {Best=D;At=S;}
    }
    assert(Best<100. && std::cos(R.Bearing(At)-Van.Heading)*(Opposite ? -1.:1.)>.95);
    return At;
}

enum class Case {Natural,Slow,Queue,Rear,Merge,Pair};
static bool Run(T::Flow F,C::Leg Start,Case Scenario,int Hz,int Wet,int Rear=-84)
{
    C::Trip V;
    V.Resume(Start);
    const bool First=Start==C::Leg::First;
    const auto Van=C::Cab(V.At,0.);
    const double Begin=Along(F.Roads.at(2),Van,false);
    const double Reverse=Along(F.Roads.at(3),Van,true);
    auto Seed=[&](int Slot,int Road,double D,double Speed,double Cruise=1.) -> T::Agent&
    {
        auto& A=F.Slots[Slot];
        const auto& R=F.Roads[Road];
        A.Path=Road;
        A.S=Road==2 ? Begin+D:Reverse-D;
        assert(A.S>0. && A.S<R.Length);
        A.Car=R.Sample(A.S,F.Model(Slot));
        A.Car.Speed=Speed;
        A.Cruise=Cruise;
        A.Next=R.Near(A.S);
        return A;
    };
    if (Scenario==Case::Natural) F.Reset(Follower(V.At,0.));
    else
    {
        Seed(0,3,75.,8.);
        Seed(1,3,158.,10.);
        if (Scenario==Case::Slow) Seed(2,2,30.,2.,.52);
        if (Scenario==Case::Rear) Seed(2,2,Rear,12.);
        // Попутная машина нагоняет именно во время выезда из кармана.
        if (Scenario==Case::Merge) Seed(2,2,Wet ? -34.:-46.,12.);
        if (Scenario==Case::Pair) Seed(2,2,Wet ? -42.:-54.,12.);
        if (Scenario==Case::Queue)
        {
            // Остановка для посадки, за машиной три участника очереди.
            auto& A=Seed(2,2,110.,0.);
            A.Pickup=A.S;
            A.Dwell=16.;
            for (int I=0;I<3;++I) Seed(3+I,2,103.-7.*I,0.);
        }
    }

    int Steps=0,Stopped=0;
    double Closest=1.e8,ClosestOncoming=1.e8,Peak=0.,PlayerPeak=0.,MinFree=30.;
    const double Dt=1./Hz;
    auto Measure=[&](T::Occupant Cab,T::Occupant Player)
    {
        for (const auto& A:F.Slots) if (A.Active())
        {
            const double D=std::hypot(Cab.X-A.Car.X,Cab.Y-A.Car.Y);
            if (A.Path==2) Closest=std::min(Closest,D);
            if (A.Path==3) ClosestOncoming=std::min(ClosestOncoming,D);
            Peak=std::max(Peak,T::Overlap(A.Car,Cab));
            PlayerPeak=std::max(PlayerPeak,T::Overlap(A.Car,Player));
        }
    };
    while (V.Phase==Start && Steps<75*Hz)
    {
        const auto Player=Follower(V.At,V.Speed);
        // Порядок из APosadkaMode. Сначала ведущий, затем UpdateTraffic.
        Measure(C::Cab(V.At,V.Speed),Player);
        double Clear=C::Free(V.At,{Player.X,Player.Y,Player.Heading});
        for (const auto& A:F.Slots) if (A.Active()) Clear=std::min(Clear,C::Free(V.At,A.Car));
        MinFree=std::min(MinFree,Clear);
        const double Old=V.At;
        V.Tick(Dt);
        V.Drive(Dt,{Player.X,Player.Y},Clear);
        assert(V.At>=Old && V.At-Old<=std::min(Clear,10.5*Dt)+.0011);
        if (V.Blocked && V.Speed<.1) ++Stopped;
        const auto Next=Follower(V.At,V.Speed);
        const std::array Extra{C::Cab(V.At,V.Speed)};
        Measure(Extra.front(),Next);
        F.Advance(Dt,Next,nullptr,Wet,Extra);
        Measure(Extra.front(),Next);
        ++Steps;
    }
    const bool Arrived=V.Phase==(First ? C::Leg::Change:C::Leg::Pass) &&
        V.At==(First ? C::Road::Swap:C::Road::Failure) && V.Speed==0.;
    static constexpr const char* Names[]={"natural","slow","queue","rear","merge","pair"};
    std::cout<<(First ? 1:2)<<','<<Names[int(Scenario)];
    if (Scenario==Case::Rear) std::cout<<Rear;
    std::cout<<','<<Hz<<','<<Wet<<','<<Steps*Dt<<','
             <<V.At<<','<<Arrived<<','<<Stopped*Dt<<','<<MinFree<<','<<Closest<<','<<ClosestOncoming
             <<','<<Peak<<','<<PlayerPeak<<'\n';
    return Arrived && Peak==0. && PlayerPeak==0. && (Scenario!=Case::Queue || Stopped>Hz) &&
           (Scenario==Case::Natural || ClosestOncoming<7.) &&
           ((Scenario!=Case::Merge && Scenario!=Case::Pair) || MinFree<2.);
}

int main(int argc,char** argv)
{
    const bool Sweep=argc==3 && std::string_view(argv[2])=="--sweep";
    if (argc!=2 && !Sweep) return 2;
    std::ifstream Input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    T::Flow Base;
    if (!Base.Load(Bytes.data(),Bytes.size()) || !PosadkaNorthLanes::Extend(Base)) return 2;
    std::cout<<"leg,case,hz,wet,time_s,station_m,arrived,stopped_s,min_free_m,same_center_m,"
               "opposite_center_m,van_overlap_m,player_overlap_m\n"<<std::fixed<<std::setprecision(4);
    bool Ok=true;
    for (auto Start:{C::Leg::First,C::Leg::Second})
    {
        if (Sweep)
        {
            for (int Wet:{0,1})
                for (int Rear=-124;Rear<=-2;Rear+=2) Ok&=Run(Base,Start,Case::Rear,30,Wet,Rear);
            continue;
        }
        for (auto CaseId:{Case::Natural,Case::Slow,Case::Queue,Case::Rear,Case::Merge,Case::Pair})
            for (int Wet:{0,1})
                for (int Hz:{30,60,120}) Ok&=Run(Base,Start,CaseId,Hz,Wet);
    }
    return Ok ? 0:1;
}
