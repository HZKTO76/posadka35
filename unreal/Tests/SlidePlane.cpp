// Из unreal/: c++ -std=c++20 -O2 Tests/SlidePlane.cpp -o SlidePlane && ./SlidePlane
// Проверка пула и отскока на плоскости из исходной точки контакта, без вызовов UE.
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/Posadka35/PosadkaSlideTrace.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
void Check(bool Pass,const char* What)
{
    if (!Pass) throw std::runtime_error(What);
}

void CheckHeat()
{
    using Trace=PosadkaDamage::SlideTrace;
    using Surface=Trace::Surface;
    constexpr double Dt=1./120.;
    const auto Pulse=[=](Trace& T,Surface P,double AirGap=0.,double Speed=12.,double Wet=0.,double Nz=1.)
    {
        return T.Sample(P,AirGap,Speed,1200.,Nz,Wet,0.,Dt);
    };
    Trace Contact;
    for (int Fault=0;Fault!=6;++Fault)
    {
        Check(!Pulse(Contact,Surface::Side) && Contact.Work>0.,"first stroke");
        Check(!Pulse(Contact,Fault==0 ? Surface::None : Surface::Side,
                     Fault==1 ? .013 : Fault==2 ? -.151 : 0.,
                     Fault==3 ? 3. : 12.,Fault==4 ? 1. : 0.,Fault==5 ? .6 : 1.),"invalid contact");
        Check(Contact.Work==0. && Contact.Previous==Surface::None,"stale friction");
    }
    Pulse(Contact,Surface::Side);
    const double One=Contact.Work;
    Pulse(Contact,Surface::Roof);
    Check(Contact.Work==One,"carried across edge");
    Pulse(Contact,Surface::Rack);
    Check(Contact.Work==One,"carried onto rack");
    Contact.Clear();
    int Last=121;
    for (double Wet:{0.,.25,.55,1.})
    {
        Contact.Clear();
        int Count=0;
        for (int K=0;K<120;++K) Count+=Pulse(Contact,Surface::Side,0.,12.,Wet)>0.;
        Check(Count<Last && (Count>0)==(Wet<1.),"wetness response");
        Last=Count;
    }
}

void CheckPool(const PosadkaSoft::Body& Shell)
{
    PosadkaPanels::Rack Mixed,Reference;
    const auto Wheel=[](auto& R){ R.ScrapeRim(0.,2.,.1,12.,-6.,5.); };
    const auto Body=[](auto& R){ R.ScrapeBody(12.,-19.,2.5,12.,-6.,0.,0.,0.,1.,5.); };
    Body(Mixed);
    Check(!Mixed.Active(),"body sparks woke panel solver");
    for (int I=0;I<48;++I) Mixed.StepBodySparks(1./120.);
    for (const auto& S:Mixed.Sparks) Check(S.Life<=0.,"idle particle did not expire");
    Mixed.Reset();
    Wheel(Mixed);
    Wheel(Reference);
    for (int K=0;K<6;++K) Body(Mixed);
    for (const auto& S:Mixed.Sparks)
        Check(S.Life>0. && S.AtWheel!=S.AtBody,"pool not filled");
    const auto SameWheels=[&](int Count)
    {
        int Found=0;
        for (std::size_t I=0;I<Reference.Sparks.size();++I)
        {
            const auto& A=Reference.Sparks[I];
            const auto& B=Mixed.Sparks[I];
            if (A.Life<=0.) continue;
            Check(A.AtWheel && B.AtWheel && !B.AtBody &&
                  A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Vx==B.Vx && A.Vy==B.Vy && A.Vz==B.Vz &&
                  A.Heat==B.Heat && A.Life==B.Life && A.RoadZ==B.RoadZ,"rim changed by body");
            ++Found;
        }
        Check(Found==Count,"unexpected rim spark count");
    };
    SameWheels(8);
    Wheel(Mixed);
    Wheel(Reference);
    SameWheels(16);
    const PosadkaPanels::Frame F{.5,3.,100.,.8,1.,1.};
    Mixed.Step(1./120.,Shell,F);
    Reference.Step(1./120.,Shell,F);
    SameWheels(16);
    Mixed.ClearBodySparks();
    SameWheels(16);
    for (const auto& S:Mixed.Sparks) Check(!S.AtBody,"body spark at parking");
}
}

int main()
{
    std::ifstream File("Content/PosadkaData/runtime/klassik.soft",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    PosadkaSoft::Body Shell;
    Check(Shell.Load(Bytes),"klassik.soft");
    CheckHeat();
    CheckPool(Shell);
    int Events=0,Total=0,Bounces=0;
    double Penetration=0.,RestitutionError=0.;
    for (double Grade:{-.21,0.,.21}) for (double Bank:{-.08,0.,.08}) for (int Hz:{30,60,120})
    {
        PosadkaPanels::Rack Rack;
        const double Nz=1./std::hypot(1.,Grade,Bank);
        const double Dt=1./Hz;
        const int Start=Bounces;
        Rack.ScrapeBody(12.,-19.,2.5,12.,-6.,12.*Grade-6.*Bank,-Grade*Nz,-Bank*Nz,Nz,5.);
        ++Events;
        for (int J=0;J<Hz;++J)
        {
            const auto Before=Rack.Sparks;
            // Переносим кузов далеко от опоры, чтобы заметить привязку к его Z.
            Rack.Step(Dt,Shell,{.5,3.,100.+J,.8,1.,1.});
            for (std::size_t K=0;K<Before.size();++K)
            {
                const auto& P=Before[K];
                const auto& Q=Rack.Sparks[K];
                if (Q.Life<=0.) continue;
                ++Total;
                Check(Q.AtBody && !Q.AtWheel && std::isfinite(Q.X+Q.Y+Q.Z+Q.Vx+Q.Vy+Q.Vz+Q.Life+Q.Heat),
                      "invalid body spark");
                const double Floor=2.5+Grade*(Q.X-12.)+Bank*(Q.Y+19.);
                Penetration=std::max(Penetration,Floor-Q.Z);
                if (std::abs(Q.Z-Floor)<1.e-10)
                {
                    // Проекция на нормаль до и после отскока, делённая на Nz.
                    const double In=P.Vz-12.*Dt-Grade*P.Vx-Bank*P.Vy;
                    const double Out=Q.Vz-Grade*Q.Vx-Bank*Q.Vy;
                    RestitutionError=std::max(RestitutionError,std::abs(Out+.32*In));
                    ++Bounces;
                }
            }
        }
        Check(Bounces>Start,"no bounce on this slope");
        for (const auto& S:Rack.Sparks) Check(S.Life<=0.,"stale spark");
        for (int J=0;J<6;++J) Rack.ScrapeRim(0.,0.,.1,12.,-6.,5.);
        for (const auto& S:Rack.Sparks)
            Check(S.AtWheel && !S.AtBody && S.SlopeX==0. && S.SlopeY==0.,"wheel inherited body contact");
        Rack.Reset();
        Check(!Rack.Active(),"active after reset");
        for (const auto& S:Rack.Sparks) Check(S.Life<=0.,"live after reset");
    }
    Check(Penetration<1.e-10 && RestitutionError<1.e-10,"contact response");
    std::cout<<"events,live_samples,bounces,penetration_m,normal_error_mps\n"
             <<Events<<','<<Total<<','<<Bounces<<','<<Penetration<<','<<RestitutionError<<'\n';
}
