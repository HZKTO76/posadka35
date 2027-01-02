#include "PosadkaSillSeat.h"
#include "PosadkaDoorSwing.h"
#include "PosadkaDoorwayPose.h"
#include "PosadkaDoorway.h"
#include "PosadkaFooting.h"
#include "PosadkaPanels.h"
#include "PosadkaUtug.h"
#include "WardExport.h"
#include <iostream>
#include <sstream>
#include <iterator>
#include <string_view>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace
{
namespace D=PosadkaDoorway;
namespace R=PosadkaRig;
template<class T> void Load(T& M,const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    if (!File || !M.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}
}
int main(int argc,char** argv)
{
    if (argc==2 && std::string_view(argv[1])=="--clock")
    {
        std::cout << D::Action::Interior << ' ' << D::Action::Crossing;
        return 0;
    }
    if ((argc==3 || argc==4) && std::string_view(argv[1])=="--lens")
    {
        const auto Lens=PosadkaSill::CabinShot::At(std::stof(argv[2]),argc==4 ? std::stod(argv[3]):0.);
        for (auto V:{Lens.Eye,Lens.Aim}) std::cout << V.X << ' ' << V.Y << ' ' << V.Z << ' ';
        std::cout << Lens.Fov;
        return 0;
    }
    if (argc==2 && std::string_view(argv[1])=="--wheel")
    {
        const auto A=PosadkaFleet::Cabin(0).Pivot;
        const auto P=PosadkaLineup::Layout(PosadkaLineup::Torp).Pivot;
        std::cout << A.X << ' ' << A.Y << ' ' << A.Z << ' ' << P.X << ' ' << P.Y << ' ' << P.Z;
        return 0;
    }
    if (argc<5 || argc>8) return 1;
    const double Steer=argc>7 ? std::stod(argv[7]):0.;
    if (!std::isfinite(Steer) || std::abs(Steer)>.74) return 2;
    const int Hz=argc>5 ? std::stoi(argv[5]):20;
    if (Hz<1 || Hz>240) return 2;
    const bool Right=argc>6 && std::string_view(argv[6])=="right";
    const bool Old=argc>6 && std::string_view(argv[6])=="before";
    const float Side=Right ? 1.f:-1.f;
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    const bool Partner=std::string_view(argv[3])=="utug";
    PosadkaGait::Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    R::Model Hero;
    Load(Hero,std::filesystem::path(argv[Partner?2:1])/(Partner?"runtime/utug.rig":"runtime/hero.rig"));
    assert(PosadkaUtug::IsWitness(Hero)==Partner);
    const auto Profile=PosadkaPanels::Profile(3,3);
    auto Axis=D::Hinge::From(Right ? 9:8,PosadkaPanels::Cut[Profile]);
    Axis.Wide=!Old;
    const auto M=D::Locate(3,8,148.5*Side);
    std::stringstream Frames(argv[4]);
    std::string Key;
    while (std::getline(Frames,Key,','))
    {
        const int I=std::stoi(Key);
        if (I<0 || I>Hz*(Old ? D::Action::Swing:D::Action::Crossing)) return 2;
        const float T=float(I)/Hz;
        D::Action Boarding{D::Phase::Approach,D::Action::Reach+T,Right ? 2u:1u,!Old};
        const auto Fraction=D::Action::Ease(Boarding.Stroke());
        const auto Mark=Axis.Turn({M.X,M.Y,M.Z},Fraction);
        const double Rad=Axis.Degrees(Fraction)*D::Hinge::Radians;
        const auto Origin=Axis.Turn({},Fraction);
        const double Panel[]={Origin.X,Origin.Y,Axis.Degrees(Fraction)};
        D::Pose Door;
        // A sampled frame may not be the first in the swing. Latch
        // the reaching arm at the closed handle just as the walker does.
        Door.Track(1.f,{float(148.5*Side-M.Y)*.01f,float(M.Z)*.01f,float(M.X-8.)*.01f},true,1.f/Hz);
        Door.Track(1.f,{float(148.5*Side-Mark.Y)*.01f,float(Mark.Z)*.01f,float(Mark.X-8.)*.01f},true,1.f/Hz,
            {Side*float(std::cos(Rad)),0,Side*float(std::sin(Rad))});
        auto Layer=PosadkaDuoPose::State{}.Frame(1.+T,Partner,false);
        Door.Look(Layer);
        std::array<float,27*12> Matrices{};
        auto* B=Matrices.data();
        G.Sample(1.+T,0,0,0,0,0,2.f,B,&Layer.Posture);
        PosadkaFooting::Align(Hero,B,0,0,0);
        Door.Hand(B);
        PosadkaSill::Frame S{float(Boarding.Across()),Right,{Side*1.485f,0,-.08f}};
        S.Steer=Steer;
        PosadkaSill::Settle Seat(S);
        if (Seat.Inside()) Seat.Eyes(Layer);
        Layer.Gaze(Hero,B,Seat.Inside() ? Seat.Key():2.f);
        Seat.Apply(G,B,Partner);
        for (int J=0;J<25;++J)
        {
            const auto Pose=PosadkaReunion::Gesture::Get(B,J);
            for (const auto V:{R::Vec{1,0,0},R::Vec{0,1,0},R::Vec{0,0,1}})
                assert(std::abs(Pose.Rotate(V).Size2()-1.f)<.0002f);
            if (!J) continue;
            const auto Parent=PosadkaReunion::Gesture::Get(B,G.ParentOf(J));
            const auto Base=G.BindPoint<R::Vec>(J);
            assert((Pose.Point(Base)+Parent.Point(Base)*(-1)).Size2()<1.e-10f);
        }
        std::cout.write(reinterpret_cast<const char*>(Panel),sizeof(Panel));
        WardStream(std::cout,Hero,Matrices,{},Layer.Closed,Partner,false,
            [&](const auto& V,auto& P,auto& N){Seat.Shape(V,P,N);});
    }
    return !std::cout;
}
