// Из unreal/ — g++ -O2 -std=c++20 Tests/PillarHeight.cpp -o PillarHeight
// ./PillarHeight Content/PosadkaData/runtime/klassik.soft > pillar.csv
// Боковая нагрузка на кузов 21214. Вход после Sweep, без колёс и отдачи шасси.
// Сравниваем столб без ограничения по высоте и кромку высотой 18 см.
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include "../Source/PosadkaBake/Private/P35Niva.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>

namespace
{
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;
using PosadkaDamage::Point;
using PosadkaSoft::Vec;
namespace N=PosadkaBake::Niva;
constexpr int Model=17,Base=PosadkaLineup::Cars[Model].Base;
constexpr int Profile=PosadkaPanels::Profile(Model,Base);
constexpr double Radius=.18,Half=.09;
constexpr int Steps=36;
static_assert(Profile==7 && Base==1 && PosadkaDrive::StepTime==1./120.);

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

Vec ToSoft(Point U) { return Vec{-U.Y,U.Z,U.X}*.01; }
Point ToUE(Vec P) { return Point{P.Z,-P.X,P.Y}*100.; }

// Сечение через край лобового стекла A либо задний стык передней двери B.
// Порог — наружная образующая трубки диаметром 2,74 см в Niva::Car::Chassis.
enum Level { Sill,Door,High };
constexpr const char* Names[]={"sill","door","high"};
std::array<Point,3> Sites(char Section,int Side)
{
    constexpr double T=.75;
    const auto A=N::Car::ScreenAt(false,Side<0 ? 0.:1.,T,-1.,0.);
    const auto Upper=Section=='A' ? Point{A.X,A.Y,A.Z} :
        Point{N::Pillar,Side*std::lerp(78.5,65.,T),std::lerp(N::Belt,N::Gutter,T)};
    const double X=Upper.X;
    return {Point{X,Side*(77.2+1.37),35.},
            Point{X,Side*(N::Car::Width(X,76.)-(Section=='B' ? .68 : 0.)),76.},Upper};
}

struct Road final : PosadkaPanels::Scene
{
    bool Flat() const override { return true; }
    bool Trace(Vec,Vec,PosadkaPanels::Plane&) const override { return false; }
};

struct Sample
{
    std::vector<Vec> Nodes;
    int Welds=0,Mask=0,Sheet=0,Mode=0;
    double LeafMM=0.,UpperMM=0.;
};
struct Trial
{
    double PeakMM=0.,PeakZ=0.;
    std::array<double,3> Load{};
    std::array<Sample,Steps/4> At;
};
using Group=std::array<Trial,3>;

Trial Run(Bodies& Car,char Section,int Side,int Speed,int Site,double HalfHeight,int Hz)
{
    const auto Points=Sites(Section,Side);
    const auto H=Points[Site];
    const Vec Hit=ToSoft(H),In{double(Side),0.,0.};
    const int Id=Side>0 ? 9:8;
    Check((ToUE(Hit)-H).Length()<1.e-10 && ToUE(In).Y*Side==-100.,"units or normal");
    Car.Repair();
    auto& Shell=Car.Shell();
    auto& Rack=Car.Panels();
    Check(!Shell.BrokenBeams() && !Shell.Active() && !Rack.Active(),"reset");
    Check(Shell.Hit(Hit,In,Speed,Radius,0.,HalfHeight),"shell rejected hit");
    Rack.Hit(Profile,Hit,In,Speed,Radius,0.,HalfHeight);

    // Отдельный экземпляр той же двери даёт начальную скорость замка и
    // петель до подмешивания смещения стойки. Режим и отказы берём из Rack.
    Trial Result;
    PosadkaPanels::Panel Leaf;
    Check(Leaf.HitClosure(Profile,Id,Hit,In,Speed,Radius,HalfHeight),"missed door");
    for (int J=0;J<3;++J) Result.Load[J]=Leaf.Joint[J].Speed;
    double Left=0.;
    const Road World;
    const int Stride=120/Hz;
    int Welds=0;
    for (int Tick=Stride;Tick<=Steps;Tick+=Stride)
    {
        PosadkaPanels::Advance(Left,float(1./Hz),Shell,Rack,{},{},World);
        Check(Left>=0. && Left<1.e-6,"incorrect step count");
        const auto& Nodes=Shell.Positions();
        Check(Nodes.size()==Field::Count && Shell.BrokenBeams()>=Welds,"node or weld count");
        Welds=Shell.BrokenBeams();
        if (Tick==1)
            for (std::size_t I=0;I<Nodes.size();++I)
            {
                const double Into=(Nodes[I]-Shell.Rest()[I]).Dot(In)*1000.;
                if (Into>Result.PeakMM) { Result.PeakMM=Into; Result.PeakZ=Shell.Rest()[I].Y*100.; }
            }
        const auto Pose=Rack.Get(Id,{});
        Sample& S=Result.At[(Tick-1)/4];
        if (Tick%4==0)
        {
            S.Nodes=Nodes;
            S.Welds=Welds;
            S.Mask=Rack.Broken(Id);
            S.Mode=Pose.Mode;
            S.Sheet=Rack.SheetBreaks(Id);
            Check(!Rack.Broken(17-Id),"opposite door");
        }
        if (Tick!=1 && Tick!=12 && Tick!=Steps) continue;
        Check(Car.Refresh(),"field update");
        Field Scratch,Core;
        const Field& Grid=Car.CommitFoundation(Core);
        const auto Shift=[&](Point P){return -10.*Side*Grid.At(P).Y;};
        const Field* Image=Rack.Frozen(Id);
        if (!Image) Image=Rack.BuildLive(Id,Car.Grid,Scratch) ? &Scratch : &Grid;
        const auto P=Points[Door];
        const auto V=ToUE(Pose.Origin+Pose.Apply(ToSoft(P+Image->At(P))));
        const double LeafMM=10.*Side*(P.Y-V.Y);
        Check(std::isfinite(LeafMM) && std::isfinite(Shift(Points[High])),"invalid field");
        if (Tick%4==0) { S.LeafMM=LeafMM; S.UpperMM=Shift(Points[High]); }
        // Первый физический шаг виден только при 120 Гц.
        std::cout<<Section<<','<<Side<<','<<Speed<<','<<Names[Site]<<','<<Tick<<','
            <<HalfHeight<<','<<Hz<<','<<H.X<<','<<H.Y<<','<<H.Z<<',';
        if (Hz==120) std::cout<<Result.PeakMM<<','<<Result.PeakZ;
        else std::cout<<',';
        std::cout<<','<<Welds<<','<<Shift(Points[Sill])<<','<<Shift(P)<<','<<Shift(Points[High])
            <<','<<Rack.Broken(Id)<<','<<Rack.SheetBreaks(Id)<<','<<Pose.Mode<<','<<LeafMM;
        for (double Load:Result.Load) std::cout<<','<<Load;
        std::cout<<'\n';
    }
    return Result;
}

void Verify(const Group& Old,const Group& New,int Speed,char Section)
{
    for (int I:{Sill,High})
    {
        Check(std::abs(Old[I].PeakZ-Old[Door].PeakZ)<1.e-6 && Old[I].Load==Old[Door].Load,
              "unbounded support changed with height");
        for (std::size_t J=0;J<Old[I].At.size();++J)
        {
            const auto& A=Old[I].At[J];
            const auto& B=Old[Door].At[J];
            Check(A.Welds==B.Welds,"legacy weld mismatch");
            for (int K=0;K<Field::Count;++K)
                Check((A.Nodes[K]-B.Nodes[K]).Squared()<1.e-14,"legacy contact moved");
        }
    }
    Check(New[Sill].PeakZ<45. && New[Door].PeakZ>50. && New[Door].PeakZ<100. &&
          New[High].PeakZ>120. && New[High].PeakZ>Old[High].PeakZ+30.,"peak not localised");
    Check(New[High].Load[0]<New[Door].Load[0] && New[Sill].Load[1]>New[Sill].Load[2] &&
          New[High].Load[2]>New[High].Load[1],"wrong hinge or latch load");
    // Тот же удар в стык B на высоте замка освобождает дверь.
    // На высоте рамки ослабление должно дойти до настоящего Rack::Hit.
    if (Section=='B' && Speed==12)
        Check((Old[High].At.back().Mask&1) && (New[Door].At.back().Mask&1) &&
              !(New[High].At.back().Mask&1),"latch insensitive to height");
    if (Speed==3)
        for (const auto& R:New) Check(!R.At.back().Welds && !R.At.back().Mask,"gentle fracture");
    if (Speed==7)
    {
        Check(New[Sill].At.back().Welds>New[High].At.back().Welds,"welds insensitive to height");
        Check(New[High].At.back().UpperMM>New[Door].At.back().UpperMM+20.,"missed upper pillar");
    }
}
}

int main(int Argc,char** Argv)
{
    std::ifstream File(Argc>1 ? Argv[1] : "Content/PosadkaData/runtime/klassik.soft",std::ios::binary);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    auto Car=std::make_unique<Bodies>();
    Check(Car->Load(Base,Bytes) && Car->Select(Base,Model),"cannot load Niva");
    std::cout<<std::setprecision(12)
        <<"section,side,speed_mps,hit,tick,half_height_m,hz,x_cm,y_cm,z_cm,first_peak_mm,first_peak_z_cm,"
          "beams_broken,sill_grid_mm,door_grid_mm,upper_grid_mm,door_mask,sheet_breaks,mode,door_leaf_mm,"
          "latch_mps,lower_hinge_mps,upper_hinge_mps\n";
    int Runs=0,Frames=0;
    double WorstMM=0.,NodeMM=0.;
    for (char Section:{'A','B'}) for (int Speed:{3,7,12,16})
    {
        Group Left[2];
        for (int Side:{-1,1})
        {
            Group Data[2];
            for (int K=0;K<2;++K) for (int Site:{Sill,Door,High})
            {
                auto& R=Data[K][Site];
                R=Run(*Car,Section,Side,Speed,Site,K ? Half:0.,120);
                ++Runs;
                if (Side<0) continue;
                const auto& L=Left[K][Site];
                Check(std::abs(L.PeakMM-R.PeakMM)<1.e-6 && L.PeakZ==R.PeakZ && L.Load==R.Load,"asymmetric input");
                for (std::size_t I=0;I<R.At.size();++I)
                {
                    const auto& A=L.At[I];
                    const auto& B=R.At[I];
                    Check(A.Welds==B.Welds && A.Mode==B.Mode && A.Mask==B.Mask && A.Sheet==B.Sheet,
                          "asymmetric failure");
                    for (int J=0;J<Field::Count;++J)
                    {
                        // В файле .soft поперечные ряды идут подряд слева направо.
                        const int Mirror=J+Field::NX-1-2*(J%Field::NX);
                        auto Ref=A.Nodes[Mirror];
                        Ref.X=-Ref.X;
                        const double Error=1000.*std::sqrt((Ref-B.Nodes[J]).Squared());
                        Check(std::isfinite(Error),"invalid node");
                        NodeMM=std::max(NodeMM,Error);
                    }
                    WorstMM=std::max({WorstMM,std::abs(A.UpperMM-B.UpperMM),std::abs(A.LeafMM-B.LeafMM)});
                }
                // Достаточно повторить ограниченные опоры справа при 7 и 16 м/с.
                if (!K || (Speed!=7 && Speed!=16)) continue;
                for (int Hz:{30,60})
                {
                    const auto Replay=Run(*Car,Section,Side,Speed,Site,Half,Hz);
                    ++Runs;
                    for (std::size_t I=0;I<R.At.size();++I)
                    {
                        const auto& A=R.At[I];
                        const auto& B=Replay.At[I];
                        Check(A.Welds==B.Welds && A.Mode==B.Mode && A.Mask==B.Mask && A.Sheet==B.Sheet &&
                              A.LeafMM==B.LeafMM && A.UpperMM==B.UpperMM,"frame-dependent damage");
                        for (std::size_t J=0;J<A.Nodes.size();++J)
                            Check((A.Nodes[J]-B.Nodes[J]).Squared()==0.,"frame-dependent node");
                        ++Frames;
                    }
                }
            }
            Verify(Data[0],Data[1],Speed,Section);
            if (Side<0) { Left[0]=std::move(Data[0]); Left[1]=std::move(Data[1]); }
        }
    }
    Check(NodeMM<.0001 && WorstMM<.01,"asymmetric shell or field");
    std::cerr<<"PillarHeight runs="<<Runs<<" matched_frames="<<Frames<<" nodes_per_frame="
             <<Field::Count<<" mirror_node_mm="<<NodeMM<<" max_side_delta_mm="<<WorstMM<<'\n';
}
