// Жёсткий блок фары. Опоры следуют за смятием передка, оптика не растягивается.
#pragma once
#include "PosadkaBodyField.h"

namespace PosadkaLampPose
{
using PosadkaSoft::Vec;

// Трилинейная выборка в исходных сечениях P35S, в метрах. Не зависит
// от частоты выгрузки текстуры и не захватывает складки листа капота.
template<class Grid>
Vec Travel(Vec P,const Grid& Shell)
{
    using Field=PosadkaDamage::Field;
    constexpr int Row=Field::NX, Slice=Row*Field::NY;
    const auto& Rest=Shell.Rest();
    const auto& Now=Shell.Positions();
    const auto Interval=[](auto At,int Size,double Value,int& I)
    {
        I=0;
        while(I<Size-2 && Value>At(I+1)) ++I;
        // Верхняя опора 2108/2109 выше края решётки примерно на пол-ячейки.
        return std::clamp((Value-At(I))/std::max(.0001,At(I+1)-At(I)),-.6,1.6);
    };
    int X,Y,Z;
    const double C=Interval([&](int I){return Rest[I*Slice].Z;},Field::NZ,P.Z,Z);
    const auto Along=[&](int I)
    {
        I+=Slice*Z;
        return Rest[I]*(1.-C)+Rest[I+Slice]*C;
    };
    const double B=Interval([&](int I){return Along(I*Row).Y;},Field::NY,P.Y,Y);
    const auto Across=[&](int I){return (1.-B)*Along(I+Row*Y).X+B*Along(I+Row*(Y+1)).X;};
    const double A=Interval(Across,Field::NX,P.X,X);
    Vec D{};
    for(int J=0;J<8;++J)
    {
        const int I=X+(J&1)+Row*(Y+((J>>1)&1))+Slice*(Z+(J>>2));
        D=D+(Now[I]-Rest[I])*((J&1?A:1.-A)*(J&2?B:1.-B)*(J&4?C:1.-C));
    }
    return D;
}

template<class Pose,class Grid>
void Fit(Pose& R,Vec Center,Vec Half,const Grid& Shell)
{
    R={};
    if (Shell.Rest().size()!=PosadkaDamage::Field::Count || Half.X<=0. || Half.Y<=0.) return;
    const double X=.81*Half.X,Y=.77*Half.Y;
    Vec D{},DX{},DY{};
    for (int I=0;I<4;++I)
    {
        const double U=I&1?1.:-1.,V=I&2?1.:-1.;
        const Vec Delta=Travel(Center+Vec{X*U,Y*V,0},Shell);
        D=D+Delta*.25;
        DX=DX+Delta*(.25*U/X);
        DY=DY+Delta*(.25*V/Y);
    }
    // Ограничиваем градиент при схлопывании ячейки, чтобы оптика
    // не вывернулась наизнанку перед отрывом последних креплений.
    const double Gain=.9/std::sqrt(std::max(.81,DX.Squared()+DY.Squared()));
    const Vec H=R.Right+DX*Gain,V=R.Up+DY*Gain;
    const auto Unit=[](Vec A){return A*(1./std::sqrt(A.Squared()));};
    const auto Cross=[](Vec A,Vec B){return Vec{A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};};
    // Ближайший поворот в плоскости четырёх опор без сдвига и масштаба.
    R.Forward=Unit(Cross(H,V));
    R.Right=Unit(H*(X*X)+Cross(V,R.Forward)*(Y*Y));
    R.Up=Cross(R.Forward,R.Right);
    R.Origin=Center+D-R.Apply(Center);
}

// Сначала поворот на оставшихся креплениях, затем перенос всей рамки.
// Тот же результат служит начальной позой при переходе в свободный полёт.
template<class Pose>
void Compose(Pose& R,const Pose& Frame)
{
    R.Origin=Frame.Origin+Frame.Apply(R.Origin);
    R.Right=Frame.Apply(R.Right);
    R.Up=Frame.Apply(R.Up);
    R.Forward=Frame.Apply(R.Forward);
}
}
