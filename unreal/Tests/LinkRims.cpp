// Вращаем тягу в систему обода, сохраняя неизменные сетки колеса и шины.
#include "HalfshaftRig.h"
#include "WheelProfile.h"
#include <iostream>
#include <limits>

namespace
{
using namespace PosadkaHalfshaft;
using ReleaseMesh::PanelMesh;
namespace fs=std::filesystem;
using HalfshaftRig::Degree;

void Project(PanelMesh& Local,const Mesh& Part,const Frame& F,double Spin)
{
    const double C=std::cos(Spin),S=std::sin(Spin);
    const Vec X=F.X*(1./F.X.Dot(F.X)),Y=F.Y*(1./F.Y.Dot(F.Y)),Z=F.Z*(1./F.Z.Dot(F.Z));
    std::vector<ReleaseMesh::Point> Points;
    Points.reserve(Part.Vertices.size());
    for (const auto& V:Part.Vertices)
    {
        const auto D=V.Position-F.Origin;
        Points.push_back({C*D.Dot(X)-S*D.Dot(Z),D.Dot(Y),S*D.Dot(X)+C*D.Dot(Z)});
    }
    HalfshaftRig::Part(Local,Part,Points,0,Part.Indices.size());
}

using Envelope=std::array<double,50*WheelProfile::Resolution>;
void Extend(Envelope& Out,const PanelMesh& M,int Sign,bool Wheel)
{
    for (auto Face:M.Faces)
    {
        WheelProfile::Polygon T;
        for (auto J:Face)
        {
            const auto P=M.Rest[J];
            T.V[T.N++]={P.X,P.Y*Sign,P.Z};
        }
        WheelProfile::Add(Out,T,Wheel);
    }
}

// Нижняя оценка вдоль оси при совпадении радиуса. Вращение вокруг оси Y
// оставляет эту границу неизменной. Учитываем масштаб ширины ступицы.
double Gap(const Envelope& Wheel,const Envelope& Link,double Scale)
{
    double Best=WheelProfile::Big;
    for (std::size_t J=0;J<Wheel.size();++J)
        if (Wheel[J]!=WheelProfile::Big && Link[J]!=WheelProfile::Big)
            Best=std::min(Best,Wheel[J]+Link[J]);
    if (Best==WheelProfile::Big) return std::numeric_limits<double>::infinity();
    return 10.*Scale*Best;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=2) return 2;
    int Failed=0,Total=0;
    std::cout<<"id,corner,yaw_deg,z_cm,tilt_deg,spin_rad,rim,tyre,rim_axial_mm,tyre_axial_mm\n";
    for (int Id:{20,22}) for (int I=0;I<4;++I)
    {
        if (!Enabled(Id,I)) continue;
        const auto Dir=fs::path(argv[1]);
        const std::string Kind=Id==20 ? "stock_m150_" : "stock_tico_";
        const std::string SideName=I%2 ? "_r.p35" : "_l.p35";
        PanelMesh Rim,Tyre,Local;
        Rim.Load(Dir/(Kind+"rim2"+SideName)); Rim.Update(nullptr,{});
        Tyre.Load(Dir/(Kind+"tyre"+SideName)); Tyre.Update(nullptr,{});
        Envelope Steel,Rubber,Moving;
        Steel.fill(WheelProfile::Big);
        Rubber.fill(WheelProfile::Big);
        Extend(Steel,Rim,Side(I),true);
        Extend(Rubber,Tyre,Side(I),true);
        Mesh M;
        PosadkaDrive::State Drive;
        Drive.Spec=PosadkaLineup::Cars[Id].Spec;Drive.Steer=.74;
        const double Limit=Drive.WheelAngle(.01*std::abs(PosadkaDamage::StockHub(Id,I).Y));
        const int Turns=I<2 ? 10 : 0;
        for (int J=-Turns;J<=Turns;++J) for (double Z:{-12.5,-9.,-6.,-3.,0.,3.,6.,8.5})
        for (int Tilt:{0,-5,5})
        {
            const auto F=HalfshaftRig::Steer(Id,I,Limit*J/(Degree*10.),Z,Tilt);
            if (!Build(Id,I,F,M)) throw std::runtime_error("lost link");
            Project(Local,M,F,0.);
            Moving.fill(WheelProfile::Big);
            Extend(Moving,Local,Side(I),false);
            const double DS=Gap(Steel,Moving,F.Y.Length()),DT=Gap(Rubber,Moving,F.Y.Length());
            for (double A:{0.,.413})
            {
                if (A!=0.) Project(Local,M,F,A);
                const auto R=Local.Count(Rim),T=Local.Count(Tyre);
                std::cout<<Id<<','<<I<<','<<Limit*J/(Degree*10.)<<','<<Z<<','<<Tilt<<','<<A<<','<<R<<','<<T<<','<<DS<<','<<DT<<'\n';
                ++Total;
                Failed+=R+T>0 || DS<=0. || DT<=0.;
            }
        }
    }
    std::cerr<<Total<<" poses, "<<Failed<<" failed\n";
    return Failed!=0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
