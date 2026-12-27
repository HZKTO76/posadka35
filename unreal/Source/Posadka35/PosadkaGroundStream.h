// Пул участков живого грунта для ISM. В пределах квадрата 32×32 м машины и
// пешеходы видят одну и ту же расстановку. Переиспользуем только слоты той же модели.
#pragma once

#include "PosadkaFlora.h"

namespace PosadkaFlora
{
class Stream
{
    static constexpr int Side=32, Margin=14, Types=6;
    static constexpr int Range=(CullRadius(4)+Margin+Side-1)/Side, Span=Range*2+1;
    struct Tile
    {
        int X=0,Y=0;
        unsigned Mask=0,Pending=0;
        std::array<int,Types> Slot{-1,-1,-1,-1,-1,-1};
    };
    std::array<Tile,Span*Span> Tiles{};
    std::array<std::vector<int>,Types> Free;
    int Created=0;

    static int Index(int I) { return (I%Span+Span)%Span; }
    static unsigned Request(double X,double Y,int I,int J)
    {
        const double DX=std::max(0.,std::abs(X-(I+.5)*Side)-Side*.5);
        const double DY=std::max(0.,std::abs(Y-(J+.5)*Side)-Side*.5);
        unsigned Mask=0;
        for (int T=0;T<Types;++T)
        {
            const int Radius=CullRadius(T)+Margin;
            if (DX*DX+DY*DY<=Radius*Radius) Mask|=1u<<T;
        }
        return Mask;
    }

public:
    // Граница по проекциям кругов на оси. Хранится не больше числа квадратов,
    // которые могут понадобиться одновременно каждой отдельной модели.
    static constexpr int MaxSlots=[]{
        int N=0;
        for (int T=0;T<Types;++T)
        {
            const int Length=2*(CullRadius(T)+Margin)/Side+2;
            N+=Length*Length;
        }
        return N;
    }();
    int Slots() const { return Created; }

    // Один поток живёт с одним неизменным полем. Массив в Add доступен до возврата.
    template<class Unload,class Upload>
    void Update(const Field& FieldData,double X,double Y,Unload Remove,Upload Add)
    {
        constexpr double Limit=(16384+Range)*Side;
        const bool Inside=std::abs(X)<=Limit && std::abs(Y)<=Limit;
        const int CX=Inside ? int(std::floor(X/Side)) : 0;
        const int CY=Inside ? int(std::floor(Y/Side)) : 0;
        // Любые Span подряд идущих координат попадают в разные ячейки кольца.
        // До добавления новых групп освобождаем все выбывшие, включая телепорт.
        for (int J=CY-Range;J<=CY+Range;++J)
            for (int I=CX-Range;I<=CX+Range;++I)
            {
                Tile& B=Tiles[Index(J)*Span+Index(I)];
                const unsigned Wanted=Inside ? Request(X,Y,I,J) : 0;
                const unsigned Kept=B.X==I && B.Y==J ? B.Mask&Wanted : 0;
                for (int T=0;T<Types;++T)
                    if (B.Slot[T]>=0 && !(Kept&(1u<<T)))
                    {
                        Remove(B.Slot[T],T);
                        Free[T].push_back(B.Slot[T]);
                        B.Slot[T]=-1;
                    }
                B.X=I;
                B.Y=J;
                B.Pending=Wanted&~Kept;
                B.Mask=Wanted; // в том числе пустые группы, чтобы не обходить их снова
            }
        std::array<std::vector<Plant>,Types> Group;
        for (auto& B : Tiles)
        {
            if (!B.Pending) continue;
            for (int J=2*B.Y;J<=2*B.Y+1;++J)
                for (int I=2*B.X;I<=2*B.X+1;++I)
                {
                    const int Id=FieldData.Find(I,J);
                    if (Id<0) continue;
                    for (const auto& P : FieldData.Emit(Id))
                        if (B.Pending&(1u<<P.Type)) Group[P.Type].push_back(P);
                }
            for (int T=0;T<Types;++T)
            {
                if (Group[T].empty()) continue;
                auto& Pool=Free[T];
                if (Pool.empty()) B.Slot[T]=Created++;
                else
                {
                    B.Slot[T]=Pool.back();
                    Pool.pop_back();
                }
                Add(B.Slot[T],T,Group[T]);
                Group[T].clear();
            }
        }
    }
};
}
