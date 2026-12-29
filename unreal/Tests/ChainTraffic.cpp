// c++ -std=c++20 -O2 Tests/ChainTraffic.cpp -o chain
// ./chain Content/PosadkaData/runtime [--baseline] [--export торп_вход папка_снимков]
// Воспроизводим два прохода MoveSwept на плоскости. Между ударами свободный
// ход, без тяги и шин. Импульс, решётки и навесные детали штатные.
#include "../Source/Posadka35/PosadkaPair.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#ifndef PREVIOUS
#include "../Source/Posadka35/PosadkaImpactContacts.h"
#endif
#include "ImpactMesh.h"
#include "ChainMeasure.h"
#include <bit>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>

namespace
{
using PosadkaDamage::Bodies;
using PosadkaPair::XY;
using PosadkaPair::Contact;
using PosadkaTraffic::Pose;
using PosadkaLineup::Cars;
constexpr double Dt=PosadkaDrive::StepTime,Pi=std::numbers::pi;
constexpr int Player=PosadkaLineup::Torp,Side=PosadkaLineup::Klassik;
static_assert(Dt==1./120.);

void Check(bool Ok,const char* Why)
{
    if (!Ok) throw std::runtime_error(Why);
}

struct Shape
{
    double SideMM=0.,NoseMM=0.,MaxMM=0.;
    int Beams=0,Fasteners=0;
};
Shape Read(Bodies& Car)
{
    const auto& S=Car.Shell();
    Shape V;
    V.Beams=S.BrokenBeams();
    for (int I=0;I<PosadkaPanels::Rack::Count;++I)
        V.Fasteners+=std::popcount(unsigned(Car.Panels().Broken(I)));
    for (std::size_t I=0;I<S.Rest().size();++I)
    {
        const auto& P=S.Rest()[I];
        const auto D=(S.Positions()[I]-P)*1000.;
        Check(std::isfinite(D.Squared()),"non-finite node");
        V.MaxMM=std::max(V.MaxMM,std::sqrt(D.Squared()));
        if (P.X<-.55 && std::abs(P.Z)<.75) V.SideMM=std::max(V.SideMM,D.X);
        if (P.Z>1.55) V.NoseMM=std::max(V.NoseMM,-D.Z);
    }
    return V;
}

void Run(const std::string& Dir,int Gap,int Front,bool Baseline,
         const char* Input=nullptr,const char* Output=nullptr,ChainMeasure::Cost* Cost=nullptr)
{
    const int Stride=Cost ? 120/Cost->Hz : 1;
    bool Dirty[3]{};
    const bool Inspect=Input && !Output;
    const ChainMeasure::Floor Floor(Inspect ? Input : nullptr);
    const int Id[]={Player,Side,Front};
    auto Car=std::make_unique<Bodies[]>(3);
    for (int I=0;I<3;++I)
    {
        const int Base=Cars[Id[I]].Base;
        std::ifstream In(Dir+"/"+Bodies::File(Base)+".soft",std::ios::binary);
        const std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
        Check(Car[I].Load(Base,Data) && Car[I].Select(Base,Id[I]),"load/select");
        Check(Read(Car[I]).MaxMM==0. && !Car[I].Damaged(),"initial");
    }
    PosadkaDrive::State A;
    Check(PosadkaDrive::ConfigureStock(A,Player),"stock");
    A.Vx=24.; A.Vy=18.; // снос вправо, модуль 108 км/ч
    XY At{-A.Vx*Dt*.5,-A.Vy*Dt*.5};
    const auto E=PosadkaLineup::Layout(Player).Extent;
    const auto F=PosadkaLineup::Layout(Front).Extent;
    const auto S=PosadkaLineup::Layout(Side).Extent;
    // Борт встречает нос 2106 на половине первого шага, затем скользит
    // вдоль него. Поверхность второго препятствия в 8 см + Gap шагов.
    const double Wall=.08+Gap*A.Vx*Dt;
    const double OutY=A.Vy*(1.-1.1*Cars[Side].Spec.Kg/(Cars[Side].Spec.Kg+A.Spec.Kg));
    const double Lane=-.005+OutY*std::max(0.,Gap-.1)*Dt;
    Pose B[2]={{0.,(E.Y+S.X)*.01,-Pi*.5,0.,0.,0.,Side},
               {Wall+(E.X+F.X)*.01,Lane,Pi,0.,0.,0.,Cars[Front].Base}};
    Check(B[0].Y-S.X*.01>At.Y+E.Y*.01 && B[1].X-F.X*.01>At.X+E.X*.01 &&
          B[1].X-F.X*.01>B[0].X+S.Y*.01,"initial overlap");
    double Cooldown=0.;
#ifndef PREVIOUS
    PosadkaImpact::History Hits;
#else
    Check(Baseline,"-DPREVIOUS requires --baseline");
#endif
    Shape Before[3]{};
    Contact C[2]{};
    auto Hit=[&](int I,XY Axis)
    {
        auto& P=B[I];
        auto& K=C[I];
        const int Model=Id[I+1];
        Check(PosadkaPair::Resolve(A,Player,At,P,K,Axis,Player,Model) && K.Width>0. &&
              P.Wreck && K.Player.Speed>1.7 && K.Other.Speed>1.7,"impact");
        Check(std::abs(K.Depth+.005)<1.e-8 && std::abs(K.Closing-(I ? 24. : 18.))<1.e-8,"contact");
        Check(std::abs(A.YawRate)+std::abs(P.Spin)<1.e-8,"off-centre impulse");
        bool Apply=Cooldown<=0.;
#ifndef PREVIOUS
        if (!Baseline)
        {
            auto Accept=[&]{return Hits.AcceptPair(unsigned(I+1),K);};
            Apply=Accept();
            Check(!Accept(),"duplicate contact");
        }
#endif
        Check(Apply==(!I || !Baseline),"filter");
        if (Apply)
        {
            auto Strike=[&](int J,const PosadkaPair::Patch& Patch)
            {
                const int Profile=PosadkaPanels::Profile(Id[J],Cars[Id[J]].Base);
                Car[J].Shell().Hit(Patch.Point,Patch.Normal,Patch.Speed,K.Width,Patch.Slip);
                Car[J].Panels().Hit(Profile,Patch.Point,Patch.Normal,Patch.Speed,K.Width,Patch.Slip);
                Check(Car[J].Shell().Active(),"wake");
            };
            Strike(0,K.Player);
            Strike(I+1,K.Other);
            Cooldown=.085;
        }
        Contact Again;
        Check(!PosadkaPair::Resolve(A,Player,At,P,Again,Axis,Player,Model),"separating impact");
    };
    for (int T=0;T<Gap+72;++T)
    {
        Cooldown=std::max(0.,Cooldown-Dt);
#ifndef PREVIOUS
        Hits.Step(Dt);
#endif
        XY Travel{A.Vx*Dt,A.Vy*Dt};
        if (T==0)
        {
            At=At+Travel*.5-XY{0.,.005};
            Hit(0,{0.,1.});
            Travel={Travel.X*.5,0.};
        }
        if (T==Gap)
        {
            for (int I=0;I<3;++I) Before[I]=Read(Car[I]);
            Check(Before[2].MaxMM==0. && !B[1].Wreck,"early impact");
            const double Fraction=(Wall-At.X)/Travel.X;
            Check(Fraction>0. && Fraction<1.,"sweep");
            At=At+Travel*Fraction-XY{.005,0.};
            Hit(1,{1.,0.});
            Travel={0.,Travel.Y*(1.-Fraction)};
        }
        At=At+Travel;
        for (auto& P:B)
        {
            P.X+=P.SlideX*Dt;
            P.Y+=P.SlideY*Dt;
            P.Heading+=P.Spin*Dt;
        }
        Check(At.X<B[1].X-(E.X+F.X)*.01 && At.Y<B[0].Y-(E.Y+S.X)*.01 &&
              B[1].X-B[0].X>(F.X+S.Y)*.01,"interpenetration");
        for (int I=0;I<3;++I)
        {
            const auto& P=B[I ? I-1 : 0];
            const PosadkaPanels::Frame Frame=I ?
                PosadkaPanels::Frame{P.X,P.Y,0.,P.Heading,P.SlideX,P.SlideY,{},0.,P.Spin} :
                PosadkaPanels::Frame{At.X,At.Y,0.,A.Yaw,A.Vx,A.Vy,{},0.,A.YawRate};
            auto& CarBody=Car[I];
            using Clock=ChainMeasure::Cost::Clock;
            const auto Start=Cost ? Clock::now():Clock::time_point{};
            Dirty[I]|=CarBody.Shell().Active();
            CarBody.Shell().Step(Dt);
            const auto ShellEnd=Cost ? Clock::now():Clock::time_point{};
            CarBody.Panels().Step(Dt,CarBody.Shell(),Frame);
            const auto PanelEnd=Cost ? Clock::now():Clock::time_point{};
            if (Dirty[I] && (T+1)%Stride==0)
            {
                Check(CarBody.Refresh(),"field");
                Dirty[I]=false;
            }
            if (Cost)
            {
                const auto End=Clock::now();
                Cost->Soft+=Cost->Ms(Start,ShellEnd);
                Cost->Panel+=Cost->Ms(ShellEnd,PanelEnd);
                Cost->Field+=Cost->Ms(PanelEnd,End);
                if (I==2 && (T+1)%Stride==0) Cost->Print(T+1,Baseline);
            }
            if (Inspect && !I) Floor.Sample(T+1,CarBody,Frame);
            if (Output && !I && (T==7 || T==71))
            {
                const auto Dest=std::filesystem::path(Output)/std::to_string(T+1);
                std::filesystem::create_directories(Dest);
                const auto Source=std::filesystem::path(Input);
                ImpactMesh::Export(CarBody.Panels(),CarBody.Grid,"torp",Source,Dest,Frame);
            }
        }
    }
    for (int I=0;I<3;++I)
    {
        const auto V=Read(Car[I]);
        const bool Dented=I!=2 || !Baseline;
        Check(Car[I].Damaged()==Dented && (V.MaxMM>1.)==Dented,"damage");
        // Пропуск второго удара оставляет нос почти целым. Замена первой
        // нагрузки второй до шага решётки стирает глубокую вмятину сбоку.
        if (I==0) Check(V.SideMM>75. && (Baseline ? V.NoseMM<100. : V.NoseMM>200.),"two axes");
        else if (Dented) Check(V.NoseMM>150.,"other nose");
        if (Dented) Check(V.Beams>0 && V.Fasteners>0,"no panel damage");
        else Check(V.MaxMM==0. && V.Beams==0 && V.Fasteners==0,"phantom damage");
        Check(V.Beams>=Before[I].Beams && V.Fasteners>=Before[I].Fasteners,"lost fracture");
        Car[I].Repair();
        const auto Fresh=Read(Car[I]);
        Check(!Car[I].Damaged() && !Car[I].Shell().Active() && !Car[I].Panels().Active() &&
              Fresh.MaxMM==0. && Fresh.Beams==0 && Fresh.Fasteners==0,"repair");
        if (Inspect || Cost || Output) continue;
        std::cout<<Baseline<<','<<Gap<<','<<I<<','<<Id[I]<<','<<C[0].Closing<<','<<C[1].Closing<<','
                 <<Before[I].MaxMM<<','<<V.MaxMM<<','<<V.SideMM<<','<<V.NoseMM<<','
                 <<V.Beams<<','<<V.Fasteners<<','<<Fresh.MaxMM<<'\n';
    }
}
}

int main(int Argc,char** Argv)
try
{
    const bool Baseline=Argc>=3 && std::string(Argv[2])=="--baseline";
    const int Opt=Baseline ? 3:2;
    if (Argc==Opt+3 && std::string(Argv[Opt])=="--export")
    {
        Run(Argv[1],0,PosadkaLineup::Priora,Baseline,Argv[Opt+1],Argv[Opt+2]);
        return 0;
    }
    if (Argc==Opt+2 && !Baseline && std::string(Argv[Opt])=="--floor")
    {
        std::cout<<"step,file,vertices,min_z_mm\n"<<std::fixed<<std::setprecision(5);
        Run(Argv[1],0,PosadkaLineup::Priora,false,Argv[Opt+1]);
        return 0;
    }
    if (Argc==Opt+1 && std::string(Argv[Opt])=="--cost")
    {
        std::cout<<"baseline,hz,trial,frame,soft_ms,panels_ms,grid_ms,total_ms\n"
                 <<std::fixed<<std::setprecision(6);
        for (int Trial=0;Trial<=5;++Trial)
            for (int Hz:{30,60,120})
            {
                ChainMeasure::Cost Measure{Hz,Trial};
                Run(Argv[1],0,PosadkaLineup::Priora,Baseline,nullptr,nullptr,&Measure);
            }
        return 0;
    }
    if (Argc!=Opt) return 2;
    std::cout<<"baseline,gap_steps,actor,variant,closing1_mps,closing2_mps,before2_mm,final_mm,"
                "side_mm,nose_mm,beams,fasteners,repaired_mm\n"<<std::fixed<<std::setprecision(3);
    Run(Argv[1],0,PosadkaLineup::Priora,Baseline);
    Run(Argv[1],4,18,Baseline);
    Run(Argv[1],10,19,Baseline);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
