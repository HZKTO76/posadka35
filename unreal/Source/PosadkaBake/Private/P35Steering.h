// Исключаем руль из цельного кузова только при запекании. Оригинальные P35M остаются цельными.
#pragma once
#include "P35Mesh.h"
#include "../../Posadka35/PosadkaCabin.h"

namespace PosadkaBake
{
// Входные секции уже проверены Parse. Новая секция ссылается на Storage до завершения AddSection.
inline bool SplitSteering(int Model,std::vector<FSection>& Body,const std::vector<FSection>& Reference,
                          std::vector<std::uint8_t>& Storage)
{
    const auto& Layout=PosadkaFleet::Cabin(Model);
    if (Model<=0 || PosadkaFleet::SplitIndex(Layout.Id)!=Model || Body.size()<2 || Reference.size()!=1) return false;
    auto& S=Body[1];
    const auto& Wheel=Reference.front();
    const std::uint32_t Start=Layout.SteeringFirst, Count=PosadkaFleet::SteeringVertices;
    if (S.Material!=1 || Wheel.Material!=1 || S.NumIndices!=S.NumVertices || S.NumVertices<Start+Count ||
        Start%3 || Count%3 || Wheel.NumIndices!=Count || Wheel.NumVertices!=Count) return false;

    // В этих двух секциях треугольники записаны подряд, без общих вершин.
    // При изменении порядка или формата не вырезаем чужой фрагмент панели приборов.
    for (std::uint32_t I=0; I<S.NumIndices; ++I)
        if (S.IndexAt(I)!=I) return false;
    const auto& Base=PosadkaFleet::Cabin(0).Pivot;
    const double Offset[]={Layout.Pivot.X-Base.X,Layout.Pivot.Y-Base.Y,Layout.Pivot.Z-Base.Z};
    for (std::uint32_t I=0; I<Count; ++I)
    {
        if (Wheel.IndexAt(I)!=I) return false;
        const auto A=S.Vertex(Start+I), B=Wheel.Vertex(I);
        for (int K=0;K<3;++K)
            if (std::abs(double(A.Position[K])-B.Position[K]-Offset[K])>.00002) return false;
        if (std::memcmp(A.Normal,B.Normal,sizeof(A.Normal)) || std::memcmp(A.UV,B.UV,sizeof(A.UV)) ||
            std::memcmp(A.Color,B.Color,sizeof(A.Color))) return false;
    }
    // Начало старого индексного буфера уже содержит нужную последовательность 0..N-1.
    Storage.resize((S.NumVertices-Count)*sizeof(FVertex));
    const auto Prefix=Start*sizeof(FVertex);
    std::memcpy(Storage.data(),S.Vertices,Prefix);
    std::memcpy(Storage.data()+Prefix,S.Vertices+Prefix+Count*sizeof(FVertex),Storage.size()-Prefix);
    S.Vertices=Storage.data();
    S.NumVertices-=Count;
    S.NumIndices-=Count;
    return true;
}
}
