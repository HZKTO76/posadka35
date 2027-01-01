// From unreal/ after Prepare. PhoneMacro DATA UTUG OUT hero|utug before|after.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"

int main(int argc,char** argv)
try
{
    using namespace PosadkaStory;
    if (argc!=6) return 2;
    const bool U=std::string_view(argv[4])=="utug";
    if (!U && std::string_view(argv[4])!="hero") return 2;
    Model Rig;
    Load(Rig,fs::path(argv[1+int(U)])/"runtime"/(U ? "utug.rig":"hero.rig"));
    if (PosadkaUtug::IsWitness(Rig)!=U) return 3;
    if (!U && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!PosadkaOral::Fit(Rig,U)) return 5;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Campaign Scene;
    Scene.Place=Stop::Square;
    Scene.Mode=Phase::Scene;
    Scene.Lead=U ? Hero::Tsarev:Hero::Utyug;
    Scene.Caught=true;
    Scene.Time=.85;
    auto F=PosadkaPassenger::ShowPrint(U,float(Scene.Time));
    if (std::string_view(argv[5])=="before") F.Middle=F.Ring=0;
    else if (std::string_view(argv[5])!="after") return 2;
    Save(argv[3],Gait,Rig,&F,float(Scene.Time),Scene);
    std::cout<<std::setprecision(9)<<F.X<<' '<<F.Y<<' '<<F.Z<<' '<<F.Yaw<<'\n';
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
