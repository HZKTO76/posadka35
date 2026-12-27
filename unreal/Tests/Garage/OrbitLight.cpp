// Экспорт одного оборота без интерфейса. Цель и FOV задаёт игровая камера.
#include "../../Source/Posadka35/PosadkaBayLight.h"
#include "../../Source/Posadka35/PosadkaOrbit.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <iterator>

int main()
{
    using namespace PosadkaOrbit;
    using PosadkaBay::Fixtures;
    int Shadow=0;
    double Lumens=0;
    for (const auto& L:Fixtures)
    {
        const Vec Aim{L.AimX-L.X,L.AimY-L.Y,L.AimZ-L.Z};
        assert(Aim.Length()>1 && Aim.Length()<L.Range);
        assert(L.Width>0 && L.Height>0 && L.Lumens>0 && L.Range<800);
        for (float C:{L.R,L.G,L.B}) assert(C>0 && C<=1);
        Shadow+=L.Shadow;
        Lumens+=L.Lumens;
    }
    assert(Shadow<=13 && std::size(Fixtures)<=20);
    // У каждой ступицы должен работать теневой свет с обеих сторон.
    for(double X:{-127.,127.}) for(double Y:{-70.,70.})
    {
        for(int I:{0,1})
        {
            const auto& L=Fixtures[I];
            const Vec Delta{X-L.X,Y-L.Y,-L.Z};
            assert(L.Shadow && Delta.Length()<L.Range);
            assert(Delta.Dot({L.AimX-L.X,L.AimY-L.Y,L.AimZ-L.Z})>0);
        }
    }
    std::cerr<<std::size(Fixtures)<<" rect lights, "<<Shadow<<" shadows, "<<Lumens<<" lm\n";
    Camera Rig;
    Rig.Home();
    const auto Initial=Rig.Tick(3.,16./9.,true);
    std::cout<<std::setprecision(10);
    for(int I=0;I<=360;++I)
    {
        if(I) Rig.Orbit(2*Pi/360,0.);
        const auto Frame=Rig.Tick(3.,16./9.,true);
        const auto E=Frame.Eye,T=Frame.Target;
        assert(std::abs(E.X)<760 && std::abs(E.Y)<760 && E.Z>=12 && E.Z<=445);
        if(I==360) assert((E-Initial.Eye).Length()<.001);
        if(I%30==0 && I<360)
            std::cout<<I/30<<' '<<E.X<<' '<<E.Y<<' '<<E.Z<<' '
                     <<T.X<<' '<<T.Y<<' '<<T.Z<<' '<<Frame.Fov<<'\n';
    }
}
