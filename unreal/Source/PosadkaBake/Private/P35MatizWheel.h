// Отдельная сборка для M150. В профиле резины используем сечения высокой
// шины до нанесения старого клейма. Ни ступица, ни колпак донора не нужны.
#pragma once
#include "P35MatizRim.h"
#include "../../Posadka35/PosadkaFactoryWheel.h"

namespace PosadkaBake::MatizRim
{
// R14 семейства 2112. Увеличиваем на полдюйма радиус обода и посадочного
// борта, оставляя крепёж 4×98, наружную ширину и беговую дорожку на месте.
inline constexpr double Seat13=18.9, InchStep=1.27;

inline bool BuildTwelve(int Corner,std::vector<FRefinedSection>& Storage,std::vector<FSection>& Rim)
{
    if (!Build<PosadkaLineup::SamaraBase>(Corner,PosadkaFactory::Diameter(true),Storage,Rim)) return false;
    for (int I:{0,1}) for (auto& V:Storage[I].Vertices)
        FactoryRim::Resize(V,Seat13,InchStep);
    // Клапан сдвигается целиком, без растяжения резьбы и колпачка.
    for (auto& V:Storage[2].Vertices)
        if (FactoryRim::Radius(V)>Seat13-2.)
        {
            V.Position[0]+=float((Corner%2 ? 1 : -1)*InchStep*std::cos(2.));
            V.Position[2]+=float(InchStep*std::sin(2.));
        }
    return true;
}

inline void Bead14(FVertex& V)
{
    // До максимальной ширины боковины сжимаем и саму резину, и клеймо.
    // Отсчёт по плоскости каждой из 48 граней удерживает надпись на хорде.
    constexpr double Bulge=23.11,Step=Builder::Circle/48.,Slope=1.-InchStep/(Bulge-Seat13);
    const double R=FactoryRim::Radius(V);
    if (R>=Bulge-1.e-5) return;
    const double X=V.Position[0]/R,Z=V.Position[2]/R;
    const double Offset=std::remainder(std::atan2(Z,X)-.5*Step,Step);
    const double Chord=std::cos(.5*Step)/std::cos(Offset);
    const double Tangent=1.+(1.-Slope)*(Bulge*Chord/R-1.);
    V.Position[0]=float(V.Position[0]*Tangent);
    V.Position[2]=float(V.Position[2]*Tangent);
    // Обратная транспонированная матрица в плоскости колеса.
    const double A=(X*V.Normal[0]+Z*V.Normal[2])/Slope;
    const double B=(X*V.Normal[2]-Z*V.Normal[0]-(Tangent-Slope)*std::tan(Offset)*A)/Tangent;
    const double L=std::hypot(A,B,double(V.Normal[1]));
    V.Normal[0]=float((X*A-Z*B)/L);
    V.Normal[1]=float(V.Normal[1]/L);
    V.Normal[2]=float((Z*A+X*B)/L);
}

// Шины штамповок с рельефной маркировкой на внешней боковине.
// Радиус и ширину узла задаёт PosadkaLineup при установке на ступицу.
template<class SaveMesh>
bool BakeTyres(std::string_view Name,const std::vector<FSection>& Source,SaveMesh Save)
{
    if (Name!="klassik_wheel_fl" && Name!="klassik_wheel_fr") return false;
    const int Corner=Name.back()=='r';
    for (int Id:{PosadkaLineup::Tico,PosadkaLineup::Lanos,PosadkaLineup::SamaraBase,PosadkaLineup::Twelve})
    {
        const auto Size=Id==PosadkaLineup::Tico ? "135/80 R12" : Id==PosadkaLineup::Lanos ? "175/70 R13" :
            Id==PosadkaLineup::Twelve ? "175/65 R14" : "165/70 R13";
        auto Parts=Source;
        FRefinedSection Trim;
        std::vector<FRefinedSection> Storage;
        std::vector<FSection> Rim,Tyre;
        if (!WheelTrim::Prepare(Name,Parts,Trim,Size) || Trim.Vertices.empty() ||
            !FactoryRim::Split(Parts[0],PosadkaFactory::Diameter(true),true,Storage,Rim,Tyre) ||
            Tyre.size()!=1) return false;
        if (Id==PosadkaLineup::Twelve)
            for (auto& V:Storage.back().Vertices) Bead14(V);
        if (!Save(PosadkaFactory::PressedTyre(Id,Corner),Tyre)) return false;
    }
    return true;
}

template<class SaveMesh>
bool Bake(std::string_view Name,const std::vector<FSection>& Source,SaveMesh Save)
{
    if (Name!="klassik_wheel_fl" && Name!="klassik_wheel_fr") return false;
    const int Corner=Name.back()=='r';
    auto Parts=Source;
    FRefinedSection Trim;
    if (!WheelTrim::Prepare(Name,Parts,Trim,"155/65 R13") || Trim.Vertices.empty()) return false;
    std::vector<FRefinedSection> Storage;
    std::vector<FSection> Rim,Tyre;
    if (!FactoryRim::Split(Parts[0],PosadkaFactory::Diameter(true),true,Storage,Rim,Tyre) ||
        Tyre.size()!=1 || !Save(PosadkaFactory::Compact(Corner),Tyre)) return false;
    for (int Size=0;Size<4;++Size)
    {
        if (!Build(Corner,Size,Storage,Rim) || !Save(PosadkaFactory::Compact(Corner,Size),Rim)) return false;
    }
    return true;
}
}
