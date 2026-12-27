// Эмаль штатных машин. Нулевой индекс принадлежит основному профилю «Сарая»
// и никогда не участвует в записи или восстановлении этого файла.
#pragma once
#include "PosadkaCabin.h"
#include "PosadkaLacquer.h"
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace PosadkaLacquer
{
struct FleetPaint
{
    std::array<Mix,7> Saved{};
    static constexpr std::size_t MaxBytes=256;

    // sRGB из линейных paintColor секций Paint. Проверяется по реальным
    // моделям и materials.json в tools/test/unreal-fleet-paint.mjs.
    static constexpr int Factory(int Index)
    {
        constexpr std::array<int,7> RGB{
            0xdcdad3,0x71291e,0x416f62,0x284a7b,0x909193,0x1c2023,0xeaeff4
        };
        return Index>=0 && Index<int(RGB.size()) ? RGB[Index] : -1;
    }

    std::string Encode() const
    {
        std::string Text(Header);
        for (int I=1;I<int(Saved.size());++I)
        {
            const auto& M=Saved[I];
            if (!M.Valid()) return {};
            Text+=PosadkaFleet::Cabin(I).Id;
            Text+=' ';
            Text+=std::to_string(M.Tint);
            for (int V:M.Surface)
            {
                Text+=' ';
                Text+=std::to_string(V);
            }
            Text+='\n';
        }
        // FNV-1a для обнаружения случайной порчи, как в P35GARAGE.
        std::uint32_t Sum=2166136261u;
        for (unsigned char Byte:Text) Sum=(Sum^Byte)*16777619u;
        Text+="end "+std::to_string(Sum)+"\n";
        return Text.size()<=MaxBytes ? Text : std::string{};
    }

    bool Restore(const std::string& Bytes)
    {
        if (Bytes.size()>MaxBytes) return false;
        std::string_view In(Bytes);
        if (!In.starts_with(Header)) return false;
        In.remove_prefix(Header.size());
        const auto Read=[&](int& Value,char Separator)
        {
            const auto* End=In.data()+In.size();
            const auto R=std::from_chars(In.data(),End,Value);
            if (R.ec!=std::errc{} || R.ptr==End || *R.ptr!=Separator) return false;
            In.remove_prefix(std::size_t(R.ptr-In.data())+1);
            return true;
        };

        auto Next=*this;
        for (int I=1;I<int(Next.Saved.size());++I)
        {
            const std::string_view Name=PosadkaFleet::Cabin(I).Id;
            if (!In.starts_with(Name) || In.size()<=Name.size() || In[Name.size()]!=' ') return false;
            In.remove_prefix(Name.size()+1);
            auto& M=Next.Saved[I];
            if (!Read(M.Tint,' ') || !Read(M.Surface[0],' ') || !Read(M.Surface[1],' ') ||
                !Read(M.Surface[2],'\n') || !M.Valid()) return false;
        }
        // Единственная допустимая запись проверяет одновременно контрольную
        // сумму, точное окончание, отсутствие ведущих нулей и посторонних данных.
        if (Next.Encode()!=Bytes) return false;
        Saved=Next.Saved;
        return true;
    }

private:
    static constexpr std::string_view Header="P35FLEET 1\n";
};
}
