// Feed all original detail_96 instances as "mesh index x y z" in UE cm.
#include "PosadkaNorthCanopy.h"
#include "PosadkaNorthPlants.h"
#include <iomanip>
#include <iostream>
#include <string>

int main()
{
    using namespace PosadkaNorthRoad;
    std::cout<<std::fixed<<std::setprecision(3);
    std::string Mesh;
    double X,Y,Z;
    int Index,Count=0,Baseline=0;
    while(std::cin>>Mesh>>Index>>X>>Y>>Z)
    {
        const int Kind=Mesh=="nature_9" ? 9 : Mesh=="nature_10" ? 10 : 0;
        if(PlantOnRoad(X,Y)) continue;
        const bool Moved=PlaceSpruce(Kind,X,Y,Z);
        Baseline+=Moved;
        const double OldX=X,OldY=Y,OldZ=Z;
        if(!PlaceEdgeSpruce(Kind,X,Y,Z))
        {
            if(X!=OldX || Y!=OldY || Z!=OldZ) return 1;
            continue;
        }
        if(Moved || Kind!=9 || (Index!=69 && Index!=100 && Index!=104)) return 2;
        if(PlantOnRoad(X,Y) || PlaceSpruce(Kind,X,Y,Z) || PlaceEdgeSpruce(Kind,X,Y,Z)) return 3;
        std::cout<<Mesh<<' '<<Index<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
        ++Count;
        for(int I=0;I<4;++I)
        {
            X=OldX+(I==0);
            Y=OldY+(I==1);
            Z=OldZ+(I==2);
            if(PlaceEdgeSpruce(I==3 ? 10 : Kind,X,Y,Z)) return 4;
        }
    }
    return std::cin.eof() && Count==3 && Baseline==3 && std::cout ? 0 : 5;
}
