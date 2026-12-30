#pragma once
#include "../../Posadka35/PosadkaLineup.h"
#include "../../Posadka35/PosadkaEstateParts.h"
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
#include "P35EstateGlass.h"
#include "P35Sputniki.h"
#include "P35SamaraDoors.h"
#include "P35SamaraCabin.h"
#include "P35SamaraShell.h"
#include "P35SamaraGlazing.h"
#include "P35SamaraFlanks.h"
#include "P35SamaraTrim.h"
#include "P35SamaraKits.h"
#include "P35Windscreen.h"
#include "P35Torp.h"
#include "P35Fifteen.h"
#include "P35Ten.h"
#include "P35Twelve.h"
#include "P35Eleven.h"
#include "P35SurfaceForm.h"
#include "P35GlassSeat.h"
#include "P35OpticsDetail.h"
#include "P35RoofCrown.h"
#include "P35FenderCrown.h"
#include "P35BumperForm.h"
#include "P35BodyContour.h"
#include "P35ClassicRails.h"
#include "P35BrakeShield.h"
#include "P35RearClearance.h"
#include "P35WheelLiner.h"
#include "P35HoodGrid.h"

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

inline bool ShapeVersion(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<5 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size() || Parts.empty()) return false;
    if (Id==6 || Id==19)
    {
        if (!Samara::Build(14,Panel,Parts,Storage,6)) return false;
        return Id==6 || Sport(Panel,Parts,Storage);
    }
    if (Id==PosadkaLineup::Eleven) return Samara::Build(PosadkaLineup::Ten,Panel,Parts,Storage);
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
    if (PosadkaEstate::SharedSplitter(Name)) return 18;
    for (int I=0;I<int(std::size(Files));++I) if (Name==Files[I]) return I;
    return -2;
}

inline bool Assemble(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,
                     int Style=0,FRefinedSection* Mirror=nullptr)
{
    if (Mirror && (Id!=PosadkaNiva::Model || (Panel!=10 && Panel!=11))) return false;
    const bool Trail=Id==PosadkaNiva::Model && Style==1 && PosadkaNiva::TrailPanel(Panel);
    if (Style && !Trail && Id!=PosadkaLineup::Matiz &&
        !(PosadkaLineup::SamaraKit(Id) && PosadkaSamara::ForPanel(Id,Panel))) return false;
    if (Panel==-2) return !Style;
    if (!Id && Panel==18)
        return !Parts.empty() && Parts.size()==Storage.size() && EarlyClassic::FitSplitter(Storage);
    if (!Id && Panel>=15 && Panel<=17) return EarlyClassic::Apply(0,Panel,Parts,Storage);
    if (Id<0 || Id>=PosadkaLineup::Count || Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if (Id==PosadkaLineup::Kalina)
        return Kalina::Build(Panel,Parts,Storage,0) && SamaraKits::Apply(Id,Panel,Style,Parts,Storage);
    if (Id==PosadkaLineup::Troyka)
        return Troyka::Build(Panel,Parts,Storage) && ClassicGlass::Apply(Id,Panel,Parts,Storage) &&
            SamaraKits::Apply(Id,Panel,Style,Parts,Storage) &&
            (Panel>0 || Windscreen::Attach(Id,Parts,Storage,ClassicGlass::Front));
    if (Id==PosadkaLineup::Tico)
        return Tico::Build(Panel,Parts,Storage) && SamaraKits::Apply(Id,Panel,Style,Parts,Storage);
    if (Id==PosadkaLineup::Lanos)
        return Lanos::Build(Panel,Parts,Storage) && SamaraKits::Apply(Id,Panel,Style,Parts,Storage);
    if (Id==PosadkaLineup::Matiz)
        return Matiz::Build(Panel,Parts,Storage,Style) && MatizMotor::Build(Panel,Parts,Storage) &&
            MatizCabin::Build(Panel,Parts,Storage);
    if (Trail || Mirror)
    {
        if (!Niva::Assemble(false,false,Panel,Parts,Storage,Trail,Mirror) ||
            (Trail && !NivaTrail::Apply(Panel,Parts,Storage))) return false;
    }
    else if (Id==PosadkaLineup::Priora)
    {
        if (!Samara::Build(PosadkaLineup::Ten,Panel,Parts,Storage)) return false;
    }
    else if (Id>=5 && !ShapeVersion(Id,Panel,Parts,Storage)) return false;
    if (Id && !PosadkaLineup::ClassicStyle(Id) && !PosadkaLineup::Samara(Id) && Id!=PosadkaLineup::Torp &&
        Id!=PosadkaLineup::Eleven && Id!=PosadkaLineup::Twelve &&
        !HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage)) return false;
    // Гаражный saray_base включает ручки и повторители, но не стекло пятой двери.
    if (Id!=PosadkaLineup::Fifteen && !PosadkaLineup::TenFamily(Id) &&
        !FactoryDetails::Build(Id,!Id && !Panel ? -1 : Panel,Parts,Storage)) return false;
    if (Id==0 || Id==1)
    {
        if (!EarlyClassic::Apply(Id,Panel,Parts,Storage)) return false;
        if (!Id && !EstateGlass::Apply(Panel,Parts,Storage)) return false;
        if (Id==1 && (!ClassicGlass::Apply(Id,Panel,Parts,Storage) ||
            !SamaraKits::Apply(Id,Panel,Style,Parts,Storage))) return false;
    }
    else if (PosadkaLineup::ClassicSedan(Id))
    {
        if (!ClassicSedans::Apply(Id,Panel,Parts,Storage) || !ClassicGlass::Apply(Id,Panel,Parts,Storage) ||
            !SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (PosadkaLineup::TenFamily(Id))
    {
        const bool Hatch=Id==PosadkaLineup::Twelve;
        const bool Wagon=Id==PosadkaLineup::Eleven;
        if (!Ten::Apply(Panel,Parts,Storage,Hatch,Wagon,Id==PosadkaLineup::Priora)) return false;
        if (Wagon && !Eleven::Apply(Panel,Parts,Storage)) return false;
        if (Hatch && !Twelve::Apply(Panel,Parts,Storage)) return false;
        if (!SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (Id==PosadkaLineup::Fifteen)
    {
        if (!Fifteen::Apply(Panel,Parts,Storage) || !SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (Id==PosadkaLineup::Torp)
    {
        if (!Torp::Apply(Panel,Parts,Storage) || !SamaraGlazing::Apply(Id,Panel,Parts,Storage) ||
            !SamaraKits::Apply(Id,Panel,Style,Parts,Storage)) return false;
    }
    else if (PosadkaLineup::Samara(Id))
    {
        return Sputniki::Apply(Id,Panel,Parts,Storage) && SamaraDoors::Apply(Id,Panel,Parts,Storage) &&
            SamaraCabin::Apply(Id,Panel,Parts,Storage) && (Panel>0 || Windscreen::Attach(Id,Parts,Storage)) &&
            SamaraShell::Apply(Id,Parts,Storage) && SamaraGlazing::Apply(Id,Panel,Parts,Storage) &&
            SamaraFlanks::Apply(Id,Panel,Parts,Storage) &&
            SamaraTrim::Apply(Id,Panel,Parts,Storage) && SamaraKits::Apply(Id,Panel,Style,Parts,Storage);
    }
    else return true;
    return Panel>0 || Windscreen::Attach(Id,Parts,Storage,PosadkaLineup::TenFamily(Id) ? TenWindow::Windscreen :
        !Id ? EstateGlass::Front : PosadkaLineup::ClassicStyle(Id) ? ClassicGlass::Front : nullptr);
}

// После всех замен кузова и оптики. Те же данные получают BakeVersions,
// штатные панели и автономный экспорт для контроля посадки.
inline bool BeforeContour(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,
                          int Style=0,FRefinedSection* Mirror=nullptr)
{
    if (!Assemble(Id,Panel,Parts,Storage,Style,Mirror)) return false;
    // У 2104 отдельный штатный блок mod_taillight_0 в мастерской.
    if (!Id && Panel==15) return OpticsDetail::Apply(Id,Panel,Parts,Storage);
    if (Panel< -1 || Panel>14 || Style) return true;
    return SurfaceForm::Apply(Id,Panel,Parts,Storage) && GlassSeat::Apply(Parts,Storage) &&
        OpticsDetail::Apply(Id,Panel,Parts,Storage);
}

inline bool Build(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,
                  int Style=0,FRefinedSection* Mirror=nullptr)
{
    if (!BeforeContour(Id,Panel,Parts,Storage,Style,Mirror)) return false;
    if (Panel< -1 || Panel>14) return true;
    if (!Style && !(RoofCrown::Apply(Id,Panel,Parts,Storage) && FenderCrown::Apply(Id,Panel,Parts,Storage) &&
        BumperForm::Apply(Id,Panel,Parts,Storage) && BodyContour::Apply(Id,Panel,Parts,Storage))) return false;
    if (PosadkaLineup::ClassicStyle(Id) && !ClassicRails::Fit(Id,Panel,Parts,Storage)) return false;
    return BrakeShield::Fit(Id,Panel,Parts,Storage) && RearClearance::Fit(Id,Panel,Parts,Storage) &&
           WheelLiner::Fit(Id,Panel,Parts,Storage) &&
           (Panel!=1 || HoodGrid::Fit(Parts,Storage,Id));
}
}
