// Отдельная оклейка одной машины. «Сарай» (0) сохраняется в P35GARAGE.
#pragma once

#include "PosadkaGarageSave.h"
#include "PosadkaLineup.h"
#include <cstddef>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace PosadkaFleetStickers
{
inline constexpr std::size_t MaxBytes=PosadkaGarageSave::MaxBytes;
inline constexpr std::string_view Header="P35STICKERS 1 ";

inline std::string Encode(int Variant,const PosadkaStickers::Editor& E)
{
    if (Variant<=0 || Variant>=PosadkaLineup::Count) return {};
    std::ostringstream Out;
    Out.imbue(std::locale::classic());
    Out << Header << PosadkaLineup::Cars[Variant].Spec.Type << '\n';
    return PosadkaGarageSave::Detail::FinishLayers(Out,E);
}

inline bool Restore(int Variant,std::string_view Bytes,PosadkaStickers::Editor& E)
{
    if (Variant<=0 || Variant>=PosadkaLineup::Count ||
        Bytes.size()>MaxBytes || !Bytes.starts_with(Header)) return false;
    PosadkaGarageSave::Detail::Reader In{Bytes.substr(Header.size())};
    if (In.Word('\n')!=PosadkaLineup::Cars[Variant].Spec.Type) return false;
    std::vector<PosadkaInk::Layer> Layers;
    if (!PosadkaGarageSave::Detail::ReadLayers(In,Bytes,E,Layers)) return false;
    E.Close(false);
    E.Installed.swap(Layers);
    return true;
}

enum class Source { Missing, Primary, Backup, Protected };

// Read(false) — основной файл, Read(true) — резервный. Отсутствующий
// файл даёт nullopt, ошибка чтения существующего файла — пустую строку.
template<class Reader>
inline Source Load(int Variant,PosadkaStickers::Editor& E,Reader Read)
{
    if (Variant<=0 || Variant>=PosadkaLineup::Count) return Source::Protected;
    bool Found=false;
    for (bool Backup:{false,true})
    {
        const auto Bytes=Read(Backup);
        if (!Bytes) continue;
        Found=true;
        // Старую копию нельзя использовать для отката неизвестной версии.
        if (Bytes->starts_with("P35STICKERS ") && !Bytes->starts_with(Header)) return Source::Protected;
        if (Restore(Variant,*Bytes,E)) return Backup ? Source::Backup : Source::Primary;
    }
    return Found ? Source::Protected : Source::Missing;
}
}
