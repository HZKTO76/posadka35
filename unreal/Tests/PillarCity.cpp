// g++ -std=c++20 -O2 Tests/PillarCity.cpp -o PillarCity
// ./PillarCity Content/PosadkaData/meshes/city_65.p35
// Мост, плитка 1,-5. Только геометрия из P35M до Bake и измерение после
// заданного контакта. Доступность на машине и Sweep UE здесь не проверяются.
#include "../Source/Posadka35/PosadkaImpactHeight.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
using PosadkaSoft::Vec;
using PosadkaPanels::Cross;
using PosadkaPanels::Norm;
using PosadkaBake::FSection;
constexpr int Model=17;
constexpr auto Box=PosadkaLineup::Layout(Model);
constexpr int Profile=PosadkaPanels::Profile(Model,PosadkaLineup::Cars[Model].Base);
// До Measure всё в сантиметрах и осях UE. Центр из runtime/world.json.
constexpr Vec Origin{-117000.,-39000.,0.},Up{0.,0.,1.};

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

struct Face
{
    Vec A,U,V,N;
    unsigned Material;
    Face(const FSection& S,unsigned Triangle) : Material(S.Material)
    {
        Check(Triangle<S.NumIndices/3,"missing city triangle");
        auto Corner=[&](unsigned K)
        {
            const auto P=S.Vertex(S.IndexAt(3*Triangle+K));
            return Origin+Vec{P.Position[0],P.Position[1],P.Position[2]};
        };
        A=Corner(0);
        U=Corner(1)-A;
        V=Corner(2)-A;
        N=Cross(V,U);
        if (Norm(N)>0.) N=N*(1./Norm(N));
    }
};
struct Hit
{
    Vec Point{},Normal{};
    unsigned Material=0;
};

struct Tile
{
    std::vector<Face> Faces;
    explicit Tile(const std::vector<FSection>& Mesh)
    {
        for (const auto& S:Mesh)
            for (unsigned K=0;K<S.NumIndices/3;++K) Faces.emplace_back(S,K);
    }
    // Ближайшая лицевая грань среди всех секций city_65, включая дорогу.
    bool Trace(Vec A,Vec B,Hit& Out) const
    {
        const Vec D=B-A;
        double Best=2.;
        for (const auto& F:Faces)
        {
            const Vec H=Cross(D,F.V);
            const double Det=F.U.Dot(H);
            if (Det>=-1.e-9) continue;
            const Vec P=A-F.A;
            const double U=P.Dot(H)/Det;
            if (U<0. || U>1.) continue;
            const Vec Q=Cross(P,F.U);
            const double V=D.Dot(Q)/Det;
            if (V<0. || U+V>1.) continue;
            const double T=F.V.Dot(Q)/Det;
            if (T>=0. && T<=1. && T<Best) { Best=T; Out={A+D*T,F.N,F.Material}; }
        }
        return Best<=1.;
    }
};

void Measure(const Tile& World,const FSection& Section,unsigned Index,double CentreCM,double HeightCM)
{
    const Face F(Section,Index);
    const Vec Site=F.A+(F.U+F.V)*(1./3.);
    const auto Side=F.N-Up*F.N.Z;
    Check(Norm(Side)>.99,"not a side face");
    const Vec Normal=Side*(1./Norm(Side));
    // Отметка опоры под осью Нивы. Снаружи это MI63, изнутри настил MI76.
    const auto Axle=Site+Normal*Box.Extent.Y;
    Hit Floor;
    Check(World.Trace(Axle,Axle-Up*220.,Floor) && Floor.Normal.Z>.95,"road missing");
    Check(Floor.Material==(F.Material==76 ? 63u : 76u),"unexpected surface beneath car");
    const double Z=(Site.Z-Floor.Point.Z)*.01;
    Check(100.*Z<=Box.CenterZ+Box.Extent.Z,"above sweep");
    const Vec Rise=(Up-Normal*(F.N.Dot(Up)/F.N.Dot(Normal)))*100.;
    int Rays=0;
    const auto Band=PosadkaImpact::Measure(Z,.01*(Box.CenterZ-Box.Extent.Z),
        std::max(.01*(Box.CenterZ+Box.Extent.Z),PosadkaPanels::Cut[Profile].Roof),[&](double Height)
    {
        ++Rays;
        const Vec P=Site+Rise*(Height-Z);
        Hit Test;
        return World.Trace(P+Normal*10.,P-Normal*10.,Test) && Test.Normal.Dot(F.N)>.90 &&
               std::abs((Test.Point-P).Dot(Normal))<5.;
    });
    const double Centre=Floor.Point.Z+100.*Band.Centre,Height=200.*Band.Half;
    std::cout<<F.Material<<','<<Index<<','<<Site.X<<','<<Site.Y<<','<<Site.Z<<','
             <<Normal.X<<','<<Normal.Y<<','<<Floor.Point.Z<<','<<Centre<<','<<Height<<','
             <<Band.Centre<<','<<Band.Half<<','<<Rays<<std::endl;
    // Шаг 10 см, шесть уточнений границы. До 0,8 мм на каждую кромку.
    Check(Band.Half>0. && std::abs(Centre-CentreCM)<.09 && std::abs(Height-HeightCM)<.17,
          "wrong contact band");
}
}

int main(int Argc,char** Argv)
{
    std::ifstream File(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes/city_65.p35",std::ios::binary);
    Check(bool(File),"missing city_65.p35");
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    std::vector<FSection> Mesh;
    if (const char* Error=PosadkaBake::Parse(Bytes,Mesh)) throw std::runtime_error(Error);
    Check(Mesh.size()>9 && Mesh[3].Material==76 && Mesh[9].Material==71,"wrong tile");
    const Tile World(Mesh);
    std::cout<<std::fixed<<std::setprecision(6)
             <<"material,triangle,x_cm,y_cm,z_cm,nx,ny,ground_cm,centre_cm,height_cm,local_m,half_m,rays\n";
    // Торец настила и две трубы. Для наклонной грани измеряем локальную
    // толщину у центра треугольника, а не перепад высоты вдоль всей трубы.
    Measure(World,Mesh[3],75,192.571,10.);
    Measure(World,Mesh[9],76,251.325,2.2);
    Measure(World,Mesh[9],64,306.326,4.);
}
