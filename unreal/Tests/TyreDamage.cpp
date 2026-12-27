// c++ -std=c++20 -O2 unreal/Tests/TyreDamage.cpp -o /tmp/tyres && /tmp/tyres
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace PosadkaDrive;

struct Run
{
    State D;
    int Contacts=0;
    double Start=-1;
    Run(int Mask,double Speed,double Steer,int Id=0,double Rain=0.)
    {
        D.Spec=PosadkaLineup::Cars[Id].Spec;
        D.AllWheelDrive=PosadkaLineup::Offroad(Id);
        D.MassHeight=D.AllWheelDrive ? .72 : .53;
        D.Vx=Speed/3.6;
        D.SetRoadWetness(Rain,true);
        Contact Wheels[4]{};
        for (int I=0;I<4;++I)
        {
            Wheels[I].Hit=true;
            if (Mask&(1<<I)) { assert(D.Tyres.Pierce(I)); assert(!D.Tyres.Pierce(I)); }
        }
        Road R(Wheels,0,0);
        double Z=0;
        for (int J=0;J<7*120;++J)
        {
            auto Prior=D.Tyres.Air;
            D.Advance({0.,J<90 ? 0. : Steer},R,Z);
            assert(std::isfinite(D.Vx+D.Vy+D.Tyres.Angle));
            if (D.Tyres.Overturned && Start<0) Start=J*StepTime;
            if (D.Tyres.Impact>0) ++Contacts;
            for (int I=0;I<4;++I)
            {
                const auto Air=D.Tyres.Air[I];
                assert(Air>=0. && Air<=Prior[I]);
                if (!(Mask&(1<<I))) assert(Air==1.);
            }
        }
    }
};
int main()
{
    for (int Size=0;Size<4;++Size)
    {
        PosadkaTyres::Damage Flat;
        Flat.SetRim(0,Size);
        Flat.SetRim(1,2);
        const auto Seats=Flat.RimRadius;
        Flat.SetRim(0,-1);
        Flat.SetRim(1,4);
        Flat.SetRim(-1,Size);
        Flat.SetRim(2,Size);
        assert(Flat.RimRadius==Seats);
        for (int I=0;I<4;++I) assert(Flat.Pierce(I));
        for (int J=0;J<360;++J)
        {
            Flat.Leak(1./120,35.);
            for (int I=0;I<4;++I)
                assert(28.08*(1.-Flat.Collapse(I))>=Flat.RimRadius[I/2]+.3499);
        }
        assert(Flat.Flat(0)==1. && Flat.Collapse(0)<=.215 && Flat.Collapse(3)==.215);
    }
    // У широкой задней оси больше плечо силы от проколотой задней шины.
    // Выбор вылета не меняет сопротивление качению или плечо передней.
    State Car;
    Car.Spec=PosadkaLineup::Cars[PosadkaLineup::Matiz].Spec;
    Car.HalfTrack=.655;
    Car.RearHalfTrack=.6375;
    const double Narrow=Car.RollArm();
    Car.RearHalfTrack+=.065;
    assert(std::abs(Car.RollArm()-Narrow-.4*.065)<1.e-9);
    for (int K=0;K<4;++K)
    {
        Car.Tyres={};
        Car.Tyres.Air[K]=0;
        const auto A=Car.Tyres.Loss(27.,Car.HalfTrack,.6375,1.,1.);
        const auto B=Car.Tyres.Loss(27.,Car.HalfTrack,Car.RearArm(),1.,1.);
        assert(B.Drag==A.Drag && A.Drag>0.);
        assert((B.Torque==A.Torque)==(K<2));
        assert(std::abs(B.Torque/B.Drag-(K%2 ? 1. : -1.)*(K<2 ? .655 : .7025))<1.e-9);
    }
    std::set<std::string_view> Types;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const auto& E=PosadkaLineup::Cars[Id];
        assert(Types.insert(E.Spec.Type).second);
        assert(E.Base>=0 && E.Base<7 && E.Source>=0 && E.Source<7);
        assert(!Run(0,150.,1.,Id).D.Tyres.Overturned);
        assert(!Run(15,140.,0.,Id).D.Tyres.Overturned);
        assert(!Run(1,30.,1.,Id).D.Tyres.Overturned);
    }
    assert(Types.size()==PosadkaLineup::Count);
    for (int Mask:{1,2,4,8,15}) assert(!Run(Mask,130.,0.).D.Tyres.Overturned);
    Run R(1,130.,1.),L(2,130.,-1.);
    assert(R.Start>.75 && R.Start<3. && R.Contacts==2 && R.D.Tyres.Overturned);
    assert(L.Start==R.Start && L.Contacts==2);
    assert(R.D.Tyres.Angle<0. && L.D.Tyres.Angle==-R.D.Tyres.Angle);
    assert(std::abs(R.D.Tyres.Angle)==std::numbers::pi);
    assert(!Run(2,130.,1.).D.Tyres.Overturned);
    assert(!Run(1,130.,.13).D.Tyres.Overturned);
    assert(Run(1,70.,0.).D.Vx<Run(0,70.,0.).D.Vx);
    R.D.Tyres={};
    assert(!R.D.Tyres.Mask && R.D.Tyres.Air[0]==1. && !R.D.Tyres.Overturned);
    for (int V:{8,12,17,18})
    {
        PosadkaPanels::Rack Doors;
        for (int I=0;I<8;++I)
            Doors.Hit(PosadkaPanels::Profile(V,1),{.81,.78,-.66},{-1,0,0},36.,.92,8.);
        assert(!Doors.Broken(10) && !Doors.Broken(11));
    }
    std::printf("24 cars. 130 km/h outside flat, full lock, tip %.3fs, side + roof. Straight and 30 km/h stable.\n",L.Start);
}
