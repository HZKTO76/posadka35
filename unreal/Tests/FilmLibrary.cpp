// node tools/test/unreal-style.mjs ./FilmLibrary unreal/Content/PosadkaData --layers [каталог кадров]
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaStickerPanel.h"
#include "../Source/Posadka35/PosadkaFilmPanel.h"
#include "../Source/Posadka35/PosadkaFleetStickers.h"
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaFilms;
using Action=PosadkaStickers::Action;
namespace fs=std::filesystem;
constexpr int Model=PosadkaLineup::Matiz;
std::string Bytes(const fs::path& Path)
{
    std::ifstream F(Path,std::ios::binary);
    assert(F);
    return {std::istreambuf_iterator<char>(F),{}};
}

Library Load(const Editor& E,const PosadkaStyle::Catalog& Source)
{
    Library L;
    auto Copy=E;
    auto Menu=Source;
    const fs::path Root="unreal/Content/PosadkaExamples";
    assert(PosadkaFleetStickers::Restore(Model,Bytes(Root/"Rally35.p35save"),Copy));
    assert(Copy.Installed.size()==52);
    L.Examples.push_back({Model,"Ралли 35",Copy.Installed});
    for (bool City:{false,true})
    {
        assert(PosadkaGarageSave::Restore(Bytes(Root/(City ? "Kharovsk.p35save" : "Sever35.p35save")),Menu,Copy));
        assert(Copy.Installed.size()==(City ? 9 : 8));
        L.Examples.push_back({0,City ? "Харовск" : "Север 35",Copy.Installed});
    }
    return L;
}

void Inputs(const Library& L,const Editor& E)
{
    for (const float W:{1280.f,1680.f,2560.f})
    {
        const float X=W*.5f-608;
        const auto Button=PosadkaStickers::Panel{W,720,W-330,90,true}.Pick(E);
        assert(Button.Command==Action::Library);
        assert((PosadkaStickers::Panel{W,720,W-330,90}.Pick(E).Command==Action::Block));
        const auto At=[&](float U,float V) {return Panel{W,720,X+U,V}.Pick(L,E);};
        for (int I=0;I<5;++I)
        {
            const auto Hit=At(655+I*120,44);
            assert(Hit.Act==Command::Side && Hit.Face==I+1);
        }
        assert(At(456,589).Act==Command::Prev && At(505,589).Act==Command::Next);
        assert(At(710,643).Act==Command::Cancel && At(710,589).Act==Command::Scale);
        assert(At(1024,588).Act==Command::Compare);
        assert(At(1024,645).Act==(L.Fits() && !L.Compared ? Command::Add : Command::None));
    }
}

void ArchClearance(const Layers& Rally)
{
    // Прежде буквы «ХАРОВСК» и «РАЛЛИ» попадали на заднее колесо 21213.
    // Проверяем расстояние до проёма для повёрнутых прямоугольников текста.
    for (int Target:{9,17,18})
    {
        Layers Items=Rally;
        Fit(Items,Model,Target);
        int Count=0;
        for (const auto& L:Items)
        {
            if (L.Zone!=6 || L.Text.empty()) continue;
            ++Count;
            const double C=std::cos(L.Angle),S=std::sin(L.Angle);
            for (int Axle:{0,2})
            {
                const auto Hub=PosadkaLineup::Hub(Axle,Target);
                const double X=-Hub.X-220.*L.X,Z=Hub.Z-80.-70.*L.Y;
                const double U=std::max(0.,std::abs(X*C+Z*S)-50.*L.W);
                const double V=std::max(0.,std::abs(X*S-Z*C)-50.*L.H);
                assert(std::hypot(U,V)>41.);
            }
        }
        assert(Count==3);
        Fit(Items,Target,Model);
        for (size_t I=0;I<Rally.size();++I)
        {
            assert(std::abs(Items[I].X-Rally[I].X)<1e-8);
            assert(std::abs(Items[I].Y-Rally[I].Y)<1e-8);
            assert(std::abs(Items[I].W-Rally[I].W)<1e-8);
            assert(std::abs(Items[I].H-Rally[I].H)<1e-8);
        }
    }
    for (int Target=0;Target<PosadkaLineup::Count;++Target)
    {
        Layers Both(3);
        Both[0].Zone=1; Both[1].Zone=3; Both[2].Zone=6;
        Both[0].X=.2; Both[1].X=Both[2].X=-.2;
        Fit(Both,Model,Target);
        assert(Both[0].X==-Both[1].X && Both[1].X==Both[2].X);
    }
}

void Transfer(Library L,Editor E)
{
    const auto Rally=L.Examples[0].Items;
    L.Switch(Model,E);
    E.Open();
    assert(L.Open(E) && L.Visible(E)==Rally && L.Count()==3);
    L.Show(E,-1);
    assert(L.Current()==2 && L.Visible(E).size()==9);
    L.Show(E,1);
    assert(L.Add(E) && !L.Active() && E.Draft.Layers==Rally);
    E.Close(true);
    for (int I=0;I<Model;++I)
    {
        L.Switch(I,E);
        assert(L.Saved[Model]==Rally && E.Installed.empty());
        E.Open();
        E.Add(2);
        const auto Before=E.Draft.Layers;
        assert(L.Open(E) && L.Count()==4 && L.Name()==PosadkaLineup::Cars[Model].Name);
        Inputs(L,E);
        const auto Trial=L.Visible(E);
        assert(E.Installed.empty() && E.Draft.Layers==Before && Trial.size()==53);
        assert(Trial.front()==Before.front() && Trial[1].W!=Rally[0].W);
        L.Compared=true;
        assert(L.Visible(E)==Before && !L.Add(E));
        Inputs(L,E);
        L.Compared=false;
        L.AutoFit=false;
        L.Show(E,0);
        assert(std::equal(Rally.begin(),Rally.end(),L.Visible(E).begin()+1));
        L.Close();
        assert(E.Draft.Layers==Before && !E.CanRedo());
        assert(L.Open(E) && L.Add(E) && E.Draft.Layers==Trial);
        E.Do(Action::Undo);
        assert(E.Draft.Layers==Before);
        E.Do(Action::Redo);
        assert(E.Draft.Layers==Trial && L.Saved[Model]==Rally);
        E.Close(true);
        if (I)
        {
            Editor Copy=E;
            Copy.Installed.clear();
            assert(PosadkaFleetStickers::Restore(I,PosadkaFleetStickers::Encode(I,E),Copy));
            assert(Copy.Installed==Trial);
        }
        E.Installed.clear();
    }
    L.Switch(Model,E);
    assert(E.Installed==Rally);
    E.Open();
    E.Draft.Layers.resize(Editor::Limit-51);
    assert(L.Open(E) && !L.Fits() && !L.Add(E));
    Inputs(L,E);
    L.Show(E,1);
    assert(L.Fits() && L.Add(E));
    L.Switch(2,E);
    assert(!E.Active && !L.Active() && E.Installed.empty() && L.Saved[Model]==Rally);
    // Первичный кузов не должен получать печать машин с общим шасси.
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        L.Switch(I,E);
        E.Installed.assign(1,{});
        E.Installed[0].Color=unsigned(I);
    }
    for (int I=PosadkaLineup::Count-1;I>=0;--I)
    {
        L.Switch(I,E);
        assert(E.Installed.size()==1 && E.Installed.front().Color==unsigned(I));
        assert(L.Count()==PosadkaLineup::Count-1+3);
    }
}

void Print(Library L,Editor E,const fs::path& Out,int Variant)
{
    const fs::path Root="unreal/Content/PosadkaData/runtime";
    const auto Fonts=Bytes(Root/"fonts.p35font");
    const auto Stamps=Bytes(Root/"stamps.bin");
    PosadkaInk::Surface Ink;
    assert(Ink.Type.Load(reinterpret_cast<const uint8_t*>(Fonts.data()),Fonts.size()));
    assert(Stamps.size()==E.Stamps.size()*512*512);
    L.Switch(Variant,E);
    E.Open();
    assert(L.Open(E));
    for (int I=0;I<3;++I)
    {
        if (I) L.Show(E,1);
        const auto& Layers=L.Visible(E);
        assert(Ink.Draw(Layers,reinterpret_cast<const uint8_t*>(Stamps.data()),int(E.Stamps.size())));
        assert(Ink.Pixels[0].size()==2048*2048*4);
        for (int Face:{1,3,5})
        {
            const auto& Pixels=Ink.Pixels.front();
            const int Row=Face==1 ? 560 : Face==3 ? 0 : 1120;
            const int Stop=Row+(Face==5 ? 512 : 560);
            int Active=0;
            for (int J=Row*2048;J<Stop*2048;++J) Active+=Pixels[4*J+3]>128;
            assert(Active>9000);
        }
        if (Out.empty()) continue;
        fs::create_directories(Out);
        const auto Base=Out/((Variant==17 ? "niva" : "")+std::to_string(I));
        std::ofstream BGRA(Base.string()+".bgra",std::ios::binary);
        const auto& Pixels=Ink.Pixels.front();
        BGRA.write(reinterpret_cast<const char*>(Pixels.data()),std::streamsize(Pixels.size()));
        std::ofstream Hud(Base.string()+".tsv");
        Panel{1280,720}.Draw(L,E,
            [&](float X,float Y,float W,float H,unsigned Tint,float Alpha)
            { Hud<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Tint<<'\t'<<Alpha<<'\n'; },
            [&](const std::string& Name,float X,float Y,float Size,unsigned Tint,float W,bool Center)
            { Hud<<"text\t"<<Name<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Tint<<'\t'<<W<<'\t'<<Center<<'\n'; });
        PosadkaOrbit::Camera Rig;
        PosadkaOrbit::SetVehicle(Rig,Variant,true);
        Rig.Look(PosadkaFleetFilm::View(L.Face,Variant));
        const auto S=Rig.Tick(2.,16./9.,true);
        std::ofstream Shot(Base.string()+".txt");
        Shot<<"0 "<<S.Eye.X<<" "<<S.Eye.Y<<" "<<S.Eye.Z<<" "
            <<S.Target.X<<" "<<S.Target.Y<<" "<<S.Target.Z<<" "<<S.Fov<<"\n";
        assert(BGRA && Hud && Shot);
    }
}
}

int main(int Argc,char** Argv)
{
    Editor E;
    const auto C=PosadkaFixture::Read(E);
    assert(E.Init());
    const auto Sets=Load(E,C);
    ArchClearance(Sets.Examples.front().Items);
    Transfer(Sets,E);
    for (int Variant:{Model,17}) Print(Sets,E,Argc==3 ? fs::path(Argv[2]) : fs::path{},Variant);
    std::cout<<"FilmLibrary OK: 3 sets, 21 independent vehicles, 20 transfers, undo/redo, limit, masks and HUD\n";
}
