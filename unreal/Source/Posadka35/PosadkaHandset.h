// Телефон пассажира в сантиметрах. Камеры смотрят по +X, Y вправо, Z вверх.
// Один набор вершин для компонента UE и контрольного P35M.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <numbers>
#include <vector>

class USceneComponent;
class UProceduralMeshComponent;

namespace PosadkaStory
{
UProceduralMeshComponent* MakeHandset(USceneComponent* Parent);

namespace Handset
{
inline constexpr double LensX=.412,LensY=-6.,LensZ=2.19;
inline constexpr double SecondZ=.75,FlashZ=-.36;

struct Vertex
{
    float Position[3],Normal[3],UV[2];
    std::uint8_t Color[4];
};
struct Finish
{
    unsigned RGB;
    float Rough,Metal;
    bool operator==(const Finish&) const=default;
};
inline constexpr Finish Screen{0x010204,.085f,0.f},Mask{0x010101,.17f,0.f},
    Gasket{0x030304,.66f,0.f},Rubber{0x050506,.55f,0.f},Cover{0x090a0c,.42f,.05f},
    Gunmetal{0x222930,.30f,.78f},Edge{0x697479,.21f,.86f},Black{0x07080a,.36f,.51f},
    Coating{0x040917,.115f,.22f},Iris{0x020406,.18f,.10f},Pupil{0x010103,.075f,.02f},
    Diffuser{0xbdbcae,.24f,0.f},Phosphor{0xf2d495,.23f,0.f},Reflector{0xf7faff,.12f,.15f},
    Enamel{0x020203,.095f,.12f};

struct Point { double X,Y,Z; };
enum class Axis { Back,Face,Top,Bottom };
struct Section
{
    double Depth,Radius,Tilt; // угол нормали от боковины к торцу, градусы
    Finish Surface;
};

struct Mesh
{
    using Index=std::uint32_t;
    std::vector<Vertex> Vertices;
    std::vector<Index> Indices;

    void Add(Point P,Point N,Finish F)
    {
        Vertices.push_back({{float(P.X),float(P.Y),float(P.Z)},
            {float(N.X),float(N.Y),float(N.Z)}, {-12.f-F.Rough,-12.f-F.Metal},
            {std::uint8_t(F.RGB>>16),std::uint8_t(F.RGB>>8),std::uint8_t(F.RGB),255}});
    }

    // Параллельные контуры с постоянной длиной прямых участков.
    // При U=V=0 получаем тело вращения. У соседних граней с разной
    // отделкой совпадают координаты и нормали, но раздельны цвет и UV.
    void Part(Point Centre,Axis Along,double U,double V,int Steps,std::initializer_list<Section> Profile)
    {
        const auto Rotate=[&](double D,double Y,double Z)->Point
        {
            if (Along==Axis::Face) return {-D,Y,-Z};
            if (Along==Axis::Top) return {-Z,Y,D};
            if (Along==Axis::Bottom) return {Z,Y,-D};
            return {D,Y,Z};
        };
        const auto Place=[&](Point P,Point N,Finish F)
        {
            Add({Centre.X+P.X,Centre.Y+P.Y,Centre.Z+P.Z},N,F);
        };
        const Index Count=4*Steps+(U>0. ? 2:0)+(V>0. ? 2:0);
        const auto Ring=[&](Section P,Finish F)
        {
            const auto Start=Index(Vertices.size());
            const double B=P.Tilt*std::numbers::pi/180.;
            for (int K=0;K<4;++K)
            {
                const double Y=K==0 || K==3 ? U:-U,Z=K<2 ? V:-V;
                const bool Straight=(K%2 ? V:U)>0.;
                for (int I=0;I<Steps+int(Straight);++I)
                {
                    const double A=(K+double(I)/Steps)*std::numbers::pi*.5;
                    const double C=std::cos(A),S=std::sin(A);
                    Place(Rotate(P.Depth,Y+P.Radius*C,Z+P.Radius*S),
                        Rotate(std::sin(B),C*std::cos(B),S*std::cos(B)),F);
                }
            }
            return Start;
        };
        const auto Cap=[&](Section P,Index Start,int Side)
        {
            const auto CentreIndex=Index(Vertices.size());
            Place(Rotate(P.Depth,0.,0.),Rotate(Side,0.,0.),P.Surface);
            for (Index I=0;I<Count;++I)
            {
                const Index A=Start+I,B=Start+(I+1)%Count;
                Indices.insert(Indices.end(),{CentreIndex,Side>0 ? B:A,Side>0 ? A:B});
            }
        };
        const auto* Row=Profile.begin();
        Index A=Ring(*Row,Row->Surface);
        Cap(*Row,A,-1);
        for (++Row;Row!=Profile.end();++Row)
        {
            if (Row->Surface!=(Row-1)->Surface) A=Ring(*(Row-1),Row->Surface);
            const auto B=Ring(*Row,Row->Surface);
            for (Index I=0;I<Count;++I)
            {
                const auto J=(I+1)%Count;
                Indices.insert(Indices.end(),{A+I,B+J,A+J,A+I,B+I,B+J});
            }
            A=B;
        }
        Cap(*(Row-1),A,1);
    }
};

// Наш знак «35» из двух полированных штрихов со скруглёнными плечами.
// У вертикального телефона верх цифр обращён к короткому торцу с камерами.
// После поворота он направлен к −Y, строка идёт вдоль −Z.
inline void Emblem(Mesh& M,bool Five)
{
    struct Pen { double X,Y,C,S; };
    std::vector<Pen> Stroke;
    const auto Arc=[&](double X,double Y,double Radius,int From,int To)
    {
        const int Sign=From<To ? 1:-1;
        for (int A=From;;A+=15*Sign)
        {
            const double Angle=A*std::numbers::pi/180.;
            const double C=std::cos(Angle),S=std::sin(Angle);
            Stroke.push_back({X+Radius*C,Y+Radius*S,-Sign*S,Sign*C});
            if (A==To) break;
        }
    };
    if (Five)
    {
        Stroke.push_back({.31,.62,-1.,0.});
        Arc(-.175,.49,.13,90,180);
        Arc(-.175,.13,.13,180,270);
        Arc(.005,-.31,.31,90,-90);
    }
    else
    {
        Stroke.push_back({-.33,.62,1.,0.});
        Arc(.04,.37,.25,90,-90);
        Stroke.pop_back(); // точка сопряжения общая
        Arc(.04,0.,.12,90,270);
        Stroke.pop_back();
        Arc(.04,-.37,.25,90,-90);
    }
    Stroke.push_back({-.33,-.62,-1.,0.});
    struct PointOnEdge { double Depth,U,NX,NU; };
    constexpr double K=.7071067811865476;
    constexpr PointOnEdge EdgeShape[]={
        {.28,-.08,-K,-K},{.29,-.08,0.,-1.},{.300,-.074,K,-K},{.303,-.065,1.,0.},
        {.303,.065,1.,0.},{.300,.074,K,K},{.29,.08,0.,1.},{.28,.08,-K,K}};
    constexpr unsigned Count=std::size(EdgeShape);
    Mesh::Index Previous=0;
    for (std::size_t I=0;I<Stroke.size();++I)
    {
        const auto [X,Y,C,S]=Stroke[I];
        const auto Ring=Mesh::Index(M.Vertices.size());
        for (const auto& E:EdgeShape)
        {
            const Point P{E.Depth,-1.86-Y-E.U*C,(Five ? -.48:.48)-X+E.U*S};
            M.Add(P,{E.NX,-C*E.NU,S*E.NU},Enamel);
        }
        if (I)
            for (unsigned J=0;J<Count;++J)
            {
                const auto A=Ring+J,B=Ring+(J+1)%Count;
                M.Indices.insert(M.Indices.end(),{Previous+J,B,Previous+(J+1)%Count,Previous+J,A,B});
            }
        Previous=Ring;
        if (I==0 || I+1==Stroke.size())
        {
            const auto End=Mesh::Index(M.Vertices.size());
            const Point N{0.,I ? -S:S,I ? -C:C};
            for (unsigned J=0;J<Count;++J)
            {
                const auto& P=M.Vertices[Ring+J].Position;
                M.Add({P[0],P[1],P[2]},N,Enamel);
            }
            M.Add({.291,-1.86-Y,(Five ? -.48:.48)-X},N,Enamel);
            for (unsigned J=0;J<Count;++J)
            {
                const auto A=End+J,B=End+(J+1)%Count;
                M.Indices.insert(M.Indices.end(),{End+Count,I ? B:A,I ? A:B});
            }
        }
    }
}

inline Mesh Build()
{
    Mesh M;
    // Стекло, чёрная рамка под ним, защитный бортик и утопленная спинка.
    M.Part({},Axis::Back,6.52,2.615,10,{
        {-.410,.580,-90,Screen},{-.410,.675,-90,Mask},{-.405,.727,-76,Mask},
        {-.398,.748,-82,Gasket},{-.418,.775,-110,Rubber},{-.425,.807,-90,Rubber},
        {-.416,.865,-70,Rubber},{-.389,.920,-48,Rubber},{-.345,.961,-28,Rubber},
        {-.284,.980,0,Rubber},{.140,.980,0,Rubber},{.207,.963,28,Rubber},
        {.258,.919,56,Rubber},{.286,.868,78,Rubber},{.294,.803,90,Rubber},
        {.294,.768,95,Gasket},{.285,.740,95,Gasket},{.285,.710,90,Cover}});
    Emblem(M,false);
    Emblem(M,true);
    // Вертикальный блок оптики в верхнем правом углу кадра.
    constexpr double Pitch=LensZ-SecondZ;
    M.Part({0.,LensY,LensZ-Pitch*.5},Axis::Back,0.,Pitch*.5,8,{
        {.280,.667,-90,Gasket},{.290,.679,0,Gasket},{.308,.672,42,Gunmetal},
        {.330,.643,66,Gunmetal},{.334,.612,90,Edge},{.334,.600,90,Black}});
    for (double Z:{LensZ,SecondZ})
    {
        // Между торцом обоймы и асферическим стеклом есть углубление.
        M.Part({0.,LensY,Z},Axis::Back,0.,0.,8,{
            {.329,.542,-90,Gasket},{.341,.559,0,Gasket},{.387,.559,0,Gunmetal},
            {.412,.550,45,Edge},{.425,.528,90,Edge},{.425,.478,90,Black},
            {.414,.460,142,Black},{.390,.453,168,Black},{.385,.420,95,Mask},
            {.391,.366,82,Coating},{.401,.316,81,Coating},{.406,.248,86,Iris},
            {.409,.196,88,Iris},{LensX,.133,90,Pupil}});
    }
    M.Part({0.,LensY,FlashZ},Axis::Back,0.,0.,6,{
        {.282,.252,-90,Gasket},{.301,.266,0,Black},{.322,.256,55,Gunmetal},
        {.331,.233,90,Edge},{.331,.198,90,Mask},{.340,.165,80,Diffuser},
        {.341,.156,90,Diffuser}});
    // Двухтоновая вспышка. Под тёплым диодом светлая выпуклая линза.
    for (int Sign:{-1,1})
        M.Part({0.,LensY,FlashZ+Sign*.078},Axis::Back,0.,0.,4,{
            {.338,.062,-90,Diffuser},{.345,.071,0,Diffuser},
            {.356,.057,75,Diffuser},{.359,.048,90,Sign>0 ? Phosphor:Reflector}});
    // Раздельная качель громкости сверху и утопленная в манжету
    // клавиша блокировки снизу. Все три имеют скруглённые торцы.
    for (int I:{0,1,2})
        M.Part({-.055,I==2 ? -2.66 : -3.96+I*1.36,0.},I==2 ? Axis::Bottom:Axis::Top,
            I==2 ? .73:.395,0.,4,{
                {3.590,.158,-90,Gasket},{3.604,.166,0,Gasket},{3.616,.158,78,Gasket},
                {3.616,.135,90,Gasket},{3.642,.114,50,Gunmetal},{3.65,.095,90,Gunmetal}});
    // Фронтальная камера у короткого края и сетка разговорного динамика.
    M.Part({0.,-6.84,0.},Axis::Face,0.,0.,5,{
        {.408,.134,-90,Mask},{.416,.145,16,Mask},{.42,.108,90,Black},
        {.422,.076,90,Coating},{.423,.052,90,Pupil}});
    M.Part({0.,-7.157,0.},Axis::Face,0.,.50,4,{
        {.408,.033,-90,Black},{.414,.040,0,Black},{.418,.031,90,Gunmetal},
        {.418,.022,90,Mask}});
    return M;
}
}

// Section 0 is immutable. Section 1 may only change vertices on a fixed topology.
void UploadProp(UProceduralMeshComponent* Mesh,int Section,const Handset::Mesh& Model,bool bCreate);
UProceduralMeshComponent* MakeProp(USceneComponent* Parent,const Handset::Mesh& Model,const Handset::Mesh* Moving);
}
