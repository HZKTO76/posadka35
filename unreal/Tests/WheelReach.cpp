// Граница отбоя, независимые маски лучей и обрыв бокового зацепа.
// Только C++ из шасси. Из unreal — bash Tests/check_wheel_support.sh.
#include "BeadRig.h"
#include <iostream>

using namespace BeadTest;
int main()
{
    // Сменные кузова используют собственные опоры. Сырые размеры
    // семи доноров не всегда совпадают с текущей базой машины.
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        Rig R(Id,1,0,Impact::Stock);
        R.D.Vx=0.; // Проверка геометрии на месте, до скоростного выравнивания углов.
        for (int I=0;I<2;++I)
        {
            const double Base=R.H[I].X-R.H[I+2].X;
            Check(std::abs(Base-R.D.Spec.Base)<1.e-9,"wrong hub spacing");
            for (int J=-74;J<=74;++J)
            {
                R.D.Steer=.01*J;
                const double S=std::sin(R.D.Steer), C=std::cos(R.D.Steer);
                const double A=std::atan2(Base*S,Base*C-R.H[I].Y*S);
                Check(std::abs(R.D.WheelAngle(R.H[I].Y)-A)<1.e-10,"steering geometry");
            }
        }
    }
    int Combinations=0;
    for (double Drop:{0.,.12}) for (double Up:{1.,.95})
        for (unsigned Ray=0;Ray<16;++Ray) for (unsigned Limit=0;Limit<16;++Limit)
        {
            Rig R(3,1,0,Impact::Stock);
            auto& D=R.D;
            D.Lowering=Drop;
            PosadkaDrive::Contact P[4]{};
            for (int K=0;K<4;++K)
            {
                // Ровно на границе есть касание. Ещё 0,01 мм и опора исчезает.
                const double High=D.Rebound()*Up+((Limit & (1u<<K)) ? .00001 : 0.);
                P[K]={R.H[K].X,R.H[K].Y,0.,bool(Ray & (1u<<K)),High};
            }
            PosadkaDrive::Road G(P,0.,0.);
            for (int Pass=0;Pass<2;++Pass)
            {
                D.Support(G,P,Up,0.);
                const auto Loads=G.WheelLoads();
                for (int K=0;K<4;++K)
                {
                    const bool On=(Ray & ~Limit & (1u<<K))!=0;
                    Check(G.Touch[K]==On && Loads[K]==double(On),"wrong wheel at rebound limit");
                }
                Check(2.*G.Front==Loads[0]+Loads[1] && 2.*G.Rear==Loads[2]+Loads[3],"axle total");
            }
            ++Combinations;
        }
    // После отрыва наружного колеса остаточный зацеп не должен
    // раскручивать кузов, даже когда второе колесо этого борта на земле.
    for (int I=0;I<4;++I)
    {
        const int Sign=I%2 ? 1 : -1;
        Rig R(3,Sign,0,Impact::Stock);
        auto& T=R.D.Tyres;
        Check(T.Pierce(I),"damage");
        T.Air[I]=0.;
        T.Trip=12.*Sign;
        T.Angle=.04*Sign;
        T.Rate=.15*Sign;
        auto Ground=T;
        std::array<double,4> Loads{1.,1.,1.,1.};
        Ground.Transfer(StepTime,-4.*Sign,4.,4.,24.,1.,.7,.5,Loads);
        Loads[I]=0.;
        T.Transfer(StepTime,-4.*Sign,4.,4.,24.,1.,.7,.5,Loads);
        Check(std::abs(T.Trip)<12. && std::abs(T.Rate)<.15 && !T.Overturned,"airborne push");
        Check(Ground.Rate*Sign>.15,"loaded trip lost");
    }
    std::cout<<Combinations<<" reach combinations, two passes each, four trip releases OK\n";
}
