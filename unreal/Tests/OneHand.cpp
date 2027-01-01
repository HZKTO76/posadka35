// OneHand runtime/hero.gait. Старый стенд собирается с -DP35_BEFORE.
#include "PosadkaGait.h"
#include "PosadkaTransfer.h"
#include "PosadkaStationReaction.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
using PosadkaRig::Vec;
using PosadkaTransfer::Get;
using PosadkaTransfer::Grip;
constexpr double Rad=std::numbers::pi/180.,Radius=10.*Grip::Radius;
constexpr int End=336;
enum Case {Sweep,Fixed,Turn,Tap};
constexpr const char* Names[]={"sweep","fixed","turn","tap"};

float Gap(Vec A,Vec B) {return std::sqrt((A+B*(-1.f)).Size2());}

struct Sample
{
    Vec Wrist{},Elbow{};
    double Column=0,Angle=0;
    float Slide=0,Weight=0;
    Sample()=default;
    Sample(const PosadkaGait::Library& Gait,bool Utug,float TurnAngle,
           const PosadkaBrakePose::Movement& Move,const PosadkaTransfer::Frame& Target)
        :Column(TurnAngle),Weight(Move.Hand)
    {
        float Bones[324]{};
        Gait.Sample(0,0,0,0,0,0,std::clamp(TurnAngle/(3.2f*.62f),-1.f,1.f),Bones);
        const PosadkaTransfer::Pose P(Bones,Utug,TurnAngle,Move.Hand,Move.Angle,Target);
        const auto& H=P.Rim.Hands[0];
        Angle=std::atan2(double(H.Out.Dot(Grip::Up)),double(H.Out.Y));
#ifdef P35_BEFORE
        // До перехвата одной рукой закрывались обе кисти, даже при смене хвата.
        // Воспроизводим этот вес и при сборке с новыми заголовками.
        Slide=Target.Hands[0].Slide*.23f*(1.f-Grip::Ramp(Move.Hand,0.f,.12f));
#else
        Slide=H.Slide;
#endif
        const auto Upper=Get(Bones,5),Fore=Get(Bones,6),Hand=Get(Bones,7);
        constexpr Vec A{.1803f,1.383f,-.005f},B{A.X,1.093f,A.Z},C{A.X,.838f,A.Z};
        Elbow=Fore.Point(B);
        Wrist=Hand.Point(C);
        assert(Gap(Elbow,Upper.Point(B))<.0001f && Gap(Wrist,Fore.Point(C))<.0001f);
        assert(std::abs(Gap(Upper.Point(A),Elbow)-.29f)<.0001f && std::abs(Gap(Elbow,Wrist)-.255f)<.0001f);
        const Vec V=Hand.Point({A.X,.73f,A.Z}).UE(100)+Grip::Centre*(-1.f);
        assert(Gap((V+Grip::Axis*(-V.Dot(Grip::Axis))).Unit(),H.Out)<.0001f);
        assert(Slide>=0 && Slide<=1);
        if (Weight==1) assert(P.Lever.Hold==1);
    }
};

struct Stats
{
    double Travel=0,Held=0,Slip=0,Peak=0,Closed=0;
    float Speed=0,Arm=0,Open=0,Error=0;

    void Step(const Sample& A,const Sample& B,int Hz,bool Measure)
    {
        Speed=std::max(Speed,Hz*Gap(A.Wrist,B.Wrist));
        Arm=std::max(Arm,Hz*Gap(A.Elbow,B.Elbow));
        if (!Measure) return;
        const double Delta=B.Column-A.Column;
        // Одна и та же точка обода сохраняет азимут ладони плюс угол колонки.
        const double Shift=Radius*std::abs(std::remainder(B.Angle-A.Angle+Delta,2.*std::numbers::pi));
        Travel+=std::abs(Delta);
        Slip+=Shift;
        Peak=std::max(Peak,Shift);
        const float Slide=std::max(A.Slide,B.Slide);
        Open=std::max(Open,Slide);
        if (Slide<.02f) Closed+=Shift;
        if (Slide<.005f && Shift<=.05*Radius*std::abs(Delta)+.0001) Held+=std::abs(Delta);
    }
};

struct Road
{
    PosadkaDrive::State Car;
    PosadkaDrive::Contact Points[4];
    double Z=0;
    explicit Road(int Speed)
    {
        constexpr int Id=PosadkaLineup::Torp;
        Car.Spec=PosadkaLineup::Cars[Id].Spec;
        Car.Vx=Speed/3.6;
        for (int I=0;I<4;++I)
        {
            const auto H=PosadkaLineup::Hub(I,Id);
            Points[I]={.01*H.X,.01*H.Y,0,true};
        }
        Car.HalfTrack=Points[1].Y;
        Car.RearHalfTrack=Points[3].Y;
    }
    float Step(int T,bool Down,int Sign)
    {
        PosadkaDrive::Controls K;
        K.Steering=T>48 && T<=144 ? Sign:0;
        K.Handbrake=Down;
        Car.Advance(K,PosadkaDrive::Road(Points,0,0),Z);
        return float(3.2*Car.Steer);
    }
};

void Run(const PosadkaGait::Library& Gait,bool Utug,Case Path,int Value,bool Brake)
{
    Sample Reference[End/4+1];
    for (int Hz:{120,60,30})
    {
        const int Steps=120/Hz;
        PosadkaTransfer::Feed F,Control;
        PosadkaFace::StationReaction Reaction;
        PosadkaStory::Campaign C;
        C.Mode=PosadkaStory::Phase::Brake;
        C.Place=PosadkaStory::Stop::Station;
        C.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
        // Оставляем окно съёмки открытым для симметричного хода туда и обратно.
        C.Brake.Time=.1;
        PosadkaStory::Input In;
        Road R(std::abs(Value));
        Stats S,Return;
        Sample Last(Gait,Utug,0,PosadkaBrakePose::Movement(0,true),F.Current);
        for (int T=Steps;T<=End;T+=Steps)
        {
            In.Handbrake=Brake && T>(Path==Sweep ? 12:72) && T<=(Path==Tap ? 84:204);
            Reaction.Tick(C,In,1./Hz,nullptr);
            const PosadkaBrakePose::Movement Move(Reaction.Hand(C),true);
            float Columns[4]{};
            for (int I=0;I<Steps;++I)
            {
                const int Tick=T-Steps+I+1;
                if (Path==Turn || Path==Tap) Columns[I]=R.Step(Tick,In.Handbrake,Value<0 ? -1:1);
                else
                {
                    const int Age=Path==Sweep ? 60-std::abs(Tick-132):Tick;
                    Columns[I]=float(Value*Rad*std::clamp(Age,0,60)/60.);
                }
            }
#ifdef P35_BEFORE
            for (int I=0;I<Steps;++I) F.Step(Columns[I],Utug);
#else
            F.Batch(Columns,Steps,Utug,Move.Hand);
#endif
            if (!Brake)
            {
                for (int I=0;I<Steps;++I) Control.Step(Columns[I],Utug);
                assert(F.Current==Control.Current);
            }
            const Sample Now(Gait,Utug,Columns[Steps-1],Move,F.Current);
            // На физике считаем вплоть до полного возврата обеих рук.
            // В заданной дуге отделяем сам поворот от смены точки хвата.
            const bool Window=T>72 && (Path!=Sweep || T<=192);
            S.Step(Last,Now,Hz,Window);
            // На выходе из дуги колонка уже стоит в нуле. Отдельно
            // считаем путь кисти и его часть с сомкнутыми пальцами.
            if (Path==Sweep && Brake && T>204)
                Return.Step(Last,Now,Hz,true);
            if (T==132) assert(Move.Hand==(Brake && Path!=Tap ? 1.f:0.f));
#ifndef P35_BEFORE
            if (Path==Sweep && Brake)
            {
                // Даже после достижения предела досягаемости первый шаг
                // в обратную сторону должен сразу вести обод за собой.
                if (T==132+Steps)
                    assert(std::abs(std::remainder(Now.Angle-Last.Angle+Now.Column-Last.Column,2.*std::numbers::pi))<.0001);
                if (T==132 && std::abs(Value)>=60) assert(Now.Slide>.01f);
            }
#endif
            if (T%4==0)
            {
                auto& Ref=Reference[T/4];
                if (Hz==120) Ref=Now;
                assert(std::abs(Ref.Weight-Move.Hand)<.00001f && Ref.Column==Now.Column);
                assert(std::abs(Ref.Slide-Now.Slide)<.0001f && std::abs(Ref.Angle-Now.Angle)<.0001);
                S.Error=std::max(S.Error,1000.f*Gap(Ref.Wrist,Now.Wrist));
            }
            if (T==End)
            {
                assert(Move.Hand==0 && Move.Angle==0);
                if (Path==Sweep) assert(Now.Slide==0);
                const Sample Free(Gait,Utug,Columns[Steps-1],Move,PosadkaTransfer::Frame(Columns[Steps-1],Utug));
                assert(Gap(Now.Wrist,Free.Wrist)<.0002f);
            }
            Last=Now;
        }
        assert(S.Error<.1f && S.Speed<2.65f && S.Arm<2.1f);
        if (Path==Fixed) assert(S.Slip<.02);
#ifndef P35_BEFORE
        if (Brake && Path==Sweep)
        {
            // В зоне уверенного хвата и после исчерпания хода кисти.
            const int Angle=std::abs(Value);
            if (Angle==15) assert(S.Slip<.05 && S.Held>.99*S.Travel);
            if (Angle==30) assert(S.Slip<.05 && S.Held>.99*S.Travel);
#ifndef P35_RETURN_BEFORE
            assert(Return.Closed<.1 && Return.Speed<1.7f);
            if (Return.Slip>5.) assert(Return.Open>.08f);
#endif
            if (Angle<=60) assert(S.Slip<110. && S.Held>.65*S.Travel);
            assert(S.Slip<.67*Radius*S.Travel);
        }
        if (Brake && Path==Turn) assert(S.Slip<475. && S.Peak*Hz<2800.);
#endif
        std::printf("%s,%s,%d,%d,%d,%.2f,%.2f,%.4f,%.4f,%.4f,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.3f\n",
            Utug ? "utug":"hero",Names[Path],Value,int(Brake),Hz,S.Travel/Rad,
            S.Travel ? 100*S.Held/S.Travel:0.,S.Slip,S.Peak,S.Open,S.Speed,S.Arm,S.Error,Return.Slip,Return.Closed,Return.Open,Return.Speed);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    PosadkaGait::Library Gait;
    if (!Gait.Load(Bytes.data(),Bytes.size())) return 2;
    std::puts("actor,case,deg_or_kmh,brake,hz,travel_deg,held_pct,slip_mm,max_slip_mm,open,wrist_m_s,elbow_m_s,common_mm,return_mm,closed_return_mm,return_open,return_wrist_m_s");
    for (bool Utug:{false,true})
        for (int Sign:{-1,1})
        {
            for (bool Brake:{false,true})
            {
                for (int Angle:{15,30,45,60,90,115,135}) Run(Gait,Utug,Sweep,Sign*Angle,Brake);
                for (int Speed:{20,40,60}) Run(Gait,Utug,Turn,Sign*Speed,Brake);
            }
            for (int Angle:{25,65,105}) Run(Gait,Utug,Fixed,Sign*Angle,true);
            Run(Gait,Utug,Tap,Sign*40,true);
        }
}
