// Из unreal/ — c++ -std=c++20 -O3 Tests/WheelSweep.cpp -o sweep
// ./sweep Content/PosadkaData/runtime Saved/PlateFit/lip/fleet Saved/Fair/wheels Saved/Fair/brakes [--folds] [--baseline]
// ВАЗ-2114, удар в столб. Поворот меняем на одной и той же позе кузова.
// Это тест зазора на ровной опоре, без крена, вращения качения и спуска.
#include "BumperTrials.h"
#include "HubAssembly.h"
#include <iomanip>
#include <iostream>

namespace
{
using namespace ReleaseMesh;
constexpr int Id=PosadkaLineup::Torp;

// Установившийся A/D без бокового скольжения для сравнения с сеткой.
// Приравниваем продольную скорость до удара к скорости испытания.
// Переносим только состояние руля, чтобы удержать U и V=0.
std::array<double,2> Steering(double U,int Key)
{
    using namespace PosadkaDrive;
    Contact W[4]{};
    for (int I=0;I<4;++I)
    {
        const auto P=PosadkaLineup::Hub(I,Id);
        W[I]={P.X*.01,P.Y*.01,0.,true};
    }
    const Road Flat(W,0.,0.);
    State Car;
    Car.Spec=PosadkaLineup::Cars[Id].Spec;
    Car.HalfTrack=W[1].Y;
    Car.RearHalfTrack=W[3].Y;
    Car.Vx=U;
    Controls Input;
    Input.Steering=Key;
    double Change=0.;
    for (int I=0;I<600;++I)
    {
        auto Step=Car;
        double Z=0.;
        Step.Advance(Input,Flat,Z);
        Change=Step.Steer-Car.Steer;
        Car.Steer=Step.Steer;
    }
    const double L=Car.WheelAngle(W[0].Y),R=Car.WheelAngle(W[1].Y);
    if (!(std::abs(Change)<1.e-14 && Key*L>0. && Key*R>0.)) throw std::runtime_error("steering");
    return {L,R};
}

HubAssembly::Masks Branches(const fs::path& Root,const Collection& Meshes)
{
    HubAssembly::Masks Result;
    for (int K:{0,2,4,8,9,10,11})
    {
        const auto Data=Read(Root/("torp_"+std::to_string(K)+".p35"));
        std::vector<PosadkaBake::FSection> Sections;
        if (auto Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
        for (const auto& S:Sections)
            for (unsigned J=0;J<S.NumVertices;++J)
                Result[K].push_back(S.Material==20 || ((S.Material==18 || S.Material==1) && S.Vertex(J).Color[3]>=128));
        if (Result[K].size()!=Meshes[K].Rest.size()) throw std::runtime_error("vertex mask");
    }
    return Result;
}
}

int main(int Argc,char** Argv)
try
{
    using namespace ReleaseMesh;
    if (Argc<5 || Argc>7) return 2;
    bool Folds=false,Before=false;
    for (int I=5;I<Argc;++I)
        if (std::string(Argv[I])=="--folds" && !Folds) Folds=true;
        else if (std::string(Argv[I])=="--baseline" && !Before) Before=true;
        else return 2;
    const auto Root=fs::path(Argv[2])/std::to_string(Id);
    const auto World=FromPanels(Root,"torp");
    Collection Meshes;
    Load(Meshes,Root,"torp");
    const auto Metal=Branches(Root,Meshes);
    HubAssembly::Assembly Wheels[2];
    for (int N=0;N<2;++N) Wheels[N].ReadMeshes(Argv[3],Argv[4],Id,N);
    Bodies Car;
    if (!Car.Load(Id,Read(fs::path(Argv[1])/"torp.soft")) || !Car.Select(Id,Id)) throw std::runtime_error("body");
    auto& Rack=Car.Panels();
    Field Core,Scratch;
    bool Good=true;
    std::cout<<std::setprecision(16)<<"mps,side,folds,tick,corner,case,angle_rad,x_cm,y_cm,toe_rad,bumper,wing,"
        "tyre,rim,brake,body,cover,arch,door,other\n";
    for (double Speed:{13.,19.4,25.}) for (int Side:{-1,1})
    {
        BumperTrials::Hit(Car,Id,Side,Speed,true);
        const auto Left=Steering(Speed,-1),Right=Steering(Speed,1);
        for (int Tick=0;Tick<=120;++Tick)
        {
            if (Tick)
            {
                Car.Shell().Step(PosadkaDrive::StepTime);
                Rack.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
                if (!Car.Refresh()) throw std::runtime_error("field");
            }
            HubAssembly::Place(Car,Meshes,{},Tick,Folds,Core,Scratch,Metal);
            for (int N=0;N<2;++N)
            {
                const auto H=HubTyre::Centre(Id,N);
                const auto D=Car.AtStrut(N,PosadkaDamage::StrutSite(N,H));
                const auto C=H+Point{D.Shift.X,D.Shift.Y,0.};
                const auto Check=[&](double Angle,char Kind)
                {
                    const auto Count=Wheels[N].Measure(C,D.Toe+Angle,Meshes);
                    unsigned Totals[3]{};
                    for (const auto& Hits:Count)
                        for (int I=0;I<3;++I) Totals[I]+=Hits[I];
                    const auto P=[&](int K) { return Count[K][0]+Count[K][1]+Count[K][2]; };
                    const auto Body=P(0)+P(4),Arch=P(8)+P(9),Door=P(10)+P(11);
                    const auto Sum=Totals[0]+Totals[1]+Totals[2];
                    Good&=Sum==0;
                    std::cout<<Speed<<','<<Side<<','<<Folds<<','<<Tick<<','<<N<<','<<Kind<<','<<Angle<<','
                             <<C.X<<','<<C.Y<<','<<D.Toe<<','<<Meshes[2].Mode<<','<<Meshes[8+N].Mode<<','
                             <<Totals[0]<<','<<Totals[1]<<','<<Totals[2]<<','<<Body<<','<<P(2)<<','<<Arch<<','
                             <<Door<<','<<Sum-Body-P(2)-Arch-Door<<'\n';
                };
                for (double Angle:{-.62,-.55,-.45,-.35,-.2,-.15,-.1,0.,.1,.15,.2,.35,.45,.55,.62}) Check(Angle,'S');
                Check(Left[N],'A');
                Check(Right[N],'D');
            }
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Good || Before ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
