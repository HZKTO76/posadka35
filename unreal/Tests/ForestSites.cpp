// Actual runtime corrections in cm. Keep row IDs so identical positions
// and dropped roadside trees cannot accidentally be re-associated.
#include "PosadkaForest.h"
#include <iomanip>
#include <iostream>
#include <string_view>

int main(int argc,char** argv)
{
    const bool Previous=argc==2 && std::string_view(argv[1])=="--before-pitch";
    const bool BeforeWalk=argc==2 && std::string_view(argv[1])=="--before-walk";
    const bool BeforeSquare=argc==2 && std::string_view(argv[1])=="--before-square";
    const bool BeforeBank=argc==2 && std::string_view(argv[1])=="--before-bank";
    if(argc!=1 && !Previous && !BeforeWalk && !BeforeSquare && !BeforeBank) return 3;
    const auto Transform=Previous ? PosadkaForest::Align : BeforeWalk ? PosadkaForest::ClearPitch :
                         BeforeSquare ? PosadkaForest::ClearWalk :
                         BeforeBank ? PosadkaForest::ClearSquare : PosadkaForest::Place;
    int North,Species;
    double X,Y,Z;
    unsigned Index=0;
    std::cout<<std::setprecision(17);
    while(std::cin>>North>>Species>>X>>Y>>Z)
    {
        if((North!=0 && North!=1) || Species<5 || Species>10 ||
           !std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return 1;
        if(Transform(North!=0,Species,X,Y,Z))
            std::cout<<Index<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
        ++Index;
    }
    return Index && std::cin.eof() && std::cout ? 0 : 2;
}
