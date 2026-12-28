// Из unreal/ — c++ -std=c++20 -O3 Tests/TreadSupport.cpp -o Saved/TreadSupport
// Независимые положения наклонённого колеса. Здесь износ задан, а в
// ReleaseActor.py он возникает в заезде от удара, скольжения и нагрузки.
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "BeadRig.h"
#include <iostream>

int main()
{
    using namespace PosadkaTyres;
    using BeadTest::Check;
    int Cases=0,Bent=0,Stops=0,Lifts=0;
    for (int Id=0;Id<24;++Id)
    for (int I=0;I<4;++I)
    {
        BeadTest::Rig Rig(Id,I%2 ? 1 : -1,0,BeadTest::Impact::Stock);
        auto& Drive=Rig.D;
        auto& T=Drive.Tyres;
        T.RimScale=PosadkaLineup::WheelScale(Id);
        Check(!RimPlane::Active(T,I),"intact tyre");
        T.Pierce(I);
        T.Air[I]=0.;
        Check(!RimPlane::Active(T,I),"puncture alone");
        T.Carcass[I].Tear=1.;
        Check(RimPlane::Active(T,I),"torn casing");
        const double R=T.Flange(I);
        for (int Dents=0;Dents<3;++Dents)
        {
            if (Dents) Check(T.Rims[I].Fold(250.,Dents==1 ? -.9 : .7,R,0,T.RimScale)>0.,"fold");
            for (double Axis:{-.23,-.11,0.,.11,.23})
            for (double Up:{.93,1.})
            for (int Phase=0;Phase<24;++Phase)
            {
                const double Down=Phase*2.*std::numbers::pi/24.;
                const double Reach=RimPlane::Rolling(T,Id,I,Axis,Down);
                if (Reach<RimPlane::Reach(T,Id,I,Axis)-1.e-6) ++Bent;
                // Расстояния и ходы в см. На наклонной опоре плоскость
                // и направление стойки не обязаны быть перпендикулярны.
                const double Mount=Rig.H[I].Z*100.;
                const double Metal=RimPlane::Stroke(Reach,-7.5*Up,Up,Mount);
                const double Rubber=7.5-100.*T.RestCollapse(I)*Drive.Spec.WheelRadius/Up;
                if (Metal>Rubber) ++Stops;
                else ++Lifts;
                double Last=std::max(Rubber,Metal);
                for (int Stage=0;Stage<=24;++Stage)
                {
                    T.Belt[I].Wear=.8+.2*Stage/24.;
                    const double Height=RimPlane::Support(T,I,Rubber,Metal);
                    Check(Height>=Metal-1.e-10 && Height<=Last+1.e-10,"outside envelope");
                    if (Stage<=4) Check(Height==std::max(Rubber,Metal),"early load");
                    if (Stage==24) Check(Height==Metal && T.Bare(I),"release");
                    Last=Height;
                    const double Drop=7.5-Height;
                    const double Travel=RepairedTravel(Drive,T,I,Height,false,true,Up,Drop);
                    Check(std::abs(Travel-std::min(7.5,100.*Drive.Compression()))<1.e-9,"repair on slope");
                    Check(RepairedTravel(Drive,T,I,Height,false,false,Up,Drop)==Height,"repair in air");
                    Check(RepairedTravel(Drive,T,I,Height,true,true,Up,Drop)==0.,"parked repair");
                    ++Cases;
                }
            }
        }
        T.Restore();
        Check(T.Flange(I)==R && !RimPlane::Active(T,I) && T.Rims[I].Count()==0,"reset");
    }
    Check(Bent>0 && Stops>0 && Lifts>0,"missing branch");
    std::cout<<Cases<<" poses, "<<Bent<<" dented contacts, "<<Stops<<" stops, "<<Lifts<<" rubber first\n";
}
