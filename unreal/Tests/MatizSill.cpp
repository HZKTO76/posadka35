// c++ -std=c++20 unreal/Tests/MatizSill.cpp -o MatizSill && ./MatizSill
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <cassert>
#include <map>

namespace
{
using namespace PosadkaBake;
using namespace Niva;
using Key=std::array<float,3>;

Key Position(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}

void Check(const Matiz::Shell& Part,bool Sill)
{
    assert(Part.Valid);
    std::map<std::pair<Key,Key>,int> Edges;
    const auto& Surface=Part.Out[Paint.Id].Vertices;
    const auto [First,Last]=std::minmax_element(Surface.begin(),Surface.end(),
        [](const auto& P,const auto& Q){return P.Position[0]<Q.Position[0];});
    for (const auto& Group:Part.Out) for (std::size_t I=0;I<Group.Indices.size();I+=3)
    {
        const auto At=[&](int K) -> const FVertex& {return Group.Vertices.at(Group.Indices[I+K%3]);};
        bool Clip=false;
        for (int K=0;K<3;++K)
        {
            // Проверяем хорду между узлами, включая внутренний радиус арки.
            auto P=Point(At(K)),D=Point(At(K+1))-P;
            Clip|=P.X<First->Position[0] || P.X>Last->Position[0];
            P.Y=D.Y=0.;
            for (const double Hub:{Matiz::FrontAxle,Matiz::RearAxle})
            {
                const auto A0=P-Vec{Hub,0.,Matiz::HubZ};
                const auto Near=A0+D*std::clamp(-A0.Dot(D)/std::max(1.e-12,D.Dot(D)),0.,1.);
                assert(Near.Dot(Near)>=Matiz::Opening*Matiz::Opening);
            }
        }
        // Сам порог замкнут, крепёж устанавливается поверх торцов.
        if (Sill && !Clip) for (int K=0;K<3;++K)
        {
            auto X=Position(At(K)),Y=Position(At(K+1));
            if (Y<X) std::swap(X,Y);
            ++Edges[{X,Y}];
        }
    }
    if (Sill) assert(!Edges.empty());
    for (const auto& Edge:Edges) assert(Edge.second==2);
}
}

int main()
{
    for (int S:{-1,1})
    {
        Matiz::Shell Sill(0);
        Sill.TurboSill(S);
        Check(Sill,true);
        std::map<Key,Vec> Seam;
        for (const auto& V:Sill.Out[Paint.Id].Vertices)
            if (V.Position[2]==float(Matiz::HubZ))
                Seam[Position(V)]={V.Normal[0],V.Normal[1],V.Normal[2]};
        for (bool RearSide:{false,true})
        {
            Matiz::Shell Flare(RearSide ? 0 : S<0 ? 8 : 9);
            Flare.ArchTrim(S,RearSide);
            Check(Flare,false);
            int Joined=0;
            for (const auto& V:Flare.Out[Paint.Id].Vertices)
            {
                if (V.Position[2]!=float(Matiz::HubZ) ||
                    V.Position[0]<Matiz::RearAxle || V.Position[0]>Matiz::FrontAxle) continue;
                const Vec N{V.Normal[0],V.Normal[1],V.Normal[2]};
                assert(Seam.at(Position(V)).Dot(N)>.98);
                ++Joined;
            }
            assert(Joined==Matiz::Shell::TrimRows+1);
        }
    }
}
