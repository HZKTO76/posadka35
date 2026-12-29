// c++ -std=c++20 -O2 Tests/ImpactContacts.cpp -o contacts
// ./contacts Content/PosadkaData/runtime
#include "../Source/Posadka35/PosadkaImpactContacts.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaSoft;
constexpr Vec Front{0.,.55,2.}, In{0.,0.,-1.};
constexpr double Dt=1./120.;

void Check(bool Ok,const char* Reason)
{
    if (!Ok) throw std::runtime_error(Reason);
}

void Filter()
{
    PosadkaImpact::History H;
    PosadkaPair::Contact C;
    C.Width=.35;
    C.Player.Point=Front;
    C.Player.Normal=In;
    C.Closing=2.4;
    C.Player.Speed=C.Other.Speed=1.2;
    Check(!H.AcceptPair(4,C),"parking contact");
    C.Closing=3.8;
    C.Player.Speed=C.Other.Speed=1.9;
    Check(H.AcceptPair(4,C),"first dent");
    Check(!H.AcceptPair(4,C) && H.AcceptPair(5,C),"wrong participant");
    Check(H.Accept(4,Front,{1.,0.,0.},7.),"other normal");
    Check(H.Accept(4,{.79,.55,2.},In,4.),"other zone");
    Check(H.Accept(4,Front,In,12.),"stronger closing");
    Check(!H.Accept(4,Front,In,10.),"duplicate");
    for (int I=0;I<10;++I) H.Step(Dt);
    Check(!H.Accept(4,Front,In,10.),"early repeat");
    H.Step(Dt);
    Check(H.Accept(4,Front,In,10.),"repeat after separation");
    H={};
    Check(H.Accept(4,Front,In,10.),"reset");
}

void Compare(Body A,Body B)
{
    for (int I=0;I<64;++I)
    {
        A.Step(Dt);
        B.Step(Dt);
        Check(A.Active()==B.Active() && A.BrokenBeams()==B.BrokenBeams(),"fractures");
        for (std::size_t J=0;J<A.Rest().size();++J)
            Check((A.Positions()[J]-B.Positions()[J]).Squared()==0.,"different load");
    }
    Check(!A.Active(),"sleep");
}
}

int main(int Count,char** Args)
{
    if (Count!=2) return 2;
    Filter();
    std::ifstream File(std::string(Args[1])+"/torp.soft",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    Body Strong,Weak;
    Check(Strong.Load(Bytes) && Weak.Load(Bytes),"load");
    Check(Strong.Hit(Front,In,25.,.35),"strong");
    const Body Reference=Strong;
    Check(!Strong.Hit(Front,In,2.,.35),"weaker collider replaced strong one");
    Compare(Reference,Strong);
    Check(Weak.Hit(Front,In,2.,.35) && Weak.Hit(Front,In,25.,.35),"increase");
    Compare(Reference,Weak);

    Body Full=Reference;
    Check(Full.Hit({.81,.5,0.},{-1.,0.,0.},12.,.2),"left");
    Check(Full.Hit({-.81,.5,0.},{1.,0.,0.},12.,.2),"right");
    Check(Full.Hit({0.,.5,-2.},{0.,0.,1.},11.,.2),"rear");
    Check(!Full.Hit({0.,1.4,0.},{0.,-1.,0.},5.,.6),"weak fifth");
    Check(Full.Hit({0.,1.4,0.},{0.,-1.,0.},18.,.6),"strong fifth");
    const Body Initial=Full;
    Full.Step(1./30.);
    Body Slow=Initial;
    for (int I=0;I<4;++I) Slow.Step(Dt);
    Compare(Full,Slow);
    Full.Reset();
    Check(Full.Hit(Front,In,25.,.35),"reset load");
    Compare(Reference,Full);
    std::cout<<"ImpactContacts OK: participant, speed, patch, time, reset, four contacts, replacement, sleep\n";
}
