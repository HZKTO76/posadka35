// c++ -std=c++20 -O2 -Wall -Wextra -pedantic -Werror Tests/DebrisMotion.cpp -o DebrisMotion
// ./DebrisMotion Content/PosadkaData/runtime [каталог Coachwork для 2114]
#include "DebrisFixture.h"
#include <random>

namespace
{
using namespace DebrisFixture;
constexpr double Dt=1./480.;
void Require(bool Good,const char* Message)
{
    if (!Good) throw std::runtime_error(Message);
}

void Release()
{
    // Отрыв крышки при развороте, крене и отрыве колёс от земли.
    for (double Roll:{-.7,0.,1.43,3.14})
    {
        Frame Car{71.,-415.,3.,1.41,3.,-6.};
        Car.Bank.Origin={0,1.-std::cos(Roll),.08};
        Car.Bank.Spin({0,0,1},Roll);
        Car.Bank.Spin({1,0,0},.16);
        Car.Vz=-3.2; Car.YawRate=.92; Car.RollRate=-1.3;
        Panel P;
        P.Hit(0,0,{.12,.48,2.12},{0,0,-1},25.,.4);
        P.Pitch=.62; P.Axis.Mode=1; P.Joint[0].Broken=true;
        const auto Before=P.Local(0);
        const auto Aim=[&](Vec V){return Turn(Car.Bank.Apply(V),-Car.Yaw);};
        const auto Origin=Car.Place()+Turn(Car.Bank.Origin,-Car.Yaw);
        P.Release(0,Car);
        for (Vec V:{P.Center,P.Joint[1].At,P.Joint[0].At})
            Require(Norm(P.Position+P.Axis.Apply(V-P.Center)-Origin-Aim(Before.Origin+Before.Apply(V)))<1.e-10,
                    "release pose jump");
        const Vec W=Aim({0,0,Car.RollRate})+Vec{0,-Car.YawRate,0};
        const auto V=Vec{-Car.Vy,Car.Vz,Car.Vx}+Cross(W,P.Position-Origin)+Aim(P.Kick);
        Require(Norm(V-P.Velocity)<1.e-9,"missing chassis velocity");
    }
}

void Energy()
{
    std::mt19937 Random(35);
    const auto Unit=[&](){return 2.*(Random()/4294967296.)-1.;};
    for (int I=0;I<10000;++I)
    {
        Panel P;
        P.Half={.68,.06,.37};
        P.Velocity={25.*Unit(),25.*Unit(),25.*Unit()};
        P.Omega={12.*Unit(),12.*Unit(),12.*Unit()};
        const auto Twice=[&](){return P.Velocity.Squared()+P.Omega.Squared()*P.Half.Squared()/3.;};
        Vec N{Unit(),Unit(),Unit()};
        N=N*(1./Norm(N));
        const double Start=Twice();
        P.Resolve({{},N});
        Require(Twice()<=Start+1.e-9,"impact created kinetic energy");
    }
}

struct Counter : Scene
{
    Map Roads;
    mutable int Rays=0,Reads=0;
    bool Trace(Vec A,Vec B,Plane& Hit) const override
    {
        ++Rays;
        return Roads.Trace(A,B,Hit);
    }
    Cloud Skin(int I) const override { ++Reads; return Roads.Source[I]; }
};

void Sweep()
{
    // В том числе старт после пробития облицовки, уже за плоскостью стены.
    for (double Speed:{5.,28.,65.}) for (double Start:{.8,2.53,2.72})
    {
        Counter Streets;
        Panel P;
        P.Hit(0,5,{0,.52,2.15},{0,0,-1},19.,.3);
        P.Release(5,{});
        P.Position={0,1.,Start};
        P.Velocity={1.,0.,Speed};
        P.Omega={.1,.4,.2};
        double Gap=10.;
        for (int J=0;J<240;++J)
        {
            P.Fly(Dt,&Streets);
            for (int K=0;K<8;++K)
                Gap=std::min(Gap,Wall-P.Position.Z-P.ArmAt(K).Z);
        }
        Require(Gap>.011 && Gap<.02,"thin wall penetration or missed fixture");
        Require(Streets.Rays<350,"unexpected trace cost");
    }
}

struct Result
{
    std::vector<Pose> Frames;
    int Rays=0,Reads=0;
};
Result Drive(int FPS,const std::vector<std::uint8_t>& Bytes,const Map& Baked)
{
    Bodies Car;
    Require(Car.Load(3,Bytes) && Car.Select(3,3),"torp.soft");
    Counter Streets;
    Streets.Roads=Baked;
    auto& R=Car.Panels();
    auto& Body=Car.Shell();
    R.Step(1./FPS,Body,{},&Streets);
    Require(!Streets.Rays && !Streets.Reads,"query on intact car");
    const Vec At{0.,.52,2.15},N{0,0,-1};
    Body.Hit(At,N,Trial.Speed,Trial.Radius);
    R.Hit(3,At,N,Trial.Speed,Trial.Radius);
    Result Data;
    for (int FrameIndex=1;FrameIndex<=FPS*8;++FrameIndex)
    {
        for (int K=0;K<120/FPS;++K)
        {
            Body.Step(PosadkaDrive::StepTime);
            R.Step(PosadkaDrive::StepTime,Body,{},&Streets);
        }
        if (FrameIndex%(FPS/30)==0)
            for (int I:Parts) Data.Frames.push_back(R.Get(I,{}));
    }
    Data.Reads=Streets.Reads;
    Data.Rays=Streets.Rays;
    Require(Data.Reads==5 && Data.Rays>0,"one shape request per release");
    for (int I:Parts) Require(R.Get(I,{}).Mode==3,"debris not sleeping");
    R.Step(.1,Body,{},&Streets);
    Require(Data.Rays==Streets.Rays,"query on sleeping part");
    Car.Repair();
    R.Step(.1,Body,{},&Streets);
    for (int I:Parts) Require(!R.Get(I,{}).Mode && !R.Broken(I) && !R.Frozen(I),"repair");
    Require(Data.Rays==Streets.Rays && !R.Active(),"trace after repair");
    return Data;
}
}

int main(int Count,char** Args)
try
{
    if (Count!=2 && Count!=3) return 2;
    Map Baked;
    if (Count==3)
    {
        Baked=FromPanels(Args[2],"torp");
        for (int I:Parts) Baked.Source[I]=SampleSkin(Baked.Source[I]);
    }
    Release();
    Energy();
    Sweep();
    const auto Bytes=Read(fs::path(Args[1])/"torp.soft");
    const auto First=Drive(30,Bytes,Baked);
    for (int FPS:{60,120})
    {
        const auto Other=Drive(FPS,Bytes,Baked);
        Require(First.Rays==Other.Rays && First.Frames.size()==Other.Frames.size(),"query schedule");
        for (std::size_t J=0;J<Other.Frames.size();++J)
        {
            const auto& A=First.Frames[J];
            const auto& B=Other.Frames[J];
            Require(A.Mode==B.Mode && Norm(A.Origin-B.Origin)+Norm(A.Forward-B.Forward)+
                Norm(A.Up-B.Up)+Norm(A.Right-B.Right)<1.e-12,"frame rate drift");
        }
    }
    std::cout<<(Count==3?"P35M":"fallback")<<" 4 release attitudes, 10000 energies, 9 sweeps, 30/60/120 Hz: "<<First.Frames.size()
             <<" shared poses, "<<First.Reads<<" shapes, "<<First.Rays<<" traces, sleep and repair OK\n";
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
