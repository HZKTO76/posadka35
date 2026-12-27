// Локальная сборка «Сарая». В файл попадает только применённое, без примерки и истории.
#pragma once

#include "PosadkaStickers.h"
#include "PosadkaStyle.h"
#include "PosadkaType.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string_view>

namespace PosadkaGarageSave
{
inline constexpr std::size_t MaxBytes = 256*1024;

namespace Detail
{
using PosadkaStyle::Build;
using PosadkaStickers::Editor;
using PosadkaInk::Layer;
using PosadkaLacquer::Mix;

// Порядок зон сохраняется независимо от выбранной в мастерской оси.
inline constexpr std::array<std::string_view,4> WheelKeys{
    "lacquer.rimFace","lacquer.rimLip","lacquer.rimFace.rear","lacquer.rimLip.rear"
};
using WheelPaint=std::array<Mix,WheelKeys.size()>;

inline bool CustomWheels(const WheelPaint& Paint)
{
    return std::any_of(Paint.begin(),Paint.end(),[](const Mix& M) { return !M.Empty(); });
}

inline bool Identifier(const std::string& Id)
{
    return !Id.empty() && Id.size()<=128 &&
        Id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ._-")==std::string::npos;
}

// Valid у каталога проверяет условия подгонки меша. В сохранении есть также задняя ось,
// четыре дополнительных зоны ливреи и прозрачность. Ключ kit в нём отсутствует.
inline Build Limits(const PosadkaStyle::Catalog& C)
{
    Build Max;
    if (!Identifier(C.Base) || !C.Find("wrap")) return {};
    for (const auto& S:C.Slots)
    {
        if (S.Id=="kit") continue;
        if (!Identifier(S.Id) || S.Options.empty()) return {};
        const int Last=int(S.Options.size())-1;
        Max[S.Id]=Last;
        if (S.Wheel()) Max[PosadkaStyle::WheelKey(S.Id,true)]=Last;
        if (S.Id=="wrap") for (auto Key:PosadkaStyle::WrapKeys) Max[Key]=Last;
    }
    Max["wrapOpacity"]=100;
    return Max;
}

inline bool ValidLayer(const Layer& L)
{
    // Умножение при масштабировании способно на один ULP выйти за ограничитель.
    const auto Extent=[](double V) { return V>=.01-1e-15 && V<=8.+1e-14; };
    return L.Zone>=1 && L.Zone<=6 && std::abs(L.X)<=1 && std::abs(L.Y)<=1 &&
        Extent(L.W) && Extent(L.H) && std::abs(L.Angle)<=PosadkaOrbit::Pi &&
        std::abs(L.Skew)<=2 && L.Color<=0xffffff && L.Opacity>=0 && L.Opacity<=100;
}

inline bool IndexStamps(const Editor& E, Build& Index)
{
    for (int I=0; I<int(E.Stamps.size()); ++I)
    {
        const auto& Id=E.Stamps[I].Id;
        if (!Identifier(Id) || !Index.emplace(Id,I).second) return false;
    }
    return true;
}

// Идентификаторы шаблонов не допускают @. Токен надписи содержит один
// номер гарнитуры и байты UTF-8 в hex, включая пробелы и знаки препинания.
inline constexpr std::string_view Hex="0123456789abcdef";
static_assert(PosadkaType::Faces<=10 && 3+6*PosadkaType::MaxLength<=128);

inline std::string TextToken(const Layer& L)
{
    if (L.Stamp!=-1 || !L.Lettering || L.Font<0 || L.Font>=PosadkaType::Faces ||
        !PosadkaType::Valid(L.Text)) return {};
    std::string Token{'@',char('0'+L.Font),':'};
    Token.reserve(3+2*L.Text.size());
    for (unsigned char Byte:L.Text)
    {
        Token+=Hex[Byte>>4];
        Token+=Hex[Byte&15];
    }
    return Token;
}

inline bool ReadText(std::string_view Token, Layer& L)
{
    if (Token.size()<5 || Token.size()%2==0 || Token[0]!='@' || Token[2]!=':' ||
        Token[1]<'0' || Token[1]>='0'+PosadkaType::Faces) return false;
    L.Stamp=-1;
    L.Lettering=true;
    L.Font=Token[1]-'0';
    L.Text.reserve((Token.size()-3)/2);
    for (std::size_t I=3; I<Token.size(); I+=2)
    {
        const auto Hi=Hex.find(Token[I]), Lo=Hex.find(Token[I+1]);
        if (Hi==Hex.npos || Lo==Hex.npos) return false;
        L.Text+=char(Hi*16+Lo);
    }
    return PosadkaType::Valid(L.Text);
}

// FNV-1a обнаруживает случайную порчу файла, в том числе замену одной допустимой цифры другой.
inline std::uint32_t Checksum(std::string_view Bytes)
{
    std::uint32_t Value=2166136261u;
    for (unsigned char B:Bytes) Value=(Value^B)*16777619u;
    return Value;
}

struct Reader
{
    std::string_view Text;
    std::string_view Word(char Sep=' ')
    {
        const auto At=Text.find(Sep);
        if (At==std::string_view::npos || At>128) return {};
        const auto Part=Text.substr(0,At);
        Text.remove_prefix(At+1);
        return Part;
    }
    template<class T> bool Number(T& Out, char Sep=' ')
    {
        const auto Part=Word(Sep);
        if (Part.empty()) return false;
        const auto End=Part.data()+Part.size();
        const auto R=std::from_chars(Part.data(),End,Out);
        return R.ec==std::errc{} && R.ptr==End;
    }
    // В libc++ из некоторых SDK from_chars есть только для целых.
    bool Number(double& Out)
    {
        const auto Part=Word();
        if (Part.empty() || Part.find_first_not_of("0123456789.e+-")!=std::string_view::npos) return false;
        std::istringstream Input{std::string(Part)};
        Input.imbue(std::locale::classic());
        Input >> Out;
        return !Input.fail() && Input.eof();
    }
};

// Формат слоя и контрольная сумма общие у «Сарая» и профиля оклейки.
// У v1–3 гаража текст невозможен, а v4 выбирается только при наличии текста.
enum class TextRule { Forbidden, Required, Optional };

inline std::string FinishLayers(std::ostringstream& Out, const Editor& E)
{
    Build Stamps;
    if (E.Installed.size()>E.Limit || !IndexStamps(E,Stamps)) return {};
    Out << std::setprecision(std::numeric_limits<double>::max_digits10);
    Out << "layers " << E.Installed.size() << '\n';
    for (const auto& L:E.Installed)
    {
        if (!ValidLayer(L)) return {};
        if (L.Text.empty())
        {
            if (L.Stamp<0 || L.Stamp>=int(E.Stamps.size()) || L.Font!=0) return {};
            const auto& S=E.Stamps[L.Stamp];
            if (L.Lettering!=S.Lettering) return {};
            Out << S.Id;
        }
        else
        {
            const auto Token=TextToken(L);
            if (Token.empty()) return {};
            Out << Token;
        }
        Out << ' ' << L.Zone << ' ' << L.X << ' ' << L.Y << ' ' << L.W << ' ' << L.H
            << ' ' << L.Angle << ' ' << L.Skew << ' ' << L.Color << ' ' << L.Opacity << ' '
            << L.Hidden << ' ' << L.Flip << '\n';
    }
    std::string Text=Out.str();
    Text+="end "+std::to_string(Checksum(Text))+"\n";
    return Text.size()<=MaxBytes ? Text : std::string{};
}

inline bool ReadLayers(Reader& In, std::string_view Text, const Editor& E,
                       std::vector<Layer>& Layers, TextRule Rule=TextRule::Optional)
{
    Build Stamps;
    if (!IndexStamps(E,Stamps)) return false;
    int Count;
    if (In.Word()!="layers" || !In.Number(Count,'\n') || Count<0 || Count>E.Limit) return false;
    Layers.assign(Count,Layer{});
    bool HasText=false;
    for (auto& L:Layers)
    {
        const auto Token=In.Word();
        if (Token.starts_with('@'))
        {
            if (Rule==TextRule::Forbidden || !ReadText(Token,L)) return false;
            HasText=true;
        }
        else
        {
            const auto It=Stamps.find(std::string(Token));
            if (It==Stamps.end()) return false;
            L.Stamp=It->second;
            L.Lettering=E.Stamps[L.Stamp].Lettering;
        }
        int Hide, Flip;
        if (!In.Number(L.Zone) || !In.Number(L.X) || !In.Number(L.Y) || !In.Number(L.W) || !In.Number(L.H) ||
            !In.Number(L.Angle) || !In.Number(L.Skew) || !In.Number(L.Color) || !In.Number(L.Opacity) ||
            !In.Number(Hide) || !In.Number(Flip,'\n') || Hide<0 || Hide>1 || Flip<0 || Flip>1 ||
            !ValidLayer(L)) return false;
        L.Hidden=Hide!=0;
        L.Flip=Flip!=0;
    }
    if (Rule==TextRule::Required && !HasText) return false;
    const auto Payload=Text.substr(0,Text.size()-In.Text.size());
    std::uint32_t Sum;
    if (In.Word()!="end" || !In.Number(Sum,'\n') || !In.Text.empty() || Sum!=Checksum(Payload)) return false;
    return true;
}
}

inline std::string Encode(const PosadkaStyle::Catalog& C, const PosadkaStickers::Editor& E)
{
    const auto Limits=Detail::Limits(C);
    if (Limits.empty() || Limits.size()!=C.Installed.size()) return {};
    std::ostringstream Out;
    Out.imbue(std::locale::classic());
    if (!C.Ride.Valid() || !C.Performance.Valid() || !C.Lacquer.Valid()) return {};
    const bool HasText=std::any_of(E.Installed.begin(),E.Installed.end(),[](const auto& L){ return !L.Text.empty(); });
    const int Version=Detail::CustomWheels(C.WheelLacquer) ? 6 : !C.Lacquer.Empty() ? 5 : HasText ? 4 :
                      C.Performance!=PosadkaPerf::Build{} ? 3 : C.Ride!=PosadkaStance::Setup{} ? 2 : 1;
    Out << "P35GARAGE " << Version << ' ' << C.Base << '\n';
    for (const auto& [Id,Value]:C.Installed)
    {
        const auto It=Limits.find(Id);
        if (It==Limits.end() || Value<(Id=="wrapOpacity"?5:0) || Value>It->second) return {};
        Out << Id << ' ' << Value << '\n';
    }
    if (Version>=2)
    {
        Out << "ride";
        for (int V : C.Ride.Value) Out << ' ' << V;
        Out << '\n';
    }
    if (Version>=3)
    {
        Out << "performance";
        for (int V : C.Performance.Level) Out << ' ' << V;
        Out << "\nhandling";
        for (int V : C.Performance.Tune) Out << ' ' << V;
        Out << '\n';
    }
    if (Version>=5)
    {
        const auto WriteMix=[&](std::string_view Name,const Detail::Mix& M)
        {
            Out << Name << ' ' << M.Tint;
            for (int V : M.Surface) Out << ' ' << V;
            Out << '\n';
        };
        WriteMix("lacquer",C.Lacquer);
        if (Version>=6)
        {
            for (std::size_t I=0; I<C.WheelLacquer.size(); ++I)
            {
                if (!C.WheelLacquer[I].Valid()) return {};
                WriteMix(Detail::WheelKeys[I],C.WheelLacquer[I]);
            }
        }
    }
    return Detail::FinishLayers(Out,E);
}

inline bool Restore(const std::string& Text, PosadkaStyle::Catalog& C, PosadkaStickers::Editor& E)
{
    if (Text.empty() || Text.size()>MaxBytes) return false;
    Detail::Reader In{Text};
    if (In.Word()!="P35GARAGE") return false;
    const auto Format=In.Word();
    if (Format.size()!=1 || Format[0]<'1' || Format[0]>'6' || In.Word('\n')!=C.Base) return false;
    const int Version=Format[0]-'0';
    auto Parts=Detail::Limits(C);
    if (Parts.empty()) return false;
    // Фиксированный порядок std::map исключает пропуски, повторы и лишние ключи.
    for (auto& [Id,Last]:Parts)
    {
        int Value;
        if (In.Word()!=Id || !In.Number(Value,'\n') || Value<(Id=="wrapOpacity"?5:0) || Value>Last) return false;
        Last=Value;
    }
    PosadkaStance::Setup Ride;
    if (Version>=2)
    {
        if (In.Word()!="ride") return false;
        for (std::size_t I=0; I<Ride.Value.size(); ++I)
            if (!In.Number(Ride.Value[I], I+1==Ride.Value.size() ? '\n' : ' ')) return false;
        if (!Ride.Valid()) return false;
    }
    PosadkaPerf::Build Performance;
    if (Version>=3)
    {
        const auto Read=[&](const char* Name,auto& Values)
        {
            if (In.Word()!=Name) return false;
            for (std::size_t I=0;I<Values.size();++I)
                if (!In.Number(Values[I],I+1==Values.size() ? '\n' : ' ')) return false;
            return true;
        };
        if (!Read("performance",Performance.Level) || !Read("handling",Performance.Tune) ||
            !Performance.Valid()) return false;
    }
    // В сборках v1–4 вся краска задаётся штатными color и finish.
    Detail::Mix Lacquer;
    Detail::WheelPaint Wheels{};
    if (Version>=5)
    {
        const auto ReadMix=[&](std::string_view Name,Detail::Mix& M)
        {
            return In.Word()==Name && In.Number(M.Tint) && In.Number(M.Surface[0]) &&
                   In.Number(M.Surface[1]) && In.Number(M.Surface[2],'\n') && M.Valid();
        };
        if (!ReadMix("lacquer",Lacquer) || (Version==5 && Lacquer.Empty())) return false;
        if (Version>=6)
        {
            for (std::size_t I=0; I<Wheels.size(); ++I)
                if (!ReadMix(Detail::WheelKeys[I],Wheels[I])) return false;
            if (!Detail::CustomWheels(Wheels)) return false;
        }
    }
    std::vector<PosadkaInk::Layer> Layers;
    const auto Rule=Version<4 ? Detail::TextRule::Forbidden : Version==4 ? Detail::TextRule::Required :
                    Detail::TextRule::Optional;
    if (!Detail::ReadLayers(In,Text,E,Layers,Rule)) return false;

    // Только после полной проверки закрываем редакторы и меняем сборку.
    C.Installed.swap(Parts);
    C.Ride=Ride;
    C.Performance=Performance;
    C.Lacquer=Lacquer;
    C.WheelLacquer=Wheels;
    C.BeforePreset.clear();
    C.Close();
    E.Close(false);
    E.Installed.swap(Layers);
    return true;
}
}
