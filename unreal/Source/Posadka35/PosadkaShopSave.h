// Профиль режима -Budget. Вложенная сборка имеет обычный формат P35GARAGE,
// а контрольная сумма профиля охватывает также начальную сумму, остаток и покупки.
#pragma once

#include "PosadkaShop.h"
#include "PosadkaGarageSave.h"
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace PosadkaShop
{
inline constexpr std::size_t MaxBytes=PosadkaGarageSave::MaxBytes+64*1024;

namespace Profile
{
inline constexpr int Ceiling=9999999;

// Десятичная запись без знака, разделителей и ведущих нулей.
template<class Integer> bool Number(std::string_view Digits,Integer& Out)
{
    if (Digits.empty() || Digits.front()<'0' || Digits.front()>'9' ||
        (Digits.size()>1 && Digits.front()=='0')) return false;
    Integer Value{};
    const char* End=Digits.data()+Digits.size();
    const auto Result=std::from_chars(Digits.data(),End,Value);
    if (Result.ec!=std::errc{} || Result.ptr!=End) return false;
    Out=Value;
    return true;
}
}

inline bool ParseBudget(std::string_view Value,int& Out)
{
    int Amount;
    if (Value.size()>7 || !Profile::Number(Value,Amount) || Amount<1 || Amount>Profile::Ceiling)
        return false;
    Out=Amount;
    return true;
}

inline std::string Encode(int Budget,const Account& Wallet,const PosadkaStyle::Catalog& C,
                          const PosadkaStickers::Editor& E)
{
    if (Budget<1 || Budget>Profile::Ceiling || Wallet.Cash<0 || Wallet.Cash>Budget) return {};
    const auto Garage=PosadkaGarageSave::Encode(C,E);
    if (Garage.empty() || !OwnsInstalled(Wallet,C)) return {};
    std::string Text="P35SHOP 1 "+std::to_string(Budget)+" "+std::to_string(Wallet.Cash)+" "+
                     std::to_string(Wallet.Owned.size())+" "+std::to_string(Garage.size())+"\n";
    for (const auto& [Key,Index]:Wallet.Owned)
    {
        if (!PosadkaGarageSave::Detail::Identifier(Key) || !ValidOwned(C,Key,Index)) return {};
        Text+=Key+" "+std::to_string(Index)+"\n";
    }
    Text+=Garage;
    Text+="profile "+std::to_string(PosadkaGarageSave::Detail::Checksum(Text))+"\n";
    return Text.size()<=MaxBytes ? Text : std::string{};
}

inline bool Restore(std::string_view Text,int Budget,Account& Wallet,PosadkaStyle::Catalog& C,
                    PosadkaStickers::Editor& E)
{
    if (Text.empty() || Text.size()>MaxBytes) return false;
    PosadkaGarageSave::Detail::Reader In{Text};
    Account Next;
    int Original;
    std::size_t Count,Size;
    if (In.Word()!="P35SHOP" || In.Word()!="1" ||
        !ParseBudget(In.Word(),Original) || Original!=Budget ||
        !Profile::Number(In.Word(),Next.Cash) || Next.Cash>Budget ||
        !Profile::Number(In.Word(),Count) || !Profile::Number(In.Word('\n'),Size) ||
        !Size || Size>PosadkaGarageSave::MaxBytes || Size>In.Text.size() ||
        Count>(In.Text.size()-Size)/4) return false;

    // Одна покупка на обе оси. Индексы проверяем по текущему каталогу,
    // а сортировку — по ключу и номеру, как при обходе std::set в Encode.
    for (std::size_t I=0;I<Count;++I)
    {
        const auto Key=In.Word();
        if (Key.empty()) return false;
        std::pair<std::string,int> Item{std::string(Key),0};
        if (!PosadkaGarageSave::Detail::Identifier(Item.first) ||
            !Profile::Number(In.Word('\n'),Item.second) ||
            (!Next.Owned.empty() && Item<=*Next.Owned.rbegin()) ||
            !ValidOwned(C,Item.first,Item.second)) return false;
        Next.Owned.emplace_hint(Next.Owned.end(),std::move(Item));
    }
    if (In.Text.size()<Size) return false;
    const auto Garage=In.Text.substr(0,Size);
    In.Text.remove_prefix(Size);
    const auto Payload=Text.substr(0,Text.size()-In.Text.size());
    std::uint32_t Sum;
    if (In.Word()!="profile" || !Profile::Number(In.Word('\n'),Sum) || !In.Text.empty() ||
        Sum!=PosadkaGarageSave::Detail::Checksum(Payload)) return false;

    // Даже корректная P35GARAGE может содержать чужую деталь. Проверяем
    // владение на временной сборке до закрытия примерки и истории наклеек.
    auto NextCatalog=C;
    PosadkaStickers::Editor NextEditor;
    NextEditor.Stamps=E.Stamps;
    if (!PosadkaGarageSave::Restore(std::string(Garage),NextCatalog,NextEditor) || !OwnsInstalled(Next,NextCatalog))
        return false;
    Wallet=std::move(Next);
    C=std::move(NextCatalog);
    E.Close(false);
    E.Installed=std::move(NextEditor.Installed);
    return true;
}
}
