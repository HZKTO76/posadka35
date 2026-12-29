// Задняя пара болтов удерживает крыло после отрыва передней пары.
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <iostream>

int main()
{
    using namespace PosadkaPanels;
    double Worst=0.;
    int Count=0;
    for (int I=0;I<int(std::size(PosadkaLineup::Cars));++I)
    {
        const int Model=Profile(I,PosadkaLineup::Cars[I].Base);
        for (int Id:{6,7})
        {
            Panel Wing;
            Wing.Hit(Model,Id,{0.,.50,Shapes[Model].Nose},{0.,0.,-1.},25.,.55);
            Wing.Axis.Mode=1;
            const auto Front=Wing.Joint[1].At;
            if (!Wing.Moving || Wing.Joint[0].Limit<=0.) return 1;
            for (int K=-60;K<=60;++K)
            {
                Wing.Pitch=.01*K;
                const auto R=Wing.Swing(Id,0b1010);
                const auto Shift=[&](Vec P){ return Norm(R.Apply(P)+R.Origin-P); };
                for (int Pin:{0,2})
                {
                    const double D=Shift(Wing.Joint[Pin].At);
                    if (!(D<=.30*Wing.Joint[Pin].Limit+1.e-12)) return 2;
                    Worst=std::max(Worst,D);
                }
                if (std::abs(K)>=25 && Shift(Front)<.10) return 3;
                ++Count;
            }
        }
    }
    std::cout<<Count<<" poses, max rear pin displacement "<<1000.*Worst<<" mm\n";
}
