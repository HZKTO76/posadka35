// №92. Проверка размера донорского кузова №47 и створок до переоборудования.
// Петли и направление вращения из PosadkaConvoyWorld.cpp, сантиметры UE.
#include "PosadkaSoundcheckVan.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numbers>

struct Bounds
{
    double Lo[3]={1.e5,1.e5,1.e5},Hi[3]={-1.e5,-1.e5,-1.e5};
    void Add(const PosadkaStory::Handset::Mesh& M,double X=0.,double Y=0.,double Z=0.,double Yaw=0.)
    {
        const double R=Yaw*std::numbers::pi/180.,C=std::cos(R),S=std::sin(R);
        assert(!M.Vertices.empty());
        for (const auto& V:M.Vertices)
        {
            const auto& A=V.Position;
            const double P[]={X+C*A[0]-S*A[1],Y+S*A[0]+C*A[1],Z+A[2]};
            for (int Axis=0;Axis<3;++Axis)
            {
                assert(std::isfinite(P[Axis]));
                Lo[Axis]=std::min(Lo[Axis],P[Axis]);Hi[Axis]=std::max(Hi[Axis],P[Axis]);
            }
        }
    }
    void Report(const char* Name,double Degrees) const
    {
        std::printf("%s,%.1f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Name,Degrees,
                    Lo[0],Hi[0],Lo[1],Hi[1],Lo[2],Hi[2]);
    }
};
int main()
{
    namespace Van=PosadkaSoundcheck::Van;
    Bounds Cab,Swept;
    Cab.Add(Van::Body());Cab.Add(PosadkaMedic::Windshield());
    std::puts("part,deg,min_x_cm,max_x_cm,min_y_cm,max_y_cm,min_z_cm,max_z_cm");
    for (int Side:{-1,1})
    {
        const auto Wheel=PosadkaMedic::Wheel(Side);
        for (double X:{-115.,115.}) Cab.Add(Wheel,X,73.*Side,37.);
        const auto Leaf=Van::Door(Side);
        Cab.Add(Leaf,-215.,76.*Side);
        for (int I=0;I<=196;++I)
        {
            Bounds B;
            B.Add(Leaf,-215.,76.*Side,0.,-Side*I*.5);
            B.Report(Side<0 ? "left":"right",I*.5);
            Swept.Add(Leaf,-215.,76.*Side,0.,-Side*I*.5);
        }
    }
    // Проверочные полуразмеры из BendSite.py, включая зону раскрытия.
    for (const auto& B:{Cab,Swept})
    {
        assert(B.Lo[0]>=-295. && B.Hi[0]<=295. && B.Lo[1]>=-114. && B.Hi[1]<=114.);
        assert(B.Lo[2]>=-.1 && B.Hi[2]<=286.);
    }
    assert(Swept.Lo[0]<Cab.Lo[0]-60.);
    Cab.Report("closed",0.);
    Swept.Report("sweep",98.);
}
