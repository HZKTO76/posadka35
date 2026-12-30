// Из unreal/  c++ -std=c++20 -O2 Tests/WestDrive.cpp -o WestDrive
// ./WestDrive > west-drive.csv  — поездка без сирены. X,Y,Z в метрах карты UE.
// Здесь проверяем сам курс и шаг интегрирования. Ввод и журнал — WestMode.inl.
#include "../Source/Posadka35/PosadkaWestDrive.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <numbers>

namespace
{
using namespace PosadkaWest;
constexpr double Tick=1./120.;
constexpr int Count=int(std::size(Bays));
constexpr double Tau=2.*std::numbers::pi;
bool Close(double A,double B,double Tolerance=1.e-7){return std::abs(A-B)<=Tolerance;}

Escape Driving(double At=0.)
{
    const auto& P=Path();
    Escape V;
    V.Begin(false,true,P.Length());
    V.Now=Stage::Roadway;
    V.Stop=P.Length();
    V.At=At;
    while (V.Patch<Count && Course::Crossing(V.Patch)<At) ++V.Patch;
    P.Notice(V);
    return V;
}

void Geometry()
{
    const auto& P=Path();
    assert(P.Length()>3800. && P.Length()<4000.);
    assert(P.Index(-1.)==1 && P.Index(P.Length()+1.)==P.Nodes-1);
    assert(!Course::Gap(P.Interpolate(-1.),Road[0]));
    assert(Course::Gap(P.Interpolate(P.Length()+1.),Road[P.Nodes-1])<1.e-9);
    for (size_t I=0;I<P.Nodes;++I)
    {
        const double D=P.Arc[I];
        const auto X=P.Interpolate(D);
        assert(Course::Gap(X,Road[I])<1.e-8 && Close(X.Z,Road[I].Z));
        assert(std::isfinite(P.Yaw(D)) && std::isfinite(P.Bend(D)));
        assert(P.Guide(D)>0. && P.Guide(D)<=21.5);
        if (!I) continue;
        const double Gap=D-P.Arc[I-1];
        assert(Gap>.1 && Gap<2.3 && std::abs(Road[I].Z-Road[I-1].Z)<.1*Gap);
        const auto Mid=P.Interpolate(D-.5*Gap);
        assert(Close(Course::Gap(Mid,X),.5*Gap));
    }
    double Last=0.;
    for (int I=0;I<Count;++I)
    {
        const auto& BayMark=Bays[I];
        assert(Last<BayMark.A && BayMark.B<P.Length());
        assert(!Course::Width(BayMark.A) && !Course::Width(BayMark.B));
        assert(Course::Width(Course::Crossing(I))==.45);
        const auto V=Driving(BayMark.A);
        assert(V.Patch==I && V.Signal==Course::Direction(I));
        assert(Close(V.Next,.5*(BayMark.B-BayMark.A)));
        Last=BayMark.B;
    }
    const auto End=Driving(P.Length());
    assert(End.Next<0. && !End.Signal);
}

void Boundaries()
{
    const auto& P=Path();
    Escape V;
    P.Step(V,{true,false,1},.1);
    assert(!V.Active() && !V.Time);
    V.Begin(false,true,P.Length());
    for (const double Bad:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        P.Step(V,{true,false,1},Bad);
    assert(!V.Time && !V.At && !V.Debt);
    P.Step(V,{},1.);
    assert(Close(V.Time,.1));
    P.Step(V,{},.5*Tick);
    assert(Close(V.Time,.1));
    P.Step(V,{},.5*Tick);
    assert(Close(V.Time,.1+Tick));
    for (double T:{1.0999,1.1,4.1999,4.2})
    {
        V.Begin(false,true,P.Length());
        V.Time=T;
        V.PressBelt();
        assert(V.Strapped==(T>=1.1 && T<4.2));
    }
    V.Halt();
    V.Time=2.3999;assert(!V.Answer(3));
    V.Time=2.4;assert(V.Answer(3));
    V=Driving();
    V.Honk();
    int Left=0,Right=0;
    for (int I=0;I<540;++I)
    {
        V.Ride=(I+.5)*.001;
        assert(!V.LeftLight() || !V.RightLight());
        Left+=int(V.LeftLight());Right+=int(V.RightLight());
    }
    assert(Left==156 && Right==156);
    V.Honk();assert(!V.Siren && V.Loud && !V.LeftLight() && !V.RightLight());
}

// В каждом случае пересекаем границу ровно одним внутренним шагом.
// Компенсируем сопротивление качению и возврат руля за этот шаг.
void Thresholds()
{
    int Samples=0;
    for (bool Hurt:{false,true}) for (int I=0;I<Count;++I)
    for (double Speed:{6.9999,7.,7.0001}) for (double Lane:{-.3,.2449,.2451})
    for (bool Siren:{false,true})
    {
        auto V=Driving(Course::Crossing(I)-.01);
        V.Hurt=Hurt;
        V.Speed=(Speed+.43*Tick)/(1.-.016*Tick);
        const int Direction=V.Signal;
        V.Steering=Direction*std::copysign(std::abs(Lane)/.45+Tick*(Hurt ? 1.35:2.1),Lane);
        if (Siren) V.Honk();
        Path().Step(V,{},Tick);
        assert(V.Patch==I+1 && Close(V.Speed,Speed));
        const bool Impact=Speed>7. && (Direction ? Lane<.245:!Siren);
        assert(V.Jolts==int(Impact) && V.Avoided==int(!Impact) && V.Shake==double(Impact));
        for (int J=0;J<8;++J) Path().Step(V,{},.1);
        assert(!V.Shake && V.Patch==I+1 && V.Jolts+V.Avoided==1);
        ++Samples;
    }
    std::fprintf(stderr,"West boundary: %d crossings, threshold 7 m/s and 0.245 m OK\n",Samples);
}

void Brakes(int Hz)
{
    constexpr double Initial=20.;
    auto V=Driving(1010.);
    V.Speed=Initial;
    for (int I=0;I<5*Hz;++I)
    {
        const double Previous=V.Speed;
        Path().Step(V,{true,true,0},1./Hz);
        assert(V.Speed>=0. && V.Speed<=Previous);
    }
    const double Stop=V.At;
    assert(!V.Speed && Close(Stop-1010.,Initial*Initial/(2.*5.45),.001));
    for (int I=0;I<Hz;++I) Path().Step(V,{false,true,1},1./Hz);
    assert(!V.Speed && V.At==Stop);
    auto A=Driving(1040.),B=A;
    B.Hurt=true;
    for (int I=0;I<Hz/5;++I)
    {
        Path().Step(A,{true,false,1},1./Hz);
        Path().Step(B,{true,false,1},1./Hz);
    }
    assert(Close(A.Steering,.42) && Close(B.Steering,.27));
    assert(A.Lane>B.Lane && A.Speed==B.Speed && A.At==B.At);
}

enum class Tactic { Cautious, Lights, Straight, Opposite };
struct Result
{
    int Hits=0,Clear=0;
    double Duration=0.,Peak=0.,Drive=0.,Brake=0.,Bend=0.,YawLoad=0.,StopSpeed=0.;
};

void Emit(const Escape& V,const View& Pose,double T,Input Keys)
{
    const char* State=V.Running() ? "road":V.Now==Stage::Loading ? "load":V.Now==Stage::Question ? "stop":
        V.Now==Stage::Reply ? "reply":"finish";
    std::printf("%.4f,%s,%.3f,%.3f,%.3f,%.5f,%.5f,%.5f,%.3f,%.4f,%.3f,%.4f,%.4f,%d,%d,%d,%d,%.3f,%d,%d,%d\n",
        T,State,Pose.X,Pose.Y,Pose.Z,Pose.Yaw,Pose.Grade,Pose.Bank,V.At,V.Speed,V.Speed*3.6,
        V.Running() ? V.Limit:0.,V.Lane,Keys.Gas,Keys.Brake,Keys.Side,V.Siren,V.Next,V.Signal,V.Avoided,V.Jolts);
}

Result Run(int Hz,bool Hurt,Tactic Style,bool Trace)
{
    const auto& P=Path();
    Escape V;
    V.Begin(Hurt,true,P.Length());
    auto Pose=P.Place(V);
    Result R;
    if (Trace)
    {
        std::puts("time_s,stage,x_m,y_m,z_m,yaw_rad,grade_rad,bank_rad,route_m,speed_ms,kph,limit_ms,lane_m,gas,brake,side,siren,next_m,signal,avoided,jolts");
        Emit(V,Pose,0.,{});
    }
    int Frame=0;
    bool Slowed=false;
    for (;Frame<600*Hz && V.Now!=Stage::Finish;++Frame)
    {
        if (V.CanSecure() && !V.Strapped) V.PressBelt();
        if (V.NeedHelp()) assert(V.Answer(3));
        Input Keys;
        if (V.Running())
        {
            Keys.Gas=true;
            const bool Queue=V.Next>=0. && V.Next<=100. && !V.Signal;
            if (Style==Tactic::Lights && V.Siren!=Queue) V.Honk();
            if (V.Signal && V.Next>=0. && V.Next<=42. && Style!=Tactic::Straight)
                Keys.Side=Style==Tactic::Opposite ? -V.Signal:V.Signal;
            // Обход без сирены. Дистанцию начала торможения определяет
            // скорость, с запасом на отпускание педали и один кадр.
            if (Style==Tactic::Cautious && Queue)
            {
                const double Required=std::max(0.,(V.Speed*V.Speed-6.4*6.4)/(2.*5.45));
                if (V.Next<Required+6. || Slowed)
                {
                    Slowed=true;
                    Keys.Brake=V.Speed>6.5;
                    Keys.Gas=V.Speed<5.9;
                }
            }
        }
        const auto Before=V;
        const auto Old=Pose;
        P.Step(V,Keys,1./Hz);
        Pose=P.Place(V);
        assert(V.At>=Before.At && V.At<=V.Stop && V.Stop<=V.End);
        assert(V.Speed>=0. && V.Speed<=21.5 && std::abs(V.Lane)<=.45 && std::abs(V.Turn)<=1.);
        const auto Centre=P.Interpolate(V.At);
        assert(Close(std::hypot(Pose.X-Centre.X,Pose.Y-Centre.Y),std::abs(V.Lane)));
        assert(std::abs(Pose.Z-Centre.Z)<=.0171 && std::abs(Pose.Bank)<=.069 && std::abs(Pose.Grade)<.13);
        if (Before.Now==Stage::Loading)
        {
            assert(V.Hoist()>=Before.Hoist() && V.Slide()>=Before.Slide() && V.Bag()>=Before.Bag());
            assert(V.Door()>=0. && V.Door()<=100. && V.Ramp()>=0. && V.Ramp()<=1.);
            if (V.Slide()>0.) assert(V.Hoist()==1.);
        }
        if (Before.Running())
        {
            const double A=Hz*(V.Speed-Before.Speed);
            const double YawRate=std::abs(std::remainder(Pose.Yaw-Old.Yaw,Tau))*Hz;
            R.Peak=std::max(R.Peak,V.Speed);
            R.Drive=std::max(R.Drive,A);
            R.Brake=std::max(R.Brake,-A);
            R.Bend=std::max(R.Bend,std::abs(P.Bend(V.At))*V.Speed*V.Speed);
            R.YawLoad=std::max(R.YawLoad,YawRate*.5*(V.Speed+Before.Speed));
            if (V.At==V.Stop) R.StopSpeed=std::max(R.StopSpeed,V.Speed);
            assert(A>=-5.50001 && A<=2.55001);
            assert(std::abs(V.Lane-Before.Lane)*Hz<1.8 && YawRate<2.);
            // На низкой частоте в один кадр могут попасть и разгон, и
            // торможение. Ограничиваем путь по огибающей, а не по двум отсчётам.
            const double Metres=V.At-Before.At;
            const double Snap=V.At==V.Stop ? .005:0.;
            assert(Metres<=Before.Speed/Hz+1.275/(Hz*Hz)+Snap+1.e-8);
            assert(Metres>=Before.Speed/Hz-2.75/(Hz*Hz)-Snap-1.e-8);
            assert(std::hypot(Pose.X-Old.X,Pose.Y-Old.Y)*Hz<23.);
            if (V.At<=16.) assert(V.Speed<=1.75);
        }
        assert(V.Patch==V.Jolts+V.Avoided);
        if (Trace && ((Frame+1)%(Hz/2)==0 || V.Now!=Before.Now || V.Patch!=Before.Patch))
            Emit(V,Pose,double(Frame+1)/Hz,Keys);
    }
    assert(V.Now==Stage::Finish && V.Strapped && V.Pick==3 && V.At==P.Length() && !V.Speed);
    assert(!V.Siren && V.Loud==(Style==Tactic::Lights));
    assert(V.Patch==Count && Slowed==(Style==Tactic::Cautious));
    assert(V.Jolts==((Style==Tactic::Cautious || Style==Tactic::Lights) ? 0:Count));
    assert(R.Drive>2.4 && R.Brake>3. && R.Peak>20. && R.StopSpeed<.0001);
    assert(R.Bend<3.8 && R.YawLoad<4.7);
    R.Hits=V.Jolts;
    R.Clear=V.Avoided;
    R.Duration=double(Frame)/Hz;
    return R;
}
}

int main()
{
    Geometry();
    Boundaries();
    Thresholds();
    for (int Hz:{30,60,120}) Brakes(Hz);
    for (auto Style:{Tactic::Cautious,Tactic::Lights,Tactic::Straight,Tactic::Opposite})
    for (bool Hurt:{false,true})
    {
        Result First;
        for (int Hz:{30,60,120})
        {
            const auto R=Run(Hz,Hurt,Style,Hz==60 && !Hurt && Style==Tactic::Cautious);
            if (Hz==30) First=R;
            assert(R.Hits==First.Hits && R.Clear==First.Clear && Close(R.Peak,First.Peak,.01));
            assert(Close(R.Duration,First.Duration,.15));
            if (Style==Tactic::Cautious && !Hurt)
                std::fprintf(stderr,"West %d Hz, %.3f s, %.3f m/s, drive %.3f, brake %.3f, bend %.3f, yaw load %.3f, stop %.4f m/s\n",
                    Hz,R.Duration,R.Peak,R.Drive,R.Brake,R.Bend,R.YawLoad,R.StopSpeed);
        }
    }
    std::fprintf(stderr,"West: %zu route points, %.3f m, 24 full trips, three rates and braking distance OK\n",
        Course::Nodes,Path().Length());
}
