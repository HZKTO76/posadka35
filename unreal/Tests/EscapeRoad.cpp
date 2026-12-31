// №58. Старт №54, смена водителя и подъезд к Роме по стрелке реального HUD.
// c++ -std=c++20 -O2 Tests/EscapeRoad.cpp -o EscapeRoad && ./EscapeRoad
#include "../Source/Posadka35/PosadkaEscape.h"
#include "EscapeDrive.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
namespace E=PosadkaEscape;
namespace R=E::Road;

double Along(R::Point A,R::Point B,double Angle)
{
    return ((B.X-A.X)*std::cos(Angle)+(B.Y-A.Y)*std::sin(Angle))/R::Distance(A,B);
}

double Leg(int Plan,bool Second)
{
    const auto Line=R::Path(Plan,Second);
    const auto Yard=R::Yard(Plan);
    const auto Begin=Second ? Yard:R::Start;
    const auto End=Second ? R::Finish:Yard;
    assert(Line.size()>2 && !R::Distance(Begin,Line.front()) && !R::Distance(End,Line.back()));
    assert(Along(Begin,Line[1],Second ? R::YardYaw(Plan):R::StartYaw)>.999);
    assert(Along(Line[Line.size()-2],End,Second ? R::FinishYaw:R::YardYaw(Plan))>.999);

    const E::Order Order{Plan,3,Second};
    E::Run Drive;
    assert(Drive.Pending(Order) && !R::Distance(Drive.Goal(Order),Begin));
    Drive.Live=true;
    assert(!R::Distance(Drive.Goal(Order),End));
    const double Total=R::Length(Plan,Second);
    assert(Total>R::Distance(Begin,End));
    double Last=Total+1.,Accumulated=0.;
    for (std::size_t I=1;I<Line.size();++I)
    {
        const auto A=Line[I-1],B=Line[I];
        const double Len=R::Distance(A,B);
        assert(std::isfinite(Len) && Len>.1);
        const int N=int(std::ceil(Len*4.));
        for (int K=0;K<N;K++)
        {
            const double U=double(K)/N;
            const R::Point Here{A.X+U*(B.X-A.X),A.Y+U*(B.Y-A.Y)};
            const auto Hint=Drive.Guide(Order,Here);
            const double Direct=R::Distance(Here,End);
            assert(std::isfinite(Hint.Metres) && Hint.Metres<=Last+1.e-6);
            Last=Hint.Metres;
            if (Direct>=15.)
            {
                assert(Hint.OnRoute && std::abs(Last-(Total-Accumulated-U*Len))<1.e-6);
                assert(R::Distance(Here,Hint.Ahead)<=12.000001);
                assert(Drive.Guide(Order,Hint.Ahead).Metres<Last);
            }
            else assert(!Hint.OnRoute && !R::Distance(Hint.Ahead,End));
            if (!Second && E::AtYard(Here)) assert(E::AtYard(Here)==Plan && Direct<=R::Radius);
        }
        Accumulated+=Len;
    }
    const auto Arrived=Drive.Guide(Order,End);
    assert(!Arrived.Metres && !Arrived.OnRoute && !R::Distance(Arrived.Ahead,End));
    const auto Away=Drive.Guide(Order,{-780.,-350.});
    assert(!Away.OnRoute && !R::Distance(Away.Ahead,End));
    return Total;
}

void Trajectory(int Plan,bool Second,bool Export)
{
    const auto Road=R::Path(Plan,Second);
    const auto End=EscapeDrive::Duration(Plan,Second);
    const auto At=[&](double T){return EscapeDrive::At(Plan,Second,T);};
    assert(End>0. && std::isfinite(End));
    for (double T:{-1.,0.,End,End+1.})
    {
        const auto P=At(T);
        assert(P.Speed==0. && R::Distance({P.X,P.Y},T<=0. ? Road.front():Road.back())<1.e-6);
    }
    E::Run State;
    State.Live=true;
    const E::Order Order{Plan,3,Second};
    for (int Hz:{30,60,120})
    {
        auto A=At(0.);
        for (int I=0;I<=int(std::ceil(End*Hz));++I)
        {
            const double T=std::min(I/double(Hz),End);
            const auto B=At(T);
            if (Export && Hz==120)
                std::printf("%d %d %.10f %.10f %.10f %.10f %.10f\n",Plan,int(Second),T,B.X,B.Y,B.Yaw,B.Speed);
            assert(B.Speed>=0. && B.Speed<=50./3.6+1.e-6 && std::isfinite(B.Yaw));
            const auto Hint=State.Guide(Order,{B.X,B.Y});
            const double Gap=R::Distance({B.X,B.Y},Road.back());
            assert(Hint.OnRoute==(Gap>=15.));
            if (I)
            {
                const double Dt=T-(I-1)/double(Hz);
                const double Jump=R::Distance({A.X,A.Y},{B.X,B.Y});
                const double Turn=std::abs(B.Yaw-A.Yaw);
                assert(Jump<=50./3.6*Dt+1.e-6 && Turn<.73*Dt+1.e-6);
                assert(Turn*std::max(A.Speed,B.Speed)<=2.16*Dt+1.e-6);
                assert(B.Speed-A.Speed<=1.6*Dt+1.e-6 && A.Speed-B.Speed<=2.8*Dt+1.e-6);
                assert((B.X-A.X)*std::cos(A.Yaw)+(B.Y-A.Y)*std::sin(A.Yaw)>-1.e-8);
            }
            A=B;
        }
    }
}
}

int main(int Argc,char** Argv)
{
    const bool Export=Argc==2 && std::string_view(Argv[1])=="--samples";
    static_assert(R::Radius==4.);
    static_assert(R::Start.X==PosadkaBusStop::Venue.X && R::Start.Y==PosadkaBusStop::Venue.Y);
    static_assert(R::Finish.X==PosadkaHome::Road::Roma.X && R::Finish.Y==PosadkaHome::Road::Roma.Y);
    static_assert(std::string_view(R::Name(1))!=R::Name(2));
    assert(!E::AtYard(R::Start) && !E::AtYard(R::Finish));
    assert(R::Distance(R::Yard(1),R::Yard(2))>100.);
    double First=0.;
    for (int Plan:{1,2})
    {
        const auto P=R::Yard(Plan);
        assert(E::AtYard(P)==Plan);
        for (int I=0;I<24;++I)
        {
            const double Angle=I*3.141592653589793/12.;
            for (double Offset:{-.001,.001})
            {
                const double D=R::Radius+Offset;
                assert(E::AtYard({P.X+D*std::cos(Angle),P.Y+D*std::sin(Angle)})==(Offset<0. ? Plan:0));
            }
        }
        const double In=Leg(Plan,false),Out=Leg(Plan,true);
        if (Plan==1) First=In+Out;
        else assert(In+Out>First+200.);
        for (bool Second:{false,true}) Trajectory(Plan,Second,Export);
        if (!Export) std::printf("%d %s  %.2f + %.2f = %.2f m\n",Plan,R::Name(Plan),In,Out,In+Out);
    }
}
