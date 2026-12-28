// Автономная проверка энергии скольжения стального обода и пула искр.
// Из unreal/ — g++ -std=c++20 -O2 Tests/RimScrape.cpp -o Saved/RimScrape
// Saved/RimScrape Content/PosadkaData/runtime/torp.soft
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <fstream>
#include <iostream>
#include <vector>

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    using namespace BeadTest;
    std::ifstream File(Argv[1],std::ios::binary);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    PosadkaSoft::Body Shell;
    Check(Shell.Load(Bytes),"load shell");
    std::cout<<"test,hz,slip_mps,work_j,bursts,peak_particles\n";
    const char* Names[]={"stock","rolling","slide","wet","dirt","alloy","held","air","stopped","damp"};
    int Reference[10]{};
    for (int Test=0;Test<10;++Test)
    for (int Hz:{120,60,30})
    {
        PosadkaPanels::Rack Parts;
        Rig R(3,1,0,Impact::Stock);
        auto& D=R.D;
        auto& W=R.Arch.Wheel[3];
        D.SetRoadWetness(Test==3 ? 1. : Test==9 ? .5 : 0.,true);
        if (Test)
        {
            D.Tyres.Mask=8;
            D.Tyres.Air[3]=0.;
            D.Tyres.Belt[3].Damage.fill(1.f);
            D.Tyres.Belt[3].Wear=1.;
        }
        D.Vx=Test==8 ? 0. : 15.;
        D.Vy=(Test==1 || Test==6 || Test==8) ? 0. : 7.;
        PosadkaDrive::Contact P[4];
        bool Touch[4]={true,true,true,Test!=7};
        for (int I=0;I<4;++I) P[I]={R.H[I].X,R.H[I].Y,0.,true,0.};
        int Peak=0,Bursts=0;
        double Work=0.;
        for (int Frame=0;Frame<Hz;++Frame) for (int Step=0;Step<120/Hz;++Step)
        {
            R.Arch.Step(D,P,Touch,R.Travel,R.Spin,Test==6);
            Work+=W.FrictionJ;
            const double Fx=W.SparkLevel(Test!=5,Test!=4,D.Wetness);
            if (Fx>0.)
            {
                Parts.ScrapeRim(5.,-13.,-.30,D.Vx,D.Vy,Fx);
                ++Bursts;
                bool Exact=false;
                for (const auto& S:Parts.Sparks) Exact|=S.Life>0. && S.AtWheel &&
                    S.X==5. && S.Y==-13. && std::abs(S.Z+.288)<1.e-8;
                Check(Exact,"spark origin");
            }
            Parts.Step(StepTime,Shell,{0.,0.,0.,0.,D.Vx,D.Vy});
            int N=0;
            for (const auto& S:Parts.Sparks) if (S.Life>0.)
            {
                Check(S.AtWheel && S.Z>=-.28801 && S.Z<.01,"wrong road height");
                ++N;
            }
            Peak=std::max(N,Peak);
        }
        if (Hz==120) Reference[Test]=Bursts;
        Check(Reference[Test]==Bursts,"different grouping");
        Check((Bursts>0)==(Test==2 || Test==6 || Test==9),"spurious or missing sparks");
        Check(Peak<=32,"pool overflow");
        for (int I=0;I<60;++I) Parts.Step(StepTime,Shell,{0.,0.,0.,0.,0.,0.});
        Check(!Parts.Active(),"spark after rest");
        std::cout<<Names[Test]<<','<<Hz<<','<<W.MetalSlip<<','<<Work<<','<<Bursts<<','<<Peak<<'\n';
    }
    Check(Reference[2]>Reference[9] && Reference[6]>Reference[2],"rate vs slip or moisture");
}
