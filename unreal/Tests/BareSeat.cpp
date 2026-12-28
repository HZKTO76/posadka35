// Из unreal/ — c++ -std=c++20 -O3 Tests/BareSeat.cpp -o Saved/BareSeat
// Saved/BareSeat Saved/Valve/bake/marked > Saved/BareSeat.csv
// Стенд голого обода без заминов. Проверяем огибающую вращения в см
// по индексируемым вершинам P35M, включая крепёж и колпаки.
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <numbers>
#include <set>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using Scales=std::map<std::pair<double,double>,int>;
struct Point { double R,Y; };
struct Totals
{
    int Factory=0,Whole=0,Catalogue=0;
    double Error=0.,PlaneError=0.;
};

// Диаметр берём из комплектации, независимо от координат сетки.
double Radius(const std::string& Name,bool Factory,bool Whole)
{
    if (Name.starts_with("stock_vaz2112_")) return 20.37;
    if (Whole) return Name.starts_with("klassik_") ? 19.1 : 22.1;
    const auto At=Name.find("_s",std::string("mod_rims_").size());
    const int D=Factory ? Name.at(Name.size()-3)-'0' : At==Name.npos ? 0 : Name.at(At+2)-'0';
    PosadkaTyres::Damage Tyres;
    Tyres.SetRim(0,D);
    return Tyres.Flange(0);
}

void Check(const fs::path& Path,const Scales& Sizes,Totals& All)
{
    const auto Name=Path.stem().string();
    const bool Wagon=Name.starts_with("saray_wheel_");
    const bool Whole=!Wagon && Name.find("_wheel_")!=Name.npos;
    const bool Factory=Name.starts_with("stock_") && Name.find("_rim")!=Name.npos;
    if (!(Factory || Whole || Wagon || Name.starts_with("mod_rims_"))) return;
    // Матрица каталога включает и нештатные для модели сочетания
    // масштаба и диска. Тип берём из имени запечённого P35M.
    using Rim=PosadkaTyres::RimPlane;
    auto Shape=Whole ? Rim::Profile::Whole : Rim::Profile::Custom;
    if (Name.starts_with("stock_niva_")) Shape=Rim::Profile::Niva;
    else if (Name.starts_with("stock_steel_") || Name.starts_with("stock_alloy_")) Shape=Rim::Profile::Factory;
    else if (Factory) Shape=Rim::Profile::Pressed;
    const int Side=Name.ends_with('r') ? 1 : -1;
    const double F=Radius(Name,Factory,Whole);
    std::ifstream Input(Path,std::ios::binary);
    const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(Input),{}};
    std::vector<PosadkaBake::FSection> Parts;
    if (const auto Error=PosadkaBake::Parse(Data,Parts)) throw std::runtime_error(Name+": "+Error);
    if (Parts.size()!=(Wagon ? 4u : Whole ? 2u : 3u)) throw std::runtime_error(Name+": sections");

    // В полном колесе Сарая резина первая. У остальных цельных она в слоте 1.
    std::vector<Point> Rows;
    double Outer=0.;
    for (std::size_t J=0;J<Parts.size();++J)
    {
        if ((Whole && J==1) || (Wagon && J==0)) continue;
        const auto& S=Parts[J];
        std::vector<bool> Used(S.NumVertices);
        for (unsigned K=0;K<S.NumIndices;++K) Used[S.IndexAt(K)]=true;
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            if (!Used[K]) continue;
            const auto V=S.Vertex(K);
            const double R=std::hypot(double(V.Position[0]),double(V.Position[2]));
            Outer=std::max(Outer,R);
            Rows.push_back({R,Side*V.Position[1]});
        }
    }
    // Гараж возвращает кузов на ровную площадку, но сохраняет состояние
    // опрокидывания для выезда. Высота металла не зависит от WPO шины.
    constexpr std::array<std::pair<double,double>,2> Tread{{{-4.925,28.48},{4.925,28.48}}};
    const int Corner=Side>0 ? 1 : 0;
    PosadkaTyres::Damage T;
    T.Pierce(Corner);
    T.Air[Corner]=0.;
    T.Carcass[Corner].Tear=1.;
    T.RimRadius[0]=Whole ? 0. : F;
    T.StockFlange[0]=Whole ? F : 0.;
    T.RimDesign[0]=Factory || Whole ? 0 : 1;
    double Worst=std::abs(Outer-F);
    for (const auto& [Size,Id]:Sizes)
    {
        const auto [Scale,Width]=Size;
        T.RimScale=Scale;
        for (int Step=0;Step<=20;++Step)
        {
            const double C=Scale*std::cos(.01*Step),S=Width*std::sin(.01*Step);
            double Metal=0.;
            for (const auto& P:Rows) Metal=std::max(Metal,P.R*C-P.Y*S);
            const double H=PosadkaTyres::FlangeHeight(F,C,S,Factory,Whole);
            if (!std::isfinite(H)) throw std::runtime_error(Name+": nonfinite height");
            Worst=std::max(Worst,std::abs(Metal-H));
            // На дороге знак наклона может смениться даже при обычном
            // развале. Проверяем внешнюю и внутреннюю полки по отдельности.
            double Opposite=0.;
            for (const auto& P:Rows) Opposite=std::max(Opposite,P.R*C+P.Y*S);
            const double In=Rim::Span(Shape,F,C,S);
            const double Out=Rim::Span(Shape,F,C,-S);
            const double Error=std::max(std::abs(In-Metal),std::abs(Out-Opposite));
            if (!std::isfinite(Error) || Error>.00001) throw std::runtime_error(Name+": road projection mismatch");
            All.PlaneError=std::max(All.PlaneError,Error);
            const double Rest=28.48*C+4.925*S-.4*Scale;
            for (double Angle:{-1.21,1.21,std::numbers::pi})
            {
                T.Angle=Angle;
                T.Overturned=Angle>3.;
                T.Belt[Corner].Wear=1.;
                const auto Pose=[&]{return PosadkaTyres::Seat(T,Id,Corner,true,.01*Side*Step);};
                const double Lower=Pose().Lower(Tread);
                if (!std::isfinite(Lower) || std::abs(Rest-Lower-Metal)>.00001)
                    throw std::runtime_error(Name+": bare rim suspended in workshop after rollover");
                T.Belt[Corner].Wear=0.;
                if (Pose().Lower(Tread)!=0.) throw std::runtime_error(Name+": unloaded rubber compressed");
            }
        }
    }
    ++(Factory ? All.Factory : Whole ? All.Whole : All.Catalogue);
    All.Error=std::max(All.Error,Worst);
    std::cout<<Name<<','<<(Factory ? "factory" : Whole ? "whole" : "catalogue")<<','<<Side<<','
             <<F<<','<<Outer<<','<<Rows.size()<<','<<21*Sizes.size()<<','<<10.*Worst<<'\n';
    if (Worst>.00001) throw std::runtime_error(Name+": flange support mismatch");
}
}

int main(int argc,char** argv)
try
{
    if (argc!=2) return 2;
    Scales Sizes;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        Sizes[{PosadkaLineup::WheelScale(Id),PosadkaLineup::WheelWidthScale(Id)}]=Id;
    std::set<fs::path> Files;
    for (const auto& Entry:fs::directory_iterator(argv[1]))
        if (Entry.is_regular_file() && Entry.path().extension()==".p35") Files.insert(Entry.path());
    Totals All;
    std::cout<<std::setprecision(10)<<"rim,profile,side,flange_cm,outer_cm,vertices,cases,max_error_mm\n";
    for (const auto& File:Files) Check(File,Sizes,All);
    if (All.Factory!=58 || All.Whole!=24 || All.Catalogue!=188) throw std::runtime_error("incomplete P35M set");
    std::cerr<<"270 rims, "<<Sizes.size()<<" scales, 21 angles, peak "<<10.*All.Error<<" mm, signed road angles peak "<<10.*All.PlaneError<<" mm\n";
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
