// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Werror -pedantic Tests/HubClearance.cpp -o HubClearance
// ./HubClearance Content/PosadkaData/runtime Saved/Rails/fleet Saved/Fair/wheels Saved/Fair/brakes 19 --post 19.4 1
// ./HubClearance Content/PosadkaData/runtime Saved/Rails/fleet Saved/Fair/wheels Saved/Fair/brakes 19 --corner 25 1 --lock -.62 --folds
// Считаем пары треугольников, включая исходные пересечения в кадре 0.
// На ровной опоре ход подвески компенсирует Shift.Z. Колёса не вращаются
// вокруг осей качения. --lock добавляет угол обеим передним ступицам.
// --strict требует чистый зазор с панелями 2,8,9 после смещения ступиц.
// --doors контролирует оба передних колеса и передние двери 10,11.
// --folds проверяет металлическую ветвь CRASH_SHIFT на указанных панелях.
#include "BumperTrials.h"
#include "HubTyre.h"
#include "DamageSampling.h"
#include <iomanip>
#include <iostream>

namespace
{
using namespace ReleaseMesh;
struct Assembly
{
    PanelMesh Rubber,Wheel,Brake;
    bool Split=false;

    void ReadMeshes(const fs::path& Wheels,const fs::path& Brakes,int Id,int Corner)
    {
        using namespace PosadkaLineup;
        Split=SplitRims(Id);
        HubTyre::Load(Rubber,Wheels,Id,Corner);
        const int Size=PosadkaFactory::Diameter(true);
        const auto Name=!Split ? HubTyre::Name(Id,Corner) :
            Offroad(Id) ? PosadkaNiva::Rim(Corner,Size) :
            Id==Matiz ? PosadkaFactory::Compact(Corner,Size) :
            DaewooCover(Id) ? PosadkaFactory::Daewoo(Id==Tico,Corner,Size) :
            Rim14(Id) ? PosadkaFactory::TwelveRim(Corner) : PosadkaFactory::Samara(Corner,Size);
        Wheel.Load(Wheels/(Name+".p35"));
        if (!Id)
        {
            // HubTyre достраивает посадочную кромку Сарая. Этих граней
            // в целом P35M нет, вычитать её пересечения из суммы нельзя.
            // Для обода берём секции после штатной шины (материал 13).
            const auto Bytes=Read(Wheels/(Name+".p35"));
            std::vector<PosadkaBake::FSection> Parts;
            if (const auto* Error=PosadkaBake::Parse(Bytes,Parts)) throw std::runtime_error(Error);
            const auto Skip=Parts.at(0).NumVertices;
            std::erase_if(Wheel.Faces,[&](Triangle F){ return F[0]<Skip; });
            if (Wheel.Faces.empty()) throw std::runtime_error("missing wagon rim");
            Wheel.Tree.clear();
            Wheel.Split(0,unsigned(Wheel.Faces.size()));
            Split=true;
        }
        else
            Brake.Load(Brakes/(PosadkaFactory::Brake(Bodies::File(Cars[Id].Base),Corner)+".p35"));
        for (auto* Mesh:{&Wheel,&Brake}) for (auto& P:Mesh->Rest)
            P={P.X*WheelScale(Id),P.Y*WheelWidthScale(Id),P.Z*WheelScale(Id)};
    }

    using Counts=std::array<std::array<unsigned,3>,15>;
    Counts Measure(Point C,double Angle,const Collection& BodyMeshes)
    {
        Pose T;
        T.Origin=Vec{-C.Y,C.Z,C.X}*.01;
        T.Spin({0,1,0},-Angle);
        for (auto* Mesh:{&Rubber,&Wheel,&Brake}) if (!Mesh->Faces.empty()) Mesh->Update(nullptr,T);
        Counts R{};
        for (int K=0;K<15;++K)
        {
            const auto& P=BodyMeshes[K];
            const auto Tyre=Rubber.Count(P),Whole=Wheel.Count(P);
            // В цельном заводском колесе покрышка HubTyre — подмножество
            // исходных треугольников. Остаток включает обод и его крепёж.
            if (!Split && Whole<Tyre) throw std::runtime_error("tyre outside whole wheel");
            R[K]={Tyre,Split ? Whole : Whole-Tyre,Brake.Faces.empty() ? 0u : Brake.Count(P)};
        }
        return R;
    }
};

struct TrialSetup
{
    int Id,Side,Ticks=15;
    std::string Kind;
    double Speed,Lock=0.;
    bool Folds=false,Strict=false,Doors=false;
};

Frame Impact(const TrialSetup& A,Bodies& Car,int Model)
{
    if (A.Kind!="--corner")
    {
        BumperTrials::Hit(Car,Model,A.Side,A.Speed,A.Kind=="--post");
        return {};
    }
    // Угловой удар из ImpactExport с продольным скольжением. Для
    // правого борта сохраняем точную пробу, для левого отражаем оси.
    const Vec P{-.59*A.Side,.45,Shapes[Model].FrontBumper-.05},N{.6*A.Side,0.,-.8};
    Car.Repair();
    Car.Shell().Hit(P,N,A.Speed,.19,6.*A.Side);
    Car.Panels().Hit(Model,P,N,A.Speed,.19,6.*A.Side);
    return {1.,-2.*A.Side,.4,.31*A.Side,6.,-3.*A.Side};
}

bool Run(const TrialSetup& A,char** Paths)
{
    const auto& Entry=PosadkaLineup::Cars[A.Id];
    const int Model=Profile(A.Id,Entry.Base);
    const auto Root=fs::path(Paths[2])/std::to_string(A.Id);
    const auto Name=std::string(Bodies::File(Entry.Source));
    Bodies Car;
    if (!Car.Load(Entry.Base,Read(fs::path(Paths[1])/(std::string(Bodies::File(Entry.Base))+".soft"))) ||
        !Car.Select(Entry.Base,A.Id)) throw std::runtime_error("body");
    const auto World=FromPanels(Root,Name);
    const auto Road=Impact(A,Car,Model);
    Collection Meshes;
    Load(Meshes,Root,Name);
    std::array<Assembly,4> Wheels;
    for (int N=0;N<4;++N) Wheels[N].ReadMeshes(Paths[3],Paths[4],A.Id,N);
    Field Core,Scratch;
    bool Good=true;
    std::cout<<std::setprecision(10)<<"variant,test,m_s,side,tick,corner,panel,mode,x_cm,y_cm,z_cm,toe_rad,lock_rad,"
        "fixed_tyre,fixed_rim,fixed_brake,live_tyre,live_rim,live_brake,bumper_wing,wing_door,folds\n";
    auto& Rack=Car.Panels();
    for (int Tick=0;Tick<=A.Ticks;++Tick)
    {
        if (Tick)
        {
            Car.Shell().Step(PosadkaDrive::StepTime);
            Rack.Step(PosadkaDrive::StepTime,Car.Shell(),Road,A.Kind=="--corner" ? nullptr:&World);
            if (!Car.Refresh()) throw std::runtime_error("field");
        }
        const Field& Base=Rack.Foundation(Car.Grid,Core);
        for (int K=0;K<15;++K)
        {
            const int I=K==4 ? -1 : K<4 ? K-1 : K-2;
            const Field* Grid=I>=0 ? Rack.Frozen(I):&Base;
            if (!Grid) Grid=Rack.BuildLive(I,Car.Grid,Scratch) ? &Scratch : &Base;
            if (I==3 || I==4 || !Tick) Grid=nullptr;
            const auto T=Tick && I>=0 ? Rack.Get(I,Road) : Pose{};
            auto& M=Meshes[K];
            if (A.Folds && Grid && (K==2 || K==8 || K==9))
            {
                Field Half=*Grid;
                DamageSampling::ToHalf(Half);
                auto Rest=M.Rest;
                for (auto& P:M.Rest) P=P+DamageSampling::Metal(Half,P);
                M.Update(nullptr,T);
                M.Rest.swap(Rest);
            }
            else M.Update(Grid,T);
        }
        for (int N=0;N<4;++N)
        {
            const auto H=HubTyre::Centre(A.Id,N);
            const auto D=Car.AtStrut(N,PosadkaDamage::StrutSite(N,H));
            const auto C=H+Point{D.Shift.X,D.Shift.Y,0.};
            const double Steer=N<2 ? A.Lock : 0.;
            const auto Stock=Wheels[N].Measure(H,0.,Meshes);
            const auto Live=Wheels[N].Measure(C,D.Toe+Steer,Meshes);
            const int Wing=8+(N&1);
            const auto Joint=N<2 ? Meshes[2].Count(Meshes[Wing]) : 0u;
            const auto Door=N<2 ? Meshes[Wing].Count(Meshes[Wing+2]) : 0u;
            for (int K=0;K<15;++K)
            {
                const auto [T0,R0,B0]=Stock[K];
                const auto [T1,R1,B1]=Live[K];
                const bool Guard=A.Strict && (K==2 || K==8 || K==9);
                const bool Sill=A.Doors && N<2 && (K==10 || K==11);
                if (Tick && (Guard || Sill) && (T1 || R1 || B1)) Good=false;
                std::cout<<A.Id<<','<<A.Kind.substr(2)<<','<<A.Speed<<','<<A.Side<<','<<Tick<<','<<N<<','<<K<<','
                    <<Meshes[K].Mode<<','<<C.X<<','<<C.Y<<','<<C.Z<<','<<D.Toe<<','<<Steer<<','
                    <<T0<<','<<R0<<','<<B0<<','<<T1<<','<<R1<<','<<B1<<','
                    <<(K==Wing ? Joint : 0u)<<','<<(K==Wing ? Door : 0u)<<','<<A.Folds<<'\n';
            }
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Good;
}
}

int main(int argc,char** argv)
try
{
    if (argc<9)
    {
        std::cerr<<"HubClearance runtime fleet wheels brakes variant --post|--load|--corner m_s side "
            "[--steps N] [--lock radians] [--strict] [--doors] [--folds]\n";
        return 2;
    }
    TrialSetup A{std::stoi(argv[5]),std::stoi(argv[8]),15,argv[6],std::stod(argv[7])};
    for (int I=9;I<argc;++I)
    {
        const std::string Arg=argv[I];
        if (Arg=="--steps" && I+1<argc) A.Ticks=std::stoi(argv[++I]);
        else if (Arg=="--lock" && I+1<argc) A.Lock=std::stod(argv[++I]);
        else if (Arg=="--folds") A.Folds=true;
        else if (Arg=="--doors") A.Doors=true;
        else if (Arg=="--strict") A.Strict=true;
        else return 2;
    }
    if (A.Id<0 || A.Id>=PosadkaLineup::Count || A.Side < -1 || A.Side>1 ||
        (A.Kind!="--load" && A.Kind!="--post" && A.Kind!="--corner") ||
        (A.Kind!="--load" && !A.Side) || !(A.Speed>=2. && A.Speed<=40.) || !(std::abs(A.Lock)<=.62)
        || A.Ticks<1 || A.Ticks>1200) return 2;
    return Run(A,argv) ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n'; return 2;
}
