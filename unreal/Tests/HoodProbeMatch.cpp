// ./HoodProbeMatch Content/PosadkaData/runtime
#include "DebrisFixture.h"
#include <random>
#include <iostream>
#include <cmath>
using namespace DebrisFixture;
using PosadkaDamage::Point;
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    Bodies Car;
    if (!Car.Load(3,Read(fs::path(argv[1])/"torp.soft")) || !Car.Select(3,3)) return 3;
    Car.Shell().Hit({.59,.45,2.02},{-.6,0.,-.8},13.,.19,6.,0.);
    for (int I=0;I<24;++I) Car.Shell().Step(1./120.);
    if (!Car.Refresh()) return 4;
    Field Ref;
    std::mt19937 Stream(132);
    std::uniform_real_distribution<double> Sample(-1.,1.);
    unsigned N=0;
    for (int I=0;I<20;++I)
    {
        const Point C{155.+50.*Sample(Stream),10.*Sample(Stream),78.+15.*Sample(Stream)};
        const Point H{78.+33.*Sample(Stream),78.+3.*Sample(Stream),22.+3.*Sample(Stream)};
        const auto Adjust=[](Point P,Point D){return D+P*(.3*std::sin(P.X+P.Y));};
        if (!Ref.Overlay(Car.Grid,C,H,Adjust)) return 5;
        if (!Car.Grid.Probe(C,H,Adjust,[&](const auto& ReadPoint) {
            for (int K=0;K<10000;++K)
            {
                const Point P{330.*Sample(Stream),160.*Sample(Stream),80.+150.*Sample(Stream)};
                const auto A=Ref.At(P),B=ReadPoint(P);
                if (A.X!=B.X || A.Y!=B.Y || A.Z!=B.Z) return false;
                ++N;
            }
            return true;
        })) return 6;
    }
    std::cout<<"exact "<<N<<" probes\n";
}
