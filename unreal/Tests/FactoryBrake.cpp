// c++ -std=c++20 -O2 unreal/Tests/FactoryBrake.cpp -o FactoryBrake
// FactoryBrake [unreal/Content/PosadkaData [папка ступиц [модель для проверки панели в Blender]]]
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaBake;
using Vec=Coachwork::V3;
using Index=std::uint32_t;
namespace fs=std::filesystem;
using Rig=std::array<FRefinedSection,4>;

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](Index V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(Index(Parts.size()));
    for(const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    Out.close();
    assert(Out);
}

std::array<double,3> Center(const std::string& World,const std::string& Wheel)
{
    auto I=World.find('"'+Wheel+'"');
    assert(I!=std::string::npos);
    I=World.find(R"("position")",I);
    assert(I!=std::string::npos);
    I=World.find('[',I);
    assert(I!=std::string::npos);
    std::array<double,3> Result{};
    const char* Cursor=World.c_str()+I+1;
    for (auto& X:Result)
    {
        char* Next=nullptr;
        X=std::strtod(Cursor,&Next);
        assert(Next!=Cursor && (*Next==',' || *Next==']'));
        Cursor=Next+1;
    }
    return Result;
}

// При любом угле поворота треугольник остаётся в том же диапазоне радиуса
// и вылета. Расстояние между этими прямоугольниками — нижняя граница
// зазора. Ближайшая точка хорды часто находится между её концами.
struct Sweep
{
    double Near=1.e6,Far=0.,Lo=1.e6,Hi=-1.e6;
    Sweep(const FSection& Part,Index I)
    {
        bool Left=false,Right=false;
        for(Index K=0;K<3;++K)
        {
            const auto A=Part.Vertex(Part.IndexAt(I+K)),B=Part.Vertex(Part.IndexAt(I+(K+1)%3));
            const double X=A.Position[0],Y=A.Position[1],Z=A.Position[2];
            const double DX=B.Position[0]-X,DZ=B.Position[2]-Z;
            const double Length=DX*DX+DZ*DZ;
            const double T=Length>0. ? std::clamp(-(X*DX+Z*DZ)/Length,0.,1.) : 0.;
            Near=std::min(Near,std::hypot(X+T*DX,Z+T*DZ));
            Far=std::max(Far,std::hypot(X,Z));
            Lo=std::min(Lo,Y);
            Hi=std::max(Hi,Y);
            Left|=X*DZ>Z*DX;
            Right|=X*DZ<Z*DX;
        }
        // В проекции поперёк оси треугольник может содержать начало координат.
        if (Left!=Right) Near=0.;
    }
    double Squared(const Sweep& B) const
    {
        const double R=std::max({0.,Near-B.Far,B.Near-Far});
        const double Y=std::max({0.,Lo-B.Hi,B.Lo-Hi});
        return R*R+Y*Y;
    }
};

double Clearance(const fs::path& Root,const std::string& Name,const FSection& Brake)
{
    std::ifstream In(Root/"meshes"/(Name+".p35"),std::ios::binary);
    assert(In);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    FRefinedSection Trim,Wheel[2],Barrel;
    assert(!Parse(Bytes,Parts) && WheelTrim::Bake(Name,Parts,Trim));
    assert(TyreFlex::StockWheelSections(Parts.at(0),Name.starts_with("klassik_"),Wheel));
    assert(RimBarrel::Close(Name,true,Wheel[0].View(1),Barrel));
    std::vector<Sweep> Rotor;
    for(Index I=0;I<Brake.NumIndices;I+=3) Rotor.emplace_back(Brake,I);
    double Distance2=1.e6;
    const auto Metal=Barrel.View(1);
    for(Index I=0;I<Metal.NumIndices;I+=3)
    {
        const Sweep Rim(Metal,I);
        for(const auto& R:Rotor) Distance2=std::min(Distance2,R.Squared(Rim));
    }
    return std::sqrt(Distance2);
}

void Inspect(const FRefinedSection& Brake,int Side,double Inset)
{
    constexpr Index Original=648*3;
    assert(Brake.Vertices.size()>Original && Brake.Indices.size()>Original);
    auto Point=[](const float* V){return Vec{V[0],V[1],V[2]};};
    Vec Center{};
    double Radius=0.;
    int Red=0;
    for(Index I=0;I<Brake.Vertices.size();++I)
    {
        const auto& V=Brake.Vertices[I];
        const auto P=Point(V.Position),N=Point(V.Normal);
        assert(std::abs(N.Dot(N)-1)<1.e-4 && Side*P.Y<0. && Side*P.Y>-6.16-Inset);
        assert(V.Color[3]==255 && V.UV[0]<=-12 && V.UV[1]<=-12);
        if (I>=Original) continue;
        if (V.Color[0]==93 && V.Color[1]==2 && V.Color[2]==3)
        {
            Center.X+=P.X; Center.Y+=P.Y; Center.Z+=P.Z; ++Red;
        }
        else Radius=std::max(Radius,std::hypot(P.X,P.Z));
    }
    assert(Red==1080 && std::abs(Center.X/Red+8.5*Side)<.0001 &&
           std::abs(Center.Y/Red+(3.4+Inset)*Side)<.0001 && std::abs(Center.Z/Red-7.2)<.0001);
    assert(std::abs(Radius-12.8)<.001);
    for(Index I=Original;I<Brake.Indices.size();I+=3)
    {
        const auto& A=Brake.Vertices.at(Brake.Indices[I]);
        const auto& B=Brake.Vertices.at(Brake.Indices[I+1]);
        const auto& C=Brake.Vertices.at(Brake.Indices[I+2]);
        const auto P=Point(A.Position),N=(Point(B.Position)-P).Cross(Point(C.Position)-P);
        assert(N.Dot(N)>1.e-9);
        for(const auto* V:{&A,&B,&C}) assert(N.Dot(Point(V->Normal))<0.);
    }
}

void Test(const fs::path& Root,const std::string& World,const std::string& Id,int Model,
          const fs::path& Output,bool Panel)
{
    std::ifstream In(Root/"panels"/(Id+"_0.p35"),std::ios::binary);
    assert(In);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    const auto Source=Parts;
    const auto& S=Source.at(1);
    Rig Hubs;
    FRefinedSection Body;
    assert(!FactoryBrake::Split(0,Parts,Body,Hubs));
    assert(!FactoryBrake::Split(7,Parts,Body,Hubs));
    assert(FactoryBrake::Split(Model,Parts,Body,Hubs));
    assert(Parts.size()==Source.size());
    for(std::size_t I=0;I<Parts.size();++I)
        if(I!=1) assert(Parts[I].Vertices==Source[I].Vertices && Parts[I].Indices==Source[I].Indices);
    assert(Parts[1].Material==1 && Parts[1].Vertices==Body.View(1).Vertices);
    constexpr const char* Ends[]={"fl","fr","rl","rr"};
    std::array<std::array<double,3>,4> Wheel{};
    const double Inset=Model==1 ? .65 : 1.25;
    double MinGap=1.e6;
    for(int K=0;K<4;++K)
    {
        Wheel[K]=Center(World,Id+"_wheel_"+Ends[K]);
        Inspect(Hubs[K],K%2 ? 1:-1,Inset);
        MinGap=std::min(MinGap,Clearance(Root,Id+"_wheel_"+Ends[K],Hubs[K].View(1)));
        if (!Output.empty()) Write(Output/(Id+"_brake_"+std::to_string(K)+".p35"),{Hubs[K].View(1)});
    }
    std::cout<<Id<<" full rotation clearance >= "<<MinGap*10.<<" mm\n";
    assert(MinGap>.25);
    // Обратная сборка в координатах world.json. Сверяем все углы всех
    // исходных граней, в том числе порядок, нормали, UV и цвет покрытия.
    // Проверяем изменённую глубину колокола отдельно от его плоского центра.
    Index Mount[4]{},Cone[4]{};
    Index Counts[5]{};
    for(Index I=0;I<S.NumIndices;++I)
    {
        const auto A=S.Vertex(S.IndexAt(I));
        int K=0;
        for(;K<4;++K)
        {
            const auto& C=Wheel[K];
            if (std::hypot(A.Position[0]-C[0],A.Position[2]-C[2])<17. &&
                std::abs(A.Position[1]-C[1])<12.) break;
        }
        const auto& Data=K==4 ? Body:Hubs[K];
        auto B=Data.Vertices.at(Data.Indices.at(Counts[K]++));
        if(K!=4)
        {
            const int Side=K%2 ? 1 : -1;
            const double X=A.Position[0]-Wheel[K][0],Z=A.Position[2]-Wheel[K][2];
            const double Depth=Side*(Wheel[K][1]-A.Position[1]);
            const bool Attached=std::hypot(X,Z)<5.81 && std::abs(Depth-1.2)<.00002;
            Mount[K]+=Attached;
            for(int J=0;J<3;++J)
            {
                const double Shift=J==1 && !Attached ? -Side*Inset : 0.;
                assert(std::abs(B.Position[J]+Wheel[K][J]-A.Position[J]-Shift)<.00002);
                B.Position[J]=A.Position[J];
            }
            if(std::hypot(X,Z)<6.01 && std::abs(A.Normal[1])>.10 && std::abs(A.Normal[1])<.12)
            {
                ++Cone[K];
                Vec N{B.Normal[0],B.Normal[1]*(1.+Inset/1.8),B.Normal[2]};
                const Vec Old{A.Normal[0],A.Normal[1],A.Normal[2]};
                assert(N.Dot(Old)/std::sqrt(N.Dot(N))>.99999);
                std::copy_n(A.Normal,3,B.Normal);
            }
        }
        assert(!std::memcmp(&A,&B,sizeof(FVertex)));
    }
    for(int K=0;K<4;++K) assert(Counts[K]==648*3 && Mount[K]==192 && Cone[K]==192);
    assert(Counts[4]==Body.Indices.size());
    assert(Body.Vertices.size()+4*648*3==S.NumVertices);
    // Неизвестный комплект и повторный вызов не публикуют частичный результат.
    FRefinedSection Empty;
    Rig Missing;
    assert(!FactoryBrake::Split(Model,Parts,Empty,Missing));
    assert(Empty.Vertices.empty() && Missing[0].Vertices.empty() && Parts[1].Vertices==Body.View(1).Vertices);
    std::vector<std::vector<FVertex>> Fitted;
    const auto Seats=Coachwork::SeatRails(Model,Parts,Fitted);
    assert(Seats==48 || Seats==72);
    std::vector<FRefinedSection> Refined;
    FRefinedSection Arches;
    assert(Arch::Fit(Model,Parts,Arches));
    assert(RefineBody(Parts,Refined,6.,Arch::Detail(Model)));
    assert(Coachwork::ShapeBody(Model,Refined));
    Coachwork::MarkGlass(Parts,Refined);
    if(Panel) Write(Output/(Id+"_0.p35"),Parts);
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    const fs::path Output=Argc>2 ? Argv[2] : "";
    if(!Output.empty()) fs::create_directories(Output);
    std::ifstream In(Root/"runtime/world.json");
    const std::string World(std::istreambuf_iterator<char>(In),{});
    int Model=0;
    for(const std::string Id:{"klassik","klin","torp","partner","granit","dps"})
        Test(Root,World,Id,++Model,Output,Argc>3 && Id==Argv[3]);
    std::cout<<"Factory brakes OK: 6 bodies, 24 hubs, 15552 triangles transferred\n";
}
