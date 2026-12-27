// Ввод из tools/test/unreal-style.mjs для автономных проверок каталога и подвески.
#pragma once
#include "../Source/Posadka35/PosadkaGarageSave.h"
#include <cassert>
#include <iostream>

namespace PosadkaFixture
{
using namespace PosadkaStyle;
inline Catalog Read(PosadkaStickers::Editor& E)
{
    Catalog C;
    C.Base = "saray_base";
    std::string Row;
    while (std::getline(std::cin, Row))
    {
        std::istringstream In(Row);
        std::string Tag;
        In >> Tag;
        auto Pairs = [&](Build& List)
        {
            std::string Id;
            int I;
            while (In >> Id >> I) List[Id] = I;
        };
        if (Tag=="stamp")
        {
            auto& S=E.Stamps.emplace_back();
            In >> S.Id >> S.Lettering >> S.W >> S.H >> std::quoted(S.Group) >> std::quoted(S.Name);
            assert(In);
        }
        else if (Tag=="slot")
        {
            auto& S=C.Slots.emplace_back();
            In >> S.Id >> std::quoted(S.Name);
        }
        else if (Tag=="finish")
        {
            auto& F=C.Slots.back().Options.back().Finish;
            F.resize(5);
            for (double& V:F) In>>V;
            assert(In);
        }
        else if (Tag=="wrap")
        {
            auto& O=C.Slots.back().Options.back();
            In >> std::quoted(O.Atlas) >> std::quoted(O.Thumb) >> O.Panels;
            assert(In);
        }
        else if (Tag=="pin")
        {
            auto& P=C.Slots.back().Options.back().Pin;
            In >> P.X >> P.Y >> P.Z;
            assert(In);
        }
        else if (Tag=="center")
        {
            int I;
            In >> I;
            assert(I==0 || I==1);
            auto& P=C.WheelCenters[I];
            In >> P.X >> P.Y >> P.Z;
            assert(In);
        }
        else if (Tag=="view")
        {
            auto& V=C.Slots.back().Axles.emplace_back();
            In >> V.Yaw >> V.Pitch >> V.Dist >> V.T.X >> V.T.Y >> V.T.Z >> V.Duration;
            assert(In);
        }
        else if (Tag=="wheel" || Tag=="hub")
        {
            auto& O=C.Slots.back().Options.back();
            O.FixedToHub=Tag=="hub";
            auto& Line=O.BySize.emplace_back();
            std::string Name;
            while (In>>Name) Line.push_back(Name);
        }
        else if (Tag=="offset")
        {
            auto& O=C.Offsets.emplace_back();
            In >> O.Axle >> O.Metres;
            Pairs(O.When);
        }
        else if (Tag=="preset") Pairs(C.Preset);
        else if (Tag=="option")
        {
            auto& O=C.Slots.back().Options.emplace_back();
            In >> std::quoted(O.Name) >> std::quoted(O.Brand) >> std::quoted(O.Description) >> O.Price >> O.Logo
               >> std::quoted(O.Color) >> std::quoted(O.Mesh);
            assert(In);
            Pairs(O.Kit);
        }
        else if (Tag=="fit")
        {
            auto& F=C.Slots.back().Options.back().Fits.emplace_back();
            In >> std::quoted(F.Mesh);
            Pairs(F.When);
        }
        else assert(false);
    }
    assert(C.Init());
    return C;
}
}
