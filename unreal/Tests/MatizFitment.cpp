// c++ -pipe -std=c++20 -O2 unreal/Tests/MatizFitment.cpp -o MatizFitment
// node tools/test/unreal-style.mjs ./MatizFitment
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include "../Source/PosadkaBake/Private/P35MatizWheel.h"
#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace
{
using PosadkaBake::FSection;
using PosadkaBake::Niva::Point;
using PosadkaBake::Niva::Vec;
using PosadkaStyle::Action;
using PosadkaStance::Setup;
constexpr int Model=PosadkaLineup::Matiz;
constexpr double Width=15.5/17.85, Scale=26.6/28.08;
const std::filesystem::path Root="unreal/Content/PosadkaData";

std::vector<std::uint8_t> Read(const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}

// Измеряем верхнюю часть арки на готовой панели, включая расширитель.
// Внутреннее ребро и наружная поверхность находятся на разных радиусах.
struct Arch
{
    double Edge=0.,Radius=100.;
    Arch(int Corner,bool Turbo)
    {
        const auto Hub=PosadkaLineup::Hub(Corner,Model);
        const int Panel=Corner<2 ? 8+Corner : 0;
        std::vector<FSection> Sections;
        std::vector<PosadkaBake::FRefinedSection> Storage;
        assert(PosadkaBake::Matiz::Build(Panel,Sections,Storage,Turbo ? (Panel ? 3 : 2) : 0));
        assert(Sections.front().Material==17);
        for (const auto& V:Storage.front().Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (std::abs(X-Hub.X)>.05 || Y*Hub.Y<=0 || Z<Hub.Z+25. || Z>Hub.Z+36.) continue;
            Edge=std::max(Edge,std::abs(Y));
            Radius=std::min(Radius,Z-Hub.Z);
        }
        assert(std::abs(Radius-32.)<.01);
        assert(std::abs(Edge-(Turbo ? PosadkaMatiz::ArchWide : PosadkaMatiz::ArchStock))<.005);
    }
};

struct Mesh
{
    std::vector<Vec> Points;
    double Radius=0.;
    std::size_t EdgeCount=0;
    explicit Mesh(const std::vector<FSection>& Sections,bool Stock=false)
    {
        for (const auto& S:Sections)
        {
            for (unsigned I=0;I<S.NumVertices;++I)
            {
                const auto [X,Y,Z]=Point(S.Vertex(I));
                Points.push_back({Scale*X,Width*Y,Scale*Z});
                Radius=std::max(Radius,Scale*std::hypot(X,Z));
            }
            // Отдельная секция крепежа, клапана и колпака не является
            // частью обода. При проверке поворота учитываем и её.
            if (!Stock || Sections.size()==1 || S.Material!=1) EdgeCount=Points.size();
        }
        assert(Radius>15.);
    }

    // Вращаем каждую вершину в верхнее сечение. У диска проверяем
    // закраину у борта шины, а не заглушку ступицы или вентиль.
    double Outside(int Sign,double Tilt,bool Rim) const
    {
        const double C=Sign*std::cos(Tilt),S=std::sin(Tilt);
        double Out=0.;
        for (std::size_t I=0;I<EdgeCount;++I)
        {
            const auto& P=Points[I];
            const double R=std::hypot(P.X,P.Z);
            if (!Rim || R>Radius-1.5) Out=std::max(Out,C*P.Y-S*R);
        }
        return Out;
    }
};

struct Samples
{
    PosadkaStance::Fit Map;
    PosadkaStance::FleetFit Body{Model,&Map};
    PosadkaStyle::FleetWheels Fleet;
    PosadkaStyle::Catalog& C=Fleet.Menu;
    PosadkaStance::Motion Pose;
    std::map<std::string,Mesh> Meshes;
    std::array<std::vector<Arch>,2> Arches;
    double Worst=0.;
    unsigned Poses=0;

    Samples()
    {
        const auto Center=[](int I)
        {
            const auto P=PosadkaLineup::Hub(I,Model);
            return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
        };
        PosadkaStickers::Editor Stamps;
        const auto Source=PosadkaFixture::Read(Stamps);
        assert(Fleet.Init(Source,PosadkaLineup::Cars[Model].Base,Center(1),Center(3),false,true));
        assert(Map.Load(Read(Root/"runtime/stance.bin")));
        for (int Wide:{0,1}) for (int I=0;I<4;++I) Arches[Wide].emplace_back(I,Wide);
        for (std::string Name:{"klassik_wheel_fl","klassik_wheel_fr"})
        {
            const auto Bytes=Read(Root/"meshes"/(Name+".p35"));
            std::vector<FSection> Parts;
            assert(!PosadkaBake::Parse(Bytes,Parts));
            assert(PosadkaBake::MatizRim::Bake(Name,Parts,[&](const auto& Key,const auto& Sections)
                {return Meshes.try_emplace(Key,Sections,true).second;}));
        }
    }

    const Mesh& Wheel(int I,bool Rim)
    {
        const auto& Slot=*C.Find(Rim ? "rims" : "tyre");
        auto Name=Fleet.Mesh(Slot,I);
        if (!Rim && Name.empty()) Name=PosadkaFactory::Compact(I);
        if (auto It=Meshes.find(Name);It!=Meshes.end()) return It->second;
        const auto Bytes=Read(Root/"meshes"/(Name+".p35"));
        std::vector<FSection> Parts;
        assert(!PosadkaBake::Parse(Bytes,Parts));
        const auto& M=Meshes.try_emplace(Name,Parts).first->second;
        double Outer=0.,Radius=0.;
        for (const auto& [Y,R]:Map.WheelProfile(Name))
        {
            Outer=std::max(Outer,Width*Y);
            Radius=std::max(Radius,Scale*R);
        }
        assert(std::abs(M.Outside(I%2 ? 1 : -1,0.,Rim)-Outer)<.001);
        assert(std::abs(M.Radius-Radius)<.001);
        return M;
    }

    void Check(bool Front,bool Rear,const Setup& S={})
    {
        const auto Guide=Body.Guide(S,C);
        assert(Guide.Ready);
        Setup Aligned=S;
        assert(Guide.Align(Aligned));
        const auto Again=Body.Guide(Aligned,C);
        auto Repeat=Aligned;
        assert(Again.Align(Repeat) && Repeat==Aligned);
        for (int I=0;I<4;++I)
        {
            const bool Back=I>=2,Wide=Back ? Rear : Front;
            const int Sign=I%2 ? 1 : -1;
            const auto Hub=PosadkaLineup::Hub(I,Model);
            const auto& Lip=Arches[Wide][I];
            const auto& Rim=Wheel(I,true);
            const auto& Tyre=Wheel(I,false);
            const double Side=Wide ? (Back ? 6.5 : 5.) : 0.;
            const double Out=std::max(Tyre.Outside(Sign,S.Camber(Back),false),Rim.Outside(Sign,S.Camber(Back),true));
            const double Room=Lip.Edge-std::abs(Hub.Y)-Side-Out;
            const auto Report=Guide.Axle[Back];
            const int Id=C.Visible().at(PosadkaStyle::WheelKey("rims",Back));
            const double Brake=Id==10 ? -3.1 : Id==1 ? -1.6 : 0.;
            assert(std::abs(C.Lateral(I,true)-C.Lateral(I,false)-Sign*Brake)<1.e-6);
            assert(Report.Offset==std::lround(10.*(Side+S.Track(Back))));
            // После подбора следующий щелчок уже не оставит 3 мм.
            // Координата измеренной грани отличается от табличной на 0,03 мм.
            const double Remaining=Room-Aligned.Track(Back);
            const double Error=std::max(std::abs(Report.Inset-10.*(Room-S.Track(Back))),
                                        std::abs(Again.Axle[Back].Inset-10.*Remaining));
            Worst=std::max(Worst,Error);
            assert(Error<.56);
            assert(!Report.Target || Remaining>=.295);
            assert(Report.Target==20 || Remaining-.425<.305);
            assert(Aligned.Value[2+Back]==Report.Target && Aligned.Camber(Back)==S.Camber(Back));
        }
        assert(S.Drop()==Aligned.Drop() && S.Pitch()==Aligned.Pitch());
        for (int Turn:{-1,0,1})
        {
            Pose.Step(Body,C,Aligned,1./60,Turn,true);
            assert(Pose.Drop<=Pose.Limit && std::isfinite(Pose.Drop));
            const auto Live=Body.Guide(Pose.Applied,C,Pose.Drop,Pose.Applied.Pitch());
            assert(Live.Ready && Live.Clearance>=3);
            assert(!Turn || (Turn*Pose.Left>.3 && Turn*Pose.Right>.3));
            for (int I=0;I<4;++I)
            {
                const bool Back=I>=2,Wide=Back ? Rear : Front;
                const int Sign=I%2 ? 1 : -1;
                const auto Hub=PosadkaLineup::Hub(I,Model);
                const double Offset=(Wide ? (Back ? 6.5 : 5.) : 0.)+Aligned.Track(Back);
                assert(std::abs(Pose.Side(I)-Sign*Offset)<.0001);
                const double Tilt=Pose.Camber(I),TurnAngle=Pose.Angle(I);
                const double Ct=std::cos(Tilt),St=std::sin(Tilt),Ca=std::cos(TurnAngle),Sa=std::sin(TurnAngle);
                double Reach=0.,Low=100.;
                for (bool Rim:{true,false}) for (const auto& P:Wheel(I,Rim).Points)
                {
                    const double Y=P.Y*Ct-P.Z*St,Z=Hub.Z+Pose.Lift[I]+P.Z*Ct+P.Y*St;
                    const auto Local=Pose.Body({Hub.X+P.X*Ca-Y*Sa,Hub.Y+Pose.Side(I)+P.X*Sa+Y*Ca,Z},true);
                    Reach=std::max(Reach,std::hypot(Local.X-Hub.X,std::max(0.,Local.Z-Hub.Z)));
                    Low=std::min(Low,Z);
                }
                assert(Reach<Arches[Wide][I].Radius-.1 && std::abs(Low+.4*Scale)<.05);
            }
            ++Poses;
        }
    }

    void Choose(const char* Slot,int Value,Action Axle=Action::All)
    {
        C.Focus(C.SectionOf(Slot));
        C.Do(Axle);
        C.Pick(Value);
        C.Do(Action::Apply);
    }
};
}

int main()
{
    Samples T;
    T.Check(false,false);
    T.Choose("rims",21);
    T.Choose("tyre",2);
    T.Check(false,false);
    T.C.Focus(T.C.SectionOf("kit"));
    T.C.Pick(4);
    T.Check(true,true);
    T.C.Comparing=true;
    T.Check(false,false);
    T.C.Comparing=false;
    T.C.Do(Action::Apply);
    T.Check(true,true);
    T.Choose("tyre",1,Action::Front);
    T.Choose("rims",10,Action::Rear);
    T.Choose("tyre",3,Action::Rear);
    assert(T.C.Visible().at("rims")==21 && T.C.Visible().at("tyre")==1);
    assert(T.C.Visible().at("rims.rear")==10 && T.C.Visible().at("tyre.rear")==3);
    const Setup Low{{50,5,3,7,20,12}};
    for (int Cycle=0;Cycle<2;++Cycle)
    {
        T.Check(true,true);
        T.Choose("fbumper",0);
        T.Check(false,true,Low);
        T.Choose("rbumper",0);
        T.Check(false,false,Low);
        T.Choose("fbumper",5);
        T.Check(true,false,Low);
        T.Choose("rbumper",4);
        T.Check(true,true,Low);
    }
    T.C.Focus(T.C.SectionOf("rims"));
    T.C.Do(Action::All);
    T.Fleet.PreviewStock();
    assert(T.Fleet.Original(0) && T.Fleet.Original(1));
    T.Check(true,true,Low);
    T.Check(true,true,{{50,-10,0,0,11,19}});
    T.C.Comparing=true;
    assert(!T.Fleet.Original(0) && !T.Fleet.Original(1));
    T.Check(true,true,Low);
    T.C.Comparing=false;
    T.C.Do(Action::Apply);
    T.Choose("kit",0);
    T.Check(false,false);
    std::cout<<"MatizFitment OK, "<<T.Poses<<" poses, max inset error "<<T.Worst<<" mm\n";
}
