// Дорожные испытания на экспортированных полосах и детерминированная запись для проверки кадров.
#include "../Source/Posadka35/PosadkaTraffic.h"
#include "../Source/Posadka35/PosadkaDynamics.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <string>
using namespace PosadkaTraffic;

static void Skid()
{
    const Occupant Far{90,20,0,0,0};
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{280,0,14,280}},{},280,false});
    auto& A=F.Slots[2];
    A.Path=0;
    A.Car.Type=3;
    A.Car.Wreck=true;
    A.Car.SlideY=12.;
    A.Car.Spin=-2.;
    A.Next={41,2,1.};
    A.Committed=41;
    Agent Green;
    Green.Next={41,1,25.};
    assert(!F.Wait(Green) && !F.Wait(A));
    const auto Motion=Body(A.Car);
    assert(Motion.Vx==0. && Motion.Vy==12.);

    auto Dry=F,Wet=F;
    auto& D=Dry.Slots[2].Car;
    auto& W=Wet.Slots[2].Car;
    Dry.Advance(.25,Far,nullptr,0.);
    Wet.Advance(.25,Far,nullptr,1.);
    assert(W.Speed>D.Speed && D.Speed>0 && W.Spin<D.Spin && D.Spin<0);
    assert(D.X==0 && D.Heading<0 && D.Distance<0 && D.Brake);
    assert(Dry.Slots[2].Next.Id==0 && Dry.Slots[2].Committed==0);
    for (int I=0;I<16;++I)
    {
        Dry.Advance(.25,Far,nullptr,0.);
        Wet.Advance(.25,Far,nullptr,1.);
    }
    assert(D.Y>9.9 && D.Y<10.2 && W.Y>16.5 && W.Y<16.9);
    assert(D.Spin==0 && W.Spin==0 && D.Speed==0 && W.Speed==0);
    const Pose Halt=D;
    Dry.Advance(.25,Far,nullptr,0.);
    assert(D.Wreck && D.Brake && D.Y==Halt.Y && D.Heading==Halt.Heading && D.Distance==Halt.Distance);
    Dry.Advance(Flow::Tick,{320,0,0,0,0},nullptr,0.);
    assert(!Dry.Slots[2].Active() && !D.Wreck);

    A.Car.SlideY=A.Car.Spin=0.;
    A.Car.SlideX=15.;
    const Occupant Front{12,0,0,0,0}, Foot{12,0,0,0,0,true};
    auto Driver=F,Pedestrian=F,Traffic=F;
    auto& Other=Traffic.Slots[5];
    Other.Path=0;
    Other.Car.Wreck=true;
    Other.Car.X=Front.X;
    for (int I=0;I<5;++I)
    {
        Driver.Advance(.25,Front,nullptr,0.);
        Pedestrian.Advance(.25,Far,&Foot,0.);
        Traffic.Advance(.25,Far,nullptr,0.);
    }
    const auto& Stop=Driver.Slots[2].Car;
    assert(!Touch(Stop,Front) && Stop.X>7 && Stop.Speed==0 && Stop.Distance==Stop.X);
    const auto& Walk=Pedestrian.Slots[2].Car;
    assert(!Touch(Walk,Foot) && Walk.X>8.9 && Walk.Speed==0.);
    assert(Traffic.Slots[2].Car.X==Stop.X && !Touch(Other.Car,Body(Stop)));
    // В защитном прямоугольнике уже есть перекрытие. Можно разъехаться,
    // но увеличивать проникновение в автомобиль перед нами нельзя.
    auto Clear=F,Deeper=F;
    Clear.Advance(.25,{-4,0,0,0,0},nullptr,0.);
    Deeper.Advance(.25,{4,0,0,0,0},nullptr,0.);
    assert(Clear.Slots[2].Car.X>3 && Deeper.Slots[2].Car.X==0.);

    int Calls=0;
    F.Context=&Calls;
    F.Obstructed=[](void* Data,int Index,const Pose& Before,const Pose& After)
    {
        ++*static_cast<int*>(Data);
        assert(Index==2 && Before.Wreck && After.Wreck && After.X>Before.X);
        return After.X>=2.;
    };
    F.Advance(.25,Far,nullptr,.5);
    assert(Calls>1 && A.Car.X<2. && A.Car.X>1.7 && A.Car.Brake && A.Car.Speed==0.);
    const int Previous=Calls;
    F.Advance(.25,Far,nullptr,.5);
    assert(Calls==Previous);
}

static void Controls()
{
    PosadkaDrive::State Test;
    Test.Vx=12;
    Test.Impact(-1,0,2,0,12,0);
    assert(Test.Vx==12);
    Test.Impact(-1,0,2,0,7,0);
    assert(std::abs(Test.Vx-6.4)<1e-6);
    const Occupant Player{57.,0.,0.,0.,0.},Walker{42.,.1,0.,0.,0.,true};
    // «Партнёр» длиннее «Сарая», «Гранит» шире. Проверяем также разворот поперёк потока.
    const Pose Origin{};
    Occupant Other{4.69,0.,0.,0.,0.};
    assert(!Touch(Origin,Other));
    Other.HalfLength=2.42;
    assert(Touch(Origin,Other));
    Other.Heading=1.5707963267948966;
    assert(!Touch(Origin,Other));
    Other.X=0.;
    Other.Y=3.32;
    assert(Touch(Origin,Other));
    Other.HalfLength=2.34;
    assert(!Touch(Origin,Other));
    Other.Heading=0.;
    Other.Y=1.91;
    assert(!Touch(Origin,Other));
    Other.HalfWidth=.97;
    assert(Touch(Origin,Other));
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{280,0,14,280}},{},280,false});
    // Игрок догоняет сзади. Защитные зазоры уже пересекаются, но до
    // контакта самих бамперов сохраняем ход и скорость передней машины.
    auto Lane=F;
    auto& Lead=Lane.Slots[0];
    Lead.Path=0;
    Lead.S=15.;
    Lead.Car=Lane.Roads[0].Sample(Lead.S,1);
    Lead.Car.Speed=6.;
    Occupant Chaser{Lead.S-4.45,0.,0.,20.,0.};
    for (int I=0;I<2;++I)
    {
        const auto Before=Lead.Car;
        assert(Touch(Before,Chaser));
        Lane.Advance(Flow::Tick,Chaser,nullptr,0.);
        assert(Lead.Car.Speed>=Before.Speed && !Lead.Car.Brake);
        assert(Overlap(Lead.Car,Chaser)<Overlap(Before,Chaser));
        Chaser.X+=Chaser.Vx*Flow::Tick;
    }
    Agent Signal;
    Signal.Car.Speed=11;
    Signal.Next={41,1,22.};
    F.Seconds=14.1;
    assert(!F.Wait(Signal) && Signal.Committed==41);
    Signal.Committed=0;
    Signal.Next.Gap=45.;
    assert(F.Wait(Signal));
    F.Seconds=35.;
    Signal.Car.Speed=0;
    Signal.Next.Gap=17.85;
    assert(F.Wait(Signal) && Signal.Delay>=.32);
    F.Seconds=36.01;
    for (int I=0;I<19;++I) assert(F.Wait(Signal));
    F.Wait(Signal);
    assert(!F.Wait(Signal));
    F.Seconds=0.;
    F.Slots[0].Path=0;
    F.Slots[0].Car.Type=1;
    for (int I=0;I<600;++I) F.Advance(Flow::Tick,Player,&Walker,.9);
    auto& P=F.Slots[0].Car;
    assert(P.Brake && P.Speed==0. && P.X>36 && P.X<39 && !Touch(P,Walker));
    for (int I=0;I<600;++I) F.Advance(Flow::Tick,Player,nullptr,0.);
    assert(P.Brake && P.Speed==0. && P.X>49. && P.X<51. && !Touch(P,Player));
    auto Dry=F,Wet=F;
    for (int I=0;I<600;++I)
    {
        Dry.Advance(Flow::Tick,{245,8,0,0,0},nullptr,0.);
        Wet.Advance(Flow::Tick,{245,8,0,0,0},nullptr,1.);
    }
    assert(Dry.Slots[0].Car.Speed>Wet.Slots[0].Car.Speed && Wet.Slots[0].Car.Speed>11);
    for (int I=0;I<300;++I) F.Advance(1./30.,{245,8,0,0,0},nullptr,0.);
    assert(std::abs(P.X-Dry.Slots[0].Car.X)<1e-8);
}

static void Frame(std::ostream& Out,const Flow& F)
{
    Out<<"{\"t\":"<<F.Seconds<<",\"lights\":["<<PosadkaSignal::Lamps(PosadkaSignal::At(F.Seconds,1))
       <<','<<PosadkaSignal::Lamps(PosadkaSignal::At(F.Seconds,2))<<"],\"cars\":[";
    int Id=0;
    for (auto& A:F.Slots)
    {
        if (Id++) Out<<',';
        const auto& P=A.Car;
        if (A.Active()) Out<<'['<<P.X<<','<<P.Y<<','<<P.Heading<<','<<P.Speed<<','<<P.Steer<<','<<P.Distance<<','<<P.Type<<','<<P.Brake<<']';
        else Out<<"null";
    }
    Out<<"]}";
}

int main(int argc,char** argv)
{
    Controls();
    Skid();
    assert(argc==2 || argc==3);
    std::ifstream Stream(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Raw((std::istreambuf_iterator<char>(Stream)),{});
    Flow F;
    assert(F.Load(Raw.data(),Raw.size()));
    assert(F.Roads.size()>=10 && F.Sites.size()>1500);
    for (auto I:{0u,4u,8u,11u,15u,19u,24u,unsigned(Raw.size()-1)})
        assert(!F.Load(Raw.data(),I));
    for (auto I:{0,4,8,12,16,20,24,28,32,36})
    {
        auto Bytes=Raw;
        std::fill_n(Bytes.data()+I,4,255);
        assert(!F.Load(Bytes.data(),Bytes.size()));
    }
    assert(F.Roads.size()>=10);
    int Loops=0,Lights=0;
    for (const auto& R:F.Roads)
    {
        if (R.Loop)
        {
            ++Loops;
            const auto First=R.At(.17),Last=R.At(R.Length+.17);
            assert(Sq(First.X-Last.X,First.Y-Last.Y)<1e-10);
        }
        for (const auto& J:R.Lights) if (J.Axis)
        {
            assert(J.Id==41 && R.Near(J.Gap-28.).Id==J.Id);
            ++Lights;
        }
    }
    assert(Loops>=2 && Lights==4);
    std::ofstream Out;
    if (argc==3)
    {
        Out.open(argv[2]);
        assert(Out);
        Out<<std::setprecision(10)<<"{\"posts\":[";
        for (auto& P:PosadkaSignal::Posts)
        {
            if (&P!=PosadkaSignal::Posts) Out<<',';
            Out<<'['<<P.X<<','<<P.Y<<','<<P.Z<<','<<P.Yaw<<','<<P.Axis<<']';
        }
        Out<<"],\"runs\":[";
    }
    Occupant Player{};
    int Start=0,Passed=0,Stopped=0;
    while (Start<6)
    {
        if (Start==5) Player=CrossingStart;
        else if (!(std::cin>>Player.X>>Player.Y>>Player.Heading)) return 2;
        F.Reset(Player);
        int Initial=0,Min=9;
        for (auto& A:F.Slots) if (A.Active()) ++Initial;
        assert(Initial>=6);
        if (argc==3)
        {
            if (Start) Out<<',';
            Out<<"{\"player\":["<<Player.X<<','<<Player.Y<<','<<Player.Heading<<"],\"frames\":[";
        }
        double Travel=0;
        int Halt=0;
        for (int I=0;I<60*72;++I)
        {
            if (argc==3 && I%3==0 && I<(Start==5 ? 60*48 : 60*8))
            {
                if (I) Out<<',';
                Frame(Out,F);
            }
            int Num=0;
            const auto Before=F.Slots;
            F.Advance(Flow::Tick,Player,nullptr,Start%2);
            for (int K=0;K<Flow::Capacity;++K)
            {
                const Agent& A=F.Slots[K];
                if (!A.Active()) continue;
                ++Num;
                auto& P=A.Car;
                assert(!Touch(P,Player) && P.Speed>=0 && P.Speed<26. && std::abs(P.Steer)<=.61 && P.Type==K%5+1);
                for (int L=0;L<K;++L)
                    if (F.Slots[L].Active()) assert(!Touch(P,Body(F.Slots[L].Car)));
                assert(std::isfinite(P.X+P.Y+P.Heading+P.Speed+P.Distance));
                Travel+=P.Speed*Flow::Tick;
                if (P.Speed<.1 && P.Brake) ++Halt;
                const auto J=Before[K].Next;
                if (J.Axis && J.Gap>0 && A.Next.Id==J.Id)
                {
                    if (J.Gap>=17. && A.Next.Gap<17.)
                        assert(!PosadkaSignal::Stop(F.Seconds,J.Axis) || A.Committed==J.Id);
                    if (A.Next.Gap<=0) ++Passed;
                    if (J.Gap>=17. && J.Gap<18. && P.Brake && P.Speed<.1 && PosadkaSignal::Stop(F.Seconds,J.Axis)) ++Stopped;
                }
            }
            Min=std::min(Min,Num);
        }
        if (argc==3) Out<<"]}";
        std::cout<<"Start "<<Start++<<", cars "<<Initial<<", min "<<Min<<", distance "<<Travel<<"m, stopped "<<Halt/60.<<"s\n";
        assert(Travel>900 && Min>=4);
    }
    if (argc==3) Out<<"]}\n";
    std::cout<<"Passed "<<Passed<<", red light "<<Stopped/60.<<"s\n";
    assert(Start==6 && Passed>=3 && Stopped>200);
}
