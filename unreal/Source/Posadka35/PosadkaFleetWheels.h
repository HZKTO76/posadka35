// Отдельная примерка и сохранение колёс шести машин. Каталог «Сарая» служит
// источником вариантов, но его установка, краска и ширина колеи не копируются.
#pragma once

#include "PosadkaCabin.h"
#include "PosadkaFactoryWheel.h"
#include "PosadkaMatizStyle.h"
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
    static constexpr std::size_t MaxBytes=896;

    bool Init(const Catalog& Source,int Model,PosadkaOrbit::Vec Front,PosadkaOrbit::Vec Rear,bool Imported=false,
              bool Compact=false)
    {
        if (Model<=0 || Model>=int(Saved.size())) return false;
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
        const bool Steel=Model==1 || Compact;
        Next.FactoryAlloy=!Imported && !Steel;
        if (!Imported)
        {
            Next.FactorySize=PosadkaFactory::Diameter(Steel);
            Stock.Description=Compact ? "Стальной диск M150 с серебристым колпаком. Штатная шина 155/65 R13." :
                Model==1 ? "Заводская штамповка с вентиляционными отверстиями. Штатный диаметр 14,7 дюйма." :
                "Литой диск с пятью спицами и полированным ободом. Основу и обод можно покрасить отдельно.";
            for (int D=0;D<4;++D)
                for (int K=0;K<4;++K) Stock.BySize[D][K]=Compact ?
                    PosadkaFactory::Compact(K,D) : PosadkaFactory::Part(Steel,K,D);
            if (Steel) Next.Slots[Next.SectionOf("rimSize")].Options[0].Name=Compact ? "Штатный R13" : "Штатный";
        }
        else Stock.Description="Родные колёса при штатных настройках оси. Для доработок ставится стальной диск с отверстиями.";
        Next.Installed=Parts(Saved[Model].Options);
        if (Compact) PosadkaMatiz::Populate(Next,Body);
        Next.Draft=Next.Installed;
        Next.WheelLacquer=Saved[Model].Wheels;
        SeparateRim=Compact;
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
        // У M150 на вращающемся узле уже есть покрышка. Её диск с
        // отдельной эмалью занимает тот же слот и при сравнении с заводом.
        if (Original(Rear,Preview) && !(SeparateRim && S.Id=="rims")) return {};
        if (Menu.FactoryHubs && S.Id=="tyre" && !Menu.Visible().at(WheelKey("tyre",Rear)) &&
            !Menu.Visible().at(WheelKey("rims",Rear)) && Menu.Diameter(Rear)==Menu.FactorySize)
            return SeparateRim ? PosadkaFactory::Compact(Corner) : PosadkaFactory::Part(CurrentModel==1,Corner);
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
        if (!CurrentModel || Menu.Installed.size()!=Next.size()+(SeparateRim ? Body.size() : 0)) return;
        auto Trim=Body;
        if (SeparateRim) for (std::size_t I=0; I<Trim.size(); ++I)
        {
            auto It=Menu.Installed.find(PosadkaMatiz::Parts[I].Id);
            if (It==Menu.Installed.end() || It->second<0 || It->second>=PosadkaMatiz::Parts[I].Count) return;
            Trim[I]=It->second;
        }
        for (std::size_t I=0; I<Next.size(); ++I)
        {
            auto It=Menu.Installed.find(Key(I));
            if (It==Menu.Installed.end() || !Allowed(I,It->second)) return;
            Next[I]=It->second;
        }
        for (const auto& Zone:Menu.WheelLacquer) if (!Zone.Valid()) return;
        Body=Trim;
        Saved[CurrentModel]={Next,Menu.WheelLacquer};
    }

    std::string Encode() const { return Format(Saved,false,Body); }

    bool Restore(const std::string& Bytes)
    {
        std::string_view In(Bytes);
        const bool Legacy=In.starts_with(Version1);
        const bool Extended=In.starts_with(Version3);
        const auto Header=Legacy ? Version1 : Extended ? Version3 : Version2;
        if (In.size()>MaxBytes || !In.starts_with(Header)) return false;
        In.remove_prefix(Header.size());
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
        if (Extended)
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
        }
        if (Format(Next,Legacy,Trim)!=Bytes) return false;
        Body=Trim;
        Saved=Next;
        if (CurrentModel)
        {
            Menu.Installed=Parts(Saved[CurrentModel].Options);
            if (SeparateRim) PosadkaMatiz::Install(Menu.Installed,Body);
            Menu.WheelLacquer=Saved[CurrentModel].Wheels;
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
    PosadkaMatiz::Setup Body{};
    Profile Saved{};
    int CurrentModel=0;
    bool SeparateRim=false;

    static bool Allowed(std::size_t I,int Value) { return Value>=0 && Value<Counts[I%Keys.size()]; }
    static std::string Key(std::size_t I) { return WheelKey(Keys[I%Keys.size()],I>=Keys.size()); }
    static Build Parts(const Row& R)
    {
        Build Result;
        for (std::size_t I=0; I<R.size(); ++I) Result.emplace(Key(I),R[I]);
        return Result;
    }
    static std::string Format(const Profile& Data,bool Legacy,const PosadkaMatiz::Setup& Trim)
    {
        const bool Extended=Trim!=PosadkaMatiz::Setup{};
        std::string Text(Legacy ? Version1 : Extended ? Version3 : Version2);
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
        std::uint32_t Sum=2166136261u;
        for (unsigned char Byte:Text) Sum=(Sum^Byte)*16777619u;
        Text+="end "+std::to_string(Sum)+"\n";
        return Text;
    }
};
}
