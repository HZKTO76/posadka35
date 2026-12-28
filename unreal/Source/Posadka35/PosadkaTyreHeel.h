// Пятка наружной боковины R14. Новый ряд принимает изгиб у закраины,
// пока борт ещё не сошёл. Сеть целой шины и вершины самой прорези не меняем.
#pragma once
#include "PosadkaTyreCut.h"
#include <numbers>

namespace PosadkaTyres::Cut
{
inline bool SupportHeel(Mesh& Part,double Side,double Flange)
{
    // У SetRim получается 18,9 + 0,2. После округления в экспорте это 19,1.
    if (!(std::abs(Flange-19.1)<1.e-6) || std::abs(Side)!=1. || Part.Indices.size()%3 ||
        Part.Nodes.size()>300000 || Part.Indices.size()>900000) return false;
    // Ищем пояс по сечению исходного профиля в сантиметрах. После импорта
    // изменяются индексы и дубли на UV-швах. Сначала проверяем весь пояс.
    const auto Row=[&](std::uint32_t Id)
    {
        const auto& P=Part.Nodes[Id].P;
        const double Y=P.Y*Side;
        if (std::abs(Y-7.525)<.001 && std::abs(P.X*P.X+P.Z*P.Z-18.9*18.9)<.05) return 1;
        if (std::abs(Y-8.3125)<.001 && std::abs(P.X*P.X+P.Z*P.Z-19.68*19.68)<1.) return 2;
        return 0;
    };
    struct Face { std::uint32_t Start,Odd; };
    std::array<Face,240> Faces;
    std::array<bool,240> Seen{};
    std::size_t Count=0;
    auto& Ids=Part.Indices;
    for (std::uint32_t J=0;J<Ids.size();J+=3)
    {
        if (Ids[J]>=Part.Nodes.size() || Ids[J+1]>=Part.Nodes.size() || Ids[J+2]>=Part.Nodes.size()) return false;
        const int A=Row(Ids[J]);
        if (!A) continue;
        const int B=Row(Ids[J+1]),C=Row(Ids[J+2]);
        if (!B || !C || (A==B && A==C)) continue;
        // На каждом из 48 секторов профиля одно ребро на пятке и
        // четыре на боковине. Дубли не могут подменить пропущенный сектор.
        const std::uint32_t Odd=A==B ? 2 : A==C ? 1 : 0;
        const auto Left=Ids[J+(Odd+1)%3],Right=Ids[J+(Odd+2)%3];
        const bool Base=Row(Left)==1;
        const auto& L=Part.Nodes[Left].P;
        const auto& R=Part.Nodes[Right].P;
        if (std::abs((L-R).Length()-(Base ? 2.47224 : .64422))>.002) return false;
        const int Sectors=Base ? 48 : 192;
        const double Phase=(std::atan2(L.Z+R.Z,L.X+R.X)/std::numbers::pi+1.)*(.5*Sectors);
        if (!(Phase>=0. && Phase<Sectors) || std::abs(Phase-int(Phase)-.5)>.01) return false;
        const int Slot=(Base ? 0 : 48)+int(Phase);
        if (Seen[Slot]) return false;
        Seen[Slot]=true;
        Faces[Count++]={J,Odd};
    }
    if (Count!=Faces.size()) return false;
    Part.Nodes.reserve(Part.Nodes.size()+2*Count);
    Ids.reserve(Ids.size()+6*Count);
    for (const auto [J,Odd]:Faces)
    {
        // Циклический сдвиг сохраняет обход. A лежит на одном краю
        // полосы, B и C на другом. На общем ребре всегда считаем изнутри.
        const auto A=Ids[J+Odd],B=Ids[J+(Odd+1)%3],C=Ids[J+(Odd+2)%3];
        const auto Insert=[&](std::uint32_t End)
        {
            const auto& U=Part.Nodes[A];
            const auto& V=Part.Nodes[End];
            const auto Id=std::uint32_t(Part.Nodes.size());
            Part.Nodes.push_back(Row(A)==1 ? Blend(U,V,.48) : Blend(V,U,.48));
            return Id;
        };
        const auto X=Insert(B),Y=Insert(C);
        Ids[J]=A; Ids[J+1]=X; Ids[J+2]=Y;
        Ids.insert(Ids.end(),{X,B,C,X,C,Y});
    }
    return true;
}
}
