#pragma once
#include "../Source/Posadka35/PosadkaClipMesh.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace ClipTrack
{
// Как при построении процедурного меша в PosadkaSparks, в локальных
// сантиметрах стенда. Искры хранят мировые метры и м/с.
inline void Write(const PosadkaPanels::Rack& Rack,const std::filesystem::path& Folder)
{
    std::ofstream Chips(Folder/"tabs.csv"),Sparks(Folder/"sparks.csv");
    Chips<<std::setprecision(9)<<"part,pin,steel,side,x0,y0,z0,x1,y1,z1,x2,y2,z2\n";
    for (const auto& P:Rack.Fragments.Parts())
    {
        if (P.Length<=0.) continue;
        PosadkaPanels::ClipMesh(P,[&](auto A,auto B,auto C,int Side)
        {
            Chips<<P.Source<<','<<P.Pin<<','<<P.Steel<<','<<Side;
            for (const auto V:{A,B,C}) Chips<<','<<V.Z*100.<<','<<-V.X*100.<<','<<V.Y*100.;
            Chips<<'\n';
        });
    }
    Sparks<<std::setprecision(9)<<"x,y,z,vx,vy,vz,life,heat\n";
    for (const auto& S:Rack.Sparks) if (S.Life>0.)
        Sparks<<S.X<<','<<S.Y<<','<<S.Z<<','<<S.Vx<<','<<S.Vy<<','<<S.Vz<<','<<S.Life<<','<<S.Heat<<'\n';
    if (!Chips.flush() || !Sparks.flush()) throw std::runtime_error("incomplete effect geometry");
}
}
