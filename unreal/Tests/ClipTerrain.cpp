// c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/ClipTerrain.cpp -o Saved/ClipTerrain
// Сброс с тротуара и уклон по ходу машины. Мировые метры, Y вверх.
#include "../Source/Posadka35/PosadkaClipMesh.h"
#include <iostream>

namespace
{
using namespace PosadkaPanels;
struct Street final : Scene
{
    double Slope=0.,Drop=0.;
    mutable int Traces=0;
    double Height(double Z) const { return Slope*Z+(Z<0. ? Drop : 0.); }
    bool Trace(Vec A,Vec B,Plane& Hit) const override
    {
        ++Traces;
        const Vec N{0,1,-Slope};
        const double Distance=N.Dot(A-B);
        if (Distance<=0.) return false;
        for (double H:{Drop,0.})
        {
            const double T=(A.Dot(N)-H)/Distance;
            if (T<0. || T>1.) continue;
            const auto At=A+(B-A)*T;
            if ((Drop && At.Z<0.)!=(H>0.)) continue;
            Hit={At,N*(1./Norm(N))};
            return true;
        }
        return false;
    }
};
bool Check(double Grade,double Drop)
{
    Street Road;
    Road.Slope=Grade; Road.Drop=Drop;
    ClipFlight Pool;
    for (int I=0;I<12;++I)
        Pool.Break(3+I/4,I%4,{0,.92,-2.65},{0,0,1},{0,1,0},{0,0,5.},6.5,0.);
    double Worst=0.,Gap=0.;
    unsigned Passed=0;
    int K=0;
    while (Pool.Active() && K++<1920)
    {
        Pool.Step(1./480.,&Road);
        for (auto& P:Pool.Parts())
        {
            if (P.Length<=0.) return false;
            ClipMesh(P,[&](Vec A,Vec B,Vec C,int)
            {
                for (Vec V:{A,B,C})
                    Worst=std::max(Worst,Road.Height(V.Z)-V.Y);
            });
        }
    }
    for (auto& P:Pool.Parts())
    {
        if (!P.Rest || !P.Hits) return false;
        if (P.Position.Z>.05) ++Passed;
        Gap=std::max(Gap,std::abs(P.Position.Y-Road.Height(P.Position.Z)));
    }
    std::cout<<Grade<<','<<Drop<<','<<Pool.Parts().size()<<','<<Passed<<','<<Road.Traces<<','
             <<K<<','<<Worst*1000<<','<<Gap*1000<<'\n';
    return !Pool.Active() && Passed>0 && Gap<.004 && Worst<.001;
}
}

int main()
{
    std::cout<<"grade,drop_m,pieces,beyond_edge,traces,substeps,mesh_depth_mm,rest_center_gap_mm\n";
    bool Good=true;
    for (double Grade:{.08,-.08,0.}) Good&=Check(Grade,0.);
    Good&=Check(0.,.16);
    return Good ? 0 : 1;
}
