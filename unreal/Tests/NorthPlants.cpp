// From unreal/ with C++20. Feed world XY positions in cm through stdin.
// Output is the centreline followed by a mask in the original asset order.
#include "PosadkaNorthPlants.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace PosadkaNorthRoad;

int main()
{
    std::cout<<std::setprecision(15);
    // Independent 2 cm stations for the camera and mesh checks. Both
    // shoulders include the bend apexes and the two clipped end points.
    constexpr int Steps=3400;
    for(int I=0;I<=Steps;++I)
    {
        const auto P=Road.At(Road.Length*I/Steps);
        std::cout<<P.X<<" "<<P.Y<<"\n";
        for(double Offset:{-4.0,-3.9,-2.75,0.,2.75,3.9,4.0})
        {
            if(PlantOnRoad(100.*(P.X-Offset*P.DY),100.*(P.Y+Offset*P.DX))!=(std::abs(Offset)<3.95))
                throw std::runtime_error("wrong verge");
        }
    }
    double X,Y;
    while(std::cin>>X>>Y) std::cout<<(PlantOnRoad(X,Y)?'1':'0');
    std::cout<<"\n";
    return std::cin.eof()?0:1;
}
