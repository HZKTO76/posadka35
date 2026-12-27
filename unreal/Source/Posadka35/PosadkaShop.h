// Мастерская «Сарая». Деньги в целых рублях. Расчёт ничего не списывает до Pay.
#pragma once

#include "PosadkaStyle.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace PosadkaShop
{
using Inventory = std::set<std::pair<std::string,int>>;

struct Account
{
    int Cash=0;
    Inventory Owned;
    bool operator==(const Account&) const = default;
};

struct Quote
{
    int Cost=0, Discount=0;
    std::string Title;
    Inventory Parts;
    bool Valid=false;
    bool operator==(const Quote&) const = default;
};

namespace Detail
{
// Отдельный ключ для узлов двигателя и ходовой. Декоративная резина и
// шины, влияющие на сцепление, не заменяют друг друга.
inline std::string MotorKey(int I) { return std::string("perf.")+PosadkaPerf::Parts[I].Id; }

inline bool Merchandise(const std::string& Id)
{
    return Id!="kit" && !PosadkaStyle::Catalog::Cosmetic(Id) && Id!="rimSize" &&
           Id!="rimFace" && Id!="rimLip" && !Id.ends_with(".rear") && !Id.starts_with("perf.");
}

// У задней оси отдельный выбор, но общий склад. У обёртки пять независимых зон.
// Проверяем все ключи и границы до обращения к ценам, включая загружаемый профиль.
template<class Visit>
inline bool Walk(const PosadkaStyle::Catalog& C,const PosadkaStyle::Build& After,Visit Check)
{
    if (C.Installed.size()!=After.size() || C.Slots.empty()) return false;
    std::size_t Count=0;
    auto Read=[&](const PosadkaStyle::Slot& S,const std::string& Key)
    {
        const auto A=C.Installed.find(Key), B=After.find(Key);
        if (A==C.Installed.end() || B==After.end()) return false;
        const int Last=int(S.Options.size())-1;
        if (A->second<0 || A->second>Last || B->second<0 || B->second>Last) return false;
        ++Count;
        return Check(S,Key,A->second,B->second);
    };
    for (const auto& S:C.Slots)
    {
        if (S.Id=="kit") continue;
        if (S.Id=="wrap")
        {
            for (const char* Key:PosadkaStyle::WrapKeys) if (!Read(S,Key)) return false;
        }
        else if (!Read(S,S.Id) || (S.Wheel() && !Read(S,PosadkaStyle::WheelKey(S.Id,true)))) return false;
    }
    const auto Opacity=[](const PosadkaStyle::Build& Parts)
    {
        const auto It=Parts.find("wrapOpacity");
        return It!=Parts.end() && It->second>=5 && It->second<=100;
    };
    return Count+1==After.size() && Opacity(C.Installed) && Opacity(After);
}
}

inline bool ValidOwned(const PosadkaStyle::Catalog& C,const std::string& Key,int Index)
{
    if (Index<=0) return false;
    if (Key.starts_with("perf."))
    {
        const auto Id=std::string_view(Key).substr(5);
        for (const auto& Part:PosadkaPerf::Parts) if (Part.Id==Id) return Index<=3;
        return false;
    }
    const auto* S=C.Find(Key);
    return S && Detail::Merchandise(Key) && Index<int(S->Options.size()) && S->Options[Index].Price>0;
}

inline bool OwnsInstalled(const Account& A,const PosadkaStyle::Catalog& C)
{
    if (!C.Performance.Valid()) return false;
    for (int I=0; I<int(C.Performance.Level.size()); ++I)
    {
        const int L=C.Performance.Level[I];
        if (L && !A.Owned.contains({Detail::MotorKey(I),L})) return false;
    }
    return Detail::Walk(C,C.Installed,[&](const auto& S,const auto&,int,int Index)
    {
        return !Index || !Detail::Merchandise(S.Id) ||
               (S.Options[Index].Price>0 && A.Owned.contains({S.Id,Index}));
    });
}

inline Quote Film() { return {400,0,"Оклейка кузова",{},true}; }
inline Quote Enamel() { return {500,0,"Окраска кузова",{},true}; }

inline Quote Style(const Account& A,const PosadkaStyle::Catalog& C)
{
    if (C.Section<0 || C.Section>=int(C.Slots.size()) || !C.Pending()) return {};
    const auto& Slot=C.Current();
    const bool Kit=Slot.Id=="kit";
    Quote Q;
    Q.Title=Slot.Name;
    if (C.Index>=0 && C.Index<int(Slot.Options.size())) Q.Title+=" · "+C.Selected().Name;
    if (Kit)
    {
        if (C.Index<0 || C.Index>=int(Slot.Options.size())) return {};
        const auto& Choice=C.Selected();
        if (Choice.Kit.empty()!=(C.Index==0) || !C.Valid(Choice.Kit)) return {};
        auto Expected=C.Installed;
        C.SetKit(Expected,Choice);
        if (Expected!=C.Draft) return {};
    }

    std::int64_t Cost=0, Total=0;
    bool Body=C.DraftMix()!=C.Lacquer, Wrap=false;
    // Браузерная мастерская берёт оплату за работу, не за право на цвет.
    // Для каждого из двух каналов диска перед / обе оси — 150, только зад — 100.
    int Face=0, Lip=0;
    const auto Wheels=C.DraftWheels();
    for (int I=0;I<4;++I)
    {
        if (C.WheelLacquer[I]==Wheels[I]) continue;
        int& Fee=I%2 ? Lip : Face;
        Fee=std::max(Fee,I<2 ? 150 : 100);
    }
    const bool Ok=Detail::Walk(C,C.Draft,[&](const auto& S,const std::string& Key,int Old,int Next)
    {
        const int Price=S.Options[Next].Price;
        if (Kit && C.Selected().Kit.contains(Key))
        {
            if (!Detail::Merchandise(S.Id) || (Next && Price<=0)) return false;
            if (Next) Total+=Price;
        }
        if (Old==Next) return true;
        if (S.Id=="color" || S.Id=="finish") Body=true;
        else if (S.Id=="wrap") Wrap=true;
        else if (S.Id=="rimFace" || S.Id=="rimLip")
        {
            int& Fee=S.Id=="rimFace" ? Face : Lip;
            Fee=std::max(Fee,Key==S.Id ? 150 : 100);
        }
        else if (Next && S.Id!="rimSize")
        {
            if (Price<=0 || !Detail::Merchandise(S.Id)) return false;
            if (!A.Owned.contains({S.Id,Next}) && Q.Parts.emplace(S.Id,Next).second) Cost+=Price;
        }
        return true;
    });
    if (!Ok) return {};
    Wrap|=C.Installed.at("wrapOpacity")!=C.Draft.at("wrapOpacity");
    Cost+=(Body ? Enamel().Cost : 0)+Face+Lip+(Wrap ? Film().Cost : 0);
    if (Kit && !C.Index && (Face || Lip)) Q.Title="Заводская сборка и окраска дисков";
    if (Cost>std::numeric_limits<int>::max()) return {};
    Q.Cost=int(Cost);
    if (Kit && C.Index && Cost)
    {
        // Пропорция от цены готового обвеса. Снятие сохраняет права на каждую
        // оплаченную деталь, поэтому повторная сборка не требует оплаты.
        const int Price=C.Selected().Price;
        if (Price<=0 || Total<Cost) return {};
        const auto Share=((Price*Cost+25*Total)/(50*Total))*50;
        Q.Cost=int(std::min(Cost,std::max<std::int64_t>(50,Share)));
        Q.Discount=int(Cost)-Q.Cost;
    }
    Q.Valid=true;
    return Q;
}

inline Quote Motor(const Account& A,const PosadkaPerf::Build& Installed,
                   const PosadkaPerf::Build& Draft,int Kit=0)
{
    if (Kit<0 || Kit>3 || !Installed.Valid() || !Draft.Valid() || Installed==Draft) return {};
    // js/tune.js PERF и PM, с округлением каждой позиции до 50 рублей.
    constexpr int Base[]={500,700,700,800,2200,1200,1000,900,900,600,700,600,2500,900,1000,1200,800,400,500};
    constexpr int Tenths[]={0,10,22,44};
    static_assert(std::size(Base)==std::size(PosadkaPerf::Parts));
    Quote Q;
    int Changes=0;
    for (int I=0; I<int(Draft.Level.size()); ++I)
    {
        const int L=Draft.Level[I], Previous=Installed.Level[I];
        // Комплект повышает только более слабые узлы. Одиночная ручная
        // замена с флагом комплекта не должна давать необоснованную скидку.
        if (Kit && L!=std::max(Kit,Previous)) return {};
        if (Previous==L) continue;
        if (++Changes==1) Q.Title=std::string(PosadkaPerf::Name(I))+" · "+PosadkaPerf::Stage(I,L);
        if (!L) continue;
        const auto Key=Detail::MotorKey(I);
        if (A.Owned.contains({Key,L})) continue;
        Q.Parts.emplace(Key,L);
        Q.Cost+=((Base[I]*Tenths[L]+250)/500)*50;
    }
    if (!Changes) Q.Title="Настройка управляемости";
    else if (Kit)
    {
        Q.Title=std::string("Комплект «")+PosadkaPerf::Stage(0,Kit)+"»";
        const int Total=Q.Cost;
        Q.Cost=((Total*9+250)/500)*50;
        Q.Discount=Total-Q.Cost;
    }
    else if (Changes>1) Q.Title="Мотор и ходовая";
    Q.Valid=true;
    return Q;
}

inline bool Pay(Account& A,const Quote& Q)
{
    if (!Q.Valid || Q.Cost<0 || Q.Cost>A.Cash || Q.Discount<0 ||
        (!Q.Cost && (!Q.Parts.empty() || Q.Discount))) return false;
    // Счёт на уже купленное устарел. Подтвердить можно только новый расчёт.
    for (const auto& Item:Q.Parts)
        if (Item.first.empty() || Item.second<=0 || A.Owned.contains(Item)) return false;
    // Выделяем память до изменения счёта. merge переносит уже готовые узлы.
    auto Purchased=Q.Parts;
    A.Owned.merge(Purchased);
    A.Cash-=Q.Cost;
    return true;
}
}
