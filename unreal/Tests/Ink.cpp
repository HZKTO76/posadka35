// c++ -std=c++20 -O3 Tests/Ink.cpp -o ink
// ./ink --render stamps.bin out.tga [fonts.p35font] читает из stdin вывод Style --layers.
#include "../Source/Posadka35/PosadkaInk.h"
#include "../Source/Posadka35/PosadkaGarageSave.h"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <string>

using namespace PosadkaInk;
using Byte = std::uint8_t;
constexpr int StampBytes = 512*512;

static std::vector<Byte> TestMasks()
{
    std::vector<Byte> Data(3*StampBytes,255);
    for (int Y=0; Y<512; ++Y)
    for (int X=0; X<512; ++X)
    {
        Data[StampBytes+Y*512+X] = X<256 ? 255 : 0;
        Data[2*StampBytes+Y*512+X] = Byte((X+3*Y)%256);
    }
    return Data;
}

static void Test()
{
    auto Masks = TestMasks();
    Surface S;
    auto Draw = [&](const std::vector<Layer>& Layers)
    {
        const bool Result = S.Draw(Layers,Masks.data(),3);
        assert(((S.X|S.Y|S.Width|S.Height)&15) == 0);
        assert(S.X>=0 && S.Y>=0 && S.X+S.Width<=2048 && S.Y+S.Height<=2048);
        return Result;
    };
    const auto Pixel = [&](int X, int Y, int Level=0)
    {
        const auto* P = S.Pixels[Level].data()+4*((Y>>Level)*(2048>>Level)+(X>>Level));
        return unsigned(P[0]) | (unsigned(P[1])<<8) | (unsigned(P[2])<<16) | (unsigned(P[3])<<24);
    };
    assert(Draw({}) && S.Width==2048 && S.Height==2048);
    assert(!Draw({}) && !S.Width && !S.Height);
    for (int L=0; L<5; ++L)
    {
        const auto& Channel = S.Pixels[L];
        assert(Channel.size()==std::size_t(4*(2048>>L)*(2048>>L)));
        assert(std::all_of(Channel.begin(),Channel.end(),[](Byte B){return B==0;}));
    }

    Layer Blue, Red;
    Blue.Color=0x0000ff;
    Red.Color=0xff0000;
    Blue.Opacity=Red.Opacity=50;
    assert(Draw({Blue,Red}) && S.Width<256 && S.Height<224);
    assert(S.Pick({Blue,Red},1,0,0)==1);
    assert(!Draw({Blue,Red}));
    for (int L=0; L<5; ++L) assert(Pixel(1024,840,L)==0xc0800040);
    assert(Draw({Red,Blue}) && Pixel(1024,840)==0xc0400080);
    Red.Hidden=true;
    assert(Draw({Red,Blue}) && Pixel(1024,840)==0x80000080);
    assert(S.Pick({Blue,Red},1,0,0)==0);
    Red.Hidden=false;
    Red.Opacity=0;
    assert(S.Pick({Blue,Red},1,0,0)==0);
    assert(S.Pick({Red},1,0,0)==-1);
    assert(Draw({}) && !Pixel(1024,840));

    // Текст не отражается на правом борту, асимметричный рисунок отражается.
    Layer Pair{1,6,.25,.25,.5,.6};
    assert(Draw({Pair}));
    assert(Pixel(1230,210) && !Pixel(1330,210));
    assert(!Pixel(718,770) && Pixel(818,770));
    assert(S.Pick({Pair},3,.2,.25)==0 && S.Pick({Pair},1,-.2,.25)==0);
    assert(S.Pick({Pair},3,.3,.25)==-1 && S.Pick({Pair},1,-.3,.25)==-1);
    assert(S.Pick({Pair},2,.2,.25)==-1 && S.Pick({Pair},6,.2,.25)==-1);
    Pair.Lettering=true;
    assert(Draw({Pair}) && Pixel(718,770) && !Pixel(818,770));
    assert(S.Pick({Pair},1,-.3,.25)==0 && S.Pick({Pair},1,-.2,.25)==-1);
    Pair.Flip=true;
    assert(Draw({Pair}) && !Pixel(718,770) && Pixel(818,770));
    assert(!Pixel(1230,210) && Pixel(1330,210));
    assert(S.Pick({Pair},3,.3,.25)==0 && S.Pick({Pair},1,-.2,.25)==0);
    Layer Under{0,1,-.25,.25,.5,.6};
    assert(S.Pick({Under,Pair},1,-.3,.25)==0 && S.Pick({Under,Pair},1,-.2,.25)==1);

    // Рисунок поперёк крыши: положительный X направлен вниз по атласу.
    Layer Roof{1,5,.25,-.5,.6,.5};
    assert(Draw({Roof}) && Pixel(512,1390) && !Pixel(512,1470));
    assert(S.Pick({Roof},5,.1,-.5)==0 && S.Pick({Roof},5,.4,-.5)==-1);
    Roof.Angle=1.5707963267948966;
    assert(Draw({Roof}) && Pixel(460,1440) && !Pixel(564,1440));
    assert(S.Pick({Roof},5,.25,-.56)==0 && S.Pick({Roof},5,.25,-.44)==-1);
    Layer Full{0,4,0,0,8,8,.3,-.2};
    assert(Draw({Full}));
    for (int L=0; L<5; ++L)
    {
        assert(Pixel(0,1632,L) && Pixel(1023,2047,L));
        assert(!Pixel(1024,1632,L) && !Pixel(1023,1631,L));
    }
    Full.Zone=2;
    assert(Draw({Full}) && !Pixel(1023,1632) && Pixel(2047,2047));
    assert(S.Pick({Full},2,-1,1)==0 && S.Pick({Full},2,0,1.01)==-1);
    Full.Zone=3;
    assert(Draw({Full}) && Pixel(0,559) && !Pixel(0,560));
    Full.Stamp=3;
    assert(Draw({Full}) && !Pixel(0,559));
    assert(S.Pick({Full},3,0,0)==-1);

    // Координаты центров пикселей на каждой развёртке. Попадание должно совпасть с альфой.
    constexpr int Zones[][4] = {{0,560,2048,560},{1024,1632,1024,416},{0,0,2048,560},
                                {0,1632,1024,416},{0,1120,2048,512}};
    for (int Zone=1; Zone<=5; ++Zone)
    {
        const auto& [Left,Top,W,H] = Zones[Zone-1];
        const std::vector<Layer> TestLayers{{2,Zone,.2,-.16,.93,.67,.39,-.4,0x52145a,19,false,false,true}};
        assert(Draw(TestLayers));
        int Hits = 0;
        for (int Y=0; Y<H; Y+=13)
        for (int X=0; X<W; X+=17)
        {
            const double U = (2*X+1.)/W-1, V = (2*Y+1.)/H-1;
            const int Picked = S.Pick(TestLayers,Zone,Zone==5 ? V : U,Zone==5 ? U : -V);
            const bool Ink = (Pixel(Left+X,Top+Y)>>24)>0;
            assert(Picked==(Ink ? 0 : -1));
            Hits += Ink;
        }
        assert(Hits > 100);
    }

    // Частичная перерисовка обязана полностью совпадать с построением с нуля.
    std::vector<Layer> Stack{{2,6,.32,.26,3.2,.77,.293,-.31,0xff1076,83},
                             {1,3,.1,-.4,.4,.3,.64,.2,0x108ada,65},Pair,Roof};
    auto Compare = [&]
    {
        assert(Draw(Stack));
        Surface Reference;
        assert(Reference.Draw(Stack,Masks.data(),3));
        assert(Reference.Pixels==S.Pixels);
    };
    Compare();
    Stack[1].X+=.07;
    Compare();
    assert(S.Width<384 && S.Height<320);
    Stack.erase(Stack.begin()+1);
    Compare();
    Stack.insert(Stack.begin(),Blue);
    Compare();
    std::swap(Stack[2],Stack[3]);
    Compare();
    Stack[1].Zone=5;
    Compare();
    for (const auto& Image : S.Pixels)
        for (std::size_t I=0; I<Image.size(); I+=4)
            assert(std::max({Image[I],Image[I+1],Image[I+2]})<=Image[I+3]);
    S.Reset();
    assert(S.Pick(Stack,1,0,0)==-1);
    for (const auto& Image : S.Pixels) assert(!Image.capacity());
    assert(Draw(Stack) && S.Width==2048 && S.Height==2048);
    std::cout << "Ink OK, 5 projections, alpha picking, lettering, source-over, 5 mips, incremental redraw\n";
}

static void Bench()
{
    using Clock = std::chrono::steady_clock;
    const auto Masks = TestMasks();
    std::vector<Layer> Layers;
    for (int I=0; I<40; ++I)
        Layers.push_back({2,1+I%5,std::sin(I)*.8,std::cos(I)*.5,.55,.33,.067*I,.15,0xee7711,80});
    Surface S;
    const auto Run = [&](int Frames, bool Reset)
    {
        const auto Start=Clock::now();
        for (int I=0; I<Frames; ++I)
        {
            if (Reset) S.Reset();
            Layers.front().X=.67*std::sin(.07*I);
            S.Draw(Layers,Masks.data(),3);
        }
        return std::chrono::duration<double,std::milli>(Clock::now()-Start).count()/Frames;
    };
    std::cout << "40 layers, full " << Run(5,true) << " ms, drag " << Run(180,false) << " ms\n";
}

static int Render(const char* Input, const char* Output, const char* Fonts)
{
    std::ifstream File(Input,std::ios::binary | std::ios::ate);
    const std::streamoff Bytes = File.tellg();
    if (!File || Bytes < 0 || Bytes % StampBytes) return 2;
    std::vector<Byte> Masks(static_cast<std::size_t>(Bytes));
    File.seekg(0);
    if (!File.read(reinterpret_cast<char*>(Masks.data()),Bytes)) return 2;
    Surface S;
    if (Fonts)
    {
        std::ifstream Source(Fonts,std::ios::binary | std::ios::ate);
        const std::streamoff Size=Source.tellg();
        if (!Source || Size<=0 || Size>4*1024*1024) return 2;
        std::vector<Byte> FontData(static_cast<std::size_t>(Size));
        Source.seekg(0);
        if (!Source.read(reinterpret_cast<char*>(FontData.data()),Size) ||
            !S.Type.Load(FontData.data(),FontData.size())) return 2;
    }
    std::vector<Layer> Layers;
    std::string Row;
    while (std::getline(std::cin,Row))
    {
        std::istringstream In(Row);
        if ((In >> std::ws).eof()) continue;
        Layer A;
        if (!(In >> A.Stamp >> A.Zone >> A.X >> A.Y >> A.W >> A.H >> A.Angle >> A.Skew
                 >> A.Color >> A.Opacity >> A.Lettering >> A.Hidden >> A.Flip) ||
            Layers.size()>=PosadkaStickers::Editor::Limit || !PosadkaGarageSave::Detail::ValidLayer(A)) return 3;
        if (A.Stamp==-1)
        {
            std::string Face, Hex;
            if (!Fonts || !A.Lettering || !(In >> Face >> Hex) || Face.size()!=1 || Hex.size()>6*PosadkaType::MaxLength ||
                !PosadkaGarageSave::Detail::ReadText("@"+Face+":"+Hex,A)) return 3;
        }
        else if (A.Stamp<0 || A.Stamp>=Bytes/StampBytes) return 3;
        if (!(In >> std::ws).eof()) return 3;
        Layers.push_back(std::move(A));
    }
    if (!S.Draw(Layers,Masks.data(),int(Bytes/StampBytes))) return 4;
    auto& Out = S.Pixels[0];
    for (std::size_t I = 0; I < Out.size(); I+=4)
    {
        const int Alpha = Out[I+3];
        if (Alpha && Alpha < 255)
            for (int K = 0; K < 3; ++K) Out[I+K] = Byte((Out[I+K]*255+Alpha/2)/Alpha);
    }
    const char Header[18] = {0,0,2,0,0,0,0,0,0,0,0,0,0,8,0,8,32,40};
    std::ofstream FileOut;
    const bool Pipe=std::string_view(Output)=="-";
#ifdef _WIN32
    if (Pipe && _setmode(_fileno(stdout),_O_BINARY)==-1) return 5;
#endif
    if (!Pipe) FileOut.open(Output,std::ios::binary);
    std::ostream& Tga=Pipe ? std::cout : FileOut;
    Tga.write(Header,sizeof Header);
    Tga.write(reinterpret_cast<const char*>(Out.data()),std::streamsize(Out.size()));
    return Tga.flush() ? 0 : 5;
}

int main(int Argc, char** Argv)
{
    if ((Argc==4 || Argc==5) && std::string(Argv[1])=="--render") return Render(Argv[2],Argv[3],Argc==5 ? Argv[4] : nullptr);
    if (Argc == 2 && std::string(Argv[1]) == "--bench") { Bench(); return 0; }
    if (Argc != 1) return 1;
    Test();
}
