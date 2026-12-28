// Колёса шести базовых машин и обвесы отдельных кузовов. Каталог «Сарая»
// задаёт варианты колёс, его установка, краска и ширина колеи не копируются.
#pragma once

#include "PosadkaCabin.h"
#include "PosadkaFactoryWheel.h"
#include "PosadkaLineup.h"
#include "PosadkaMatizStyle.h"
#include "PosadkaNivaStyle.h"
#include "PosadkaSamaraStyle.h"
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace PosadkaStyle
{
struct FleetWheels
{
    Catalog Menu;
    using Paint=std::array<PosadkaLacquer::Mix,4>;
    // Полный v7 вмещает шестнадцать комплектов, одиннадцать наборов фар и восемь спойлеров.
    static constexpr std::size_t MaxBytes=1536;

    static constexpr int BodyIndex(int Id,bool Imported=false)
    {
        return !Imported && (PosadkaLineup::PressedDisc(Id) || PosadkaLineup::ClassicStyle(Id)) ? Id : 0;
    }

    bool Init(const Catalog& Source,int Model,PosadkaOrbit::Vec Front,PosadkaOrbit::Vec Rear,bool Imported=false,
              bool Compact=false,bool Niva=false,int BodyId=0,bool FactoryShell=true,bool Offroad=false)
    {
        if (Model<=0 || Model>=int(Saved.size())) return false;
        // У 2103, 2105, 2106 и 2107 есть раздельные обвесы, но заводские диски входят
        // в цельные колёса «Классики». Не подменяем их штамповкой «Самары».
        const bool Classic=PosadkaLineup::ClassicStyle(BodyId);
        if (Classic && (Model!=1 || Compact || Niva || Offroad || Imported)) return false;
        const int Cover=Classic ? 0 : BodyId;
        // Пятишпилечный диск общий для трёх «Нив». Комплект «Экспедиция»
        // и его настройка в профиле доступны только гражданской 21214.
        const bool NivaRim=Niva || Offroad;
        if (NivaRim && (Model!=1 || Compact || Imported || Cover)) return false;
        if (Cover && (!PosadkaLineup::PressedDisc(Cover) || PosadkaLineup::Cars[Cover].Base!=Model ||
            Compact || Niva || Imported)) return false;
        Catalog Next;
        Next.BodyPaintView=Source.PaintView(0);
        const PosadkaOrbit::Vec Centers[]={Front,Rear};
        PosadkaOrbit::Vec Shift[2];
        for (int A=0; A<2; ++A)
        {
            // Привязки меток заданы в UE см, цели камеры в метрах орбиты.
            const auto P=Centers[A], Q=Source.WheelCenters[A];
            if (!(P.X>0 && P.Y>0 && (A ? P.Z<0 : P.Z>0) && P.Length()<5. &&
                  Q.Y>0 && Q.Z>0 && (A ? Q.X<0 : Q.X>0) && Q.Length()<500.)) return false;
            Next.WheelCenters[A]={100*P.Z,100*P.X,100*P.Y};
            Shift[A]=P-PosadkaOrbit::Vec{Q.Y,Q.Z,Q.X}*.01;
        }
        for (std::size_t J=0; J<Keys.size(); ++J)
        {
            const auto* S=Source.Find(Keys[J]);
            if (!S || S->Axles.size()!=2 || int(S->Options.size())!=Counts[J]) return false;
            auto& Copy=Next.Slots.emplace_back(*S);
            for (int A=0; A<2; ++A) Copy.Axles[A].T=Copy.Axles[A].T+Shift[A];
            const bool Hub=S->Id=="disc" || S->Id=="caliper";
            const bool Mesh=Hub || S->Id=="rims" || S->Id=="tyre";
            for (auto& O:Copy.Options)
            {
                if (O.FixedToHub!=Hub || int(O.BySize.size())!=(Mesh ? Counts[3] : 0)) return false;
                for (const auto& Line:O.BySize)
                {
                    if (Line.size()!=4) return false;
                    for (const auto& Name:Line) if (Name.empty()) return false;
                }
                if (S->Id=="rimFace" || S->Id=="rimLip")
                {
                    if (O.Color.size()!=6 || O.Color.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)
                        return false;
                }
                if (O.Pose.Dist>0) O.Pose.T=O.Pose.T+Shift[0];
            }
        }
        for (const auto& O:Source.Offsets) if (O.Axle<0)
        {
            if (O.When.size()!=1 || !O.When.count("rims") || !Next.Valid(O.When) || !std::isfinite(O.Metres))
                return false;
            Next.Offsets.push_back(O);
        }
        auto& Stock=Next.Slots.front().Options.front();
        Stock.Name="Заводские";
        Next.FactoryHubs=!Imported;
        if (Compact && Imported) return false;
        const bool Steel=Model==1 || Compact || Cover;
        const bool Samara=PosadkaLineup::SamaraRim(Cover);
        if (Samara) Next.FactoryTint=0xb7bbbc;
        if (NivaRim) Next.FactoryTint=PosadkaNiva::RimTint(false);
        Next.FactoryAlloy=!Imported && !Steel;
        if (!Imported)
        {
            Next.FactorySize=PosadkaFactory::Diameter(Steel);
            Stock.Description=Cover==PosadkaLineup::Tico ? "Стальной диск с колпаком SX на восемь окон. Крепление 4×114,3. Шина 135/80 R12." :
                Cover==PosadkaLineup::Lanos ? "Стальной диск с колпаком на шесть окон. Крепление 4×100. Шина 175/70 R13." :
                PosadkaLineup::Rim14(Cover) ? "Стальной диск R14 с шестью продолговатыми окнами. Крепление 4×98. Шина 175/65 R14." :
                PosadkaLineup::TenFamily(Cover) || Cover==PosadkaLineup::Kalina ?
                    "Штампованный диск с шестью продолговатыми окнами. Крепление 4×98. Шина 175/70 R13." :
                Samara ? "Штампованный диск с шестью продолговатыми окнами. Крепление 4×98. Шина 165/70 R13." :
                Compact ? "Стальной диск M150 с серебристым колпаком. Штатная шина 155/65 R13." :
                Niva ? "Стальной диск с пятью гайками, 5×139,7. Комплект «Экспедиция» добавляет грунтозацепы на штатную шину." :
                NivaRim ? "Стальной диск с двенадцатью окнами и пятью гайками. Крепление 5×139,7." :
                Model==1 ? "Заводская штамповка с вентиляционными отверстиями. Штатный диаметр 14,7 дюйма." :
                "Литой диск с пятью спицами и полированным ободом. Основу и обод можно покрасить отдельно.";
            for (int D=0;D<4;++D)
                for (int K=0;K<4;++K) Stock.BySize[D][K]=Samara ? PosadkaFactory::Samara(K,D) : Cover ?
                    PosadkaFactory::Daewoo(Cover==PosadkaLineup::Tico,K,D) : Compact ?
                    PosadkaFactory::Compact(K,D) : NivaRim ? PosadkaNiva::Rim(K,D) : PosadkaFactory::Part(Steel,K,D);
            if (Steel)
            {
                auto& OriginalSize=Next.Slots[Next.SectionOf("rimSize")].Options.front();
                OriginalSize.Name=Cover==PosadkaLineup::Tico ? "Штатный R12" :
                    PosadkaLineup::Rim14(Cover) ? "Штатный R14" : (Compact || Samara || Cover==PosadkaLineup::Lanos) ? "Штатный R13" : "Штатный";
                if (Cover==PosadkaLineup::Tico)
                    OriginalSize.Description="Штатный комплект 135/80 R12. При смене размера обода внешний диаметр колеса сохраняется.";
                if (Cover==PosadkaLineup::Lanos)
                    OriginalSize.Description="Штатный комплект 175/70 R13. При смене размера обода внешний диаметр колеса сохраняется.";
                if (PosadkaLineup::Rim14(Cover))
                    OriginalSize.Description="Штатный комплект 175/65 R14. При смене размера обода внешний диаметр колеса сохраняется.";
            }
        }
        else Stock.Description="Родные колёса при штатных настройках оси. Для доработок ставится стальной диск с отверстиями.";
        const auto& ProfileRow=Saved[PosadkaSamara::ProfileSlot(Cover,Model)];
        Next.Installed=Parts(ProfileRow.Options);
        if (Compact) PosadkaMatiz::Populate(Next,Body);
        if (Niva) PosadkaNiva::Populate(Next,Expedition);
        // При смене кузова конфигурация обвеса остаётся в профиле.
        SamaraId=PosadkaLineup::SamaraKit(BodyId,FactoryShell) ? BodyId : 0;
        if (SamaraId) PosadkaSamara::Populate(Next,Kits[SamaraId],SamaraId,Headlights[SamaraId],Spoilers[SamaraId]);
        Next.Draft=Next.Installed;
        Next.WheelLacquer=ProfileRow.Wheels;
        SeparateRim=Compact;
        NivaBody=Niva;
        OffroadRim=NivaRim;
        WheelCover=Cover;
        CurrentModel=Model;
        Menu=std::move(Next);
        return true;
    }

    bool Original(int AxleIndex,const Paint* Preview=nullptr) const
    {
        if (!CurrentModel || (AxleIndex!=0 && AxleIndex!=1)) return false;
        const auto& Coats=Preview ? *Preview : Menu.VisibleWheels();
        if (!Coats[2*AxleIndex].Empty() || !Coats[2*AxleIndex+1].Empty()) return false;
        const auto& Visible=Menu.Visible();
        for (const char* Id:Keys)
        {
            auto It=Visible.find(WheelKey(Id,AxleIndex!=0));
            if (It==Visible.end() || It->second!=0) return false;
        }
        return true;
    }

    // Внедорожный протектор нельзя надеть на шину другого размера.
    // Явный выбор резины или диска на одной оси не затрагивает другую.
    bool TrailTyre(bool Rear) const
    {
        const auto& PartsOnCar=Menu.Visible();
        return NivaBody && PartsOnCar.at(PosadkaNiva::Id) &&
               !PartsOnCar.at(WheelKey("rims",Rear)) && !PartsOnCar.at(WheelKey("tyre",Rear)) &&
               Menu.Diameter(Rear)==Menu.FactorySize;
    }

    // При примерке оставляем соседние узлы на месте. В штатном комплекте
    // шина уже на диске, а неподвижный тормоз нужен и в этом случае.
    std::string Mesh(const Slot& S,int Corner,const Paint* Preview=nullptr) const
    {
        const bool Rear=Corner>=2;
        if (Menu.StockBrake(Rear))
        {
            if (S.Id=="disc") return PosadkaFactory::Brake(PosadkaFleet::Cabin(CurrentModel).Id,Corner);
            if (S.Id=="caliper") return {};
        }
        if (S.Id=="tyre" && TrailTyre(Rear)) return PosadkaNiva::TrailTyre(Corner);
        // У Daewoo, «Самары» и «Нивы» штатная покрышка отдельная, диск остаётся
        // в своём слоте и при сравнении с заводом.
        if (Original(Rear,Preview) && !((SeparateRim || OffroadRim || WheelCover) && S.Id=="rims")) return {};
        // У 2112 и 2170 заводской R14 и опция 14,7″ используют один индекс тормозов,
        // но разные посадочные борта. Меняем шину и обод только выбранной оси.
        const bool Rim14=PosadkaLineup::Rim14(WheelCover);
        if (Menu.FactoryHubs && (S.Id=="tyre" || (Rim14 && S.Id=="rims")) &&
            !Menu.Visible().at(WheelKey("tyre",Rear)) && !Menu.Visible().at(WheelKey("rims",Rear)) &&
            (Rim14 ? !Menu.Visible().at(WheelKey("rimSize",Rear)) : Menu.Diameter(Rear)==Menu.FactorySize))
        {
            if (S.Id=="rims") return PosadkaFactory::TwelveRim(Corner);
            return (SeparateRim || WheelCover) ? PosadkaFactory::PressedTyre(WheelCover,Corner) : PosadkaFactory::Part(CurrentModel==1,Corner);
        }
        return Menu.WheelMesh(S,Corner);
    }

    // Delete примеряет целые штатные колёса, включая шину и тормоза.
    // Отмена, сравнение и подтверждение используют обычный черновик каталога.
    void PreviewStock()
    {
        if (!CurrentModel || !Menu.Editing || !Menu.Current().Wheel() || Menu.Comparing || Menu.Listing) return;
        Menu.Strip={};
        Menu.Draft=Menu.Installed;
        Menu.StockWheelPreview=true;
        Menu.Index=0;
        for (const char* Id:Keys)
        {
            if (Menu.Target!=Axle::Rear) Menu.Draft.at(Id)=0;
            if (Menu.Target!=Axle::Front) Menu.Draft.at(WheelKey(Id,true))=0;
        }
    }

    // Сохраняем только подтверждённый комплект после Menu.Do(Action::Apply).
    void Commit()
    {
        Row Next{};
        const bool HasLights=PosadkaSamara::Paired(SamaraId);
        const bool HasWing=PosadkaSamara::HasSpoiler(SamaraId);
        const auto Extra=SeparateRim ? Body.size() : SamaraId ?
            PosadkaSamara::Parts.size()+HasLights+HasWing : std::size_t(NivaBody);
        if (!CurrentModel || Menu.Installed.size()!=Next.size()+Extra) return;
        bool Trail=Expedition;
        if (NivaBody)
        {
            const auto It=Menu.Installed.find(PosadkaNiva::Id);
            if (It==Menu.Installed.end() || It->second<0 || It->second>1) return;
            Trail=It->second!=0;
        }
        const auto ReadPart=[&](const auto& SlotInfo,int& Value)
        {
            const auto It=Menu.Installed.find(SlotInfo.Id);
            if (It==Menu.Installed.end() || It->second<0 || It->second>=SlotInfo.Count) return false;
            Value=It->second;
            return true;
        };
        const auto ReadParts=[&](const auto& Slots,auto& Values)
        {
            for (std::size_t I=0;I<Values.size();++I)
                if (!ReadPart(Slots[I],Values[I])) return false;
            return true;
        };
        int Lamps=0,Spoiler=0;
        if (HasLights && !ReadPart(PosadkaSamara::Headlamps[0],Lamps)) return;
        if (HasWing && !ReadPart(PosadkaSamara::RearWing,Spoiler)) return;
        auto Trim=Body;
        PosadkaSamara::Setup Fit{};
        if (SeparateRim && !ReadParts(PosadkaMatiz::Parts,Trim)) return;
        if (SamaraId && !ReadParts(PosadkaSamara::Parts,Fit)) return;
        for (std::size_t I=0; I<Next.size(); ++I)
        {
            auto It=Menu.Installed.find(Key(I));
            if (It==Menu.Installed.end() || !Allowed(I,It->second)) return;
            Next[I]=It->second;
        }
        for (const auto& Zone:Menu.WheelLacquer) if (!Zone.Valid()) return;
        Body=Trim;
        Expedition=Trail;
        if (SamaraId) Kits[SamaraId]=Fit;
        if (HasLights) Headlights[SamaraId]=Lamps;
        if (HasWing) Spoilers[SamaraId]=Spoiler;
        Saved[PosadkaSamara::ProfileSlot(WheelCover,CurrentModel)]={Next,Menu.WheelLacquer};
    }

    std::string Encode() const { return Format(Saved,false,Body,Expedition,Kits,Headlights,Spoilers); }

    bool Restore(const std::string& Bytes)
    {
        std::string_view In(Bytes);
        constexpr std::array Headers{Version1,Version2,Version3,Version4,Version5,Version6,Version7};
        std::size_t Version=1;
        while (Version<=Headers.size() && !In.starts_with(Headers[Version-1])) ++Version;
        if (In.size()>MaxBytes || Version>Headers.size()) return false;
        In.remove_prefix(Headers[Version-1].size());
        const bool Legacy=Version==1;
        Profile Next{};
        const auto Read=[&](int& Value)
        {
            if (!In.starts_with(' ')) return false;
            In.remove_prefix(1);
            const auto Parsed=std::from_chars(In.data(),In.data()+In.size(),Value);
            if (Parsed.ec!=std::errc{}) return false;
            In.remove_prefix(std::size_t(Parsed.ptr-In.data()));
            return true;
        };
        for (int Model=1; Model<int(Next.size()); ++Model)
        {
            const std::string_view Name=PosadkaFleet::Cabin(Model).Id;
            if (!In.starts_with(Name)) return false;
            In.remove_prefix(Name.size());
            auto& R=Next[Model].Options;
            for (std::size_t I=0; I<R.size(); ++I)
                if (!Read(R[I]) || !Allowed(I,R[I])) return false;
            if (!Legacy) for (auto& Zone:Next[Model].Wheels)
            {
                if (!Read(Zone.Tint)) return false;
                for (int& V:Zone.Surface) if (!Read(V)) return false;
                if (!Zone.Valid()) return false;
            }
            if (!In.starts_with('\n')) return false;
            In.remove_prefix(1);
        }
        // Каноническая форма одновременно проверяет контрольную сумму и конец файла.
        PosadkaMatiz::Setup Trim{};
        if (Version==3 || (Version>=4 && In.starts_with("m150 ")))
        {
            if (!In.starts_with("m150")) return false;
            In.remove_prefix(4);
            // Поле фар остаётся номером пары мешей. В старых профилях
            // 1 и 2 означали реснички со штатным отражателем, 3 — линзу.
            auto& [Front,Rear,Wing,Rails,Dark,Vinyl,Lashes]=Trim;
            int Lamp=0;
            if (!Read(Front) || !Read(Rear) || !Read(Wing) || !Read(Rails) ||
                !Read(Lamp) || Lamp<0 || Lamp>=PosadkaMatiz::LampCount || !Read(Vinyl)) return false;
            Dark=PosadkaMatiz::DarkLamp(Lamp);
            Lashes=PosadkaMatiz::LashType(Lamp);
            for (std::size_t I=0;I<Trim.size();++I)
                if (Trim[I]<0 || Trim[I]>=PosadkaMatiz::Parts[I].Count) return false;
            if (!In.starts_with('\n')) return false;
            In.remove_prefix(1);
        }
        const bool Trail=Version>=4 && In.starts_with(TrailRow);
        if (Trail) In.remove_prefix(TrailRow.size());
        SamaraKits Loaded{};
        if (Version>=5) for (int Id=1;Id<PosadkaLineup::Count;++Id)
        {
            if (!PosadkaLineup::SamaraKit(Id) || !In.starts_with(SamaraRow)) continue;
            const std::string_view Name=PosadkaLineup::Cars[Id].Spec.Type;
            if (!In.substr(SamaraRow.size()).starts_with(Name)) continue;
            In.remove_prefix(SamaraRow.size()+Name.size());
            for (int& Value:Loaded[Id]) if (!Read(Value)) return false;
            if (!PosadkaSamara::Valid(Loaded[Id]) || !In.starts_with('\n')) return false;
            In.remove_prefix(1);
        }
        const auto ReadExtras=[&](std::string_view Prefix,auto Available,int Count,Choices& Values)
        {
            for (int Id=1;Id<PosadkaLineup::Count && In.starts_with(Prefix);++Id)
            {
                if (!Available(Id)) continue;
                const std::string_view Name=PosadkaLineup::Cars[Id].Spec.Type;
                if (!In.substr(Prefix.size()).starts_with(Name)) continue;
                In.remove_prefix(Prefix.size()+Name.size());
                int& Value=Values[Id];
                if (!Read(Value) || Value<1 || Value>=Count || !In.starts_with('\n')) return false;
                In.remove_prefix(1);
            }
            return true;
        };
        Choices Lights{},Wings{};
        if (Version>=6 && !ReadExtras(LightRow,PosadkaSamara::Paired,PosadkaSamara::Headlamps[0].Count,Lights)) return false;
        if (Version>=7 && !ReadExtras(WingRow,PosadkaSamara::HasSpoiler,PosadkaSamara::RearWing.Count,Wings)) return false;
        if (Format(Next,Legacy,Trim,Trail,Loaded,Lights,Wings)!=Bytes) return false;
        Body=Trim;
        Expedition=Trail;
        Kits=Loaded;
        Headlights=Lights;
        Spoilers=Wings;
        Saved=Next;
        if (CurrentModel)
        {
            const auto& ProfileRow=Saved[PosadkaSamara::ProfileSlot(WheelCover,CurrentModel)];
            Menu.Installed=Parts(ProfileRow.Options);
            if (SeparateRim) PosadkaMatiz::Install(Menu.Installed,Body);
            if (NivaBody) Menu.Installed[PosadkaNiva::Id]=int(Expedition);
            if (SamaraId) PosadkaSamara::Install(Menu.Installed,Kits[SamaraId],SamaraId,Headlights[SamaraId],Spoilers[SamaraId]);
            Menu.WheelLacquer=ProfileRow.Wheels;
            Menu.Close();
            Menu.Target=Axle::Both;
            Menu.Section=Menu.Index=0;
        }
        return true;
    }

private:
    // Версия 1. Сначала семь индексов передней оси, затем те же семь задней.
    // Пределы проверяются и при чтении до Init, и по реальному каталогу при Init.
    // Версия 2 дописывает четыре зоны в порядке центр, обод каждой оси.
    // У старых профилей остаются каталожные цвета без индивидуальной эмали.
    static constexpr std::string_view Version1="P35WHEELS 1\n",Version2="P35WHEELS 2\n";
    static constexpr std::array<const char*,7> Keys{"rims","rimFace","rimLip","rimSize","tyre","disc","caliper"};
    static constexpr std::array<int,7> Counts{23,15,15,4,11,4,4};
    using Row=std::array<int,2*Keys.size()>;
    struct Record { Row Options{}; Paint Wheels{}; };
    using Profile=std::array<Record,7>;
    // Версия 3 добавляет строку M150 под общей контрольной суммой.
    // Без обвеса оставляем файл в прежнем формате.
    static constexpr std::string_view Version3="P35WHEELS 3\n";
    // В v4 строка Нивы идёт после необязательной M150. При снятии
    // экспедиционного комплекта снова достаточно привычной v2 или v3.
    static constexpr std::string_view Version4="P35WHEELS 4\n",TrailRow="niva 1\n";
    // В v5 после необязательных M150 и Нивы записываются только изменённые
    // «Самары». Идентификатор кузова нужен и у 2108 и 2109 с общей базой 2.
    static constexpr std::string_view Version5="P35WHEELS 5\n",SamaraRow="samara ";
    using SamaraKits=std::array<PosadkaSamara::Setup,PosadkaLineup::Count>;
    SamaraKits Kits{};
    // В v6 после обвесов идут отдельные строки оптики. Для заводских
    // фар строка не нужна, исходные профили v1–v5 загружаются с нулём.
    static constexpr std::string_view Version6="P35WHEELS 6\n",LightRow="headlights ";
    // В v7 ненулевой спойлер хранится отдельно от обвеса и оптики.
    static constexpr std::string_view Version7="P35WHEELS 7\n",WingRow="spoiler ";
    using Choices=std::array<int,PosadkaLineup::Count>;
    Choices Headlights{},Spoilers{};
    int SamaraId=0;
    bool NivaBody=false, OffroadRim=false, Expedition=false;
    PosadkaMatiz::Setup Body{};
    Profile Saved{};
    int CurrentModel=0;
    bool SeparateRim=false;
    int WheelCover=0;

    static bool Allowed(std::size_t I,int Value) { return Value>=0 && Value<Counts[I%Keys.size()]; }
    static std::string Key(std::size_t I) { return WheelKey(Keys[I%Keys.size()],I>=Keys.size()); }
    static Build Parts(const Row& R)
    {
        Build Result;
        for (std::size_t I=0; I<R.size(); ++I) Result.emplace(Key(I),R[I]);
        return Result;
    }
    static std::string Format(const Profile& Data,bool Legacy,const PosadkaMatiz::Setup& Trim,bool Trail,
                              const SamaraKits& Builds,const Choices& Lights,const Choices& Wings)
    {
        const bool Extended=Trim!=PosadkaMatiz::Setup{};
        const bool Modified=Builds!=SamaraKits{};
        const bool CustomLights=Lights!=Choices{},CustomWings=Wings!=Choices{};
        std::string Text(Legacy ? Version1 : CustomWings ? Version7 : CustomLights ? Version6 : Modified ? Version5 :
                         Trail ? Version4 : Extended ? Version3 : Version2);
        for (int Model=1; Model<int(Data.size()); ++Model)
        {
            Text+=PosadkaFleet::Cabin(Model).Id;
            for (int I:Data[Model].Options) Text+=" "+std::to_string(I);
            if (!Legacy) for (const auto& Zone:Data[Model].Wheels)
            {
                Text+=" "+std::to_string(Zone.Tint);
                for (int V:Zone.Surface) Text+=" "+std::to_string(V);
            }
            Text+='\n';
        }
        if (Extended)
        {
            Text+="m150";
            const auto& [Front,Rear,Wing,Rails,Dark,Vinyl,Lashes]=Trim;
            for (int N:{Front,Rear,Wing,Rails,PosadkaMatiz::LampStyle(Dark,Lashes),Vinyl})
                Text+=" "+std::to_string(N);
            Text+='\n';
        }
        if (Trail) Text+=TrailRow;
        if (Modified) for (int Id=1;Id<PosadkaLineup::Count;++Id)
        {
            if (Builds[Id]==PosadkaSamara::Setup{}) continue;
            Text+=SamaraRow;
            Text+=PosadkaLineup::Cars[Id].Spec.Type;
            for (int Value:Builds[Id]) Text+=" "+std::to_string(Value);
            Text+='\n';
        }
        const auto WriteExtras=[&](std::string_view Prefix,const Choices& Values)
        {
            for (int Id=1;Id<PosadkaLineup::Count;++Id)
            {
                if (!Values[Id]) continue;
                Text+=Prefix;
                Text+=PosadkaLineup::Cars[Id].Spec.Type;
                Text+=" "+std::to_string(Values[Id])+"\n";
            }
        };
        if (CustomLights) WriteExtras(LightRow,Lights);
        if (CustomWings) WriteExtras(WingRow,Wings);
        std::uint32_t Sum=2166136261u;
        for (unsigned char Byte:Text) Sum=(Sum^Byte)*16777619u;
        Text+="end "+std::to_string(Sum)+"\n";
        return Text;
    }
};
}
