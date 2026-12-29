// c++ -std=c++20 -O2 Tests/PillarClosure.cpp -o PillarClosure
// ./PillarClosure Content/PosadkaData/runtime > closure.csv
#include "DebrisFixture.h"
#include <iomanip>
#include <limits>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
constexpr int Variant=17,Base=PosadkaLineup::Cars[Variant].Base,Model=Profile(Variant,Base);
constexpr double Width=.18,Dt=PosadkaDrive::StepTime;
static_assert(Model==7 && Base==1);

void Check(bool Ok,const char* Failure)
{
    if (!Ok) throw std::runtime_error(Failure);
}

// Сначала проверяем прямой импульс, исключая движение кузова.
void Mounts(int M,int Id)
{
    const bool Boot=Id==12;
    const auto& H=Cut[M];
    const double S=Id%2 ? -1.:1.;
    const Vec N=Boot ? Vec{0,0,1}:Vec{-S,0,0};
    const Vec At=Boot ? Vec{.14,H.Bottom+.07,-Shapes[M].DeckEdge+.03}:
                        Vec{S*H.Side,H.Belt-.19,(Id<10 ? H.Middle:H.Back)+.027};
    Panel Full,Narrow;
    Check(Full.HitClosure(M,Id,At,N,7.,Width),"full strike");
    Check(Narrow.HitClosure(M,Id,At,N,7.,Width,.09),"bounded strike");
    Check(Full.Joint[0].Speed==Narrow.Joint[0].Speed,"direct latch unloaded");
    if (!Boot)
    {
        // Контакт с одной петлёй не должен одинаково нагружать обе.
        for (int Pin:{1,2})
        {
            Panel Test;
            const Vec P=Full.Joint[Pin].At;
            Check(Test.HitClosure(M,Id,P,N,7.,Width,.09),"pin strike");
            Check(Test.Joint[Pin].Speed>Test.Joint[3-Pin].Speed,"wrong hinge");
        }
        Panel Miss;
        Check(!Miss.HitClosure(M,Id,{At.X,H.Roof+.1,At.Z},N,7.,Width,.09) &&
              !Miss.Moving && !Miss.Metal.Size(),"contact above door");
        Narrow=Full;
        Full.Axis.Mode=Narrow.Axis.Mode=1;
        Full.Joint[0].Broken=Narrow.Joint[0].Broken=true;
        Full.Pitch=Narrow.Pitch=.91;
        const auto T=Full.Local(Id);
        const Vec P=T.Origin+T.Apply(At),In=T.Apply(N);
        Check(Full.HitClosure(M,Id,P,In,7.,Width) &&
              Narrow.HitClosure(M,Id,P,In,7.,Width,.09),"open leaf");
    }
    for (int J=0;J<3;++J)
        Check(Full.Joint[J].Speed==Narrow.Joint[J].Speed,"boot or open leaf changed");
    Check(Full.Rate==Narrow.Rate,"swing changed");
}

using Response=std::array<double,3>;
Response Run(Bodies& Car,int Side,const char* Site,double Lateral,double Height,double Along,
             double Speed,double HalfHeight,int Expected)
{
    Car.Repair();
    auto& Body=Car.Shell();
    auto& Parts=Car.Panels();
    const int Door=Side>0 ? 9:8;
    const Vec P{-Side*Lateral,Height,Along},N{double(Side),0.,0.};
    Check(!Parts.Active() && !Parts.HasLive(Door),"repair");
    Check(Body.Hit(P,N,Speed,Width,0.,HalfHeight),"body contact");
    Parts.Hit(Model,P,N,Speed,Width,0.,HalfHeight);
    // Параллельная одиночная дверь даёт ход пружины без доступа к Rack.
    Panel Leaf;
    Check(Leaf.HitClosure(Model,Door,P,N,Speed,Width,HalfHeight),"side contact");
    const double Impulse=Leaf.Joint[0].Speed;
    double Peak[3]{};
    for (int Tick=0;Tick<36;++Tick)
    {
        Body.Step(Dt);
        Parts.StepObserved(Dt,Body,{},nullptr,[&](int,int Count){
            Leaf.Step(Door,Dt/Count,Body,{});
            for (int J=0;J<3;++J) Peak[J]=std::max(Peak[J],1000.*Leaf.Joint[J].Travel);
        });
        Check(Parts.Broken(Door)==Leaf.Mask(),"rack vs panel");
    }
    for (int I=0;I<Rack::Count;++I)
        if (I!=Door) Check(!Parts.Broken(I) && !Parts.HasLive(I),"other panel loaded");
    Check(Parts.LiveRevision(Door) && Car.Refresh(),"no live metal");
    // Отличие листа от общего поля до поворота на петлях, включая
    // сохранённую при открытии двери форму каркаса.
    double Correction=0.;
    for (int K=0;K<Leaf.Metal.Size();++K)
    {
        const auto V=Leaf.Metal.Rest(K);
        const PosadkaDamage::Point At{100.*V.Z,-100.*V.X,100.*V.Y};
        const double Mm=10.*(Parts.Live(Door,Car.Grid,At)-Car.Grid.At(At)).Length();
        Check(std::isfinite(Mm),"nonfinite sheet");
        Correction=std::max(Correction,Mm);
    }
    const auto Pose=Parts.Get(Door,{});
    const double Angle=std::atan2(Side*Pose.Forward.X,Pose.Forward.Z);
    const int Mask=Parts.Broken(Door);
    std::cout<<Side<<','<<Site<<','<<Speed<<','<<HalfHeight<<','<<Impulse<<','<<Peak[0]
             <<','<<Mask<<','<<Pose.Mode<<','<<Correction<<','<<Parts.SheetBreaks(Door)
             <<','<<Peak[1]<<','<<Peak[2]<<','<<Angle<<'\n';
    Check(Mask==Expected && Pose.Mode==Expected && (Expected ? Angle>0.:Angle==0.),"latch or swing");
    Check(Correction>0. && !Parts.SheetBreaks(Door),"sheet lost or torn");
    return {Peak[1],Peak[2],Angle};
}
}

int main(int Argc,char** Argv)
{
    Check(Argc==2,"runtime directory required");
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const int M=Profile(I,PosadkaLineup::Cars[I].Base);
        for (int Id:{8,9,10,11,12})
            if ((Id!=10 && Id!=11) || (M!=7 && M!=8 && M!=13)) Mounts(M,Id);
    }
    auto Car=std::make_unique<Bodies>();
    Check(Car->Load(Base,DebrisFixture::Read(std::filesystem::path(Argv[1])/"klassik.soft")) &&
          Car->Select(Base,Variant),"Niva");
    for (double Bad:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        Car->Panels().Hit(Model,{.79,.89,-.42},{-1,0,0},7.,Width,0.,Bad);
        Check(!Car->Panels().Active(),"invalid height");
    }
    std::cout<<"side,site,speed_mps,half_height_m,latch_mps,peak_mm,mask,mode,sheet_mm,sheet_breaks,"
               "lower_mm,upper_mm,opening_rad\n"
             <<std::setprecision(9);
    // Нива, верх средней стойки на 3/4 от пояса до желоба, наружный
    // край порога и ответная планка замка. Оси Soft в метрах.
    for (int S:{-1,1}) for (double H:{0.,.09,.18})
    {
        Run(*Car,S,"pillar",.68375,1.46625,-.42,7.,H,H==0.);
        Run(*Car,S,"sill",.7857,.35,-.42,3.,H,0);
        Run(*Car,S,"sill",.7857,.35,-.42,7.,H,H==0.);
        Run(*Car,S,"latch",.7857,.89,-.393,7.,H,1);
    }
    // За углом 0,44 рад в работу вступает ограничитель открытия.
    // У правой двери он не должен нагружать только нижнюю петлю.
    for (double H:{0.,.09,.18})
    {
        const auto L=Run(*Car,-1,"door",.8052,.76,-.42,16.,H,1);
        const auto R=Run(*Car, 1,"door",.8052,.76,-.42,16.,H,1);
        Check(L[2]>.44 && (!H || L[1]>L[0]),"hinge load distribution");
        for (int I=0;I<3;++I) Check(std::abs(L[I]-R[I])<.001,"asymmetric hinge or angle");
    }
}
