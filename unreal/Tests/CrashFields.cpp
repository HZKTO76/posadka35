// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/CrashFields.cpp -o CrashFields
// ./CrashFields unreal/Content/PosadkaData/runtime
// Один поток. Время относится к заполнению объёмов CPU перед Upload.
// Преобразование в half, загрузка GPU и отрисовка в замер не входят.
#include "../Source/Posadka35/PosadkaBodies.h"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <numeric>
#include <string>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;
using PosadkaDamage::Pixel;
using PosadkaDamage::Point;
using Clock=std::chrono::steady_clock;
constexpr int W=Field::Width,D=Field::Depth,H=Field::Height,B=Field::Band;
constexpr Frame Road{1.,-2.,.4,.31,6.,-3.};
constexpr int Steps=24;
constexpr int Rates[]={30,60,120};
constexpr const char* Names[]={"corner","flank","rear","wall"};
int Id,Case,Hz,Step;
unsigned Coverage=0;
std::size_t Compared=0;

void Check(bool Ok,const char* Why)
{
    if (Ok) return;
    std::cerr<<PosadkaLineup::Cars[Id].Spec.Type<<' '<<Names[Case]<<' '<<Hz<<" Hz step "<<Step<<" "<<Why<<'\n';
    std::exit(1);
}

struct Stats
{
    std::vector<double> Time;
    int Builds=0;
    void Report()
    {
        std::sort(Time.begin(),Time.end());
        std::cout<<" frames "<<Time.size()<<" builds "<<Builds
            <<" mean_ms "<<std::accumulate(Time.begin(),Time.end(),0.)/Time.size()
            <<" p95_ms "<<Time[Time.size()*95/100]<<'\n';
    }
};
Stats Times[4][3];

void Motion(const Pose& R)
{
    Check(std::isfinite(Norm(R.Origin)) && std::abs(Norm(R.Right)-1.)<1.e-8 &&
          std::abs(Norm(R.Up)-1.)<1.e-8 && std::abs(R.Right.Dot(R.Up))<1.e-8 &&
          Norm(Cross(R.Right,R.Up)-R.Forward)<1.e-8,"invalid rigid transform");
}

// Контроль формата WPO, метаданных юза и нормалей в месте максимальной
// поправки, включая пограничные узлы с односторонней производной.
double Inspect(const Field& Out,const Field& Shared)
{
    const auto& T=Out.Texels;
    Check(T.size()==4*B,"texture size");
    int K=0;
    double Peak=0.;
    bool Mark=false;
    for (int J=0;J<B;++J)
    {
        const auto P=T[J];
        Check(P.A>=0.f && P.A<=1.f && std::isfinite(P.X+P.Y+P.Z),"nonfinite warp");
        Check(T[J+B].A==Shared.Texels[J+B].A && T[J+2*B].A==Shared.Texels[J+2*B].A,"lost scratch");
        Mark|=T[J+B].A>0.f && T[J+2*B].A>0.f;
        const auto R=P.Vector()-Shared.Texels[J].Vector();
        if (R.Dot(R)>Peak) { Peak=R.Dot(R); K=J; }
    }
    Check(Mark,"missing contact mark");
    auto Column=[&](int Stride,int I,int N,double Span,Point Axis)
    {
        const int L=K-(I>0 ? Stride : 0),R=K+(I+1<N ? Stride : 0);
        return Axis+(T[R].Vector()-T[L].Vector())*((N-1.)*Stride/(Span*(R-L)));
    };
    const auto X=Column(1,K%W,W,450.,{1,0,0}),Y=Column(W,K/W%D,D,200.,{0,1,0}),Z=Column(W*D,K/(W*D),H,170.,{0,0,1});
    Check((Y.Cross(Z)-T[K+B].Vector()).Length()<1.e-4 && (Z.Cross(X)-T[K+2*B].Vector()).Length()<1.e-4 &&
          (X.Cross(Y)-T[K+3*B].Vector()).Length()<1.e-4,"stale normal basis");
    return std::sqrt(Peak);
}

using Snapshot=std::vector<Pixel>;
struct Replay
{
    // Эталон только на общих тактах. Сравниваем все четыре канала побитно.
    Snapshot Samples[Steps/4][Rack::Count];
    void Compare(int I,const Field& Grid)
    {
        auto& Ref=Samples[Step/4-1][I];
        if (Hz==30) Ref=Grid.Texels;
        else
        {
            Check(Ref.size()==Grid.Texels.size() &&
                !std::memcmp(Ref.data(),Grid.Texels.data(),Ref.size()*sizeof(Pixel)),"render cadence affected field");
            ++Compared;
        }
    }
};

double Run(Bodies& Cars,Field& Buffer,Replay& Ref,int Rate)
{
    Hz=Rates[Rate];
    auto& Body=Cars.Shell();
    auto& Panels=Cars.Panels();
    const int Model=Profile(Id,PosadkaLineup::Cars[Id].Base);
    const auto& S=Shapes[Model];
    const auto& A=Cut[Model];
    const double Side=Id%2 ? 1. : -1.;
    struct Impact { Vec At,In; double Speed,Radius; int Target; };
    const Impact Hits[]={
        {{-.59,.45,S.FrontBumper-.05},{.6,0,-.8},13.,.19,0},
        {{Side*A.Side,.56,A.Middle+.22},{-Side,0,0},8.,.27,Side>0 ? 8 : 9},
        {{-.22,.62,-S.RearBumper},{0,0,1},14.,.26,12},
        {{0,.45,S.FrontBumper},{0,0,-1},33.,1.2,1}
    };
    const auto Hit=Hits[Case];
    Body.Hit(Hit.At,Hit.In,Hit.Speed,Hit.Radius,6.);
    Panels.Hit(Model,Hit.At,Hit.In,Hit.Speed,Hit.Radius,6.);
    Check(Body.Active() && Panels.HasLive(Hit.Target),"impact registration");
    Check(!Panels.BuildLive(Hit.Target,Cars.Grid,Cars.Grid),"in-place volume");
    auto& Stats=Times[Case][Rate];
    double Peak=0.;
    // Независимый эталон формы кузова на такте отрыва. Позже машина
    // продолжает сминаться, но разность с ней уже не является ходом листа.
    Field AtRelease[Rack::Count];
    Snapshot Saved;
    Vec Released{};
    for (Step=1;Step<=Steps;++Step)
    {
        Body.Step(1./120.);
        Panels.Step(1./120.,Body,Road);
        for (int I=0;I<Rack::Count;++I)
        {
            auto& Base=AtRelease[I];
            if (!Base.Texels.empty() || Panels.Get(I,Road).Mode<2 || (!Panels.HasLive(I) && !Panels.Frozen(I))) continue;
            Check(Base.Init(Body.Rest()),"release rest");
            Base.CopyScratches(Panels.Wear);
            Check(Base.Update(Body.Positions()),"release frame");
        }
        if (Step%(120/Hz)) continue;
        Check(Cars.Refresh(),"refresh");
        double Elapsed=0.;
        for (int I=0;I<Rack::Count;++I)
        {
            const auto P=Panels.Get(I,Road);
            Motion(P);
            const auto* Frozen=Panels.Frozen(I);
            const auto& Base=P.Mode>=2 ? AtRelease[I]:Cars.Grid;
            if (I==3 || I==4)
                Check(!Frozen && !Panels.HasLive(I) && !Panels.BuildLive(I,Cars.Grid,Buffer),"stretchable lamp");
            if (Frozen)
            {
                Check(P.Mode>=2 && !Panels.HasLive(I),"conflicting fields");
                if (Step%4==0) Ref.Compare(I,*Frozen);
                if (Case==3 && I==1)
                {
                    if (Saved.empty())
                    {
                        const double Local=Inspect(*Frozen,Base);
                        Check(Local>.001 && Local<16.,"invalid detached bumper");
                        Saved=Frozen->Texels;
                        Released=P.Origin;
                    }
                    else Check(!std::memcmp(Saved.data(),Frozen->Texels.data(),Saved.size()*sizeof(Pixel)),"snapshot changed");
                }
                continue;
            }
            if (!Panels.HasLive(I)) continue;
            const auto Start=Clock::now();
            const bool Ok=Panels.BuildLive(I,Cars.Grid,Buffer);
            Elapsed+=std::chrono::duration<double,std::milli>(Clock::now()-Start).count();
            Check(Ok && Panels.LiveRevision(I)>0,"live preparation");
            ++Stats.Builds;
            Coverage|=1u<<I;
            if (Step%4==0) Ref.Compare(I,Buffer);
            if (Step==4 || I==Hit.Target)
            {
                const double Local=Inspect(Buffer,Base);
                Check(Local<16.,"excessive local displacement");
                if (I==Hit.Target) Peak=std::max(Peak,Local);
            }
        }
        Stats.Time.push_back(Elapsed);
    }
    Check(Peak>.001,"panel identical to shell");
    if (Case==3)
    {
        Check(!Saved.empty() && Norm(Panels.Get(1,Road).Origin-Released)>.01,"detached bumper motion");
        Check(Panels.Get(3,Road).Mode>=2 && Panels.Get(4,Road).Mode>=2,"lamp release");
    }
    Cars.Repair();
    Check(!Cars.Damaged() && !Panels.Active() && !Body.Active() && !Body.BrokenBeams(),"repair");
    for (int I=0;I<Rack::Count;++I)
    {
        const auto P=Panels.Get(I,Road);
        Check(!Panels.HasLive(I) && !Panels.Frozen(I) && !Panels.Broken(I) && !P.Mode &&
              Norm(P.Origin)<1.e-9 && Norm(P.Right-Vec{1,0,0})<1.e-9,"lingering panel");
    }
    for (int J=0;J<B;++J)
        Check(Cars.Grid.Texels[J].Vector().Length()==0. && Cars.Grid.Texels[J+B].A==0.f &&
              Cars.Grid.Texels[J+2*B].A==0.f,"lingering scar");
    return Peak;
}
}

int main(int Count,char** Args)
{
    if (Count!=2) return 2;
    Bodies Cars;
    for (int I=0;I<Bodies::Size;++I)
    {
        std::ifstream Input(std::string(Args[1])+"/"+Bodies::File(I)+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
        Check(Cars.Load(I,Bytes),"load");
    }
    Field Buffer;
    Buffer.Texels.reserve(4*B);
    std::cout<<"model peak_local_cm corner_hood flank_door rear_lid wall_bumper\n";
    for (Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const auto& Car=PosadkaLineup::Cars[Id];
        Case=0;
        Check(Cars.Select(Car.Base,Id),"select");
        std::cout<<Car.Spec.Type;
        for (Case=0;Case<4;++Case)
        {
            Replay Ref;
            double Peak=0.;
            for (int Rate=0;Rate<3;++Rate) Peak=std::max(Peak,Run(Cars,Buffer,Ref,Rate));
            std::cout<<' '<<Peak;
        }
        std::cout<<std::endl;
    }
    std::cout<<"byte_matches "<<Compared<<" coverage "<<Coverage<<'\n';
    for (int C=0;C<4;++C)
    for (int R=0;R<3;++R)
    {
        std::cout<<Names[C]<<' '<<Rates[R]<<" Hz";
        Times[C][R].Report();
    }
    return Coverage==((1u<<Rack::Count)-1u-8u-16u) ? 0 : 1;
}
