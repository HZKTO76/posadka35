// Из корня — c++ -std=c++20 -O2 unreal/Tests/Garage/Door.cpp -o /tmp/door && /tmp/door
// Пересекаем действительную сетку Builder с лучами из помещения. Измерения
// в сантиметрах от южной стены (Y = -878), без камеры или движка.
#include "../../Source/PosadkaBake/Private/P35BayDetails.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Bay::V;
using Bay::Index;

// На заданной высоте возвращает ближайшую точку лицевой поверхности.
// Нулевое расстояние означает, что луч попал в просвет между деталями.
double Depth(const FRefinedSection& Mesh,double X,double Z)
{
    double Front=0.;
    const auto Point=[&](Index I)
    {
        const auto* P=Mesh.Vertices[Mesh.Indices[I]].Position;
        return V{P[0],P[1]+878.,P[2]};
    };
    for(Index I=0;I<Mesh.Indices.size();I+=3)
    {
        const V P=Point(I);
        if(P.Y>40.) continue;
        const V A=Point(I+1)-P,B=Point(I+2)-P;
        const double Cross=A.X*B.Z-A.Z*B.X;
        if(std::abs(Cross)<1.e-7) continue;
        const double U=((X-P.X)*B.Z-(Z-P.Z)*B.X)/Cross;
        const double W=(A.X*(Z-P.Z)-A.Z*(X-P.X))/Cross;
        if(U>=-1.e-6 && W>=-1.e-6 && U+W<=1.000001)
            Front=std::max(Front,P.Y+U*A.Y+W*B.Y);
    }
    return Front;
}
}

int main()
{
    FRefinedSection Mesh,Prints;
    Bay::Builder(Mesh,&Prints).Build();
    const auto At=[&](double X,double Z){return Depth(Mesh,X,Z);};

    // У ручки остаётся зазор для пальцев. Вместо прямой грани — дуга.
    const double Grip=At(-145.,111.9),Edge=At(-145.,112.9);
    assert(Grip>19. && Grip<19.3 && Edge<Grip-.32 && Edge>18.4);
    assert(At(-145.,113.4)==0.);
    for(double H:{35.25,199.25})
    {
        assert(At(-231.,H)>18.8);
        assert(At(-232.5,H)<18.2 && At(-232.5,H)>17.8);
        assert(At(-231.,H+8.)==0.);
    }

    // Крышка скруглена даже у самого верхнего угла. Четвёртый
    // переключатель оставлен в нижнем положении независимо от остальных.
    assert(At(-63,233.5)>23.6 && At(-86.,233.9)==0.);
    for(int I=0;I<6;++I)
    {
        const double X=-76.5+I*5.4;
        assert(At(X,I==3 ? 204.12:207.88)>32.);
        assert(At(X,I==3 ? 207.88:204.12)<30.);
    }
    for(double X:{-63.,195.})
    {
        assert(At(X,125.23)>14.5 && At(X,117.97)>13.6);
        assert(At(X,143.)>7.2 && At(X,154.)>7.7);
    }
    // Контакты утоплены в обе розетки, козырёк ниже рамы карты (137.4).
    for(double X:{116.8,129.2})
    {
        assert(At(X+4.7,119.)>10.5);
        assert(At(X+1.45,119.)<9.5 && At(X-1.45,119.)>9.);
    }
    assert(At(123.,134.)>9.55 && At(123.,137.)==0.);
    // При взгляде из помещения надписи читаются слева направо (+X).
    // Проверяем три конкретные ячейки атласа и зазор до основания.
    const auto CheckLabel=[&](double X,double Z,int Cell)
    {
        const double Gap=Depth(Prints,X,Z)-At(X,Z);
        assert(Gap>.04 && Gap<.12);
        const double U=1.+(Cell%4+.5)*.25,T=(Cell/4+.5)*.25;
        int Corners=0;
        for(const auto& Vertex:Prints.Vertices)
        {
            const auto [PX,PY,PZ]=Vertex.Position;
            if(std::abs(PX-X)>7. || std::abs(PZ-Z)>6. || PY>-837.) continue;
            const double S=Vertex.UV[0]-U,VOffset=Vertex.UV[1]-T;
            assert(std::abs(S)<.125 && std::abs(VOffset)<.125);
            assert((PX-X)*S>0. && (PZ-Z)*VOffset<0.);
            ++Corners;
        }
        assert(Corners==4);
    };
    CheckLabel(-74.4,224.7,12);
    CheckLabel(-63.,187.92,13);
    CheckLabel(123.,131.49,14);
    std::cout<<"Door OK — grip depth "<<Grip<<" cm, hinges, six breakers, two stations, sockets, three labels\n";
}
