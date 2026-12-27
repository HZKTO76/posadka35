// Проверка опор и стен по исходным треугольникам P35M. Оси UE, метры.
// tools/test/unreal-ground.mjs передаёт сюда крепления колёс и участки из world.json.
#include "../Source/Posadka35/PosadkaDynamics.h"
#include "../Source/Posadka35/PosadkaTraffic.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <unordered_map>

namespace
{
using Path = std::filesystem::path;
using PosadkaTraffic::Pose;
struct V { double X,Y,Z; };
struct Triangle { V A,B,C; };
struct Vehicle
{
    V Hub[4];
    double Rear=0, Nose=0, HalfWidth=0, Roof=0;
};

std::vector<uint8_t> Read(const Path& File)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    const auto Size=In.tellg();
    if (!In || Size<=0 || Size>128*1024*1024) throw std::runtime_error(File.string());
    std::vector<uint8_t> Bytes(static_cast<size_t>(Size));
    if (!In.seekg(0).read(reinterpret_cast<char*>(Bytes.data()),Size)) throw std::runtime_error(File.string());
    return Bytes;
}

template<class Visit>
void Mesh(const Path& Root,const std::string& Key,V Offset,Visit Add)
{
    const auto Data=Read(Root/"meshes"/(Key+".p35"));
    std::vector<PosadkaBake::FSection> Sections;
    if (auto Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Key+": "+Error);
    for (const auto& S:Sections)
    {
        const auto Point=[&](uint32_t I) {
            const auto Vertex=S.Vertex(S.IndexAt(I));
            return V{.01*(Offset.X+Vertex.Position[0]),.01*(Offset.Y+Vertex.Position[1]),.01*(Offset.Z+Vertex.Position[2])};
        };
        for (uint32_t I=0;I<S.NumIndices;I+=3) Add(Point(I),Point(I+1),Point(I+2));
    }
}

// Отсекаем треугольник шестью гранями кузова. Не теряем длинную стену,
// даже если все три вершины находятся далеко за пределами машины.
bool Intersects(const Vehicle& Car,V A,V B,V C)
{
    std::array<V,12> P{A,B,C},Next;
    int Count=3;
    const auto Clip=[&](double V::* Axis,double Plane,double Sign) {
        int N=0;
        for (int I=0;I<Count;++I)
        {
            const V L=P[(I+Count-1)%Count],R=P[I];
            const double X=(L.*Axis-Plane)*Sign,Y=(R.*Axis-Plane)*Sign;
            if ((X>=0)!=(Y>=0))
            {
                const double F=X/(X-Y);
                Next[N++]={L.X+(R.X-L.X)*F,L.Y+(R.Y-L.Y)*F,L.Z+(R.Z-L.Z)*F};
            }
            if (Y>=0) Next[N++]=R;
        }
        Count=N;
        std::copy_n(Next.begin(),N,P.begin());
        return Count>0;
    };
    // Нижние 26 см оставлены для бордюров, стыков и железнодорожных переездов.
    return Clip(&V::X,Car.Rear,1) && Clip(&V::X,Car.Nose,-1) &&
           Clip(&V::Y,-Car.HalfWidth,1) && Clip(&V::Y,Car.HalfWidth,-1) &&
           Clip(&V::Z,.26,1) && Clip(&V::Z,Car.Roof,-1);
}

struct Surface
{
    double Z=0,Pitch=0,Roll=0;
};

class City
{
    // Ячейка 8 м больше расстояния от центра машины до любого её угла.
    struct Cell { std::vector<unsigned> Floors,Walls; };
    std::unordered_map<uint64_t,Cell> Grid;
    std::vector<Triangle> Faces;
    static int At(double X) { return int(std::floor(X/8.)); }
    static uint64_t Key(int I,int J) { return (uint64_t(uint32_t(I))<<32)|uint32_t(J); }

    double Probe(double X,double Y) const
    {
        const auto It=Grid.find(Key(At(X),At(Y)));
        if (It==Grid.end()) throw std::runtime_error("Нет участка");
        double Height=-6;
        for (unsigned Id:It->second.Floors)
        {
            const auto& [A,B,C]=Faces[Id];
            const double D=(B.X-A.X)*(C.Y-A.Y)-(C.X-A.X)*(B.Y-A.Y);
            const double U=((X-A.X)*(C.Y-A.Y)-(Y-A.Y)*(C.X-A.X))/D;
            const double W=((B.X-A.X)*(Y-A.Y)-(B.Y-A.Y)*(X-A.X))/D;
            if (U<0 || W<0 || U+W>1.) continue;
            const double Z=A.Z+(B.Z-A.Z)*U+(C.Z-A.Z)*W;
            if (Z<=5.) Height=std::max(Height,Z);
        }
        return Height;
    }
public:
    size_t Poses=0;
    double Tilt=0, Bank=0, Travel=0;
    void Add(V A,V B,V C)
    {
        const double Lo=std::min({A.Z,B.Z,C.Z}),Hi=std::max({A.Z,B.Z,C.Z});
        if (Lo>6.6 || Hi<-5.) return;
        const double X=(B.Y-A.Y)*(C.Z-A.Z)-(C.Y-A.Y)*(B.Z-A.Z);
        const double Y=(B.Z-A.Z)*(C.X-A.X)-(C.Z-A.Z)*(B.X-A.X);
        const double Z=(B.X-A.X)*(C.Y-A.Y)-(C.X-A.X)*(B.Y-A.Y);
        // У треугольников P35M обход UE. Для попадания сверху нормаль направлена вверх.
        const bool Floor=Z<0 && Z*Z>=.36*(X*X+Y*Y+Z*Z);
        if (!Floor && Hi-Lo<.12) return;
        for (int I=At(std::min({A.X,B.X,C.X}));I<=At(std::max({A.X,B.X,C.X}));++I)
            for (int J=At(std::min({A.Y,B.Y,C.Y}));J<=At(std::max({A.Y,B.Y,C.Y}));++J)
            {
                auto& Bucket=Grid[Key(I,J)];
                (Floor ? Bucket.Floors : Bucket.Walls).push_back(unsigned(Faces.size()));
            }
        Faces.push_back({A,B,C});
    }

    Surface Check(const Vehicle& Car,const Pose& P,const Surface* Last=nullptr,double Dt=0)
    {
        const double C=std::cos(P.Heading), S=std::sin(P.Heading);
        auto Fail=[&](const char* Reason) {
            throw std::runtime_error(std::string(Reason)+" T="+std::to_string(P.Type)+
                " X="+std::to_string(P.X)+" Y="+std::to_string(P.Y));
        };
        PosadkaDrive::Contact Feet[4];
        for (int I=0;I<4;++I)
        {
            const auto& H=Car.Hub[I];
            const double Z=Probe(P.X+H.X*C-H.Y*S,P.Y+H.Y*C+H.X*S);
            if (Z<-5. || (Last && std::abs(Z-Last->Z)>.55)) Fail("Нет опоры");
            Feet[I]={H.X,H.Y,Z,true};
        }
        const PosadkaDrive::Road Road(Feet,0.,0.);
        Surface R{Road.Height,Road.Pitch,Road.Roll};
        if (Last && Dt>0.)
        {
            const double Keep=std::exp(-20.*Dt);
            R.Pitch+=(Last->Pitch-R.Pitch)*Keep;
            R.Roll+=(Last->Roll-R.Roll)*Keep;
        }
        if (std::abs(Road.Pitch)>.16 || std::abs(Road.Roll)>.18) Fail("Скачок уклона");
        const double CP=std::cos(R.Pitch), SP=std::sin(R.Pitch), CR=std::cos(R.Roll), SR=std::sin(R.Roll);
        double Lift=0., Low=0.;
        for (const auto& H:Feet)
        {
            const double Stroke=(H.Height-R.Z-H.X*SP+H.Y*SR*CP)/(CP*CR);
            Low=std::min(Low,Stroke);
            Lift=std::max(Lift,Stroke-.04);
            Travel=std::max(Travel,std::abs(Stroke));
        }
        if (Low-Lift<-.08) Fail("Не хватает отбоя");
        R.Z+=Lift*CP*CR;
        const auto Local=[&](V A) {
            const double X=(A.X-P.X)*C+(A.Y-P.Y)*S, Y=(A.Y-P.Y)*C-(A.X-P.X)*S;
            const double Z=A.Z-R.Z, Up=Z*CP-X*SP;
            return V{X*CP+Z*SP,Y*CR-Up*SR,Up*CR+Y*SR};
        };
        for (int I=At(P.X-3.);I<=At(P.X+3.);++I)
            for (int J=At(P.Y-3.);J<=At(P.Y+3.);++J)
            {
                const auto It=Grid.find(Key(I,J));
                if (It==Grid.end()) continue;
                for (unsigned Id:It->second.Walls)
                {
                    const auto& [A,B,D]=Faces[Id];
                    if (Intersects(Car,Local(A),Local(B),Local(D))) Fail("Пересечение стены");
                }
            }
        Tilt=std::max(Tilt,std::abs(R.Pitch));
        Bank=std::max(Bank,std::abs(R.Roll));
        ++Poses;
        return R;
    }
};

int Run(int Argc,char** Argv)
{
    const bool Frames=Argc==3 && std::string(Argv[2])=="--heights";
    if (Argc!=2 && !Frames) throw std::runtime_error("Запуск через tools/test/unreal-ground.mjs");
    const Path Root(Argv[1]);
    std::array<Vehicle,5> Cars{};
    for (auto& Car:Cars)
    {
        std::string Name;
        std::cin>>Name;
        for (auto& H:Car.Hub) std::cin>>H.X>>H.Y>>H.Z;
        Car.HalfWidth=std::max(Car.Hub[1].Y,Car.Hub[3].Y)+.14;
        Mesh(Root,Name,{},[&](V A,V B,V C) {
            Car.Rear=std::min({Car.Rear,A.X,B.X,C.X});
            Car.Nose=std::max({Car.Nose,A.X,B.X,C.X});
            Car.Roof=std::max({Car.Roof,A.Z,B.Z,C.Z});
        });
    }
    City Map;
    int Tiles=0;
    std::cin>>Tiles;
    for (int I=0;I<Tiles;++I)
    {
        V Offset{};
        std::string Name;
        std::cin>>Name>>Offset.X>>Offset.Y>>Offset.Z;
        Mesh(Root,Name,Offset,[&](V A,V B,V C){Map.Add(A,B,C);});
    }
    if (!std::cin || !Tiles) throw std::runtime_error("Нет данных world.json");
    if (Frames)
    {
        std::array<Surface,PosadkaTraffic::Flow::Capacity> Prev{};
        int Slot=0;
        Pose P;
        double Dt=0.;
        std::cout<<std::setprecision(12);
        while (std::cin>>Slot>>Dt>>P.Type>>P.X>>P.Y>>P.Heading)
        {
            auto& Last=Prev.at(Slot);
            Last=Map.Check(Cars.at(P.Type-1),P,Dt>0 ? &Last : nullptr,Dt);
            std::cout<<Last.Z<<' '<<Last.Pitch<<' '<<Last.Roll<<'\n';
        }
    }
    else
    {
        std::vector<PosadkaTraffic::Route> Roads;
        const auto File=Read(Root/"runtime"/"traffic.bin");
        if (!PosadkaTraffic::Decode(File.data(),File.size(),Roads)) throw std::runtime_error("traffic.bin");
        for (const auto& Road:Roads)
            for (size_t I=0;I<Cars.size();++I)
            {
                Surface Last;
                for (double D=0.;D<Road.Length;D+=.5)
                    Last=Map.Check(Cars[I],Road.Sample(D,int(I+1)),D>0 ? &Last : nullptr);
            }
    }
    if (!Map.Poses) throw std::runtime_error("Нет поз для проверки");
    std::cerr<<"TrafficGround: "<<Map.Poses<<" poses, "<<Map.Poses*4<<" contacts, max pitch/roll "
             <<Map.Tilt<<" / "<<Map.Bank<<" rad, max stroke "<<100.*Map.Travel<<" cm\n";
    return 0;
}
}

int main(int Argc,char** Argv)
{
    try { return Run(Argc,Argv); }
    catch (const std::exception& E) { std::cerr<<E.what()<<'\n'; return 1; }
}
