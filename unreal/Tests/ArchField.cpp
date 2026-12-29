// Из unreal/ — c++ -std=c++20 -O3 Tests/ArchField.cpp -o arch
// ./arch Content/PosadkaData/runtime Saved/Guides/fleet/3 > arch.csv
#include "BumperTrials.h"
#include <chrono>
#include <ctime>
#include <iomanip>

namespace
{
using namespace ReleaseMesh;

double ClockUs()
{
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec T{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID,&T)) throw std::runtime_error("CPU clock");
    return T.tv_sec*1.e6+T.tv_nsec*.001;
#else
    return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}


struct Sample
{
    unsigned Count=0,Bad=0;
    double Min=1.e9;
    Point Worst{};
    void Read(Point P,const Field& Grid)
    {
        const auto Move=Grid.At(P);
        const auto Column=[&](Point U) { return U+(Grid.At(P+U*.01)-Move)*100.; };
        const auto X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
        const double Det=X.Dot(Y.Cross(Z));
        if (!std::isfinite(Det)) throw std::runtime_error("invalid grid");
        if (Min>Det) { Min=Det; Worst=P; }
        ++Count;
        Bad+=Det<=0.;
    }
};
}

int main(int Argc,char** Argv)
try
{
    using namespace ReleaseMesh;
    if (Argc!=3) return 2;
    Bodies Car;
    if (!Car.Load(3,Read(fs::path(Argv[1])/"torp.soft")) || !Car.Select(3,3))
        throw std::runtime_error("body");
    const auto World=FromPanels(Argv[2],"torp");
    std::vector<Point> Points[2];
    // Нижняя часть основания и двух передних дверей около обеих арок.
    for (int K:{0,10,11}) for (const auto& V:Mesh(fs::path(Argv[2])/("torp_"+std::to_string(K)+".p35")))
    {
        const Point P{100.*V.Z,-100.*V.X,100.*V.Y};
        if (P.X>=48. && P.X<=187. && P.Z<83. && std::abs(P.Y)>46.)
            Points[K!=0].push_back(P);
    }
    auto& Rack=Car.Panels();
    Field Core,Live;
    bool Good=true;
    std::cout<<"side,tick,part,samples,non_positive,min_det,x_cm,y_cm,z_cm,fields_us\n"
             <<std::fixed<<std::setprecision(6);
    for (int Side:{-1,1})
    {
        BumperTrials::Hit(Car,3,Side,19.4,true);
        for (int Step=1;Step<=120;++Step)
        {
            Car.Shell().Step(PosadkaDrive::StepTime);
            Rack.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
            if (!Car.Refresh()) throw std::runtime_error("refresh");
            double Times[5]{};
            for (int I=-1;I<5;++I)
            {
                const double Start=ClockUs();
                Rack.Foundation(Car.Grid,Core);
                for (int J:{1,6,7}) if (Rack.HasLive(J) && !Rack.BuildLive(J,Car.Grid,Live))
                    throw std::runtime_error("live");
                if (I>=0) Times[I]=ClockUs()-Start;
            }
            std::sort(std::begin(Times),std::end(Times));
            const auto& Visible=Rack.Foundation(Car.Grid,Core);
            for (int I:{8,9}) if (Rack.HasLive(I) || Rack.Frozen(I) || Rack.Get(I,{}).Mode)
                throw std::runtime_error("door not on shared grid");
            for (int I:{0,1})
            {
                Sample S;
                for (const auto& P:Points[I]) S.Read(P,Visible);
                Good&=S.Count>0 && S.Bad==0;
                std::cout<<Side<<','<<Step<<','<<(I ? "doors":"body")<<','<<S.Count<<','<<S.Bad<<','
                    <<S.Min<<','<<S.Worst.X<<','<<S.Worst.Y<<','<<S.Worst.Z<<','<<Times[2]<<'\n';
            }
        }
    }
    return Good ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
