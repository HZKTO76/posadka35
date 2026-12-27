// Отдельная сборка для M150. В профиле резины используем сечения высокой
// шины до нанесения старого клейма. Ни ступица, ни колпак донора не нужны.
#pragma once
#include "P35MatizRim.h"
#include "../../Posadka35/PosadkaFactoryWheel.h"

namespace PosadkaBake::MatizRim
{
template<class SaveMesh>
bool Bake(std::string_view Name,const std::vector<FSection>& Source,SaveMesh Save)
{
    if (Name!="klassik_wheel_fl" && Name!="klassik_wheel_fr") return false;
    const int Corner=Name.back()=='r';
    auto Parts=Source;
    FRefinedSection Trim;
    if (!WheelTrim::Prepare(Name,Parts,Trim,true) || Trim.Vertices.empty()) return false;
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
