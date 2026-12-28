// ./HubContact Content/PosadkaData/runtime Saved/Rails/fleet Saved/Fair/wheels [variant]
#include "BumperTrials.h"
#include "HubTyre.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;
void Run(int Id,const fs::path& Runtime,const fs::path& Panels,const fs::path& Wheels)
{
    const auto& Entry=PosadkaLineup::Cars[Id];
    const int Model=Profile(Id,Entry.Base);
    Bodies Car;
    if (!Car.Load(Entry.Base,Read(Runtime/(std::string(Bodies::File(Entry.Base))+".soft"))) || !Car.Select(Entry.Base,Id))
        throw std::runtime_error("body");
    const auto Dir=Panels/std::to_string(Id);
    const auto Name=std::string(Bodies::File(Entry.Source));
    const auto World=FromPanels(Dir,Name);
    PanelMesh Tyre[2],Wing[2],Trim;
    Trim.Load(Dir/(Name+"_2.p35"));
    for (int I=0;I<2;++I)
    {
        HubTyre::Load(Tyre[I],Wheels,Id,I);
        Wing[I].Load(Dir/(Name+"_"+std::to_string(8+I)+".p35"));
    }
    auto& Rack=Car.Panels();
    Field Scratch;
    const auto Place=[&](int N,PanelMesh& P)
    {
        const auto T=Rack.Get(N,{});
        const Field* F=Rack.Frozen(N);
        if (!F) F=Rack.BuildLive(N,Car.Grid,Scratch) ? &Scratch : &Car.Grid;
        P.Update(F,T);
    };
    for (int Case=0;Case<5;++Case)
    {
        const auto Side=Case==0 ? 0 : Case%2 ? 1 : -1;
        const bool Post=Case==1 || Case==2;
        const double Speed=Case>=3 ? 25. : 19.4;
        BumperTrials::Hit(Car,Model,Side,Speed,Post);
        for (int K=0;K<=15;++K)
        {
            if (K)
            {
                Car.Shell().Step(1./120.);
                Rack.Step(1./120.,Car.Shell(),{},&World);
                if (!Car.Refresh()) throw std::runtime_error("field");
            }
            else if (Case) continue;
            Place(1,Trim);
            for (int I=0;I<2;++I)
            {
                const auto H=HubTyre::Centre(Id,I);
                const auto D=Car.AtStrut(I,StrutSite(I,H));
                auto& W=Wing[I];
                Place(6+I,W);
                std::cout<<Id<<','<<Entry.Spec.Type<<','<<Speed<<','<<Side<<','<<K<<','<<I<<','<<Trim.Mode<<','<<W.Mode
                         <<','<<D.Shift.X<<','<<D.Shift.Y<<','<<D.Shift.Z<<','<<D.Toe;
                for (bool Bent:{false,true})
                {
                    Pose Q;
                    const Point C=Bent ? H+Point{D.Shift.X,D.Shift.Y,0.} : H;
                    Q.Origin=Vec{-C.Y,C.Z,C.X}*.01;
                    if (Bent) Q.Spin({0,1,0},-D.Toe);
                    auto& M=Tyre[I];
                    M.Update(nullptr,Q);
                    std::cout<<','<<Trim.Count(M)<<','<<W.Count(M);
                }
                std::cout<<'\n';
            }
        }
    }
    std::cout.flush();
}
}
int main(int argc,char** argv)
try
{
    if (argc!=4 && argc!=5) return 2;
    std::cout<<std::setprecision(9)<<"variant,car,speed_mps,side,tick,corner,bumper_mode,wing_mode,dx_cm,dy_cm,dz_cm,toe_rad,fixed_bumper,fixed_wing,live_bumper,live_wing\n";
    const int From=argc==5 ? std::stoi(argv[4]) : 0;
    const int End=argc==5 ? From+1 : PosadkaLineup::Count;
    if (From<0 || End>PosadkaLineup::Count) return 2;
    for (int Id=From;Id<End;++Id) Run(Id,argv[1],argv[2],argv[3]);
    return std::cout.flush() ? 0 : 2;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
