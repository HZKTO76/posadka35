#pragma once
#include "../../Posadka35/PosadkaLineup.h"
#include "P35Vintage.h"
#include "P35Samara.h"
#include "P35Niva.h"
#include "P35NivaTrail.h"
#include "P35Troyka.h"
#include "P35Tico.h"
#include "P35Lanos.h"
#include "P35Matiz.h"
#include "P35MatizMotor.h"
#include "P35MatizCabin.h"
#include "P35HeatedGlass.h"
#include "P35FactoryDetails.h"
#include "P35EarlyClassic.h"
#include "P35ClassicSedans.h"
#include "P35Sputniki.h"
#include "P35SamaraDoors.h"
#include "P35SamaraCabin.h"
#include "P35SamaraShell.h"
#include "P35SamaraFlanks.h"
#include "P35SamaraTrim.h"
#include "P35SamaraKits.h"
#include "P35Windscreen.h"
#include "P35Torp.h"
#include "P35Fifteen.h"
#include "P35Ten.h"
#include "P35Twelve.h"

namespace PosadkaBake::Lineup
{
inline Coachwork::V3 operator+(Coachwork::V3 A,Coachwork::V3 B) { return {A.X+B.X,A.Y+B.Y,A.Z+B.Z}; }
inline Coachwork::V3 operator*(Coachwork::V3 A,double D) { return {A.X*D,A.Y*D,A.Z*D}; }

// Профиль антикрыла и порогов с загнутыми торцами. Локальные координаты
// и материал сохраняются при отделении от машины вместе с несущей панелью.
inline void Foil(FRefinedSection& Mesh,Coachwork::V3 Center,Coachwork::V3 Span,
                 Coachwork::V3 Chord,Coachwork::V3 Thickness,double Curve,Coachwork::FrontTrim::Finish Material)
{
    auto Sample=[&](double U,double V,double Scale)
    {
        const double D=2.*U-1.,A=V*2.*std::numbers::pi;
        const auto P=Center+Span*D+Chord*(std::cos(A)*Scale)+Thickness*(std::sin(A)*Scale)+
            Coachwork::V3{0.,0.,Curve*D*D};
        FVertex Out{};
        Out.Position[0]=float(P.X); Out.Position[1]=float(P.Y); Out.Position[2]=float(P.Z);
        Vintage::FinishVertex(Out,Material);
        return Out;
    };
    const bool Reverse=Span.Cross(Thickness).Dot(Chord)<0.;
    Vintage::Grid(Mesh,36,16,[&](double U,double V){return Sample(U,V,1.);},Reverse);
    for (int End=0;End<2;++End)
    {
        const auto Base=std::uint32_t(Mesh.Vertices.size());
        auto N=Span*((End ? 1. : -1.)/std::sqrt(Span.Dot(Span)));
        for (int I=-1;I<16;++I)
        {
            auto P=Sample(End,I/16.,I<0 ? 0. : 1.);
            P.Normal[0]=float(N.X); P.Normal[1]=float(N.Y); P.Normal[2]=float(N.Z);
            Mesh.Vertices.push_back(P);
            if (I<0) continue;
            auto A=Base+1+I,B=Base+1+(I+1)%16;
            if (bool(End)==Reverse) std::swap(A,B);
            Mesh.Indices.insert(Mesh.Indices.end(),{Base,A,B});
        }
    }
}

inline bool Sport(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    using namespace Coachwork::FrontTrim;
    for (auto& M:Storage) for (auto& V:M.Vertices) V.Position[2]-=3.f;
    auto It=std::find_if(Parts.begin(),Parts.end(),[](const auto& Part){return Part.Material==1;});
    if (Panel==-1 || Panel==14 || Panel==0 || Panel==2)
    {
        if (It==Parts.end())
        {
            Parts.push_back({});
            Storage.emplace_back();
            It=Parts.end()-1;
            It->Material=1;
        }
        auto& Mesh=Storage[It-Parts.begin()];
        for (double S:{-1.,1.})
        {
            if (Panel==-1 || Panel==14)
                Foil(Mesh,{-198.,S*45.,93.},{-2.,0.,8.},{5.,0.,0.},{0.,1.2,0.},0.,Smoked);
            if (Panel==-1 || Panel==0)
                Foil(Mesh,{5.,S*83.,14.},{79.,0.,0.},{0.,4.,0.},{0.,0.,2.},1.,Blade);
        }
        if (Panel==-1 || Panel==14)
            Foil(Mesh,{-200.,0.,100.},{0.,65.,0.},{8.,0.,-1.6},{.1,0.,1.2},1.5,Blade);
        if (Panel==-1 || Panel==2)
            Foil(Mesh,{215.,0.,16.3},{0.,73.,0.},{8.,0.,0.},{0.,0.,2.25},1.,Blade);
    }
    for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
    return true;
}

// Короткий седан 1118 и универсал 2111. Границы дверей, уплотнители,
// внутренняя обшивка и стёкла проходят через ту же карту сечений.
// Y масштабируем только кнаружи от салона. Арки остаются над ступицами.
inline Coachwork::V3 Family(int Id,Coachwork::V3 P)
{
    using Coachwork::Step;
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    if (Id==5)
    {
        const double Nose=Step(157.,215.,X),Tail=Step(148.,215.,-X);
        const double Shoulder=Step(42.,80.,A);
        const double Belt=Step(60.,100.,Z);
        const double Screen=Step(98.,147.,Z);
        const double Outer=Step(111.,155.,X);
        // Широкие закруглённые фары, более короткие свесы и плавное
        // сопряжение высокого багажника с выпуклым задним стеклом.
        const double Lamp=Coachwork::Ridge(Z-67.,30.)*Step(18.,53.,A);
        P.X-=16.1*Nose-18.65*Tail+2.5*Shoulder*Nose+1.6*Lamp*Outer;
        P.X+=Screen*(Step(0.,72.,X)*5.1-Step(22.,95.,-X)*4.6);
        P.Y*=1.-.017*Shoulder-.022*Belt*Shoulder;
        P.Z+=Outer*(Lamp*3.3+Step(37.,83.,Z)*(3.6-3.8*Shoulder));
        P.Z-=Step(72.,114.,-X)*Belt*(4.-3.*Screen)+1.7*Shoulder*Belt;
        return P;
    }
    const double Rear=Step(4.,99.,-X);
    const double Upper=std::clamp((Z-92.)/44.,0.,1.);
    const double Corner=Step(54.,82.,A);
    P.X-=Rear*Upper*69.+4.1*Step(151.,211.,-X);
    P.X+=Step(151.,211.,X)*2.8;
    P.Z+=Upper*(6.4+2.6*Rear)+Step(146.,199.,X)*Step(33.,66.,Z)*(5.5-3.7*Corner);
    P.Y*=1.+.012*Corner;
    return P;
}

inline bool FamilyBody(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    using namespace Coachwork::FrontTrim;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& Group=Storage[K];
        for (auto& V:Group.Vertices)
        {
            if (!Vintage::Transform(V,[&](Coachwork::V3 P){ return Family(Id,P); })) return false;
        }
        if (Id==7 && (Panel==-1 || Panel==0) && Parts[K].Material==1)
        {
            for (double Side:{-1.,1.})
            {
                Foil(Group,{-83.,Side*55.,148.1},{79.,0.,-.6},{0.,1.53,0.},{0.,0.,1.8},-3.9,Smoked);
                for (double X:{-156.,-86.,-11.})
                    Foil(Group,{X,Side*55.,141.7},{0.,0.,X==-86. ? 6.2 : 3.8},{6.,0.,0.},{0.,1.9,0.},0.,Blade);
            }
        }
        Parts[K]=Group.View(Parts[K].Material);
    }
    return true;
}

inline bool ShapeVersion(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<5 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size() || Parts.empty()) return false;
    if (Id==6 || Id==19)
    {
        if (!Samara::Build(14,Panel,Parts,Storage,6)) return false;
        return Id==6 || Sport(Panel,Parts,Storage);
    }
    if (Id==7 && !Samara::Build(16,Panel,Parts,Storage)) return false;
    if (Id==5 || Id==7) return FamilyBody(Id,Panel,Parts,Storage);
    if (Id==8) return Samara::Build(Id,Panel,Parts,Storage);
    if (Id==9) return Niva::Long(Panel,Parts,Storage);
    if (Id<=11) return Vintage::Build(Id,Panel,Parts,Storage);
    if (Id==PosadkaLineup::Twelve) return Samara::Build(PosadkaLineup::Ten,Panel,Parts,Storage);
    if (Id<=16) return Samara::Build(Id,Panel,Parts,Storage);
    if (Id<=18) return Niva::Build(Id==18,Panel,Parts,Storage);
    return false;
}

inline int WorkshopPanel(std::string_view Name)
{
    constexpr std::string_view Files[]={"saray_base","saray_hood","","","","saray_lampL","saray_lampR","saray_grille",
        "saray_wingL","saray_wingR","saray_doorFL","saray_doorFR","saray_doorRL","saray_doorRR","saray_boot"};
    if (Name=="saray" || Name=="saray_tuned") return -1;
    if (Name=="mod_fbumper_0") return 2;
    if (Name=="mod_rbumper_0") return 3;
    if (Name=="mod_taillight_0") return 15;
    if (Name=="mod_exhaust_0") return 16;
    if (Name=="mod_diffuser_0") return 17;
    for (int I=0;I<int(std::size(Files));++I) if (Name==Files[I]) return I;
    return -2;
}

inline bool Build(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,int Style=0)
{
    const bool Trail=Id==PosadkaNiva::Model && Style==1 && PosadkaNiva::TrailPanel(Panel);
    if (Style && !Trail && Id!=PosadkaLineup::Matiz &&
        !(PosadkaLineup::SamaraKit(Id) && PosadkaSamara::ForPanel(Id,Panel))) return false;
    if (Panel==-2) return !Style;
    if (!Id && Panel>=15 && Panel<=17) return EarlyClassic::Apply(0,Panel,Parts,Storage);
    if (Id<0 || Id>=PosadkaLineup::Count || Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if (Id==PosadkaLineup::Troyka) return Troyka::Build(Panel,Parts,Storage);
    if (Id==PosadkaLineup::Tico) return Tico::Build(Panel,Parts,Storage);
    if (Id==PosadkaLineup::Lanos) return Lanos::Build(Panel,Parts,Storage);
    if (Id==PosadkaLineup::Matiz)
        return Matiz::Build(Panel,Parts,Storage,Style) && MatizMotor::Build(Panel,Parts,Storage) &&
            MatizCabin::Build(Panel,Parts,Storage);
    if (Trail)
    {
        if (!Niva::Assemble(false,false,Panel,Parts,Storage,true) ||
            !NivaTrail::Apply(Panel,Parts,Storage)) return false;
    }
    else if (Id>=5 && !ShapeVersion(Id,Panel,Parts,Storage)) return false;
    if (Id!=PosadkaLineup::Twelve && !HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage)) return false;
    // Гаражный saray_base включает ручки и повторители, но не стекло пятой двери.
    if (Id!=PosadkaLineup::Fifteen && !PosadkaLineup::TenFamily(Id) &&
        !FactoryDetails::Build(Id,!Id && !Panel ? -1 : Panel,Parts,Storage)) return false;
    if (Id==0 || Id==1)
    {
        if (!EarlyClassic::Apply(Id,Panel,Parts,Storage)) return false;
    }
    else if (Id==10 || Id==11)
    {
        if (!ClassicSedans::Apply(Id,Panel,Parts,Storage)) return false;
    }
    else if (PosadkaLineup::TenFamily(Id))
    {
        const bool Hatch=Id==PosadkaLineup::Twelve;
        if (!Ten::Apply(Panel,Parts,Storage,Hatch)) return false;
        if (Hatch && !Twelve::Apply(Panel,Parts,Storage)) return false;
        if (!SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (Id==PosadkaLineup::Fifteen)
    {
        if (!Fifteen::Apply(Panel,Parts,Storage) || !SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (Id==PosadkaLineup::Torp)
    {
        if (!Torp::Apply(Panel,Parts,Storage) || !SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (PosadkaLineup::Samara(Id))
    {
        return Sputniki::Apply(Id,Panel,Parts,Storage) && SamaraDoors::Apply(Id,Panel,Parts,Storage) &&
            SamaraCabin::Apply(Id,Panel,Parts,Storage) && (Panel>0 || Windscreen::Attach(Id,Parts,Storage)) &&
            SamaraShell::Apply(Id,Parts,Storage) && SamaraFlanks::Apply(Id,Panel,Parts,Storage) &&
            SamaraTrim::Apply(Id,Panel,Parts,Storage) && SamaraKits::Apply(Id,Panel,Style,Parts,Storage);
    }
    else return true;
    return Panel>0 || Windscreen::Attach(Id,Parts,Storage);
}
}
