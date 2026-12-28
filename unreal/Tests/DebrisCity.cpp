// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic Tests/DebrisCity.cpp -o DebrisCity
// ./DebrisCity Content/PosadkaData
// Удары свободной решётки ВАЗ-2104 о треугольники квартала у -Crossing.
// Только city_19, без декораций, объектов потока и коллизий движка.
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numbers>
#include <stdexcept>

namespace
{
using namespace PosadkaPanels;

Vec World(double X,double Y,double Z) { return {-Y*.01,Z*.01,X*.01}; }

struct City final : Scene
{
    struct Face { Vec A,U,V; };
    std::vector<Face> Faces;

    explicit City(const std::filesystem::path& Folder)
    {
        std::ifstream File(Folder/"meshes"/"city_19.p35",std::ios::binary);
        if (!File) throw std::runtime_error("missing city_19.p35");
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
        std::vector<PosadkaBake::FSection> Sections;
        if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
        for (const auto& S:Sections)
        {
            // runtime/world.json, квартал 3,0. Вершины P35M локальны.
            const auto Vertex=[&](unsigned I)
            {
                const auto P=S.Vertex(S.IndexAt(I));
                return World(13000.+P.Position[0],-91000.+P.Position[1],P.Position[2]);
            };
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                const auto A=Vertex(I);
                Faces.push_back({A,Vertex(I+1)-A,Vertex(I+2)-A});
            }
        }
    }

    // Ближайшее двустороннее пересечение отрезка. Здесь нет подмены
    // асфальта горизонтальной плоскостью или выбора по номеру материала.
    bool Trace(Vec From,Vec To,Plane& Hit) const override
    {
        const auto Ray=To-From;
        double Best=2.;
        for (const auto& F:Faces)
        {
            const auto H=Cross(Ray,F.V);
            const double Det=F.U.Dot(H);
            if (std::abs(Det)<1.e-12) continue;
            const auto P=From-F.A;
            const double U=P.Dot(H)/Det;
            if (U<0. || U>1.) continue;
            const auto Q=Cross(P,F.U);
            const double V=Ray.Dot(Q)/Det;
            if (V<0. || U+V>1.) continue;
            const double T=F.V.Dot(Q)/Det;
            if (T<0. || T>1. || T>=Best) continue;
            Best=T;
            const auto N=Cross(F.U,F.V);
            Hit={From+Ray*T,N*((N.Dot(Ray)>0. ? -1. : 1.)/Norm(N))};
        }
        return Best<=1.;
    }
};

// Используем штатную опорную сетку. Момент освобождения и начальная
// скорость заданы явно, чтобы результат не зависел от порога разрыва.
Panel Grille(Vec Start,Vec Speed,double Yaw)
{
    Panel P;
    const auto& S=Shapes[0];
    P.Hit(0,5,{0,S.GrilleHeight,S.GrilleAlong},{0,0,-1},12.,.2);
    const Vec Car=Start-Turn(P.Center,-Yaw);
    P.Release(5,{Car.Z,-Car.X,Car.Y,Yaw,0.,0.});
    P.Velocity=Speed;
    P.Omega={};
    P.Contacts=P.Metal.Size();
    if (P.Contacts!=45 || !P.Moving || P.Axis.Mode!=2 || Norm(P.Position-Start)>1.e-8)
        throw std::runtime_error("invalid free grille");
    for (int I=0;I<P.Contacts;++I) P.Support[I]=P.Metal.Rest(I)-P.Center;
    P.Bounds();
    return P;
}

double Gap(const Panel& P,const Plane& Face)
{
    double D=1.e9;
    for (int I=0;I<P.Contacts;++I)
        D=std::min(D,(P.Position+P.Axis.Apply(P.Support[I])-Face.At).Dot(Face.Normal));
    return D;
}

bool Trial(const City& Map,const char* Name,Vec Target,bool Wall)
{
    const Vec Probe=Wall ? Vec{0,0,2.} : Vec{0,2.,0};
    Plane Face;
    if (!Map.Trace(Target+Probe,Target-Probe,Face) || Norm(Face.At-Target)>.003 ||
        (Wall ? Face.Normal.Z : Face.Normal.Y)<.98) throw std::runtime_error("unexpected city surface");
    Panel P=Grille(Face.At+Face.Normal*1.25,Face.Normal*(Wall ? -14. : -2.),Wall ? std::numbers::pi : 0.);
    const double Dt=1./480.;
    double MinGap=Gap(P,Face),Approach=0.,Exit=-100.;
    int Step=0,Contact=0;
    for (;P.Moving && Step<(Wall ? 108 : 2880);++Step)
    {
        const double Before=P.Velocity.Dot(Face.Normal);
        P.Fly(Dt,&Map);
        const double After=P.Velocity.Dot(Face.Normal);
        const double Distance=Gap(P,Face);
        if (!std::isfinite(Distance+After+P.Omega.Squared())) throw std::runtime_error("non-finite trajectory");
        MinGap=std::min(MinGap,Distance);
        if (!Contact && After-Before>.5)
        {
            Contact=Step+1;
            Approach=Before;
        }
        if (Contact) Exit=std::max(Exit,After);
    }
    // Проверяем окончательное положение непосредственно по мешу, даже
    // если деталь после отскока соскользнула на соседний треугольник.
    double Final=1.e9;
    for (int I=0;I<P.Contacts;++I)
    {
        const auto Tip=P.Position+P.Axis.Apply(P.Support[I]);
        Plane Actual;
        if (!Map.Trace(Tip+Probe,Tip-Probe,Actual)) throw std::runtime_error("lost city surface");
        Final=std::min(Final,(Tip-Actual.At).Dot(Actual.Normal));
    }
    std::cout<<Name<<" hit_ms="<<Contact*Dt*1000.<<" vn_in="<<Approach<<" vn_peak="<<Exit
             <<" min_gap_mm="<<MinGap*1000.<<" end_gap_mm="<<Final*1000.
             <<" mode="<<P.Axis.Mode<<" steps="<<Step<<" v="<<Norm(P.Velocity)<<" omega="<<Norm(P.Omega)<<'\n';
    return Contact>0 && Approach<(Wall ? -10. : -3.) && Exit>0. &&
           MinGap>=-.01 && MinGap<.03 &&
           (Wall ? Final>.05 : P.Axis.Mode==3 && Final>=-.01 && Final<.03);
}
}

int main(int Count,char** Args)
try
{
    if (Count!=2) return 2;
    City Map(Args[1]);
    std::cout<<"city_19 triangles="<<Map.Faces.size()<<'\n';
    // Контрольные координаты UE в сантиметрах. Под асфальтом и
    // тротуаром есть второй слой грунта, а фасад развёрнут к улице.
    bool Ok=Trial(Map,"asphalt",World(6746.,-95362.,-398.389),false);
    Ok&=Trial(Map,"sidewalk",World(7220.,-96690.,-381.370),false);
    Ok&=Trial(Map,"facade",World(4082.48,-95567.8,-10.),true);
    return Ok ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
