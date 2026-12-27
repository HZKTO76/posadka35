#include "../Source/PosadkaBake/Private/P35TenBumperKits.h"
#include <cassert>
#include <iostream>
#include <set>
#include <array>

using namespace PosadkaBake;
using Vintage::Point;
using Position=std::array<float,3>;
static Position Key(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}

struct Check
{
    bool Front;
    double Outer=0.,Width=0.,Min=100.,Arch=100.,Pipe=100.;
    std::set<Position> Stations;

    void Measure(FRefinedSection& M)
    {
        TorpBody::FinishFaces(M);
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<1.e-5);
            assert(Z>=15.9 && Z<=56.01 && std::abs(X)>140.);
            Stations.insert(Key(V));
            Min=std::min(Min,Z);
            Outer=std::max(Outer,std::abs(X));
            Width=std::max(Width,std::abs(Y));
        }
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto At=[&](int J){return M.Vertices.at(M.Indices[I+J]);};
            const auto A=Point(At(0)),B=Point(At(1)),C=Point(At(2));
            const auto N=(C-A).Cross(B-A);
            for (int K=0;K<3;++K)
            {
                const auto V=At(K);
                assert(N.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})>0.);
                const auto P=Point(V),Q=Point(At((K+1)%3));
                const auto Gap=[](double X,double Y,double U,double W)
                {
                    const double Length=U*U+W*W;
                    const double T=Length>0. ? std::clamp(-(U*X+W*Y)/Length,0.,1.) : 0.;
                    return std::hypot(X+U*T,Y+W*T);
                };
                Arch=std::min(Arch,Gap(P.X-(Front ? 130.6 : -118.6),P.Z-28.08,Q.X-P.X,Q.Z-P.Z));
                if (!Front && std::min(P.X,Q.X)<-186. && std::abs(P.Y-35.5)<15.)
                {
                    // Проверяем прямой участок и оба загиба трубы под
                    // внутренним подворотом, с запасом по радиусу 0,9 мм.
                    constexpr double Sections[][3]={{-202.3,21.,0.},{-202.3,21.,.16},
                                                    {-197.3,21.8,.36},{-192.3,23.6,.325}};
                    for (const auto& R:Sections)
                    {
                        if (R[2]==.325 && std::max(P.X,Q.X)<R[0]) continue;
                        const auto Axis=[&](Coachwork::V3 Coord)
                        {return (Coord.Z-R[1]-(Coord.X-R[0])*R[2])/std::hypot(1.,R[2]);};
                        const double D=Gap(P.Y-35.5,Axis(P),Q.Y-P.Y,Axis(Q)-Axis(P));
                        Pipe=std::min(Pipe,D-2.63);
                    }
                }
            }
        }
    }
};

int main()
{
    for (const int Panel:{2,3})
    {
        const bool Front=Panel==2;
        FRefinedSection Paint,Trim,Plate,Lamps;
        assert(TenBumpers::Build(Panel,Paint,Trim,&Plate,&Lamps));
        const auto Original=Plate;
        assert(!TenBumperKits::Apply(Panel,0,Paint,Trim));
        assert(!TenBumperKits::Apply(Panel,3,Paint,Trim));
        for (int Style:{0,1,2})
        {
            if (Style) assert(TenBumperKits::Apply(Panel,Style,Paint,Trim,&Lamps));
            Check Test{};
            Test.Front=Front;
            Test.Measure(Paint); Test.Measure(Trim); Test.Measure(Plate); Test.Measure(Lamps);
            std::cout<<Panel<<'/'<<Style<<" height "<<Test.Min<<" arch "<<Test.Arch;
            if (!Front) std::cout<<" pipe gap "<<Test.Pipe;
            std::cout<<std::endl;
            assert(Test.Arch>35. && Test.Pipe>.95);
            assert(std::abs(Test.Outer-(Front ? 213.5 : 213.))<1.e-4 && std::abs(Test.Width-84.)<1.e-4);
            assert(Plate.Vertices.size()==85 && Plate.Indices==Original.Indices);
            for (const auto& V:Plate.Vertices)
            {
                const auto P=Point(V);
                assert(std::abs(P.X-(Front ? 213.5 : -207.85))<.001);
                assert(std::abs(P.Y-(Front ? 1. : -1.)*(.5-V.UV[0])*52.)<.001);
                assert(std::abs(P.Z-(Front ? 43.24 : 38.89)-(.5-V.UV[1])*11.2)<.001);
            }
            const TenBumpers::Bumper Stock{Front};
            for (int I=-TenBumpers::End;I<=TenBumpers::End;++I)
                for (int J=0;J<=TenBumpers::Bottom;++J)
                    if (J<=5 || std::abs(I)>=TenBumpers::Wall)
                        assert(Test.Stations.contains(Key(Stock.Surface(I,J))));
            assert(Lamps.Vertices.size()==(Front ? 2*41*19 : 0));
            if (Front)
            {
                for (const auto& V:Lamps.Vertices)
                {
                    assert(V.Normal[0]>.45f);
                    for (float A:V.UV) assert(A>=0.f && A<=1.f);
                    if (V.UV[0]==.5f && V.UV[1]==.5f)
                    {
                        constexpr double Centres[][3]={{204.333,39.8,28.61},{205.643,39.8,27.78},{206.434,44.,26.79}};
                        const auto [X,Y,Z]=Point(V);
                        const auto& Q=Centres[Style];
                        assert(std::hypot(X-Q[0],std::abs(Y)-Q[1],Z-Q[2])<.001);
                    }
                }
            }
        }
    }
    FRefinedSection Body,Trim,Plate,Light;
    for (auto* M:{&Body,&Trim,&Light,&Plate}) M->Vertices.push_back({});
    assert(TenBumpers::Build(-1,Body,Trim,&Plate,&Light));
    assert(Light.Vertices.size()==1+2*41*19 && Plate.Vertices.size()==170);
    for (auto* M:{&Body,&Trim,&Light}) assert(M->Vertices.size()>1 && Key(M->Vertices.front())==Position{});
}
