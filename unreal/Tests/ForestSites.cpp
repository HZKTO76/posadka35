// Actual runtime corrections in cm. Keep row IDs so identical positions
// and dropped roadside trees cannot accidentally be re-associated.
#include "PosadkaForest.h"
#include <iomanip>
#include <iostream>

int main()
{
    int North,Species;
    double X,Y,Z;
    unsigned Index=0;
    std::cout<<std::setprecision(17);
    while(std::cin>>North>>Species>>X>>Y>>Z)
    {
        if((North!=0 && North!=1) || Species<5 || Species>10 ||
           !std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return 1;
        if(PosadkaForest::Place(North!=0,Species,X,Y,Z))
            std::cout<<Index<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
        ++Index;
    }
    return Index && std::cin.eof() && std::cout ? 0 : 2;
}
