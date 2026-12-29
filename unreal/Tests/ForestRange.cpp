// C++20, -ISource/Posadka35. Проверяет границы и историю без UE и данных игры.
#include "PosadkaForestRange.h"
#include "PosadkaLineup.h"
#include <algorithm>
#include <cmath>
#include <iostream>

using PosadkaForestRange::Wanted;
using PosadkaForestRange::RootWanted;
static_assert(RootWanted(42399.,0.,false) && !RootWanted(42400.,0.,false));
static_assert(RootWanted(45000.,0.,true) && !RootWanted(45001.,0.,true));
static_assert(PosadkaForestRange::Key(1,5)==PosadkaForestRange::Key(0,10)+1);
static_assert(Wanted(55799.99,0.,false) && !Wanted(55800.,0.,false));
static_assert(Wanted(58000.,0.,true) && !Wanted(58000.01,0.,true));
static_assert(Wanted(45999.,45999.,false) && !Wanted(46000.,46000.,false));
static_assert(Wanted(52000.,52000.,true) && !Wanted(52001.,52001.,true));
static_assert(!Wanted(55799.,55799.,false));

// Независимое расстояние до ближайшей точки прямоугольника.
bool Reference(double X,double Y,bool Live)
{
    const double D=std::max(std::abs(X),std::abs(Y));
    const double R=std::hypot(X-std::clamp(X,-13000.,13000.),Y-std::clamp(Y,-13000.,13000.));
    return Live ? (D<=52000. || R<=45000.) : (D<46000. || R<42800.);
}

int main()
{
    double Arm=0.;
    for(int I=0;I<PosadkaLineup::Count;++I)
        Arm=std::max(Arm,double(PosadkaLineup::Layout(I).CameraArm));
    // A further 9 m (90 m/s for one 100 ms physics update).
    constexpr double Travel=900.;
    const double Margin=PosadkaForestRange::Enter-39000.-1200.-Arm-65.-Travel-1060.;
    const double RootMargin=PosadkaForestRange::RootEnter-39000.-1200.-Arm-65.-Travel-656.;
    if(Margin<30. || RootMargin<30.) return 1;
    int Samples=0;
    for(int X=-64000;X<=64000;X+=211)
        for(int Y=-64000;Y<=64000;Y+=157)
        {
            for(bool Live : {false,true})
                if(Wanted(X,Y,Live)!=Reference(X,Y,Live) ||
                   Wanted(X,Y,Live)!=Wanted(-Y,X,Live)) return 2;
            if(Wanted(X,Y,false) && !Wanted(X,Y,true)) return 3;
            if(Wanted(X,Y,true) && std::max(std::abs(X),std::abs(Y))+26000>=89000) return 4;
            ++Samples;
        }

    // Сквозной прогон через полосу гистерезиса, отдаление и возврат.
    int Adds=0,Drops=0;
    bool Loaded=false;
    for(double X : {61000.,56000.,55750.,56950.,55750.,56950.,58000.,58001.,56700.,55400.,-76000.})
    {
        const bool Next=Wanted(X,0.,Loaded);
        Adds+=Next && !Loaded;
        Drops+=!Next && Loaded;
        Loaded=Next;
    }
    if(Loaded || Adds!=2 || Drops!=2) return 5;

    // Допустимые направления обзора, шаг между вызовами и выступ кроны.
    for(int I=0;I<3600;++I)
    {
        const double A=.1*I*3.141592653589793/180.;
        const double Radius=39000.+1200.+Arm+65.+Travel+1060.;
        const double X=std::cos(A)*Radius,Y=std::sin(A)*Radius;
        const double RootRadius=39000.+1200.+Arm+65.+Travel+656.;
        if(!RootWanted(std::cos(A)*RootRadius,std::sin(A)*RootRadius,false)) return 7;
        for(double EdgeX : {-13000.,13000.})
            for(double EdgeY : {-13000.,13000.})
                if(!Wanted(EdgeX+X,EdgeY+Y,false)) return 6;
    }
    // Для разных видов одной плитки важен собственный бит загрузки.
    // Возврат между 424 и 450 м не должен заново создавать дальний ISM.
    bool A=false,B=false;
    for(int Pass=0;Pass<2;++Pass)
    {
        const double X=Pass ? 43500. : 41400.;
        A=RootWanted(X,0.,A) || RootWanted(47000.,0.,A);
        B=RootWanted(43500.,0.,B);
        if(!A || B) return 8;
    }
    if(RootWanted(45001.,0.,A) || !RootWanted(41000.,0.,B)) return 9;
    std::cout<<"ForestRange "<<Samples<<" positions, 24 arms, margin "<<Margin<<" / "<<RootMargin<<" cm, "
             <<Adds<<" loads, "<<Drops<<" removals\n";
}
