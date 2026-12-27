#include "../Source/PosadkaBake/Private/P35FifteenRearKit.h"
#include <array>
#include <cassert>
#include <iostream>
#include <map>
#include <set>

namespace
{
using namespace PosadkaBake;
namespace Bumper=FifteenBumper;
using Vintage::Point;
using Coachwork::V3;
using Position=std::array<double,3>;

Position Key(const FVertex& V)
{
    const auto P=Point(V);
    return {P.X,P.Y,P.Z};
}

// Минимальное расстояние до проекции всего треугольника на сечение трубы
// или колеса. Проверяем рёбра и случай, когда ось пересекает треугольник.
double Radial(V3 A,V3 B,V3 C)
{
    const auto Edge=[](V3 P,V3 Q)
    {
        const auto U=Q-P;
        const double T=U.Dot(U)>0. ? std::clamp(-P.Dot(U)/U.Dot(U),0.,1.) : 0.;
        return std::hypot(P.X+T*U.X,P.Y+T*U.Y);
    };
    const double L=A.Cross(B).Z,M=B.Cross(C).Z,N=C.Cross(A).Z;
    if ((L>0. && M>0. && N>0.) || (L<0. && M<0. && N<0.)) return 0.;
    return std::min({Edge(A,B),Edge(B,C),Edge(C,A)});
}

// На границах краски, уплотнителя и вставок вершины продублированы
// из-за разных материалов. Каждая ячейка оболочки должна присутствовать
// ровно один раз и целиком, включая загибы около прорезей.
void CheckSkin(int Style,const FRefinedSection& Paint,const FRefinedSection& Trim)
{
    constexpr int W=2*Bumper::End,H=int(std::size(Bumper::Contour))-1;
    const FifteenRearKit::Apron Shape{Style==2};
    std::map<Position,int> Index;
    for (int Y=0;Y<=H;++Y) for (int X=0;X<=W;++X)
        Index.emplace(Key(Shape.Surface(X-Bumper::End,Y)),Y*(W+1)+X);
    assert(Index.size()==(H+1)*(W+1));
    std::set<std::array<int,3>> Skin;
    for (const auto* M:{&Paint,&Trim})
    {
        for (std::size_t J=0;J<M->Indices.size();J+=3)
        {
            std::array<int,3> Face{};
            bool OnSkin=true;
            for (int K=0;K<3;++K)
            {
                auto It=Index.find(Key(M->Vertices[M->Indices[J+K]]));
                if (It==Index.end()) { OnSkin=false; break; }
                Face[K]=It->second;
            }
            if (!OnSkin) continue;
            std::sort(Face.begin(),Face.end());
            assert(Skin.insert(Face).second);
        }
    }
    assert(Skin.size()==2*W*H);
    for (int Y=0;Y<H;++Y) for (int X=0;X<W;++X)
    {
        const int K=Y*(W+1)+X;
        assert(Skin.contains({K,K+1,K+W+1}));
        assert(Skin.contains({K+1,K+W+1,K+W+2}));
    }
}

struct Metrics
{
    double Height=100.,Width=0.,Arch=100.,Exhaust=100.;
    int Left=0,Right=0,Shield=0,Slats=0;
    std::set<Position> Points;
    std::set<int> Blades;

    void Check(const FRefinedSection& Mesh,bool Paint,const FRefinedSection& Tube)
    {
        assert(!Mesh.Indices.empty() && Mesh.Indices.size()%3==0);
        for (const auto& V:Mesh.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            assert(X>=-218.001 && X< -140. && std::abs(Y)<82.501 && Z<55.71 && Z>17.);
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<1.e-5);
            assert(V.Color[3]==255);
            if (Paint)
            {
                assert(V.Color[0]==255 && V.Color[1]==255 && V.Color[2]==255);
                for (float A:V.UV) assert(A>=-.0031f && A<=1.f);
            }
            else
            {
                for (float A:V.UV) assert(A<=-12.f && A>=-13.f);
                if (V.Color[0]>120 && V.Color[1]<60)
                {
                    assert(Z>42. && Z<47. && std::abs(Y)>43. && std::abs(Y)<61.);
                    assert(V.Normal[0]<-.5f);
                    ++(Y>0. ? Right : Left);
                }
                if (Z<19.55 && std::abs(Y)<25.) Blades.insert(int(std::lround(Y)));
                if (std::abs(Y)<30. && Z<31. && Z>21. && V.Color[0]==16) ++Shield;
                if (std::abs(Y)>58. && Z>25. && Z<40. && V.Color[0]==2) ++Slats;
            }
            Height=std::min(Height,Z);
            Width=std::max(Width,std::abs(Y));
            Points.insert(Key(V));
        }
        for (std::size_t I=0;I<Mesh.Indices.size();I+=3)
        {
            const auto At=[&](int J){return Mesh.Vertices.at(Mesh.Indices[I+J]);};
            const auto A=Point(At(0)),B=Point(At(1)),C=Point(At(2));
            const V3 N=(C-A).Cross(B-A);
            for (int K=0;K<3;++K)
            {
                const auto V=At(K);
                assert(N.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})>0.);
            }
            const auto Wheel=[](V3 P){return V3{P.X+117.,P.Z-28.,0.};};
            Arch=std::min(Arch,Radial(Wheel(A),Wheel(B),Wheel(C)));
            // У каждого отрезка трубы берём одновременно больший радиус
            // и запас на подъём оси от середины отрезка до любого из торцов.
            const auto Center=[&](int K)
            {
                const auto F=Point(Tube.Vertices.at(K)),G=Point(Tube.Vertices.at(K+16));
                return V3{F.X,F.Z,.5*(F.Y-G.Y)};
            };
            for (int K=33;K<int(Tube.Vertices.size());K+=33)
            {
                const auto P=Center(K-33),Q=Center(K);
                if (std::max(P.X,Q.X)<std::min({A.X,B.X,C.X}) ||
                    std::min(P.X,Q.X)>std::max({A.X,B.X,C.X})) continue;
                const auto Pipe=[&](V3 R){return V3{R.Y+42.,R.Z-.5*(P.Y+Q.Y),0.};};
                const double Bound=std::max(P.Z,Q.Z)+.5*std::abs(P.Y-Q.Y);
                Exhaust=std::min(Exhaust,Radial(Pipe(A),Pipe(B),Pipe(C))-Bound);
            }
        }
    }
};
}

int main()
{
    FRefinedSection Paint,Trim,Tube;
    FRefinedSection Plate;
    Bumper::Build(Paint,Trim,Plate);
    TorpBody::FinishFaces(Paint);
    TorpBody::FinishFaces(Trim);
    TorpBumpers::Exhaust(Tube);
    for (auto& V:Tube.Vertices)
    {
        V.Position[0]-=20.8f;
        V.Position[1]-=84.f;
    }
    for (int Style:{-1,0,3})
    {
        const auto P=Paint.Indices,T=Trim.Indices;
        assert(!FifteenRearKit::Apply(Style,Paint,Trim));
        assert(Paint.Indices==P && Trim.Indices==T);
    }
    for (int Style:{1,2})
    {
        auto P=Paint,T=Trim;
        assert(FifteenRearKit::Apply(Style,P,T));
        Metrics M;
        M.Check(P,true,Tube);
        M.Check(T,false,Tube);
        CheckSkin(Style,P,T);
        std::cout<<"Style "<<Style<<" width "<<2.*M.Width<<" height "<<M.Height
                 <<" arch "<<M.Arch<<" pipe gap >= "<<M.Exhaust<<" cm"<<std::endl;
        // Рамка и оба плафона в оригинале идут после широкого пояса.
        // Сверяем каждую вершину с учётом перенумерации при его удалении.
        constexpr unsigned Start=2*Bumper::End*16*6;
        assert(Trim.Indices.size()==Start+6*(128*5+2*28*4));
        for (unsigned I=Start;I<Trim.Indices.size();++I)
        {
            const auto& V=Trim.Vertices.at(Trim.Indices[I]);
            const auto& W=T.Vertices.at(T.Indices.at(I-Start));
            assert(std::memcmp(&V,&W,sizeof(FVertex))==0);
        }
        assert(M.Arch>35.7 && M.Width>82.49 && M.Exhaust>2.8);
        for (int I=-Bumper::End;I<=Bumper::End;++I)
            for (int J=0;J<int(std::size(Bumper::Contour));++J)
                if (J<=28 || std::abs(I)>=Bumper::Wall-2)
                    assert(M.Points.contains(Key(Bumper::At(I,J,false))));
        if (Style==1)
        {
            assert(M.Left==M.Right && M.Left>350 && M.Shield==0 && M.Slats==0);
            assert(M.Height>22. && M.Height<22.2);
        }
        else
        {
            assert(M.Left==0 && M.Right==0 && M.Shield>300 && M.Slats>100);
            assert(M.Blades==std::set<int>({-22,-14,-5,5,14,22}));
            assert(M.Height>19. && M.Height<19.2);
        }
    }
}
