// node tools/test/unreal-style.mjs ./FleetStickers unreal/Content/PosadkaData --layers
#include "../Source/Posadka35/PosadkaFleetStickers.h"
#include "ReadCatalog.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <optional>

namespace
{
using PosadkaFleetStickers::Encode;
using PosadkaFleetStickers::Restore;
using PosadkaStickers::Editor;
using PosadkaInk::Layer;
constexpr int Model=PosadkaLineup::Matiz;

Layer Text(int Face)
{
    Layer L;
    L.Stamp=-1;
    L.Text="Ёж — №35 ★";
    L.Font=Face;
    L.Lettering=true;
    L.Zone=Face+1;
    L.X=-.13;
    L.Y=.256;
    L.W=.01;
    L.H=8.;
    L.Angle=PosadkaOrbit::Pi;
    L.Skew=-2.;
    L.Color=0x123456;
    L.Opacity=47;
    L.Hidden=Face%2!=0;
    L.Flip=true;
    return L;
}

void Cars(Editor E)
{
    Editor Target=E;
    E.Open();
    E.Add(0);
    E.Close(true);
    for (int I=0;I<PosadkaType::Faces;++I) E.Installed.push_back(Text(I));
    // Слой привязан к идентификатору шаблона даже после перестановки каталога.
    std::swap(Target.Stamps.front(),Target.Stamps.back());
    assert(Target.Init());
    auto Expected=E.Installed;
    Expected.front().Stamp=int(Target.Stamps.size())-1;
    for (int I=1;I<PosadkaLineup::Count;++I)
    {
        const auto Data=Encode(I,E);
        assert(!Data.empty() && Data.find(PosadkaLineup::Cars[I].Spec.Type)!=Data.npos);
        assert(Restore(I,Data,Target) && Target.Installed==Expected && Encode(I,Target)==Data);
        for (int Other=1;Other<PosadkaLineup::Count;++Other)
            if (I!=Other) assert(!Restore(Other,Data,Target));
        assert(Target.Installed==Expected);
        const auto Clear=Encode(I,Editor{});
        assert(!Clear.empty() && Restore(I,Clear,Target) && Target.Installed.empty());
    }
}

void Failures(Editor E)
{
    E.Open();
    E.Add(0);
    E.Close(true);
    E.Installed.push_back(Text(0));
    const auto Data=Encode(Model,E);
    E.Open();
    E.Add(1);
    E.Add(0);
    E.Do(PosadkaStickers::Action::Undo);
    assert(!Data.empty() && Encode(Model,E)==Data);
    const auto Installed=E.Installed,Preview=E.Visible();
    const auto Reject=[&](std::string_view Bytes,int Id=Model)
    {
        assert(!Restore(Id,Bytes,E));
        assert(E.Active && E.CanUndo() && E.CanRedo() && E.Installed==Installed && E.Visible()==Preview);
    };
    for (int I:{-1,0,PosadkaLineup::Count})
    {
        assert(Encode(I,E).empty());
        Reject(Data,I);
    }
    Reject(Data+"\n");
    Reject(std::string(PosadkaFleetStickers::MaxBytes+1,'x'));
    for (std::size_t I=0;I<Data.size();++I)
    {
        Reject(std::string_view(Data).substr(0,I));
        auto Bad=Data;
        Bad[I]^=1;
        Reject(Bad);
    }
    // Проверяем правила формата отдельно от проверки целостности.
    const auto Change=[&](std::string_view From,std::string_view To)
    {
        auto Body=Data.substr(0,Data.rfind("\nend ")+1);
        const auto At=Body.find(From);
        assert(At!=Body.npos);
        Body.replace(At,From.size(),To);
        Reject(Body+"end "+std::to_string(PosadkaGarageSave::Detail::Checksum(Body))+"\n");
    };
    Change("P35STICKERS 1","P35STICKERS 2");
    Change("matiz","niva");
    Change("layers 2","layers -1");
    Change("layers 2","layers 301");
    Change("layers 2","layers 1");
    Change("\n"+E.Stamps[0].Id+" 6 ","\nunknown 6 ");
    Change("@0:","@6:");
    Change("@0:","@0:ff");
    Change(" 47 0 1\n"," 101 0 1\n");
    Change(" 47 0 1\n"," 47 0 2\n");
    E.Stamps[1].Id=E.Stamps[0].Id;
    assert(Encode(Model,E).empty());
    Reject(Data);
    E.Stamps[1].Id="changed";
    assert(Restore(Model,Data,E) && E.Installed==Installed);
    assert(!E.Active && !E.CanUndo() && !E.CanRedo());
}

void Recovery(Editor E)
{
    using PosadkaFleetStickers::Source;
    using File=std::optional<std::string>;
    const auto Empty=Encode(Model,E);
    E.Installed={Text(1)};
    const auto Saved=Encode(Model,E);
    auto Future=Saved;
    Future.replace(0,PosadkaFleetStickers::Header.size(),"P35STICKERS 2 ");
    const auto Bad=Saved.substr(0,Saved.size()-1);
    const auto Check=[&](File Primary,File Backup,Source Expected)
    {
        Editor Viewer=E;
        Viewer.Installed={Text(4)};
        Viewer.Open();
        Viewer.Add(0);
        const auto Draft=Viewer.Visible();
        const auto Pick=PosadkaFleetStickers::Load(Model,Viewer,[&](bool Spare){return Spare ? Backup : Primary;});
        assert(Pick==Expected);
        if (Pick==Source::Protected || Pick==Source::Missing)
        {
            assert(Viewer.Active && Viewer.CanUndo() && Viewer.Visible()==Draft);
            assert(Viewer.Installed.size()==1 && Viewer.Installed.front()==Text(4));
        }
        else assert(!Viewer.Active && Encode(Model,Viewer)==Saved);
    };
    Check({}, {}, Source::Missing);
    Check(Saved, Empty, Source::Primary);
    Check({}, Saved, Source::Backup);
    Check(Bad, Saved, Source::Backup);
    Check(Future, Saved, Source::Protected);
    Check({}, Future, Source::Protected);
    Check(Bad, Bad, Source::Protected);
    Check(Bad, {}, Source::Protected);
    Check({}, std::string{}, Source::Protected);
    Check(std::string{}, {}, Source::Protected);
}

void Limits(Editor E)
{
    auto L=Text(5);
    L.Text="№№№№№№№№№№№№№№№№№№";
    E.Installed.assign(Editor::Limit,L);
    const auto Save=Encode(Model,E);
    assert(!Save.empty() && Save.size()<=PosadkaFleetStickers::MaxBytes);
    E.Installed.push_back(L);
    assert(Encode(Model,E).empty());
    assert(Restore(Model,Save,E) && E.Installed.size()==Editor::Limit && Encode(Model,E)==Save);
    auto& First=E.Installed.front();
    First.Text+="A";
    assert(Encode(Model,E).empty());
    First=Text(0);
    First.X=std::numeric_limits<double>::quiet_NaN();
    assert(Encode(Model,E).empty());
    First=Text(PosadkaType::Faces);
    assert(Encode(Model,E).empty());
}
}

int main()
{
    Editor E;
    const auto C=PosadkaFixture::Read(E);
    assert(E.Init() && E.Stamps.size()>1);
    assert(!Restore(Model,PosadkaGarageSave::Encode(C,E),E));
    Cars(E);
    Failures(E);
    Recovery(E);
    Limits(E);
    std::cout<<"Fleet stickers: "<<PosadkaLineup::Count-1<<" cars, "<<PosadkaType::Faces
             <<" fonts, "<<Editor::Limit<<" layers, corrupt profiles rejected\n";
}
