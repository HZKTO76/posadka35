// Из unreal/ — c++ -std=c++20 -O3 Tests/CordSweep.cpp -o Saved/CordSweep
// Нагруженный участок в пределах одного подшага. Сверяем с частым
// независимым перебором и проверяем переход через шов при отрицательном угле.
#include "../Source/Posadka35/PosadkaTyreFailure.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaTyres;
constexpr double Tau=CordImpact::Turn;

void Check(bool Good,const char* Why)
{
    if (!Good) throw std::runtime_error(Why);
}

void Pinch(double Sign)
{
    Casing C;
    const double Place=Sign*(std::numbers::pi-.01);
    C.Impacts.Add(Place,.25);
    // Ресурс слабого места закончился, пока оно было вне зоны зажатия.
    // Само вращение без дальнейшей нагрузки не рвёт корд.
    Check(!C.Work(0.,0.,1.,.76*36000.,Place,.3*Sign,std::numbers::pi),"off-site rub");
    Check(!C.Work(1.,1.,1.,0.,Place,Sign*Tau,0.),"coasting");
    Casing Free=C;
    Check(!Free.Work(.25,1.,1.,.1,Place,Sign*Tau*.25,std::numbers::pi),"wrong arch");
    Check(C.Work(.25,1.,1.,.1,Place+Sign*2.,Sign*Tau*.25,std::numbers::pi),"missed pinch");
    Check(C.Cause==Failure::Pinch && std::abs(std::remainder(C.Angle-Place,Tau))<.15,"pinch site");
}
}

int main()
try
{
    int Count=0,Hits=0;
    double Max=0.;
    for (int Sign:{-1,1})
    {
        Pinch(Sign);
        for (double Phase:{0.,3.137,-3.14,11.43}) for (double Offset:{0.,.34,1.8,3.14})
        {
            CordImpact M;
            M.Add(Phase,.23);
            M.Add(Phase+Offset,.13);
            for (double Sweep:{0.,.0001,.06,.3,.86,2.9,6.4,14.3})
                for (double Common:{0.,.69,.78,.905}) for (double Cost:{.003,.19,.75,1.4})
                {
                    const double Start=Phase-Sign*.63;
                    const double T=M.Crossing(Start,Sign*Sweep,Common,Cost);
                    const auto Level=[&](double X){return Common+Cost*X+M.At(Start+Sign*Sweep*X);};
                    constexpr int N=4096;
                    int J=0;
                    while (J<=N && Level(double(J)/N)<1.) ++J;
                    Check((T<=1.)==(J<=N),"missed or false contact");
                    if (J<=N)
                    {
                        const double Error=double(J)/N-T;
                        Check(T>=0. && Error>=-1.e-12 && Error<=1./N+1.e-12,"later patch selected");
                        Check(std::abs(Level(T)-1.)<1.e-10 || T==0.,"wrong threshold");
                        Max=std::max(Max,Error);
                        ++Hits;
                    }
                    ++Count;
                }
        }
    }
    std::cout<<"sweeps,failures_reached,max_fraction_to_next_sample\n"<<Count<<','<<Hits<<','<<Max<<'\n';
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
