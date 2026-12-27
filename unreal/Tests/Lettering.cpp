// Текст на реальных масках без зависимости от Slate. См. tools/test/unreal-lettering.mjs.
#include "../Source/Posadka35/PosadkaStickerPanel.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace PosadkaStickers;
using A=Action;
using Byte=std::uint8_t;

static void CheckPick(const PosadkaInk::Surface& Ink, const Editor& E, int Zone)
{
    const auto& Pixels=Ink.Pixels.front();
    const int X0=Zone==2 ? 1024 : 0;
    const int Y0=Zone==1 ? 560 : Zone==3 ? 0 : Zone==5 ? 1120 : 1632;
    const int W=Zone==2 || Zone==4 ? 1024 : 2048;
    const int H=Zone==2 || Zone==4 ? 416 : Zone==5 ? 512 : 560;
    int Hits=0;
    for (int Y=0;Y<H;Y+=5) for (int X=0;X<W;X+=5)
    {
        const double U=(X+.5)*2/W-1, V=(Y+.5)*2/H-1;
        const int Alpha=Pixels[4*((Y0+Y)*2048+X0+X)+3];
        const int Hit=Ink.Pick(E.Visible(),Zone,Zone==5 ? V : U,Zone==5 ? U : -V);
        assert(Hit==(Alpha ? 0 : -1));
        Hits+=Hit==0;
    }
    assert(Hits>80);
}

int main(int Argc,char** Argv)
{
    std::ifstream F(Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime/fonts.p35font",std::ios::binary);
    const std::vector<Byte> Bytes{std::istreambuf_iterator<char>(F),{}};
    PosadkaInk::Surface Ink;
    assert(Ink.Type.Load(Bytes.data(),Bytes.size()));
    Editor E;
    E.Stamps.push_back({"test","Круг","Фигуры",false,.5,.5});
    assert(E.Init());
    E.Open(true);
    const Panel Button{1280,720,1100,548};
    assert(Button.Pick(E).Command!=A::Apply);
    E.Transition(.275);
    assert(std::abs(E.PanelShift-114)<1.e-5);
    const Panel Mid{1280,720,1100,662};
    assert(Mid.Pick(E).Command==A::Apply && Button.Pick(E).Command!=A::Apply);
    E.Transition(.55);
    E.Transition(.1);
    assert(E.PanelShift==0 && Button.Pick(E).Command==A::Apply);
    assert(!E.Write("Харовск",1,true,Ink.Type));
    assert(!E.Write(" ",1,false,Ink.Type));
    assert(!E.Write("Север",6,false,Ink.Type));
    assert(!E.Write("Фото\n35",2,false,Ink.Type));
    assert(!E.CanUndo());
    assert(E.Preview("ХА",1,false,Ink.Type));
    assert(!E.Current() && E.Visible().front().Text=="ХА");
    assert(E.Preview("ХАРОВСК",1,false,Ink.Type));
    assert(E.Visible().size()==1 && E.Draft.Layers.empty());
    assert(!E.CanUndo() && E.Installed.empty());
    E.CancelPreview();
    assert(E.Visible().empty());
    assert(E.Write("ХАРОВСК 35",1,false,Ink.Type));
    assert(!E.Previewing() && E.Current()->Stamp==-1 && E.Current()->Lettering);
    assert(Ink.Draw(E.Visible(),nullptr,0));
    CheckPick(Ink,E,1);
    CheckPick(Ink,E,3);
    const auto& Pixels=Ink.Pixels.front();
    assert(std::equal(Pixels.begin(),Pixels.begin()+560*2048*4,Pixels.begin()+560*2048*4));
    E.Do(A::Tab,1);
    int Titles=0;
    Panel{1280,720}.Draw(E,[](auto...){},[&](const std::string& S,auto...){Titles+=S=="ХАРОВСК 35";},
        [](int I,auto...){assert(I>=0);});
    assert(Titles==2);
    const Panel Create{1280,720,600,90},Edit{1280,720,770,90};
    assert(Create.Pick(E).Command==A::NewText && Edit.Pick(E).Command==A::EditText);
    E.Do(A::MoveX,12);
    E.Do(A::Rotate,7);
    E.Do(A::Paint,10);
    E.Do(A::Opacity,-20);
    const auto Before=*E.Current();
    assert(E.Preview("ЁЛКА",2,true,Ink.Type));
    assert(*E.Current()==Before && E.Visible()[0].Text=="ЁЛКА");
    assert(E.Write("СЕВЕР 35",2,true,Ink.Type));
    assert(!E.Previewing());
    const auto After=*E.Current();
    assert(Before.Color==After.Color && Before.Opacity==After.Opacity && Before.H==After.H &&
           Before.X==After.X && Before.Y==After.Y && Before.Angle==After.Angle && Before.W!=After.W);
    E.Do(A::Undo);
    assert(*E.Current()==Before);
    E.Do(A::Redo);
    assert(*E.Current()==After);
    assert(Ink.Draw(E.Visible(),nullptr,0) && Ink.Width<2048);
    const auto Updated=Ink.Pixels;
    Ink.Reset();
    assert(Ink.Draw(E.Visible(),nullptr,0) && Updated==Ink.Pixels);
    assert(!Ink.Draw(E.Visible(),nullptr,0));
    for (int Zone=1;Zone<=5;++Zone)
    {
        E.Do(A::Side,Zone);
        assert(Ink.Draw(E.Visible(),nullptr,0));
        CheckPick(Ink,E,Zone);
    }
    E.Do(A::Duplicate);
    E.Do(A::Hide);
    assert(E.Draft.Layers.size()==2 && E.Current()->Hidden);
    E.Do(A::Apply);
    E.Open();
    assert(E.Write("Черновик",0,true,Ink.Type));
    E.Do(A::Close);
    assert(E.Visible().back().Text=="СЕВЕР 35");
    E.Installed.resize(Editor::Limit,E.Installed.front());
    E.Open();
    assert(!E.Preview("Лимит",3,false,Ink.Type) && !E.Write("Лимит",3,false,Ink.Type));
    assert(E.Write("Слой 300",4,true,Ink.Type));
    // Контрольная сумма проверяется независимо в JS. Расхождение даже на один байт недопустимо.
    for (int I=0;I<PosadkaType::Faces;++I)
    for (auto Text:{"ХАРОВСК 35","«Ёлка» — №1 ★","AV-35 / Серёжа","Я"})
    {
        const auto Raster=Ink.Type.Raster(Text,I,1024,128);
        std::uint32_t Hash=2166136261u;
        for (Byte B:Raster) Hash=(Hash^B)*16777619u;
        std::cout<<Hash<<'\n';
    }
}
