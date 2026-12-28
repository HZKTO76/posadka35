// c++ -std=c++20 -O3 Tests/BrakeClearance.cpp -o Saved/BrakeClearance
// node ../tools/test/unreal-style.mjs Saved/BrakeClearance Content/PosadkaData --pairs Content/PosadkaData/meshes > Saved/pairs.txt
// Saved/BrakeClearance Saved/Valve/bake/marked Saved/BrakeFit/machined Saved/BrakeFit/tuned Saved/pairs.txt > Saved/clearance.csv
#include "HubTyre.h"
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include <bit>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaBake;
using ReleaseMesh::PanelMesh;
using Pair=std::tuple<std::string,std::string,double>;

// Отдельное крепление выставляется в SyncWheels по сокету на ободе.
// В P35M нет сокетов UE. Читаем глубину тем же способом, что и при запекании.
double Socket(const fs::path& Raw,const std::string& Name)
{
    const auto Bytes=ReleaseMesh::Read(Raw/(Name+".p35"));
    std::vector<FSection> Parts;
    FRefinedSection Shell;
    WheelTrim::RimHub::Mount Mount;
    if (Parse(Bytes,Parts) || !WheelTrim::RimHub::Prepare(Name,Parts,Shell,&Mount) || !Mount.Split)
        throw std::runtime_error(Name+": missing wheel mount");
    return Mount.Offset;
}

void Pairs(const fs::path& Raw)
{
    PosadkaStickers::Editor Editor;
    const auto Source=PosadkaFixture::Read(Editor);
    std::map<Pair,unsigned> Table;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        PosadkaStyle::FleetWheels Wheels;
        auto& C=Wheels.Menu;
        const auto Centre=[&](int I)
        {
            const auto P=HubTyre::Centre(Id,I);
            return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
        };
        if (!Id) C=Source;
        else if (!Wheels.Init(Source,PosadkaLineup::Cars[Id].Base,Centre(1),Centre(3),false,
            Id==PosadkaLineup::Matiz,Id==PosadkaNiva::Model,PosadkaStyle::FleetWheels::BodyIndex(Id),
            true,PosadkaLineup::Offroad(Id))) throw std::runtime_error("wheel catalog "+std::to_string(Id));
        for (int I=0;I<4;++I)
        {
            const auto Set=[&](const char* Key,int V){ C.Installed.at(PosadkaStyle::WheelKey(Key,I>=2))=V; };
            const auto Mesh=[&](const char* Key)
            {
                const auto S=C.Find(Key);
                if (!S) throw std::runtime_error(Key);
                return Id ? Wheels.Mesh(*S,I) : C.WheelMesh(*S,I);
            };
            // Для выбора сетки обода существенна только замена шины, а не тип новой резины.
            for (int D=0;D<4;++D) for (int R=0;R<23;++R) for (int T:{0,1})
            for (int Rotor=0;Rotor<4;++Rotor) for (int Cast=0;Cast<4;++Cast)
            {
                Set("rimSize",D); Set("rims",R); Set("tyre",T); Set("disc",Rotor); Set("caliper",Cast);
                auto Rim=Mesh("rims");
                if (Rim.empty()) Rim=HubTyre::Name(Id,I);
                const double Offset=C.Lateral(I,true)-C.Lateral(I,false);
                for (const auto Key:{"disc","caliper"})
                    if (const auto Brake=Mesh(Key); !Brake.empty())
                        Table[{Rim,Brake,Offset}]|=1u<<Id;
            }
        }
    }
    // Трафик получает целое колесо из vehicles[Source], в том числе для моделей,
    // у которых игрок видит отдельные стальные диски. Нулевая маска — только трафик.
    constexpr const char* Ends[]={"fl","fr","rl","rr"};
    for (int Base=1;Base<PosadkaLineup::Original;++Base) for (int I=0;I<4;++I)
    {
        const auto Name=std::string(PosadkaDamage::Bodies::File(Base))+"_wheel_"+Ends[I];
        const auto Brake=PosadkaFactory::Brake(PosadkaFleet::Cabin(Base).Id,I);
        Table.try_emplace({Name,Brake,0.},0u);
    }
    if (Table.size()!=1912) throw std::runtime_error("unexpected number of brake combinations");
    std::map<std::string,double> Sockets;
    std::cout<<std::setprecision(17);
    for (const auto& [Key,Mask]:Table)
    {
        const auto& [Rim,Brake,Delta]=Key;
        if (!Sockets.contains(Rim)) Sockets[Rim]=Rim.starts_with("mod_rims_") ? Socket(Raw,Rim) : 0.;
        std::cout<<Rim<<' '<<Brake<<' '<<Delta<<' '<<Mask<<' '<<Sockets.at(Rim)<<'\n';
    }
}

void Finish(PanelMesh& M)
{
    if (M.Faces.empty()) throw std::runtime_error("empty mesh");
    M.Split(0,unsigned(M.Faces.size()));
    M.Bounds.resize(M.Faces.size());
    M.Now.resize(M.Rest.size());
    M.Update(nullptr,{});
}

void Append(PanelMesh& M,const FSection& S)
{
    const auto Base=unsigned(M.Rest.size());
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        M.Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
    }
    for (unsigned I=0;I<S.NumIndices;I+=3)
        M.Faces.push_back({Base+S.IndexAt(I),Base+S.IndexAt(I+1),Base+S.IndexAt(I+2)});
}

// Закрытая бочка и фурнитура из экспорта. У цельных колёс вторая секция — шина.
void Wheel(const fs::path& Root,const std::string& Name,PanelMesh& Metal,PanelMesh& Trim)
{
    const auto Bytes=ReleaseMesh::Read(Root/(Name+".p35"));
    const bool Whole=Name.find("_wheel_")!=Name.npos;
    std::vector<FSection> Parts;
    if (Parse(Bytes,Parts) || Parts.size()!=(Whole ? 2u : 3u) || Parts.back().Material!=1)
        throw std::runtime_error(Name+": expected baked wheel sections");
    Metal={}; Trim={};
    for (unsigned J=0;J<(Whole ? 1u : 3u);++J)
    {
        FRefinedSection Barrel;
        if (RimBarrel::Close(Name,Whole,Parts[J],Barrel)) throw std::runtime_error(Name+": open barrel");
        Append(J==2 ? Trim : Metal,Parts[J]);
    }
    Finish(Metal);
    if (!Whole) Finish(Trim);
}

// Вдоль оси Y зазор не меняется при вращении. Проверяем весь узел с крепежом
// и его реальный масштаб на каждой машине. Знак стороны уже учтён в сокете.
double MountGap(const std::string& Rim,unsigned Mask,double Y,double Face)
{
    using namespace PosadkaWheelMount;
    static std::map<std::pair<Kind,Cover>,double> Depth;
    const auto Cap=Design(std::stoi(Rim.substr(std::string_view("mod_rims_").size())));
    double Gap=1e9;
    for (int Id=0;Id<PosadkaLineup::Count;++Id) if (Mask&(1u<<Id))
    {
        const auto K=Family(Id);
        auto [It,New]=Depth.try_emplace({K,Cap},1e9);
        if (New)
        {
            FRefinedSection Pins;
            WheelTrim::RimHub::Build({Pins,1},0.,K,Cap);
            if (Pins.Vertices.empty() || Pins.Indices.empty()) throw std::runtime_error("empty mounting");
            for (const auto& V:Pins.Vertices) It->second=std::min(It->second,double(V.Position[1]));
        }
        const auto Fit=Scale(Id,Rim.ends_with('r'));
        Gap=std::min(Gap,(Y*Fit.Side-Face+Fit.Axial*It->second)*PosadkaLineup::WheelWidthScale(Id));
    }
    return Gap;
}

int Check(const fs::path& Rims,const fs::path& Factory,const fs::path& Tuned,const fs::path& List)
{
    std::ifstream Input(List);
    if (!Input) throw std::runtime_error(List.string());
    std::set<Pair> Seen;
    std::set<std::string> Names;
    std::map<std::string,PanelMesh> Brakes;
    std::string Last,Row;
    PanelMesh Metal,Trim;
    constexpr unsigned All=(1u<<PosadkaLineup::Count)-1;
    unsigned Poses=0,Failures=0,Ids=0,Traffic=0,MountPairs=0,MountFits=0,FactoryFaces=0;
    double MinGap=1e9;
    std::cout<<"rim,brake,offset_cm,spin_rad,metal_hits,decor_hits,vehicle_mask,mount_gap_cm\n"<<std::setprecision(10);
    while (std::getline(Input,Row))
    {
        std::istringstream Line(Row);
        std::string Rim,Brake,Extra;
        double Delta,Y;
        unsigned Mask;
        if (!(Line>>Rim>>Brake>>Delta>>Mask>>Y) || Line>>Extra || !Seen.emplace(Rim,Brake,Delta).second)
            throw std::runtime_error("invalid or duplicate row: "+Row);
        const bool Custom=Rim.starts_with("mod_rims_");
        const bool Rotor=Brake.starts_with("mod_disc_");
        const bool Casting=Brake.starts_with("mod_caliper_");
        if ((!Mask && Rim.find("_wheel_")==Rim.npos) || Mask>>PosadkaLineup::Count || Custom!=(Y!=0.))
            throw std::runtime_error("invalid fit: "+Row);
        const int Side=Rim.ends_with('r') ? 1 : -1;
        if (Custom)
        {
            // Комплект 0 берётся из каталога только на «Сарае», на других
            // машинах он вызывает заводской обод без отдельного крепежа.
            if (Mask!=(Rim.starts_with("mod_rims_0_") ? 1u : All))
                throw std::runtime_error("invalid mounting: "+Row);
            ++MountPairs;
            MountFits+=std::popcount(Mask);
        }
        Ids|=Mask;
        Traffic+=Mask==0;
        if (Rim!=Last)
        {
            Wheel(Rims,Rim,Metal,Trim);
            Names.insert(Rim);
            Last=Rim;
        }
        auto [It,New]=Brakes.try_emplace(Brake);
        auto& B=It->second;
        if (New)
        {
            const auto Bytes=ReleaseMesh::Read((Rotor || Casting ? Tuned : Factory)/(Brake+".p35"));
            std::vector<FSection> Parts;
            // После Prepare каталожные детали индексированы. У сырого экспорта
            // на каждый угол треугольника приходится отдельная вершина.
            if (Parse(Bytes,Parts) || Parts.size()!=1 || Parts[0].Material!=1 ||
                ((Rotor || Casting) && Parts[0].NumIndices<=Parts[0].NumVertices))
                throw std::runtime_error(Brake+": expected baked brake");
            Append(B,Parts[0]);
            Finish(B);
            // Не смешиваем старые и новые ступицы в одном измерении.
            if (!Rotor && !Casting)
            {
                if (FactoryFaces && FactoryFaces!=B.Faces.size()) throw std::runtime_error("mixed factory brakes");
                FactoryFaces=unsigned(B.Faces.size());
            }
        }
        // Вращение тормоза в системе обода. Сменный ротор вращается вместе с
        // колесом. У заводского единого блока и суппорта восемь исходных фаз.
        double Gap=0.;
        for (int K=0;K<(Rotor ? 1 : 8);++K)
        {
            const double Phase=K*.791197;
            PosadkaPanels::Pose T;
            T.Origin.X=-Delta*.01;
            T.Spin({1.,0.,0.},-Phase);
            B.Update(nullptr,T);
            if (K==0)
            {
                const auto& Box=B.Tree.front().Bounds;
                const double Face=Side>0 ? Box.Hi.Y : -Box.Lo.Y;
                if (Face>=0.) throw std::runtime_error("inverted brake: "+Row);
                if (Custom)
                {
                    Gap=MountGap(Rim,Mask,Y,Face);
                    MinGap=std::min(MinGap,Gap);
                }
            }
            const unsigned Hits=Metal.Count(B),Decor=Trim.Faces.empty() ? 0 : Trim.Count(B);
            std::cout<<Rim<<','<<Brake<<','<<Delta<<','<<Phase<<','<<Hits<<','<<Decor<<','<<Mask<<',';
            if (Custom) std::cout<<Gap;
            std::cout<<'\n';
            Failures+=Hits || Decor || (Custom && Gap<=0.);
            ++Poses;
        }
    }
    std::cerr<<std::setprecision(10)<<"pairs="<<Seen.size()<<" poses="<<Poses<<" rims="<<Names.size()<<" brakes="<<Brakes.size()
             <<" traffic_only="<<Traffic<<" factory_faces="<<FactoryFaces<<" mount_pairs="<<MountPairs
             <<" mount_fits="<<MountFits<<" min_mount_gap_cm="<<MinGap<<" failed="<<Failures<<'\n';
    if (!Input.eof() || !std::cout || Ids!=All || Names.size()!=254 || Brakes.size()!=72 ||
        Traffic!=12 || MountPairs!=1472 || MountFits!=33856 || Seen.size()!=1912 || Poses!=8856)
        throw std::runtime_error("incomplete coverage");
    return Failures ? 1 : 0;
}
}
int main(int Argc,char** Argv)
try
{
    if (Argc==3 && std::string_view(Argv[1])=="--pairs") Pairs(Argv[2]);
    else if (Argc==5) return Check(Argv[1],Argv[2],Argv[3],Argv[4]);
    else return 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
