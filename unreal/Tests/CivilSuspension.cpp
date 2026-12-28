// g++ -std=c++20 -O2 Tests/CivilSuspension.cpp -o CivilSuspension
// ./CivilSuspension Content/PosadkaData/runtime
// Сжатие, разгрузка, отбой и смещение стоек на реальных каркасах после удара.
// Профиль дороги синтетический. Трассировки UE заменены четырьмя высотами.
#include "../Source/Posadka35/PosadkaCivilSuspension.h"
#include "../Source/Posadka35/PosadkaBench.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
using PosadkaDamage::Bodies;
using PosadkaDamage::Point;
using PosadkaCivil::WheelProbe;
using PosadkaCivil::FitSuspension;

void Limits()
{
    WheelProbe P[4]={{10.,0.,0.,true},{0.,0.,0.,true},{-2.,0.,0.,true},{100.,0.,0.,false}};
    const auto Start=FitSuspension(P,0.,1.);
    assert(Start.Lift==6. && Start.Travel[0]==4. && Start.Contact[2] && !Start.Contact[3]);
    P[0].MountZ=-1.;
    const auto Compressed=FitSuspension(P,0.,1.);
    assert(Compressed.Lift==7. && Compressed.Travel[0]==4. && !Compressed.Contact[2]);
    P[0].MountZ=3.;
    const auto Released=FitSuspension(P,0.,1.);
    assert(Released.Lift==3. && Released.Travel[2]==-5. && Released.Contact[2]);
    P[0].MountZ=0.;
    const auto Repaired=FitSuspension(P,0.,1.);
    assert(Repaired.Lift==Start.Lift && Repaired.Travel[1]==Start.Travel[1]);
}

using Corners=std::array<Point,4>;
struct Report
{
    int Cases=0,Overflow=0,Unload=0,Changed=0;
    double MaxOld=0.,MaxNew=0.,MaxGap=0.;
    void Run(const Corners& Rest,const Corners& Before,const Corners& After,int Curb)
    {
        PosadkaDrive::Contact C[4]{};
        for (int I=0;I<4;++I)
        {
            const auto P=(Rest[I]+Before[I])*.01;
            C[I]={P.X,P.Y,1.8+.07*P.X-.025*P.Y+(I==Curb ? .24 : 0.),true};
        }
        const PosadkaDrive::Road Road(C,0.,0.);
        const double Base=Road.Height*100.,Up=std::cos(Road.Pitch)*std::cos(Road.Roll);
        const auto Sample=[&](const Corners& Shift,WheelProbe (&Probes)[4])
        {
            for (int I=0;I<4;++I)
            {
                const Point P=Rest[I]+Shift[I];
                // Компонента Z у Frame.RotateVector(FVector(P.X,P.Y,0)).
                const double Offset=P.X*std::sin(Road.Pitch)-P.Y*std::cos(Road.Pitch)*std::sin(Road.Roll);
                Probes[I]={C[I].Height*100.,Offset,Shift[I].Z,C[I].Hit};
            }
            return FitSuspension(Probes,Base,Up);
        };
        WheelProbe Old[4]{},New[4]{};
        const auto First=Sample(Before,Old);
        const auto Fixed=Sample(After,New);
        ++Cases;
        if (First.Lift-Fixed.Lift>1.e-7) ++Unload;
        for (int I=0;I<4;++I)
        {
            const auto& P=New[I];
            const double Required=(P.RoadZ-(Base+P.OffsetZ))/Up-P.MountZ;
            const double Stale=Required-First.Lift;
            MaxOld=std::max(MaxOld,Stale-4.);
            MaxNew=std::max(MaxNew,Fixed.Travel[I]-4.);
            if (Stale>4.+1.e-7) ++Overflow;
            if ((Stale>=-8.)!=Fixed.Contact[I]) ++Changed;
            assert(Fixed.Travel[I]>=-8. && Fixed.Travel[I]<=4.);
            const double Height=Base+P.OffsetZ+(Fixed.Lift+P.MountZ+Fixed.Travel[I])*Up;
            if (Fixed.Contact[I]) MaxGap=std::max(MaxGap,std::abs(Height-P.RoadZ));
            else assert(Height>=P.RoadZ-1.e-7 && Fixed.Travel[I]==-8.);
        }
    }
};

struct EmptyScene final: PosadkaPanels::Scene
{
    bool Trace(PosadkaPanels::Vec,PosadkaPanels::Vec,PosadkaPanels::Plane&) const override { return false; }
};

void Check(const std::string& Dir,int Variant,Report (&Totals)[3])
{
    const auto Base=PosadkaLineup::Cars[Variant].Base;
    auto Car=std::make_unique<Bodies>();
    std::ifstream File(Dir+"/"+Bodies::File(Base)+".soft",std::ios::binary);
    const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
    if (!Car->Load(Base,Data) || !Car->Select(Base,Variant)) throw std::runtime_error("missing runtime");
    Corners Rest;
    assert(PosadkaLineup::CustomHubs(Variant));
    for (int I=0;I<4;++I)
    {
        const auto P=PosadkaLineup::Hub(I,Variant);
        Rest[I]={P.X,P.Y,P.Z};
    }
    for (const auto& Trial:PosadkaDamage::Bench)
    {
        Car->Repair();
        const auto V=[](Point P){return PosadkaSoft::Vec{P.X,P.Y,P.Z};};
        Car->Shell().Hit(V(Trial.Centre),V(Trial.Normal),Trial.Speed,Trial.Radius,Trial.Slip);
        // Повторная привязка к поднятому кузову в StepPanels(0.) не делает шага.
        double Remainder=.003;
        const auto Before=Car->Shell().Positions().back();
        const bool Moved=PosadkaPanels::Advance(Remainder,0.,Car->Shell(),Car->Panels(),{},{},EmptyScene{});
        assert(!Moved && Remainder==.003 && (Car->Shell().Positions().back()-Before).Squared()==0.);
        Corners History[25]{};
        for(int T=1;T<=24;++T)
        {
            Car->Shell().Step(PosadkaDrive::StepTime);
            if (!Car->Refresh()) throw std::runtime_error("invalid field");
            for (int I=0;I<4;++I)
            {
                const Point P=Rest[I]+Point{I<2 ? 12. : -12.,0.,15.};
                History[T][I]=Car->AtStrut(I,P).Shift;
            }
        }
        for (int K=0;K<3;++K)
        {
            const int Batch=4>>K;
            for (int Tick=Batch;Tick<=24;Tick+=Batch)
                for (int Curb=-1;Curb<4;++Curb)
                    Totals[K].Run(Rest,History[Tick-Batch],History[Tick],Curb);
        }
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    Limits();
    Report Modes[3];
    for(int Id:{3,17,20,22}) Check(argv[1],Id,Modes);
    std::cout<<"fps,cases,prior_overflows,unloaded,patch_changes,old_excess_cm,new_excess_cm,max_contact_gap_cm\n";
    for (int K=0;K<3;++K)
    {
        const auto& R=Modes[K];
        std::cout<<(30<<K)<<','<<R.Cases<<','<<R.Overflow<<','<<R.Unload<<','<<R.Changed<<','
                 <<R.MaxOld<<','<<R.MaxNew<<','<<R.MaxGap<<'\n';
        assert(R.Overflow>0 && R.Unload>0 && R.MaxNew==0. && R.MaxGap<1.e-7);
    }
}
