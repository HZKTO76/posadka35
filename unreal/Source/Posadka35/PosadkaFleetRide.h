// Применённая посадка по ключу модели. Индекс 0 остаётся в сохранении «Сарая».
#pragma once

#include "PosadkaGarageSave.h"
#include "PosadkaLineup.h"
#include "PosadkaStance.h"
#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace PosadkaStance
{
struct FleetRide
{
    static constexpr std::size_t MaxBytes=1024;
    static constexpr std::string_view Header="P35RIDE 1\n";
    std::array<Setup,PosadkaLineup::Count> Saved{};
    bool PrimaryValid=false, Writable=false;

    std::string Encode() const
    {
        std::string Text(Header);
        for (int I=1;I<PosadkaLineup::Count;++I)
        {
            // Штатная посадка подразумевается и для машин, добавленных после записи.
            if (Saved[I]==Setup{}) continue;
            if (!Saved[I].Valid()) return {};
            Text+=PosadkaLineup::Cars[I].Spec.Type;
            for (int V:Saved[I].Value) Text+=" "+std::to_string(V);
            Text+='\n';
        }
        Text+="end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Text))+"\n";
        return Text.size()<=MaxBytes ? Text : std::string{};
    }

    bool Restore(const std::string& Bytes)
    {
        if (Bytes.size()>MaxBytes || !Bytes.starts_with(Header)) return false;
        PosadkaGarageSave::Detail::Reader In{std::string_view(Bytes).substr(Header.size())};
        FleetRide Next;
        Next.Saved[0]=Saved[0];
        auto Key=In.Word();
        for (int I=1;I<PosadkaLineup::Count && Key!="end";++I)
        {
            if (Key!=PosadkaLineup::Cars[I].Spec.Type) continue;
            auto& Profile=Next.Saved[I];
            for (std::size_t J=0; J<Profile.Value.size(); ++J)
                if (!In.Number(Profile.Value[J],J+1==Profile.Value.size() ? '\n' : ' ')) return false;
            if (!Profile.Valid()) return false;
            Key=In.Word();
        }
        // Сверяем порядок и полноту строк, контрольную сумму и конец файла до применения.
        if (Key!="end" || Next.Encode()!=Bytes) return false;
        Saved=Next.Saved;
        return true;
    }
};
}
