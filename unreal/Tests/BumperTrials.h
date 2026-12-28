// Одинаковые параметры для проверки смятия и контактов накладки бампера.
#pragma once
#include "ReleaseMesh.h"

namespace BumperTrials
{
using namespace ReleaseMesh;
constexpr double Speeds[]={13.,Trial.Speed,25.};

inline void Hit(Bodies& Car,int Index,int Side,double Speed,bool Pole)
{
    const auto& S=Shapes[Index];
    const Vec Wall{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z};
    const Vec Post{-.64*Side,PosadkaDamage::Bench[0].Centre.Y,S.FrontBumper};
    const Vec Corner{-.81*Side*S.Width,.45,S.FrontBumper-.10};
    const Vec P=!Side ? Wall : Pole ? Post : Corner;
    const Vec N=Side && !Pole ? Vec{.6*Side,0.,-.8} : Vec{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    const double Radius=Side ? PosadkaDamage::Bench[0].Radius : Trial.Radius;
    Car.Repair();
    Car.Shell().Hit(P,N,Speed,Radius);
    Car.Panels().Hit(Index,P,N,Speed,Radius);
    if (!Car.Shell().Active()) throw std::runtime_error("missed shell");
}
}
