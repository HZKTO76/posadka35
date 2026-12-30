// c++ -std=c++20 -O2 Tests/StoryLens.cpp -o StoryLens
// ./StoryLens [Saved/PlateFit/lip/fleet/3 Saved/Fair/wheels]
#include "../Source/Posadka35/PosadkaStoryLens.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaWeather.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace
{
using namespace PosadkaStory;
using Point=PosadkaFleet::Point;
constexpr int Id=PosadkaLineup::Torp;
constexpr double Aspect=2.39;
struct Camera
{
    View V;
    double Yaw,Pitch,Half;
    explicit Camera(View A): V(A),Yaw(std::atan2(A.AimY-A.Y,A.AimX-A.X)),
        Pitch(std::atan2(A.AimZ-A.Z,std::hypot(A.AimY-A.Y,A.AimX-A.X))),
        Half(std::tan(A.Fov*std::numbers::pi/360.)) {}

    // Координаты относительно центра кадра. На краях ±1.
    double Edge(Point P) const
    {
        const double X=P.X-V.X,Y=P.Y-V.Y,Z=P.Z-V.Z;
        const double Along=X*std::cos(Yaw)+Y*std::sin(Yaw);
        const double Right=Y*std::cos(Yaw)-X*std::sin(Yaw);
        const double Up=Z*std::cos(Pitch)-Along*std::sin(Pitch);
        const double Depth=Along*std::cos(Pitch)+Z*std::sin(Pitch);
        if (!(Depth>10.)) throw std::runtime_error("near clip");
        return std::max(std::abs(Right),Aspect*std::abs(Up))/(Half*Depth);
    }
};

auto Fields(View V) { return std::array{V.X,V.Y,V.Z,V.AimX,V.AimY,V.AimZ,V.Fov}; }

void Check(Shot Plan)
{
    const auto Hub=PosadkaLineup::Hub(0,Id);
    const auto Seat=PosadkaLineup::Layout(Id).Driver;
    if (Fields(Frame(Plan,-1))!=Fields(Frame(Plan,0)) || Fields(Frame(Plan,2))!=Fields(Frame(Plan,1)))
        throw std::runtime_error("unbounded shot");
    for (int Hz : {30,60,120})
    {
        Camera Prev(Frame(Plan,0));
        double Peak=0.,Pan=0.,Edge=0.;
        for (int I=0;I<=4*Hz;++I)
        {
            const Camera C(Frame(Plan,double(I)/(4*Hz)));
            const auto& V=C.V;
            if (Fields(V)!=Fields(Frame(Plan,double(I*(120/Hz))/480.)))
                throw std::runtime_error("frame drift");
            // Только ответный план обходит автомобиль с правой стороны.
            const double Side=Plan==Shot::Witness ? -1.:1.;
            if (!(V.Y*Side < -100. && V.AimY*Side>V.Y*Side && V.Z>=25. && V.Fov==Prev.V.Fov &&
                  C.Half>.3 && C.Half<.5)) throw std::runtime_error("camera axis or lens");
            const auto Mark=[&](Point P){Edge=std::max(Edge,C.Edge(P));};
            if (Plan==Shot::Establish)
            {
                for (double Y : {-70.,70.})
                {
                    Mark({211,Y,45}); Mark({-193,Y,58}); Mark({-72,Y,139});
                    Mark({129,Y,0}); Mark({-117,Y,0});
                }
            }
            if (Plan==Shot::Wheel)
                for (double Z : {-28.48,28.48}) Mark({Hub.X,Hub.Y,Hub.Z+Z});
            if (Plan==Shot::Driver || Plan==Shot::Witness)
            {
                // Поза hero.gait при Steer=0. Уровень глаз и линия плеч.
                Mark({Seat.X+1,Side*(Seat.Y-3),Seat.Z+94.5});
                Mark({Seat.X-5,Side*Seat.Y,Seat.Z+105.5});
                Mark({Seat.X-7,Side*(Seat.Y-16),Seat.Z+71.5});
            }
            if (Plan==Shot::Rear)
            {
                Mark({-187,-51,70}); Mark({-194,26,70}); Mark({-186,-36,95});
            }
            const double Speed=Hz*std::hypot(V.X-Prev.V.X,V.Y-Prev.V.Y,V.Z-Prev.V.Z);
            const double Rate=Hz*std::hypot(C.Yaw-Prev.Yaw,C.Pitch-Prev.Pitch);
            if ((I==1 || I==4*Hz) && Speed>.1) throw std::runtime_error("abrupt cut");
            Peak=std::max(Peak,Speed);
            Pan=std::max(Pan,Rate*180./std::numbers::pi);
            Prev=C;
        }
        std::cout<<int(Plan)<<','<<Hz<<','<<Peak<<','<<Pan<<','<<Edge<<'\n';
        if (!(Peak>1. && Peak<40. && Pan<8. && Edge<.94)) throw std::runtime_error("dolly or frame");
    }
}

// Дополнительная проверка на выгрузке 15 панелей и шинах штатной 2114.
void Meshes(const std::filesystem::path& Panels,const std::filesystem::path& Wheels)
{
    double All=0.,Wheel=0.,Rear=0.;
    const auto Scan=[&](const std::filesystem::path& File,int Panel,int Corner)
    {
        std::ifstream In(File,std::ios::binary);
        const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
        std::vector<PosadkaBake::FSection> Sections;
        if (const char* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(File.string()+Error);
        for (int K=0;K<=16;++K)
        {
            const Camera A(Frame(Shot::Establish,K/16.)),B(Frame(Shot::Wheel,K/16.)),C(Frame(Shot::Rear,K/16.));
            for (auto& S : Sections) for (unsigned J=0;J<S.NumVertices;++J)
            {
                const auto V=S.Vertex(J);
                Point P{V.Position[0],V.Position[1],V.Position[2]};
                if (Corner>=0)
                {
                    const auto H=PosadkaLineup::Hub(Corner,Id);
                    P={P.X+H.X,P.Y*PosadkaLineup::WheelWidthScale(Id)+H.Y,P.Z+H.Z};
                    if (Corner==0) Wheel=std::max(Wheel,B.Edge(P));
                }
                if ((Panel==0 && S.Material==4 && P.Y<0.) || (Panel==14 && S.Material==18))
                    Rear=std::max(Rear,C.Edge(P));
                All=std::max(All,A.Edge(P));
            }
        }
    };
    for (int I=0;I<15;++I) Scan(Panels/("torp_"+std::to_string(I)+".p35"),I,-1);
    for (int I=0;I<4;++I) Scan(Wheels/(I%2 ? "stock_samara_tyre_r.p35":"stock_samara_tyre_l.p35"),-1,I);
    std::cerr<<"P35M edge (whole, tyre, lamp+plate): "<<All<<' '<<Wheel<<' '<<Rear<<'\n';
    if (!(All>0. && Wheel>0. && Rear>0. && std::max({All,Wheel,Rear})<.94))
        throw std::runtime_error("mesh frame");
}
}

int main(int argc,char** argv)
try
{
    if (argc!=1 && argc!=3) return 2;
    for (int Hour=0;Hour<24;++Hour)
    {
        const float Dry=FillLumens(PosadkaWeather::Sample(Hour,0.).SunLux);
        const float Wet=FillLumens(PosadkaWeather::Sample(Hour,1.).SunLux);
        if (!(Wet>=2.4f && Dry>=Wet && Dry<523.f && (Hour!=0 || Dry==2.4f)))
            throw std::runtime_error("unexpected cabin fill");
    }
    std::cout<<"shot,hz,peak_cm_s,peak_deg_s,max_edge\n";
    for (auto S : {Shot::Establish,Shot::Wheel,Shot::Driver,Shot::Rear,Shot::Witness}) Check(S);
    if (argc==3) Meshes(argv[1],argv[2]);
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
