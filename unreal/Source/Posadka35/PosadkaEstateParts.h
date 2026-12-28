// Общий выбор сетки для запекания и примерки на «Сарае».
// Имя в каталоге и в профиле проверки клиренса остаётся исходным.
#pragma once

#include <string>
#include <string_view>

namespace PosadkaEstate
{
inline bool SharedSplitter(std::string_view Name)
{
    constexpr std::string_view Prefix="mod_splitter_";
    return Name.size()==Prefix.size()+1 && Name.starts_with(Prefix) &&
        Name.back()>='0' && Name.back()<='4';
}

inline std::string SplitterMesh(const std::string& Fitted,int Bumper)
{
    // У вариантов *_fitN своя геометрия. Пустое имя скрывает деталь.
    return Bumper && SharedSplitter(Fitted) ? Fitted+"_low" : Fitted;
}
}
