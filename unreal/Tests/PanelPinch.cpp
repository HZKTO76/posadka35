// C++20. Проверяем опору боковой кромки до следующего подшага 480 Гц.
#include "../Source/Posadka35/PosadkaPanels.h"
#include <iostream>

int main()
{
    using namespace PosadkaPanels;
    constexpr double Dt=1./480.;
    Panel Part;
    Part.Contacts=1;
    Part.Support[0]={.1,0.,0.};
    Part.Position.Y=Panel::Clearance+.0001;
    Part.Velocity.Y=-.1;
    Part.Nearby.Add({{}, {0.,1.,0.}});
    if (Part.PressingRoad(Dt)) return 1; // только дорога
    Part.Nearby.Add({{}, {0.,0.,-1.}});
    if (!Part.PressingRoad(Dt)) return 2; // до касания 0,1 мм
    Part.Velocity.Y=-.01;
    if (Part.PressingRoad(Dt)) return 3; // не успевает за один подшаг
    Part.Velocity.Y=.1;
    if (Part.PressingRoad(Dt)) return 4; // удаляется от дороги
    Part.Velocity.Y=0.;
    if (Part.PressingRoad(Dt)) return 5; // неподвижная кромка без опоры
    Part.Omega.Z=-1.;
    if (!Part.PressingRoad(Dt)) return 6; // приближается при вращении
    Part.Position.Y=Panel::Clearance+.0003;
    Part.Velocity.Y=-.5;
    if (Part.PressingRoad(Dt)) return 7; // слишком большой зазор
    Part.Position.Y=Panel::Clearance+.0001;
    Part.Nearby.Faces[0].Normal={1.,0.,0.};
    if (Part.PressingRoad(Dt)) return 8; // две стены без пола
    std::cout<<"Pinch PASS: 8 edge contact checks at 480 Hz\n";
}
