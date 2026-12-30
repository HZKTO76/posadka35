// Метры и секунды. Путевые точки из SmokeRoute.py и координаты реальных
// дверей. Синтетическая подача поз для проверки триггеров, без физики UE.
#include "../Source/Posadka35/PosadkaSmoke.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace
{
using namespace PosadkaSmoke;
struct Sample {double X,Y,Yaw,Arc;};

void AroundTown(const std::vector<Sample>& Samples,int Hz)
{
    Yard V;
    size_t I=1;
    double First=-1.;
    int Poses=0;
    for (int N=0;;++N)
    {
        const double T=double(N)/Hz,End=Samples.back().Arc;
        const double U=std::min(End,T<18. ? T*2.:T<186. ? 36.+(T-18.)*12.:2052.+(T-186.)*2.);
        while (I+1<Samples.size() && Samples[I].Arc<U) ++I;
        const auto& A=Samples[I-1];
        const auto& B=Samples[I];
        const double Fraction=(U-A.Arc)/(B.Arc-A.Arc);
        const double Yaw=A.Yaw+Fraction*std::remainder(B.Yaw-A.Yaw,6.283185307179586);
        V.Road(std::lerp(A.X,B.X,Fraction),std::lerp(A.Y,B.Y,Fraction),std::cos(Yaw),std::sin(Yaw),.11);
        ++Poses;
        if (V.Parked)
        {
            assert(End-U<1.55);
            if (First<0.) First=U;
        }
        if (U==End)
        {
            assert(V.Parked && V.Distance<.00001 && First>0.);
            std::printf("%d,drive,%d,%.3f,%.3f,0\n",Hz,Poses,T,End-First);
            return;
        }
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream F(argv[1]);
    std::string Line;
    std::getline(F,Line);
    std::vector<Sample> Trail;
    while (std::getline(F,Line))
    {
        std::replace(Line.begin(),Line.end(),',',' ');
        std::istringstream Fields(Line);
        Sample P{};
        assert(Fields>>P.X>>P.Y>>P.Yaw>>P.Arc);
        assert(Trail.empty() || P.Arc>Trail.back().Arc);
        Trail.push_back(P);
    }
    assert(Trail.size()>8000);
    std::puts("hz,scenario,frames,elapsed_s,park_window_m,turn_back");
    for (int Hz:{30,60,120})
    {
        AroundTown(Trail,Hz);
        for (double Speed:{1.2,2.,5.5})
        {
            Yard V;
            V.Start(Step::Lead);
            V.Outcome=3;
            int Turns=0;
            bool Returning=false;
            double S=-1.55;
            int Frame=0;
            auto Prior=V.Neighbour();
            while (!V.Safe && Frame<20*Hz)
            {
                // В середине проёма Y=0, далее по диагонали к выходу.
                const double Lateral=.8*std::clamp((3.-S)/1.9,0.,1.);
                V.Walk(PullIn,Outside.X+std::cos(Outside.Yaw)*(S-11.)-std::sin(Outside.Yaw)*Lateral,
                    Outside.Y+std::sin(Outside.Yaw)*(S-11.)+std::cos(Outside.Yaw)*Lateral,Outside.Yaw,true,false);
                if (V.Gap>3.7 && !Returning) {Returning=true; ++Turns;}
                if (Returning && V.Gap<1.7) Returning=false;
                S=std::min(11.,S+(Returning ? -2.:Speed)/Hz);
                V.Follow(1./Hz);
                const auto P=V.Neighbour();
                assert(P.Range(Prior.X,Prior.Y)<=1.75/Hz);
                Prior=P;
                ++Frame;
            }
            assert(V.Safe && V.AtExit && (Turns>0)==(Speed>2.));
            std::printf("%d,%.1f_mps,%d,%.3f,0,%d\n",Hz,Speed,Frame,double(Frame)/Hz,Turns);
        }
    }
}
