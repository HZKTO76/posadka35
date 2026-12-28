// c++ -std=c++20 -O2 unreal/Tests/MatizRim.cpp -o /tmp/rim && /tmp/rim
// Проверка четырёх размеров штамповки M150 с заводским тормозом и шиной.
#include "../Source/PosadkaBake/Private/P35MatizRim.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include "../Source/Posadka35/PosadkaTyreDamage.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;

struct Mesh
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;
    explicit Mesh(const fs::path& Path)
    {
        std::ifstream In(Path,std::ios::binary);
        assert(In);
        Bytes.assign(std::istreambuf_iterator<char>(In),{});
        assert(!Parse(Bytes,Parts));
    }
};

void CheckNormals(const FRefinedSection& Data)
{
    const auto Point=[](const float* V){return Coachwork::V3{V[0],V[1],V[2]};};
    for (unsigned J=0;J<Data.Indices.size();J+=3)
    {
        const auto& A=Data.Vertices.at(Data.Indices[J]);
        const auto& B=Data.Vertices.at(Data.Indices[J+1]);
        const auto& C=Data.Vertices.at(Data.Indices[J+2]);
        const auto N=(Point(B.Position)-Point(A.Position)).Cross(Point(C.Position)-Point(A.Position));
        for (const auto* V:{&A,&B,&C})
        {
            const auto D=Point(V->Normal);
            assert(std::abs(D.Dot(D)-1)<1.e-5 && D.Dot(N)<0.);
        }
    }
}

// Луч от оси +Y к тормозному диску. Сталь у перемычек и свободный
// просвет на всей глубине каждого отверстия, в том числе с обратной стороны.
bool Covered(const FRefinedSection& Data,double X,double Z)
{
    for (unsigned J=0;J<Data.Indices.size();J+=3)
    {
        const auto At=[&](unsigned K){return Data.Vertices.at(Data.Indices[J+K]).Position;};
        const auto Edge=[&](unsigned K)
        {
            const auto A=At(K),B=At((K+1)%3);
            return (B[0]-A[0])*(Z-A[2])-(B[2]-A[2])*(X-A[0]);
        };
        const auto A=Edge(0),B=Edge(1),C=Edge(2);
        if ((A>=0 && B>=0 && C>=0) || (A<=0 && B<=0 && C<=0)) return true;
    }
    return false;
}

// Топология одного замкнутого листа со сквозными вырезами. Секции
// кольца, заглушки и клапана не должны оставлять свободных кромок.
template<int Model>
void CheckCover(const FRefinedSection& Hardware,int Side)
{
    FRefinedSection Cover;
    MatizRim::WheelCover<Model>({Cover,Side});
    constexpr int Windows=Model==PosadkaLineup::Tico ? 8 : Model==PosadkaLineup::Lanos ? 6 : 5;
    const auto Start=Hardware.Vertices.size()-Cover.Vertices.size();
    assert(Start>0 && !std::memcmp(Hardware.Vertices.data()+Start,Cover.Vertices.data(),Cover.Vertices.size()*sizeof(FVertex)));
    using Key=std::array<int,3>;
    std::set<Key> Points;
    std::map<std::pair<Key,Key>,unsigned> Edges;
    const auto Point=[&](unsigned I)
    {
        const auto* V=Cover.Vertices.at(Cover.Indices[I]).Position;
        return Key{int(std::lround(V[0]*10000)),int(std::lround(V[1]*10000)),int(std::lround(V[2]*10000))};
    };
    double MinSeat=10.;
    for (unsigned J=0;J<Cover.Indices.size();J+=3)
    for (unsigned K=0;K<3;++K)
    {
        const auto A=Point(J+K),D=Point(J+(K+1)%3);
        assert(A!=D);
        Points.insert(A);
        ++Edges[std::minmax(A,D)];
        const double X=Side*A[0]*.0001,Z=A[2]*.0001,H=Side*A[1]*.0001;
        const double R=std::hypot(X,Z);
        assert(R<17.5 && H<=(Windows==8 ? 8.611 : 8.501) && H>4.86+.4);
        if (R>16.54)
        {
            // Коническая часть обода под юбкой, с поправкой на хорды.
            const double Radius=R/std::cos(WheelTrim::Builder::Circle/(2*MatizRim::Segments));
            const double Height=Radius<16.79 ? 4.87+(Radius-16.54)*.47/.25 : 5.34+(Radius-16.79)*.43/.72;
            MinSeat=std::min(MinSeat,H-Height);
        }
        // Клапан выступает до H=8,5. Проверяем отступ на всём ребре.
        const double DX=Side*D[0]*.0001-X,DZ=D[2]*.0001-Z;
        const double U=X-17.68*std::cos(2.),V=Z-17.68*std::sin(2.);
        const double T=std::clamp(-(U*DX+V*DZ)/std::max(DX*DX+DZ*DZ,1.e-12),0.,1.);
        assert(std::hypot(U+T*DX,V+T*DZ)>.56+.08);
    }
    assert(MinSeat>=0. && MinSeat<.02);
    for (const auto& Edge:Edges) assert(Edge.second==2);
    assert(int(Points.size()+Cover.Indices.size()/3)-int(Edges.size())==2-2*Windows);
    const auto Solid=[&](double R,double A)
        {return Covered(Cover,Side*R*std::cos(A),R*std::sin(A));};
    if constexpr (Windows!=5)
    {
        const double Pitch=WheelTrim::Builder::Circle/Windows;
        const double Phase=std::round(Windows*20*.32)*Pitch/20.;
        const double Radius=Windows==8 ? 14.23 : 12.35;
        for (int I=0;I<Windows;++I)
        {
            const double A=Phase+Pitch*(I+.5);
            assert(Solid(Radius,A+Pitch*.5) && !Solid(Radius,A) && Solid(6.,A));
        }
    }
    else for (int I=0;I<5;++I)
    {
        const double A=(32./100.+(I+.5)/5.)*WheelTrim::Builder::Circle;
        assert(Solid(12.93,A-.53) && Solid(12.93,A+.53));
        for (double Offset:{-.2,0.,.2}) assert(!Solid(12.93,A+Offset));
        assert(Solid(14.75,A-.2) && !Solid(14.75,A+.2));
    }
    for (int I=0;I<4;++I) assert(Solid((Model==PosadkaLineup::Lanos ? 5. : 5.715)/PosadkaLineup::WheelScale(Model),WheelTrim::Builder::Circle*I/4-.4));
}
}

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    fs::create_directories(File.parent_path());
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](std::uint32_t V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    assert(Out);
}
template<int Model>
void CheckRim(const fs::path& Root,const fs::path& Output)
{
    constexpr bool Lanos=Model==PosadkaLineup::Lanos,Samara=PosadkaLineup::Samara(Model);
    constexpr int Holes=Samara ? 6 : 14;
    Mesh Body(Root/(Model==13 ? "panels/partner_0.p35" : Lanos ? "panels/torp_0.p35" : "panels/klin_0.p35"));
    FRefinedSection Rest;
    std::array<FRefinedSection,4> Brakes;
    assert(FactoryBrake::Split(Model==13 ? 4 : Lanos ? 3 : 2,Body.Parts,Rest,Brakes));
    std::vector<FSection> Rim;
    std::vector<FRefinedSection> Data;
    assert(!MatizRim::Build(-1,2,Data,Rim) && !MatizRim::Build(4,2,Data,Rim));
    assert(!MatizRim::Build(0,-1,Data,Rim) && !MatizRim::Build(0,4,Data,Rim));
    for (int Corner=0;Corner<4;++Corner)
    {
        const int Side=Corner%2 ? 1 : -1;
        double BrakeR=0.,BrakeY=-100.;
        for (const auto& V:Brakes[Corner].Vertices)
        {
            BrakeR=std::max(BrakeR,FactoryRim::Radius(V));
            BrakeY=std::max(BrakeY,double(Side*V.Position[1]));
        }
        constexpr const char* Ends[]={"fl","fr","rl","rr"};
        const auto Name="klassik_wheel_"+std::string(Ends[Corner]);
        Mesh Wheel(Root/"meshes"/(Name+".p35"));
        FRefinedSection Prepared;
        assert(WheelTrim::Prepare(Name,Wheel.Parts,Prepared,"155/65 R13"));
        for (int Size=0;Size<4;++Size)
        {
            assert(MatizRim::Build<Model>(Corner,Size,Data,Rim));
            assert(Data.size()==3 && Rim.size()==3);
            // После изгиба наружной закраины поверхность под бортом
            // должна остаться на исходном радиусе вплоть до Y=5,4 см.
            for (std::size_t J=0;J<Data[1].Indices.size();J+=3)
            {
                double Far=-10.,Near=10.;
                for (int K=0;K<3;++K)
                {
                    const double Y=Side*Data[1].Vertices.at(Data[1].Indices.at(J+K)).Position[1];
                    Far=std::max(Far,Y);
                    Near=std::min(Near,Y);
                }
                assert(Far<5.401 || Near>4.);
            }
            assert(Rim[0].Material==14 && Rim[1].Material==15 && Rim[2].Material==1);
            for (unsigned K=0;K<3;++K)
            {
                CheckNormals(Data[K]);
                assert(Rim[K].Vertices==Data[K].View(Rim[K].Material).Vertices);
                for (const auto& V:Data[K].Vertices)
                {
                    // Внутренняя бочка полностью за радиусом суппорта.
                    // Остальные части лежат снаружи его передней плоскости.
                    if (K==1)
                        assert(FactoryRim::Radius(V)*std::cos(WheelTrim::Builder::Circle/(2.*MatizRim::Segments))>BrakeR+.2);
                    else assert(V.Position[1]*Side>BrakeY+.1);
                }
            }
            if (Size==2 && !Samara) CheckCover<Model>(Data[2],Side);
            else assert(!Covered(Data[2],Side*12.,0.));
            std::vector<FRefinedSection> Reference;
            std::vector<FSection> Steel,Tyre;
            assert(FactoryRim::Split(Wheel.Parts.front(),Size,true,Reference,Steel,Tyre));
            // На спущенной шине обе закраины должны остаться над дорогой.
            // Сверяем предел просадки с измеренной геометрией данного диска.
            PosadkaTyres::Damage Flat;
            Flat.SetRim(Corner/2,Size);
            Flat.Air[Corner]=0.;
            const double Ground=28.08*(1.-Flat.Collapse(Corner));
            for (double Y:{7.525,-7.68})
            {
                const auto RadiusAt=[&](const FRefinedSection& Mesh)
                {
                    double R=0;
                    for (const auto& V:Mesh.Vertices)
                        if (std::abs(Side*V.Position[1]-Y)<.001) R=std::max(R,FactoryRim::Radius(V));
                    assert(R>19.);
                    return R;
                };
                // Геометрия борта стыкуется с шиной на том же радиусе,
                // что и штатный обод, с меньшим отклонением между хордами.
                const double Radius=RadiusAt(Data[1]);
                assert(std::abs(Radius-RadiusAt(Reference[1]))<.001);
                assert(std::abs(Radius-Flat.RimRadius[Corner/2])<.001);
                assert(Ground-Radius>.349);
            }
            for (int I=0;I<Holes;++I)
            {
                const double Pitch=WheelTrim::Builder::Circle/Holes;
                const auto Hit=[&](double Offset)
                {
                    const double Angle=(I+Offset)*Pitch;
                    // Маркер середины отверстия изменяется с диаметром обода.
                    FVertex P{{13.4f,0,0},{0,1,0},{0,0},{0,0,0,0}};
                    constexpr double D[]={3.,4.8,0.,2.4};
                    FactoryRim::Resize(P,18.9,D[Size]);
                    return Covered(Data[0],Side*P.Position[0]*std::cos(Angle),P.Position[0]*std::sin(Angle));
                };
                assert(!Hit(.5) && Hit(.04));
            }
            for (int I=0;I<4;++I)
            {
                const double Angle=WheelTrim::Builder::Circle*I/4-.4;
                constexpr double Scale=PosadkaLineup::WheelScale(Model);
                constexpr double Lug=Samara ? 4.9 : Lanos ? 5. : 5.715;
                const double X=Side*std::cos(Angle),Z=std::sin(Angle);
                assert(Covered(Data[2],X*Lug/Scale,Z*Lug/Scale));
                bool Center=false;
                for (const auto& V:Data[2].Vertices)
                    if (std::abs(V.Position[1]*Side-4.74)<.001 &&
                        std::abs(V.Position[0]*Scale-X*Lug)<.001 &&
                        std::abs(V.Position[2]*Scale-Z*Lug)<.001) Center=true;
                assert(Center);
            }
            if (!Output.empty() && Corner<2)
            {
                const auto Id=Samara ? PosadkaFactory::Samara(Corner,Size) : Model==PosadkaLineup::Matiz ? PosadkaFactory::Compact(Corner,Size) :
                    PosadkaFactory::Daewoo(!Lanos,Corner,Size);
                Write(Output/(Id+".p35"),Rim);
            }
        }
    }
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    const fs::path Output=Argc>2 ? Argv[2] : "";
    CheckRim<PosadkaLineup::Matiz>(Root,Output);
    CheckRim<PosadkaLineup::Tico>(Root,Output);
    CheckRim<PosadkaLineup::Lanos>(Root,Output);
    CheckRim<12>(Root,Output);
    CheckRim<13>(Root,{});
    std::cout<<"Daewoo and Samara steel: 80 wheels, 14/6 through vents, 4 lugs, 5/8/6 window covers, seats and brake clearance OK\n";
}
