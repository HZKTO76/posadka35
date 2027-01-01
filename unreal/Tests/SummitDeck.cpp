// №93. Из unreal/ запустить SummitDeck > summit-deck.csv.
// Проверяем не только вершины, но и грани в габаритах прохода и кармана двери.
#include "../Source/Posadka35/PosadkaSummitDeck.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Vertex;
using namespace PosadkaSummit::Deck;

Point Read(const float* V){return {V[0],V[1],V[2]};}
double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

// Разделяющие оси треугольника и прямоугольного параллелепипеда.
struct Box
{
    Point Lo,Hi;
    bool Hit(Point A,Point B,Point C) const
    {
        const auto D=Scale(Plus(Hi,Lo),.5),H=Scale(Minus(Hi,Lo),.5);
        A=Minus(A,D);B=Minus(B,D);C=Minus(C,D);
        const auto Gap=[&](Point N)
        {
            const double T=std::abs(H.X*N.X)+std::abs(H.Y*N.Y)+std::abs(H.Z*N.Z);
            const double X=Dot(A,N),Y=Dot(B,N),Z=Dot(C,N);
            return std::min({X,Y,Z})>T || std::max({X,Y,Z})< -T;
        };
        constexpr Point Axes[]={{1,0,0},{0,1,0},{0,0,1}};
        for (auto N:Axes) if (Gap(N)) return false;
        const auto U=Minus(B,A),V=Minus(C,A);
        if (Gap(Cross(U,V))) return false;
        for (auto E:{U,V,Minus(B,C)}) for (auto N:Axes) if (Gap(Cross(E,N))) return false;
        return true;
    }
};

void Check(const char* Name,const Mesh& M,std::size_t Limit,std::initializer_list<Box> KeepClear)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    assert(M.Indices.size()/3<Limit);
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Finishes;
    float Lo[]={9999,9999,9999},Hi[]={-9999,-9999,-9999};
    for (const auto& V:M.Vertices)
    {
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        assert(V.Color[3]==255);
        Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        Finishes.emplace(V.UV[0],V.UV[1]);
        for (int K=0;K<3;++K)
        {
            assert(std::isfinite(V.Position[K]));
            Lo[K]=std::min(Lo[K],V.Position[K]);Hi[K]=std::max(Hi[K],V.Position[K]);
        }
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const Point U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (!(Dot(N,N)>1.e-15 && Dot(N,D)<0.))
        {
            std::fprintf(stderr,"%s, %zu: %.3f %.3f %.3f .. %.3f %.3f %.3f .. %.3f %.3f %.3f\n",
                Name,I/3,U.X,U.Y,U.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z);
            assert(false);
        }
        for (auto Zone:KeepClear) if (Zone.Hit(U,V,W))
        {
            std::fprintf(stderr,"%s, %zu: %.3f %.3f %.3f .. %.3f %.3f %.3f .. %.3f %.3f %.3f\n",
                Name,I/3,U.X,U.Y,U.Z,V.X,V.Y,V.Z,W.X,W.Y,W.Z);
            assert(false);
        }
    }
    std::printf("%s,%zu,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Name,
        M.Vertices.size(),M.Indices.size()/3,Colours.size(),Finishes.size(),Lo[0],Hi[0],Lo[1],Hi[1],Lo[2],Hi[2]);
    if (Limit==70000)
    {
        assert(Lo[0]==-1100 && Hi[0]==2000 && Lo[1]==-1100 && Hi[1]==1100 && Lo[2]==-3500);
        assert(Hi[2]<110 && Colours.size()>90);
    }
    if (Limit==5000)
    {
        assert(Lo[0]>1399.6 && Hi[0]<1408.1 && Lo[2]>.1 && Hi[2]<241);
        assert(Lo[1]+185.>90. && Hi[1]+185.<277.);
        // Плоскость под костяшки Утюга по всей высоте зоны контакта.
        for (int Y=22;Y<=46;++Y) for (int Z=131;Z<=154;++Z)
        {
            const Box Tip{{1399.99,Y-.01,Z-.01},{1400.01,Y+.01,Z+.01}};
            bool Found=false;
            for (std::size_t I=0;I<M.Indices.size();I+=3)
            {
                const auto P=[&](int K){return Read(M.Vertices[M.Indices[I+K]].Position);};
                if (Tip.Hit(P(0),P(1),P(2))) {Found=true;break;}
            }
            assert(Found);
        }
    }
}
}

int main()
{
    const Box Touchdown{{-900.,-700.,.2},{780.,700.,900.}},
        Approach{{150.,-130.,.21},{1384.,130.,239.99}},
        Entrance{{1384.,-89.98,.58},{1865.,89.98,239.98}},
        Pocket{{1399.61,-91.1,.2},{1408.2,276.1,240.7}};
    std::puts("part,vertices,triangles,colours,finishes,x_min,x_max,y_min,y_max,z_min,z_max");
    Check("tower",Tower(),70000,{Touchdown,Approach,Entrance,Pocket});
    Check("penthouse",Penthouse(),26000,{Touchdown,Approach,Entrance,Pocket});
    Check("sliding",Door(),5000,{Touchdown,Approach});
}
