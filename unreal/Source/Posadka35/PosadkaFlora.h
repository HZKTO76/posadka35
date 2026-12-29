// Растительность Харовска. Индекс участков и позы экземпляров без зависимостей от UE.
// Координаты мировые в метрах UE, азимут в радианах, размеры — множители модели.
#pragma once

#include "PosadkaPitch.h"
#include "PosadkaWalk.h"
#include "PosadkaWaterFlora.h"
#include "PosadkaSquareFlora.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <numbers>
#include <span>
#include <unordered_map>
#include <vector>

namespace PosadkaFlora
{
struct Plant
{
    double X,Y,Z,Yaw,Width,Height;
    int Type;
};

constexpr int CullRadius(int Type)
{
    return Type==4 ? 100 : Type==5 ? 30 : 55;
}

// Необязательный разреженный слой P35F. X,Y — метровая ячейка,
// DX,DY — смещение в 1/256 м, Z — отметка опоры в миллиметрах.
struct Seed
{
    std::int16_t X,Y;
    std::uint8_t DX,DY;
    std::int16_t Z;
    std::uint8_t Height,Type;
};

class Field
{
    static constexpr int Side=16, Margin=8, Range=(CullRadius(4)+Margin+Side-1)/Side;
    static constexpr std::size_t Step=6, Payload=Side*Side*Step;
    struct Block
    {
        int X,Y,Radius,Count;
        std::array<std::uint8_t,Payload> Cells;
    };
    std::vector<Block> Blocks;
    std::unordered_map<std::uint32_t,int> Lookup;

    static int Signed(const std::uint8_t* P)
    {
        const int V=P[0]+256*P[1];
        return V<32768 ? V : V-65536;
    }
    static std::uint32_t Word(const std::uint8_t* P)
    {
        return P[0] | (std::uint32_t(P[1])<<8) | (std::uint32_t(P[2])<<16) | (std::uint32_t(P[3])<<24);
    }
    static std::uint32_t Key(int X,int Y)
    {
        return std::uint16_t(X) | (std::uint32_t(std::uint16_t(Y))<<16);
    }
    // hs из js/flora.js. Беззнаковое переполнение повторяет Math.imul на отрицательных
    // координатах. На результат не влияет порядок загрузки и удаления соседей.
    static double Hash(int I,int J,std::uint32_t Seed)
    {
        auto N=std::uint32_t(I)*374761393u+std::uint32_t(J)*668265263u+Seed*1274126177u;
        N=(N^(N>>13))*1274126177u;
        return double(N^(N>>16))/4294967296.;
    }

public:
    static constexpr int MaxVisible=(2*Range+1)*(2*Range+1);
    int Count() const { return int(Blocks.size()); }
    int Find(int BlockX,int BlockY) const
    {
        if (BlockX<-32768 || BlockX>32767 || BlockY<-32768 || BlockY>32767) return -1;
        const auto It=Lookup.find(Key(BlockX,BlockY));
        return It==Lookup.end() ? -1 : It->second;
    }

    bool Load(const std::uint8_t* Data,std::size_t Size,std::span<const Seed> Extra={},
              bool KeepStream=false,bool KeepSquare=false)
    {
        if (!Data || Size<12 || std::memcmp(Data,"P35F",4) || Word(Data+4)!=1) return false;
        const auto N=Word(Data+8);
        if (!N || N>0x7fffffffu || (Size-12)%(4+Payload) || (Size-12)/(4+Payload)!=N) return false;
        // Проверяем весь файл до замены рабочего поля. В памяти оставляем ячейки
        // в исходных шести байтах, разворачиваем трансформы только для новых участков.
        Field Next;
        // Резервируем верхнюю границу добавки, чтобы первый новый
        // блок не вызвал перевыделение всего массива из десятков МБ.
        std::size_t Capacity=N;
        std::uint32_t Last=0;
        for(const Seed& S:Extra)
        {
            const auto Id=Key(int(std::floor(double(S.X)/Side)),int(std::floor(double(S.Y)/Side)));
            if(&S==Extra.data() || Id!=Last) ++Capacity;
            Last=Id;
        }
        if(Capacity>0x7fffffffu) return false;
        Next.Blocks.reserve(Capacity);
        Next.Lookup.reserve(Capacity);
        const auto* P=Data+12;
        for (std::uint32_t Id=0;Id<N;++Id,P+=4+Payload)
        {
            const int X=Signed(P),Y=Signed(P+2);
            if (!Next.Lookup.emplace(Key(X,Y),int(Id)).second) return false;
            Block B;
            B.X=X;
            B.Y=Y;
            B.Radius=B.Count=0;
            std::memcpy(B.Cells.data(),P+4,Payload);
            for (std::size_t K=0;K<Payload;K+=Step)
            {
                if (!B.Cells[K+4]) continue;
                const int Type=B.Cells[K+5];
                if (Type!=0 && Type!=3 && Type!=4 && Type!=5) return false;
                B.Radius=std::max(B.Radius,CullRadius(Type));
                ++B.Count;
            }
            Next.Blocks.push_back(B);
        }
        // Дополняем загруженные блоки до обмена, не копируя весь P35F.
        // Чужую клетку не заменяем. Неудачный импорт сохраняет старое поле.
        for(const Seed& S:Extra)
        {
            if(!S.Height || (S.Type!=0 && S.Type!=3 && S.Type!=4 && S.Type!=5)) return false;
            const int X=int(std::floor(double(S.X)/Side)),Y=int(std::floor(double(S.Y)/Side));
            const auto It=Next.Lookup.emplace(Key(X,Y),int(Next.Blocks.size()));
            if(It.second) Next.Blocks.push_back(Block{X,Y,0,0,{}});
            Block& B=Next.Blocks[It.first->second];
            auto* C=B.Cells.data()+Step*((S.Y-Y*Side)*Side+S.X-X*Side);
            if(C[4]) return false;
            C[0]=S.DX;
            C[1]=S.DY;
            C[2]=std::uint8_t(S.Z);
            C[3]=std::uint8_t(std::uint16_t(S.Z)>>8);
            C[4]=S.Height;
            C[5]=S.Type;
            B.Radius=std::max(B.Radius,CullRadius(S.Type));
            ++B.Count;
        }
        // Сверяем только исходные записи P35F после проверки всех блоков
        // и добавок. Поиск выполняется при загрузке, без работы в тиках.
        const auto ApplyMask=[&](const auto& Spans,const auto& Original)
        {
            for(const auto& Patch:Spans)
            {
                const int Id=Next.Find(Patch.X,Patch.Y);
                if(Id<0 || std::uint32_t(Id)>=N) continue;
                auto& B=Next.Blocks[Id];
                const auto* Raw=Data+12+std::size_t(Id)*(4+Payload)+4;
                for(auto I=Patch.Begin;I<Patch.End;++I)
                {
                    const auto& Cell=Original[I];
                    const auto K=std::size_t(Cell[0])*Step;
                    if(std::memcmp(Raw+K,Cell+1,Step)==0) B.Cells[K+4]=0;
                }
                B.Count=B.Radius=0;
                for(std::size_t K=0;K<Payload;K+=Step)
                    if(B.Cells[K+4])
                    {
                        ++B.Count;
                        B.Radius=std::max(B.Radius,CullRadius(B.Cells[K+5]));
                    }
            }
        };
        if(!KeepStream) ApplyMask(PosadkaWaterFlora::Blocks,PosadkaWaterFlora::Cells);
        if(!KeepSquare) ApplyMask(PosadkaSquareFlora::Blocks,PosadkaSquareFlora::Cells);
        Lookup.swap(Next.Lookup);
        Blocks.swap(Next.Blocks);
        return true;
    }

    // Расстояние до прямоугольника, а не его центра. Запас в 8 м позволяет
    // двигать окно после 6 м пути без пропадания растений на краю радиуса.
    std::vector<int> Visible(double X,double Y) const
    {
        constexpr double Limit=(32768+Range)*Side;
        if (Blocks.empty() || !(std::abs(X)<=Limit && std::abs(Y)<=Limit)) return {};
        const int I=int(std::floor(X/Side)), J=int(std::floor(Y/Side));
        struct Candidate { double Distance; int Id; };
        std::array<Candidate,MaxVisible> Near;
        int N=0;
        for (int B=std::max(-32768,J-Range);B<=std::min(32767,J+Range);++B)
            for (int A=std::max(-32768,I-Range);A<=std::min(32767,I+Range);++A)
            {
                const auto It=Lookup.find(Key(A,B));
                if (It==Lookup.end()) continue;
                const auto& Tile=Blocks[It->second];
                if (!Tile.Count) continue;
                const double DX=std::max(0.,std::abs(X-(A+.5)*Side)-.5*Side);
                const double DY=std::max(0.,std::abs(Y-(B+.5)*Side)-.5*Side);
                const double D=DX*DX+DY*DY, R=Tile.Radius+Margin;
                if (D<=R*R) Near[N++]={D,It->second};
            }
        std::sort(Near.begin(),Near.begin()+N,[](const Candidate& A,const Candidate& B){
            return A.Distance!=B.Distance ? A.Distance<B.Distance : A.Id<B.Id;
        });
        std::vector<int> Ids;
        Ids.reserve(N);
        for (int K=0;K<N;++K) Ids.push_back(Near[K].Id);
        return Ids;
    }

    std::vector<Plant> Emit(int BlockId,bool KeepPitch=false,bool KeepWalk=false) const
    {
        if (BlockId<0 || BlockId>=Count()) return {};
        const auto& B=Blocks[BlockId];
        std::vector<Plant> Out;
        Out.reserve(B.Count);
        for (int K=0;K<Side*Side;++K)
        {
            const auto* C=B.Cells.data()+K*Step;
            if (!C[4]) continue;
            const int X=B.X*Side+K%Side, Y=B.Y*Side+K/Side;
            const double WorldX=X+C[0]/256., WorldY=Y+C[1]/256.;
            if (!KeepPitch && PosadkaPitch::Inside(WorldX,WorldY)) continue;
            if (!KeepWalk && PosadkaWalk::Inside(WorldX,WorldY)) continue;
            // В Three.js +x влево, +z вперёд. При отражении интервала [Y,Y+1)
            // индекс соответствующей клетки меняется на -Y-1.
            const int I=-Y-1, J=X;
            const int Type=C[5] ? C[5] : int(3.*Hash(I,J,11));
            // Высота земли уже измерена под корнем, заглубление задано в меше.
            Out.push_back({WorldX,WorldY,Signed(C+2)*.001,
                           -2.*std::numbers::pi*Hash(I,J,6),.75+.45*Hash(I,J,5),
                           .4+.9*(C[4]-1)/254.,Type});
        }
        return Out;
    }
};
}
