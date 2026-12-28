// Из unreal после RestoreData. Вход — экземпляры detail_96 в см, вывод — три изменённых корня.
#include "PosadkaNorthCanopy.h"
#include "PosadkaNorthPlants.h"
#include <iomanip>
#include <iostream>
#include <string>

int main()
{
    std::cout<<std::fixed<<std::setprecision(3);
    std::string Mesh;
    double X,Y,Z;
    int Index,Count=0;
    using namespace PosadkaNorthRoad;
    while(std::cin>>Mesh>>Index>>X>>Y>>Z)
    {
        const int Kind=Mesh=="nature_9" ? 9 : Mesh=="nature_10" ? 10 : 0;
        const double OldX=X,OldY=Y,OldZ=Z;
        if(PlantOnRoad(X,Y)) continue;
        if(!PlaceSpruce(Kind,X,Y,Z))
        {
            if(X!=OldX || Y!=OldY || Z!=OldZ) return 1;
            continue;
        }
        if(PlantOnRoad(X,Y) || PlaceSpruce(Kind,X,Y,Z)) return 2;
        std::cout<<Mesh<<' '<<Index<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
        ++Count;
        for(int I=0;I<4;++I)
        {
            X=OldX+(I==0);
            Y=OldY+(I==1);
            Z=OldZ+(I==2);
            if(PlaceSpruce(I==3 ? 19-Kind : Kind,X,Y,Z)) return 3;
        }
    }
    return std::cin.eof() && Count==3 && std::cout ? 0 : 4;
}
