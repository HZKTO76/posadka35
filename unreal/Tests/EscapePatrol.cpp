// №58. На реальных полосах банка из traffic.bin. Камера, видимость и
// возможность парковки заданы стендом. Уклон обочины и разметка проверяются в UE.
#include "../Source/Posadka35/PosadkaPursuit.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "../Source/Posadka35/PosadkaEscapeRoad.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaPursuit;
constexpr auto Bank=PosadkaBankYard::Road::Finish;
constexpr Occupant Here{Bank.X,Bank.Y,PosadkaBankYard::Road::FinishYaw,0.,0.};

struct View
{
    bool On=false,NoParking=false,Blind=false;
    int BankSight=0,Checks=0;
    World AsWorld()
    {
        World W;
        W.Context=this;
        W.OnCamera=[](void* P,const Pose&){return static_cast<View*>(P)->On;};
        W.Hidden=[](void* P,int I,const Occupant&)
        {
            auto& V=*static_cast<View*>(P);
            if (I==1) ++V.BankSight;
            return V.Blind;
        };
        W.CanPark=[](void* P,const Pose& Lane,const Pose& Spot)
        {
            auto& V=*static_cast<View*>(P);
            ++V.Checks;
            assert(std::abs(std::hypot(Lane.X-Spot.X,Lane.Y-Spot.Y)-2.8)<1.e-8);
            return !V.NoParking;
        };
        return W;
    }
};

void Levels(const Flow& F)
{
    Chase Invalid;
    assert(!Invalid.StartBank(0,true,0.,0.) && !Invalid.StartBank(6,true,0.,0.));
    assert(!Invalid.StartBank(3,true,std::numeric_limits<double>::infinity(),0.));
    for (int Level=1;Level<=5;++Level)
    {
        Chase Normal,BankRun,Help;
        Normal.SetStars(Level);
        assert(!Normal.StartBank(3,true,Bank.X,Bank.Y));
        Normal.CancelBank();
        assert(Normal.Stars==Level);
        assert(BankRun.StartBank(Level,false,Bank.X,Bank.Y));
        assert(Help.StartBank(Level,true,Bank.X,Bank.Y));
        for (int I=0;I<=60;++I)
        {
            for (auto* C:{&Normal,&BankRun,&Help})
                C->Advance(1./60.,F,Here,nullptr,false,0.);
            assert(Normal.Count()==Level && BankRun.Count()==Level);
            assert(Help.Count()==Level-int(Level>=2));
            for (int U=0;U<Level;++U)
            {
                const auto A=Normal.Units[U].Car,B=BankRun.Units[U].Car;
                assert(A.X==B.X && A.Y==B.Y && A.Speed==B.Speed && A.Heading==B.Heading);
                assert(Help.Units[U].Active() && Help.Posted(U)==(U==1));
                assert(Help.Units[U].Car.Type==(U==2 ? 1:6));
            }
        }
        Help.Reset();
        assert(!Help.AtBank(1) && !Help.Count() && !Help.Stars);
    }
}

void Reserve(const Flow& F)
{
    Chase C;
    View V;
    const auto W=V.AsWorld();
    assert(C.StartBank(3,true,Bank.X,Bank.Y));
    V.On=true;
    C.Advance(0.,F,Here,nullptr,false,0.,W);
    assert(!C.Count() && !C.Units[1].Active() && !V.Checks);
    V.On=false;V.NoParking=true;
    for (int I=0;I<60;++I) C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(C.Count()==2 && !C.Units[1].Active() && V.Checks);
    V.NoParking=false;
    for (int I=0;I<60;++I) C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(C.Posted(1));
    const auto Post=C.Units[1].Car;
    assert((C.Units[0].Task.Role==Duty::Contact && C.Units[2].Task.Role==Duty::Intercept) ||
           (C.Units[2].Task.Role==Duty::Contact && C.Units[0].Task.Role==Duty::Intercept));
    assert(Locate(F,PosadkaTraffic::Body(Post)).Gap>2.54 && !Post.Speed);
    assert(C.Units[1].Task.Role==Duty::Cover && !V.BankSight);

    // Закрыты все точки кроме поста. Даже когда игрок стоит в 52 м,
    // занятый экипаж не корректирует место поиска и не даёт контакта.
    World Only;
    Pose Target=Post;
    Only.Context=&Target;
    Only.OnCamera=[](void* P,const Pose& Q)
    {
        const auto& T=*static_cast<Pose*>(P);
        return Sq(T.X-Q.X,T.Y-Q.Y)>.01;
    };
    Chase Alone;
    assert(Alone.StartBank(3,true,Bank.X,Bank.Y));
    Alone.Advance(.1,F,Here,nullptr,false,0.,Only);
    assert(Alone.Posted(1) && !Alone.Count() && !Alone.InSight && Alone.Lost>0.);
    for (int Case=0;Case<3;++Case)
    {
        auto Traffic=F;
        auto Check=Only;
        const Occupant Near=PosadkaTraffic::Body(Target);
        if (Case==0) Check.Companion=&Near;
        if (Case==1)
        {
            Traffic.Slots[0].Path=Alone.Units[1].Path;
            Traffic.Slots[0].Car=Target;
        }
        Chase Busy;
        assert(Busy.StartBank(3,true,Bank.X,Bank.Y));
        Busy.Advance(.1,Traffic,Here,Case==2 ? &Near:nullptr,false,0.,Check);
        assert(!Busy.Posted(1) && !Busy.Count());
    }

    // При ударе пост не приклеен к асфальту.
    auto Crashed=C;
    auto& Car=Crashed.Units[1].Car;
    Car.Wreck=true;Car.SlideX=3.;
    Crashed.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(Car.X>Post.X && Car.X<=Post.X+.051 && Car.SlideX<3.);

    // Отмена с открытым видом, затем кузов уходит за край кадра.
    V.On=true;
    C.CancelBank();
    assert(!C.Stars && !C.AtBank(1) && C.Units[1].Active());
    C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(C.Units[1].Active() && std::hypot(C.Units[1].Car.X-Post.X,C.Units[1].Car.Y-Post.Y)<.01);
    V.On=false;
    C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(!C.Units[1].Active());
    C.SetStars(3);
    C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    assert(C.Count()==3 && C.Units[1].Car.Speed>0.);

    // Даже если новый эпизод начался сразу после прежнего, видимую
    // машину на обочину не переносим. Она выезжает в прежнем направлении.
    V.On=true;
    C.SetStars(0,W);
    const auto Prior=C.Units[1].Car;
    assert(C.StartBank(3,true,Bank.X,Bank.Y));
    C.Advance(1./60.,F,Here,nullptr,false,0.,W);
    const auto Current=C.Units[1].Car;
    assert(!C.Posted(1) && C.Units[1].Active());
    assert(std::hypot(Current.X-Prior.X,Current.Y-Prior.Y)<.5 && Current.Speed>0.);
}

void Resume(const Flow& F)
{
    namespace R=PosadkaEscape::Road;
    int Runs=0;
    for (int Route:{1,2}) for (int Heat=1;Heat<=5;++Heat) for (bool Help:{false,true})
    for (double Wet:{0.,1.}) for (int Hz:{30,60,120})
    {
        const auto Yard=R::Yard(Route);
        const Occupant Driver{Yard.X,Yard.Y,R::YardYaw(Route),0.,0.};
        assert(R::Distance(Yard,Bank)>125.+65.);
        View V;
        V.Blind=true;
        const auto W=V.AsWorld();
        Chase C;
        assert(C.StartBank(Heat,Help,Bank.X,Bank.Y));
        for (int I=0;I<2*Hz;++I)
        {
            C.CycleStars(W);
            C.Advance(1./Hz,F,Driver,nullptr,false,Wet,W);
            assert(!C.InSight && C.Stars==Heat && C.BankActive());
            assert(C.AtBank(1)==Help);
            if (Help && Heat>=2)
            {
                const auto& P=C.Units[1].Car;
                assert(C.Posted(1) && !V.BankSight);
                assert(std::hypot(P.X-Bank.X,P.Y-Bank.Y)<=65.);
                assert(std::hypot(P.X-Yard.X,P.Y-Yard.Y)>125.);
            }
        }
        assert(C.Lost>1.9999 && C.Count()>0);
        C.CancelBank();
        assert(!C.BankActive() && !C.Stars);
        C.CycleStars(W);
        assert(C.Stars==1);
        ++Runs;
    }
    std::fprintf(stderr,"%d yard starts: search, post range and F6 lock OK\n",Runs);
}

void Run(const Flow& F,int Hz,double Wet,bool Help)
{
    Chase C;
    View V;
    const auto W=V.AsWorld();
    assert(C.StartBank(3,Help,Bank.X,Bank.Y));
    C.Advance(0.,F,Here,nullptr,false,Wet,W);
    const auto P=C.Units[1].Car;
    const double D=std::hypot(P.X-Bank.X,P.Y-Bank.Y);
    assert(C.InSight && C.Count()==3-int(Help));
    if (Help) assert(C.Posted(1) && D>=48. && D<=65. && !P.Speed);
    const int Start=C.Count();
    V.Blind=true;
    for (int I=1;I<=28*Hz;++I)
    {
        C.Advance(1./Hz,F,Here,nullptr,false,Wet,W);
        const int Expected=(I<12*Hz)+(I<20*Hz)+(I<28*Hz);
        assert(!C.InSight && C.Stars==Expected);
        if (Help && Expected)
        {
            assert(C.Posted(1) && !V.BankSight);
            const auto& Q=C.Units[1].Car;
            assert(Q.X==P.X && Q.Y==P.Y && !Q.Speed);
        }
    }
    assert(!C.BankActive() && !C.AtBank(1) && !C.Stars && !C.Count());
    const int Queries=V.BankSight;
    assert(Help ? !Queries:Queries>0);
    C.SetStars(3);
    C.Advance(0.,F,Here,nullptr,false,Wet,W);
    assert(C.Count()==3 && !C.Posted(1));
    std::printf("%d,%.0f,%d,%d,%.3f,%.3f,%.3f,%d,28\n",
        Hz,Wet,int(Help),Start,P.X,P.Y,D,Queries);
}
}
int main(int Argc,char** Argv)
{
    std::ifstream File(Argc>1 ? Argv[1]:"Content/PosadkaData/runtime/traffic.bin",std::ios::binary);
    const std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    assert(F.Load(Bytes.data(),Bytes.size()) && PosadkaNorthLanes::Extend(F));
    Levels(F);
    Reserve(F);
    Resume(F);
    std::puts("hz,wet,help,chasing,slot1_x,slot1_y,bank_m,slot1_sight_queries,escape_s");
    for (bool Help:{false,true}) for (double Wet:{0.,1.}) for (int Hz:{30,60,120}) Run(F,Hz,Wet,Help);
}
