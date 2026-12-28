// Из unreal/ — c++ -std=c++20 -O3 Tests/CordSource.cpp -o Saved/CordSource
// Читаем колёса после RimBarrel и шины после TyreFlex. Последний путь
// необязателен: заново собираем цельные колёса и проверяем оба слота.
// Saved/CordSource wheels flex mesh Content/PosadkaData/meshes > tyres.csv 2> wall.csv
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

struct Mesh
{
    Bytes Data;
    std::vector<FSection> Parts;
    explicit Mesh(const fs::path& Path)
    {
        std::ifstream In(Path,std::ios::binary);
        Data.assign(std::istreambuf_iterator<char>(In),{});
        if (const auto* Error=Parse(Data,Parts)) throw std::runtime_error(Path.string()+" / "+Error);
    }
};

bool Same(const FSection& A,const FSection& B)
{
    return A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
        !std::memcmp(A.Vertices,B.Vertices,sizeof(FVertex)*A.NumVertices) &&
        !std::memcmp(A.Indices,B.Indices,sizeof(std::uint32_t)*A.NumIndices);
}

void Save(const fs::path& Path,const std::vector<FSection>& Parts)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    const auto Write=[&](const void* P,std::size_t N){Out.write(static_cast<const char*>(P),std::streamsize(N));};
    Write("P35M",4);
    const std::uint32_t Header[]={1,std::uint32_t(Parts.size())};
    Write(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const std::uint32_t Row[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Row,sizeof(Row));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(std::uint32_t));
    }
    Out.close();
    const Mesh Check(Path);
    if (Parts.size()!=Check.Parts.size() || !std::equal(Parts.begin(),Parts.end(),Check.Parts.begin(),Same))
        throw std::runtime_error(Path.string()+" / P35M mismatch");
}

// Высота наружной стенки в локальных см. Проецируем реальные треугольники
// в XZ на 48 лучах. В одном слоте с резиной также встречается рельеф букв.
double Height(const FSection& S,int Side,double Radius,int Ray)
{
    const double A=(Ray+.37)*WheelTrim::Builder::Circle/48.;
    const double X=Radius*std::cos(A),Z=Radius*std::sin(A);
    double High=0.;
    for (unsigned K=0;K<S.NumIndices;K+=3)
    {
        const auto P=S.Vertex(S.IndexAt(K)),Q=S.Vertex(S.IndexAt(K+1)),R=S.Vertex(S.IndexAt(K+2));
        const auto* B=P.Position;
        const auto* C=Q.Position;
        const auto* D=R.Position;
        if (B[1]*Side<6. || X<std::min({B[0],C[0],D[0]}) || X>std::max({B[0],C[0],D[0]})) continue;
        const double DX=C[0]-B[0],DZ=C[2]-B[2],EX=D[0]-B[0],EZ=D[2]-B[2];
        const double Area=DX*EZ-EX*DZ;
        if (std::abs(Area)<1.e-12) continue;
        const double U=((X-B[0])*EZ-(Z-B[2])*EX)/Area;
        const double V=(DX*(Z-B[2])-DZ*(X-B[0]))/Area;
        if (U>=0. && V>=0. && U+V<=1.)
            High=std::max(High,Side*(B[1]+U*(C[1]-B[1])+V*(D[1]-B[1])));
    }
    return High;
}

struct Inventory
{
    int Stock=0,Whole=0,Saray=0,Mod=0,Printed=0;
    fs::path Wheels,Flex,Output,Raw;

    void Export(const fs::path& Path)
    {
        const auto Name=Path.stem().string();
        const auto Check=[&](bool Ok,const char* Why)
        {
            if (!Ok) throw std::runtime_error(Name+" / "+Why);
        };
        const bool Separate=Name.starts_with("stock_"),Custom=Name.starts_with("mod_tyre_");
        const bool Wagon=Name.starts_with("saray_wheel_");
        const bool Split=!Separate && !Custom && !Wagon;
        const int Side=Name.ends_with("r") ? 1 : -1;
        Check(Side==1 || Name.ends_with("l"),"unknown side");
        const int Slot=Split ? 1 : 0;
        int Print=-1;
        Mesh Source(Path);
        auto& Parts=Source.Parts;
        FRefinedSection Trim;
        if (Custom)
        {
            ++Mod;
            Check(Parts.size()==1 || Parts.size()==2,"catalogue slots");
            Check(WheelTrim::Bake(Name,Parts,Trim),"catalogue shoulder");
            if (Parts.size()==2)
            {
                ++Printed;
                Print=1;
                Check(Parts[1].Material>=49 && Parts[1].Material<=56,"ink material");
                Check(TyreFlex::SupportTyrePrint(Trim,Parts[1]),"print support");
                Parts[0]=Trim.View(Parts[0].Material);
            }
        }
        else if (Separate)
        {
            ++Stock;
            const Mesh Plain(Wheels/Path.filename());
            Check(Parts.size()==1 && Plain.Parts.size()==1 && TyreFlex::Build(Plain.Parts[0],Side,Trim) &&
                  Same(Parts[0],Trim.View(1)),"stale flex export");
        }
        else
        {
            if (Wagon)
            {
                ++Saray;
                Check(Parts.size()==4 && Parts[0].Material==13 && Parts[1].Material==14 &&
                      Parts[2].Material==15 && Parts[3].Material==1,"wagon slots");
            }
            else
            {
                ++Whole;
                Check(Parts.size()==2 && Parts[0].Material==1 && Parts[1].Material==1,"stock slots");
            }
            if (!Raw.empty())
            {
                Mesh Input(Raw/Path.filename());
                FRefinedSection Baked,Wheel[2],Barrel;
                Check(WheelTrim::Bake(Name,Input.Parts,Baked),"wheel trim");
                if (Split)
                {
                    Check(Input.Parts.size()==1 &&
                          TyreFlex::StockWheelSections(Input.Parts[0],Name.starts_with("klassik_"),Wheel),"split");
                    Check(RimBarrel::Close(Name,true,Wheel[0].View(1),Barrel),"rim barrel");
                    Input.Parts={Barrel.View(1),Wheel[1].View(1)};
                }
                Check(Input.Parts.size()==Parts.size() &&
                      std::equal(Parts.begin(),Parts.end(),Input.Parts.begin(),Same),"stale wheel export");
            }
            if (Split)
            {
                Check(TyreFlex::Build(Parts[1],Side,Trim),"stock sidewall");
                Parts[1]=Trim.View(1);
            }
        }

        const auto& S=Parts[Slot];
        const bool Stamped=Separate || Split;
        Check(Stamped ? S.Material==1 : S.Material==13 || S.Material==47 || S.Material==48,"rubber material");
        double Inner=100.,Outer=0.;
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            const auto R=FactoryRim::Radius(S.Vertex(K));
            Inner=std::min(Inner,R);
            Outer=std::max(Outer,R);
        }
        const double Flange=Name.starts_with("stock_vaz2112_") ? 20.37 :
            Custom ? (Name.ends_with("_s1_l") || Name.ends_with("_s1_r") ? 23.9 :
                      Name.ends_with("_s2_l") || Name.ends_with("_s2_r") ? 19.1 :
                      Name.ends_with("_s3_l") || Name.ends_with("_s3_r") ? 21.5 : 22.1) :
            Wagon || (Split && !Name.starts_with("klassik_")) || Name.starts_with("stock_alloy_") ? 22.1 : 19.1;
        // SeatTyre добавляет фаску 1,9 мм под обод, отдельно от зазора посадки 2 мм.
        Check(std::abs(Inner+(Custom ? .39 : .2)-Flange)<.001 && std::abs(Outer-28.48)<.001,"rim seat");
        const double Low=std::lerp(Flange,Outer,.2),High=std::lerp(Flange,Outer,.65);
        double Near=100.,Far=0.;
        for (int K=0;K<48;++K)
            for (int J=0;J<=4;++J)
            {
                const double H=Height(S,Side,std::lerp(Low,High,.25*J),K);
                Near=std::min(Near,H);
                Far=std::max(Far,H);
            }
        Check(Near>8. && Far<11.,"wall not continuous");
        Save(Output/Path.filename(),Parts);
        std::cout<<Name<<','<<Side<<','<<Flange<<','<<Slot<<','<<Print<<'\n';
        std::cerr<<Name<<','<<S.Material<<','<<(Print<0 ? -1 : int(Parts[1].Material))<<','
                 <<S.NumVertices<<','<<S.NumIndices/3<<','<<Inner<<','<<Outer<<','<<Low<<','<<High<<','
                 <<Near<<','<<Far<<'\n';
    }
};
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=4 && Argc!=5) return 2;
    Inventory List{0,0,0,0,0,Argv[1],Argv[2],Argv[3],Argc==5 ? Argv[4] : ""};
    fs::create_directories(List.Output);
    for (const auto& Folder:{List.Wheels,List.Flex,List.Raw})
        if (!Folder.empty() && fs::equivalent(Folder,List.Output)) return 2;
    std::vector<fs::path> Paths;
    for (const auto& F:fs::directory_iterator(List.Flex))
        if (F.path().extension()==".p35" && F.path().stem().string().starts_with("stock_")) Paths.push_back(F.path());
    for (const auto& F:fs::directory_iterator(List.Wheels))
    {
        const auto Name=F.path().stem().string();
        if (F.path().extension()==".p35" && (Name.starts_with("mod_tyre_") || Name.find("_wheel_")!=Name.npos))
            Paths.push_back(F.path());
    }
    std::sort(Paths.begin(),Paths.end());
    std::cout<<"name,side,flange,slot,print_slot\n";
    std::cerr<<"name,rubber,ink,vertices,triangles,rmin,rmax,wall_min,wall_max,y_min,y_max\n";
    for (const auto& P:Paths) List.Export(P);
    if (List.Stock!=16 || List.Whole!=24 || List.Saray!=4 || List.Mod!=88 || List.Printed!=64)
        throw std::runtime_error("incomplete tyre catalogue");
    return std::cout && std::cerr ? 0 : 2;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
