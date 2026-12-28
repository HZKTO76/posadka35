// Только шаблонные пристройки, пересекающие проезжую часть. Пары P35M
// проверяются целиком до исключения граней и до переработки фонарей.
#pragma once

#include "P35Molodezhnaya.h"
#include <algorithm>
#include <utility>

namespace PosadkaBake::Porches
{
struct Pair
{
    std::string_view City,Detail;
    uint64_t CityHash,DetailHash;
};

inline constexpr Pair Pairs[]={
    {"city_95","detail_95",0x04b71c29f26c27c0ULL,0x04212d1fcc807a99ULL},
    {"city_96","detail_96",0x7c4f60c96533eb1aULL,0xd6daba019440ebc2ULL},
    {"city_82","detail_82",0x4b068077a35846fbULL,0xa6959fb94206dbacULL},
    {"city_36","detail_36",0x5c0ccce83178cc61ULL,0x65f0b11f3b1a370aULL},
};

inline std::string_view Partner(std::string_view Name)
{
    for (const Pair& P:Pairs)
    {
        if (Name==P.City) return P.Detail;
        if (Name==P.Detail) return P.City;
    }
    return {};
}

// По материалу и номеру первой грани. Фундамент, стенки с дверью, крыша,
// затем накладки ступеней, фурнитура, порог и стойки. Только у B2596
// шесть граней стен попали в отдельный материал 77.
struct Porch
{
    std::string_view Tile;
    uint32_t Foundation,Wall,Roof,Steps,Hardware,Sill,Trim;
    uint32_t Separate=0;
};

inline constexpr Porch Sites[]={
    {"city_95",10,10,8,452,1626,176,0},                 // B37, Молодёжная
    {"city_96",74,58,28,96,404,64,52},                 // B2558
    {"city_82",294,242,88,3654,10578,1738,208},        // B2041, пер. Строителей
    {"city_82",1542,1328,494,4122,12996,2986,1222,154},// B2596
    {"city_82",1574,1354,504,4134,13058,3018,1248},    // B2597
    {"city_36",138,114,48,1436,6826,5246,104},         // B396, Ручейная
};

struct Storage
{
    std::vector<Molodezhnaya::Buffer> Shed,PorchParts;
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,std::span<const uint8_t> Other,
                    std::vector<FSection>& Sections,Storage& Result)
{
    const auto Key=Partner(Name);
    if (Key.empty()) return false;
    const bool City=Name.starts_with("city_");
    const auto Tile=City ? Name : Key;
    const auto Hash=[](std::span<const uint8_t> Raw)
    {
        uint64_t H=14695981039346656037ULL;
        for (const uint8_t B:Raw.subspan(12)) H=(H^B)*1099511628211ULL;
        return H;
    };
    std::vector<FSection> Mesh,Mate;
    if (Parse(Bytes,Mesh) || Parse(Other,Mate)) return false;
    for (const auto& P:Pairs)
        if (P.City==Tile && (Hash(City ? Bytes : Other)!=P.CityHash || Hash(City ? Other : Bytes)!=P.DetailHash))
            return false;
    Storage Out;
    if (Tile=="city_96" && !Molodezhnaya::Prepare(Name,Mesh,Mate,Out.Shed)) return false;
    // Все диапазоны в 96 расположены до граней сарая в соответствующих секциях.
    Out.PorchParts.resize(Mesh.size());
    uint32_t Removed=0,Moved=0;
    for (size_t K=0;K<Mesh.size();++K)
    {
        auto& S=Mesh[K];
        std::vector<uint8_t> Action(S.NumIndices/3);
        bool Valid=true;
        const auto Mark=[&](uint32_t Material,uint32_t First,uint32_t Count,uint8_t Code=1)
        {
            if (S.Material!=Material) return;
            if (First+Count>Action.size()) {Valid=false; return;}
            std::fill_n(Action.begin()+First,Count,Code);
        };
        for (const auto& P:Sites) if (P.Tile==Tile)
        {
            if (City)
            {
                Mark(70,P.Foundation,22);
                Mark(76,P.Wall,P.Separate ? 16 : 22);
                if (P.Separate) Mark(77,P.Separate,6);
                Mark(65,P.Roof,2);
            }
            else
            {
                Mark(1,P.Steps,12);
                Mark(71,P.Hardware,62);
                Mark(76,P.Sill,32);
                Mark(81,P.Trim,26);
            }
        }
        if (Name=="detail_82")
        {
            // Адрес «пер. Строителей, 3». Оставляем и табличку, и окантовку
            // на той же высоте и оси. Отступ от стены пристройки был 0–17 мм.
            Mark(66,7142,8,2);
            Mark(73,18,4,2);
        }
        if (!Valid) return false;
        if (std::none_of(Action.begin(),Action.end(),[](auto A){return A!=0;})) continue;
        auto& Buffer=Out.PorchParts[K];
        std::vector<uint32_t> To(S.NumVertices,UINT32_MAX);
        std::vector<uint8_t> Move(S.NumVertices);
        for (uint32_t F=0;F<Action.size();++F)
        {
            if (Action[F]==1) {++Removed; continue;}
            if (Action[F]==2) ++Moved;
            for (uint32_t J=0;J<3;++J)
            {
                const auto I=S.IndexAt(F*3+J);
                if (To[I]!=UINT32_MAX && Move[I]!=Action[F]) return false;
                Move[I]=Action[F];
                To[I]=0;
                Buffer.Indices.push_back(I);
            }
        }
        for (uint32_t I=0;I<S.NumVertices;++I) if (To[I]!=UINT32_MAX)
        {
            auto V=S.Vertex(I);
            if (Move[I])
            {
                V.Position[0]+=199.9282f; // 200 sin(1,544)
                V.Position[1]+=5.358624f; // 200 cos(1,544)
            }
            To[I]=uint32_t(Buffer.Vertices.size());
            Buffer.Vertices.push_back(V);
        }
        for (auto& Index:Buffer.Indices) Index=To[Index];
        S={S.Material,uint32_t(Buffer.Vertices.size()),uint32_t(Buffer.Indices.size()),
           reinterpret_cast<const uint8_t*>(Buffer.Vertices.data()),
           reinterpret_cast<const uint8_t*>(Buffer.Indices.data())};
    }
    if (Removed!=(City ? 46u : 132u)*(Tile=="city_82" ? 3u : 1u) || Moved!=(Name=="detail_82" ? 12u : 0u))
        return false;
    Result=std::move(Out);
    Sections=std::move(Mesh);
    return true;
}
}
