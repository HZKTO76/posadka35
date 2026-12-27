// Чтение P35M без зависимостей от редактора. Секции ссылаются на исходный буфер.
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

namespace PosadkaBake
{
static_assert(std::endian::native == std::endian::little);
struct FVertex
{
    float Position[3], Normal[3], UV[2];
    uint8_t Color[4];
};
static_assert(sizeof(FVertex) == 36);

struct FSection
{
    uint32_t Material, NumVertices, NumIndices;
    const uint8_t* Vertices;
    const uint8_t* Indices;

    FVertex Vertex(uint32_t Index) const
    {
        FVertex V;
        std::memcpy(&V, Vertices + Index * sizeof(V), sizeof(V));
        return V;
    }

    uint32_t IndexAt(uint32_t Index) const
    {
        uint32_t Value;
        std::memcpy(&Value, Indices + Index * sizeof(Value), sizeof(Value));
        return Value;
    }
};

// Проверяем всю модель до создания ресурса. Нельзя передавать повреждённые индексы
// в FMeshDescription: редактор может остановиться на внутренней проверке.
inline const char* Parse(std::span<const uint8_t> Bytes, std::vector<FSection>& Sections)
{
    Sections.clear();
    if (Bytes.size() < 12 || std::memcmp(Bytes.data(), "P35M", 4) != 0)
        return "Missing P35M header";
    Bytes = Bytes.subspan(4);
    auto ReadU32 = [&Bytes]()
    {
        uint32_t Value;
        std::memcpy(&Value, Bytes.data(), sizeof(Value));
        Bytes = Bytes.subspan(sizeof(Value));
        return Value;
    };
    if (ReadU32() != 1)
        return "Unsupported P35M version";
    const uint32_t Count = ReadU32();
    if (Count == 0 || Count > 65535)
        return "Invalid section count";
    for (uint32_t I = 0; I < Count; ++I)
    {
        if (Bytes.size() < 12)
            return "Truncated section header";
        FSection S{ReadU32(), ReadU32(), ReadU32(), nullptr, nullptr};
        const uint64_t VBytes = uint64_t(S.NumVertices) * sizeof(FVertex);
        const uint64_t IBytes = uint64_t(S.NumIndices) * sizeof(uint32_t);
        if (S.NumVertices < 3 || S.NumIndices < 3 || S.NumIndices % 3 || VBytes + IBytes > Bytes.size())
            return "Invalid vertex or index count";
        S.Vertices = Bytes.data();
        S.Indices = S.Vertices + VBytes;
        Bytes = Bytes.subspan(VBytes + IBytes);
        for (uint32_t J = 0; J < S.NumVertices; ++J)
        {
            const FVertex V = S.Vertex(J);
            float N2 = 0;
            for (int Axis = 0; Axis < 3; ++Axis)
            {
                if (!std::isfinite(V.Position[Axis])) return "Invalid position";
                N2 += V.Normal[Axis] * V.Normal[Axis];
            }
            if (!std::isfinite(N2) || N2 < 1.e-8f) return "Invalid normal";
            if (!std::isfinite(V.UV[0]) || !std::isfinite(V.UV[1])) return "Invalid UV";
        }
        for (uint32_t J = 0; J < S.NumIndices; J += 3)
        {
            const uint32_t A = S.IndexAt(J), B = S.IndexAt(J+1), C = S.IndexAt(J+2);
            if (A >= S.NumVertices || B >= S.NumVertices || C >= S.NumVertices)
                return "Index outside section";
            if (A == B || B == C || A == C)
                return "Duplicate index in triangle";
        }
        Sections.push_back(S);
    }
    return Bytes.empty() ? nullptr : "Trailing P35M data";
}
}
