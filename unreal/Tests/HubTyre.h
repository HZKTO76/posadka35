// Штатные колёса игрока без сменного импорта, тюнинга и повреждений.
// Нужна полная выгрузка WheelTrim и заводских шин, без --stock-only.
#pragma once
#include "ReleaseMesh.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include "../Source/PosadkaBake/Private/P35FactoryRim.h"

namespace HubTyre
{
using PosadkaDamage::Point;

inline void Check(int Id,int Corner)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Corner<0 || Corner>=4)
        throw std::out_of_range("invalid car or wheel index");
}

inline Point Centre(int Id,int Corner)
{
    Check(Id,Corner);
    return PosadkaDamage::StockHub(Id,Corner);
}

inline std::string Name(int Id,int Corner)
{
    Check(Id,Corner);
    if (Id==PosadkaLineup::Matiz || PosadkaLineup::PressedDisc(Id))
        return PosadkaFactory::PressedTyre(Id,Corner);
    // На штатной Ниве шина от общего комплекта со стальным диском.
    if (PosadkaLineup::Offroad(Id)) return PosadkaFactory::Part(true,Corner);
    constexpr const char* Ends[]={"fl","fr","rl","rr"};
    return std::string(PosadkaDamage::Bodies::File(PosadkaLineup::Cars[Id].Base))+"_wheel_"+Ends[Corner];
}

// Возвращает только резину в локальных см ступицы. Centre, поворот,
// ход подвески и смещение при ударе вызывающий применяет отдельно.
inline void Load(ReleaseMesh::PanelMesh& Mesh,const std::filesystem::path& Wheels,int Id,int Corner)
{
    using namespace PosadkaBake;
    const auto File=Wheels/(Name(Id,Corner)+".p35");
    const auto Bytes=ReleaseMesh::Read(File);
    std::vector<FSection> Parts;
    if (const auto* Error=Parse(Bytes,Parts)) throw std::runtime_error(File.string()+": "+Error);
    std::vector<FRefinedSection> Storage;
    FRefinedSection Seat;
    std::vector<FSection> Rim,Tyre;
    if (!Id)
    {
        // В выгрузке «Сарая» секция 13 совпадает с mod_tyre_0_* по
        // протектору и боковинам. Для сменного обода UE достраивает борт.
        if (Parts.size()!=4 || Parts.front().Material!=13 || !FactoryRim::SeatTyre(Parts,Seat))
            throw std::runtime_error("invalid wagon wheel: "+File.string());
    }
    else if (!PosadkaLineup::SplitRims(Id))
    {
        const bool Steel=PosadkaLineup::Cars[Id].Base==1;
        if (Parts.size()!=1 || !FactoryRim::Split(Parts.front(),PosadkaFactory::Diameter(Steel),Steel,Storage,Rim,Tyre)
            || Tyre.size()!=1) throw std::runtime_error("cannot separate wheel: "+File.string());
        Parts.swap(Tyre);
    }
    else if (Parts.size()!=1 || Parts.front().Material!=1)
        throw std::runtime_error("invalid stock tyre: "+File.string());

    const auto& S=Parts.front();
    const double Scale=PosadkaLineup::WheelScale(Id),Width=PosadkaLineup::WheelWidthScale(Id);
    Mesh={};
    Mesh.Rest.reserve(S.NumVertices);
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        Mesh.Rest.push_back({V.Position[0]*Scale,V.Position[1]*Width,V.Position[2]*Scale});
    }
    Mesh.Faces.reserve(S.NumIndices/3);
    for (unsigned I=0;I<S.NumIndices;I+=3)
        Mesh.Faces.push_back({S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2)});
    if (Mesh.Faces.empty()) throw std::runtime_error("empty tyre: "+File.string());
    Mesh.Split(0,unsigned(Mesh.Faces.size()));
    Mesh.Bounds.resize(Mesh.Faces.size());
    Mesh.Now.resize(Mesh.Rest.size());
    Mesh.Update(nullptr,{});
}
}
