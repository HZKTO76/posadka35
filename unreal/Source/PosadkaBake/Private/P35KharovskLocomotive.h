// Сквер у Пушкина, 9. На месте памятника (OSM 157912592) оказался обычный
// дом B2381, а сам Кч4-276 стоит восточнее. Работает до прохода StreetLamps.
#pragma once

#include "P35Mesh.h"
#include "P35Kch4Front.h"
#include "P35Kch4Cab.h"
#include "P35Kch4Gear.h"
#include <numbers>
#include <string_view>
#include <utility>

namespace PosadkaBake::KharovskLocomotive
{
struct Buffer
{
    std::vector<FVertex> V;
    std::vector<uint32_t> I;
};
using Storage=std::vector<Buffer>;
using Mesh=std::vector<FSection>;

inline std::string_view Partner(std::string_view Name)
{
    if (Name=="city_18") return "detail_18";
    if (Name=="detail_18") return "city_18";
    return {};
}

inline uint64_t Hash(std::span<const uint8_t> File)
{
    uint64_t H=14695981039346656037ULL;
    for (uint8_t B:File) H=(H^B)*1099511628211ULL;
    return H;
}

// Все интервалы относятся к исходным P35M, границы включены.
// Подиум, рельсы, экипажная часть и кабина перемещаются единым телом.
enum class Action : uint8_t { Unseen, Keep, Remove, Move };
struct Range
{
    uint32_t Section,Material,First,Last;
    Action Edit=Action::Remove;
};
inline constexpr Range CityRanges[]={
    {3,70,5994,6025}, {5,65,54,63}, {6,66,7459,7502}, {8,67,178,187},
    {8,67,304,311}, {11,76,96,127}, {12,64,300,311},
    {3,70,7908,7917,Action::Move}, {6,66,10070,10121,Action::Move},
    {10,71,942,2431,Action::Move}, {14,68,342,365,Action::Move},
    {18,84,0,3,Action::Move}, {19,143,0,11,Action::Move}};
inline constexpr Range DetailRanges[]={
    {3,66,192,255}, {3,66,29738,30057}, {4,1,54,71}, {4,1,514,525},
    {6,71,19980,20041}, {7,76,3578,3609}, {11,70,11672,11715},
    {23,67,678,827}, {23,67,1126,1261}, {24,81,78,103}};

// Координаты в см от центра плитки (13000, -65000). Ось нового места
// берём из B2381 (3.131 рад), сохраняем исходную сторону передка.
// Грунт в центрах по MI78, грани 4148 и 4082. Верх на 60 см над грунтом.
inline void Relocate(FVertex& V)
{
    constexpr double Angle=std::numbers::pi-3.131-.05;
    const double C=std::cos(Angle),S=std::sin(Angle);
    const double X=V.Position[0]-8400.,Y=V.Position[1]-6100.;
    V.Position[0]=float(7630.+C*X-S*Y);
    V.Position[1]=float(7240.+S*X+C*Y);
    V.Position[2]=float(V.Position[2]+(120.132410-108.077101));
    const double NX=V.Normal[0],NY=V.Normal[1];
    V.Normal[0]=float(C*NX-S*NY);
    V.Normal[1]=float(S*NX+C*NY);
}

inline bool Locate(std::string_view Name,std::span<const uint8_t> Data,std::span<const uint8_t> Other,
                    Mesh& Sections,Storage& Store)
{
    if (Partner(Name).empty()) return false;
    const bool City=Name=="city_18";
    const auto Main=City ? Data : Other,Decor=City ? Other : Data;
    if (Main.size()!=3875184 || Decor.size()!=9685956 ||
        Hash(Main)!=0x38238c6368cf24c9ULL || Hash(Decor)!=0x0b02632b73744995ULL) return false;
    Mesh Parts;
    if (Parse(Data,Parts) || Parts.size()!=(City ? 20u : 37u)) return false;
    const std::span<const Range> Edits=City ? std::span<const Range>(CityRanges)
                                            : std::span<const Range>(DetailRanges);
    Storage Buffers(Parts.size());
    uint32_t Removed=0,Moved=0;
    for (size_t K=0;K<Parts.size();++K)
    {
        FSection& P=Parts[K];
        std::vector<Action> Faces;
        for (const auto& R:Edits)
        {
            if (R.Section!=K) continue;
            if (R.Material!=P.Material || R.Last>=P.NumIndices/3) return false;
            if (Faces.empty()) Faces.resize(P.NumIndices/3,Action::Keep);
            for (uint32_t T=R.First;T<=R.Last;++T)
            {
                if (Faces[T]!=Action::Keep) return false;
                Faces[T]=R.Edit;
            }
        }
        if (Faces.empty()) continue;
        // Удаляем и вершины. При общем индексе с соседней постройкой
        // или несогласованных границах отказываемся от всей операции.
        std::vector<Action> Uses(P.NumVertices,Action::Unseen);
        for (uint32_t I=0;I<P.NumIndices;++I)
        {
            auto& A=Uses[P.IndexAt(I)];
            if (A!=Action::Unseen && A!=Faces[I/3]) return false;
            A=Faces[I/3];
        }
        auto& B=Buffers[K];
        B.V.reserve(P.NumVertices);
        B.I.reserve(P.NumIndices);
        std::vector<uint32_t> Map(P.NumVertices);
        for (uint32_t I=0;I<P.NumVertices;++I)
        {
            if (Uses[I]==Action::Unseen) return false;
            if (Uses[I]==Action::Remove) { ++Removed; continue; }
            Map[I]=uint32_t(B.V.size());
            B.V.push_back(P.Vertex(I));
            if (Uses[I]==Action::Move) { Relocate(B.V.back()); ++Moved; }
        }
        for (uint32_t I=0;I<P.NumIndices;++I)
            if (Faces[I/3]!=Action::Remove) B.I.push_back(Map[P.IndexAt(I)]);
        P={P.Material,uint32_t(B.V.size()),uint32_t(B.I.size()),
           reinterpret_cast<const uint8_t*>(B.V.data()),reinterpret_cast<const uint8_t*>(B.I.data())};
    }
    if (Removed!=(City ? 298u : 1030u) || Moved!=(City ? 3246u : 0u)) return false;
    Store=std::move(Buffers);
    Sections=std::move(Parts);
    return true;
}

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Data,std::span<const uint8_t> Other,
                    Mesh& Sections,Storage& Store)
{
    Mesh Parts;
    Storage Buffers;
    if (!Locate(Name,Data,Other,Parts,Buffers)) return false;
    if (Name=="city_18")
    {
        // Gear consumes the original wheel slots. Front compacts the
        // old drum after that. Both use the common frame of the plinth.
        for (uint32_t K:{6u,10u,14u})
        {
            auto& B=Buffers[K];
            if (!Gear::Build(K,B.V,B.I) || !Front::Build(K,B.V,B.I)) return false;
            if (K==6 && !Cab::Build(Parts[18],B.V,B.I)) return false;
            Parts[K]={Parts[K].Material,uint32_t(B.V.size()),uint32_t(B.I.size()),
                      reinterpret_cast<const uint8_t*>(B.V.data()),reinterpret_cast<const uint8_t*>(B.I.data())};
        }
    }
    Store=std::move(Buffers);
    Sections=std::move(Parts);
    return true;
}
}
