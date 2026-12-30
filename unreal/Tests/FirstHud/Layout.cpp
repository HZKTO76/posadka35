// Built by Tests/FirstHud.py with the current DrawHUD fragment.
#include "PosadkaFirstTake.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaTwoKeys.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <string_view>
#include <utility>

#define TEXT(x) x
#define UTF8_TO_TCHAR(x) x

namespace
{
struct FLinearColor { static constexpr int Black=0; };
enum { White=1,Cyan,Grey,Amber,Panel };

struct Rect
{
    float L,T,R,B;
    bool Apart(const Rect& Other) const
    {
        return R<=Other.L || Other.R<=L || B<=Other.T || Other.B<=T;
    }
};

struct Layout
{
    float W,H;
    PosadkaStory::FirstTake Debut;
    std::array<Rect,5> Bounds{};
    int Labels=0,Strips=0,Mattes=0;
    bool Title=false,Prompt=false,Controls=false,Speaker=false,Words=false;

    Layout(int Width,int Height)
    {
        const float Unit=std::min(Width/1280.f,Height/720.f);
        W=Width/Unit;
        H=Height/Unit;
    }

    void Box(float X,float Y,float Width,float Height,int Tone)
    {
        assert(X>=-.001f && Y>=-.001f && Width>0 && Height>0);
        assert(X+Width<=W+.001f && Y+Height<=H+.001f);
        if (Tone==FLinearColor::Black)
        {
            ++Mattes;
            const auto A=PosadkaFirst::Gate(W,H);
            if (Width==W) assert(Height==A.Band);
            else assert(Width==A.Side && Height==H-2*A.Band);
        }
        if (Height==3.f)
        {
            ++Strips;
            assert(Debut.Window() && std::abs(Width-512*Debut.Remaining())<.001);
        }
    }

    void Label(std::string_view Text,float X,float Y,float Size,int Tone,float Width,bool Center=false)
    {
        if (Center) X-=Width*.5f;
        assert(!Text.empty() && X>=0 && Y>=Size*.5f && Y+Size*.5f<=H && X+Width<=W);
        const Rect Here{X,Y-Size*.5f,X+Width,Y+Size*.5f};
        assert(Labels<int(Bounds.size()));
        for (int I=0;I<Labels;++I) assert(Bounds[I].Apart(Here));
        Bounds[Labels++]=Here;
        if (Text=="ПЕРВЫЙ РЯД") Title=true;
        if (Text==Debut.Prompt())
        {
            Prompt=true;
            assert((Tone==Cyan)==((Debut.Window() && !Debut.Early()) || Debut.HoldingKey()));
            assert((Tone==Amber)==(Debut.Early() || (Debut.Late() && !Debut.KeyLine())));
            assert(Text.starts_with("E ")==(Debut.Window() && !Debut.Early()));
            if (Debut.HoldingKey()) assert(Text.starts_with("Отпусти E") && Size>=24);
            if (Debut.KeyLine()) assert(Tone!=Amber);
            if (Debut.WaitingKey()) assert(Tone==Cyan);
        }
        if (Text.find("Backspace")!=Text.npos && Text.find("R ")!=Text.npos) Controls=true;
        if (Text==PosadkaStory::Name(Debut.Speaker())) Speaker=true;
        if (Text==Debut.Line()) Words=true;
    }

    void Draw()
    {
        const auto* Mode=this;
#include "TakeHud.inl"
    }

    void Check()
    {
        Labels=Strips=Mattes=0;
        Title=Prompt=Controls=Speaker=Words=false;
        Draw();
        const auto A=PosadkaFirst::Gate(W,H);
        assert(Mattes==(A.Side>0 ? 4:2) && Title && Prompt && Controls);
        assert(std::abs((W-2*A.Side)/(H-2*A.Band)-2.39f)<.0001f);
        for (int I=0;I<Labels;++I)
            assert(Bounds[I].B<=A.Band || Bounds[I].T>=H-A.Band);
        const double Shot=PosadkaFirst::Camera(Debut.Time).Fov;
        constexpr double Rad=3.141592653589793/360.;
        const double Actual=std::tan(A.Fov(Shot)*Rad)*(W-2*A.Side)/W;
        assert(std::abs(Actual-std::tan(Shot*Rad))<1.e-6);
        assert(Words==(*Debut.Line()!=0) && Speaker==Words);
        assert(Labels==(Words ? 5:3) && Strips==int(Debut.Window()));
    }
};
}

int main()
{
    int Total=0;
    for (auto [Width,Height]:{std::pair{1280,720},std::pair{1024,768},std::pair{2560,1080},
                              std::pair{3440,1440},std::pair{3840,1080}})
    for (auto Hero:{PosadkaStory::Hero::Tsarev,PosadkaStory::Hero::Utyug})
    for (bool Hit:{true,false})
    for (int Release:{0,9*60,11*60,14*60})
    {
        Layout L(Width,Height);
        L.Debut.Start(Hero,false);
        int Frames=0,Words=0,Buttons=0;
        while (L.Debut.Open())
        {
            L.Check();
            Words+=L.Words;
            Buttons+=L.Strips;
            const bool Rec=Hit && Frames==int(L.Debut.Signal()*60)+15;
            L.Debut.Advance(1.f/60,Rec || (Frames>=480 && Frames<Release),false,false);
            ++Frames;
        }
        const int Delay=std::clamp(Release-615,0,72);
        assert(Frames==720+Delay && Words==(Hit ? 720:676)+Delay && Buttons==(Hit ? 16:60));
        Total+=Frames;
    }
    std::printf("FirstTake HUD: 5 resolutions, 2 leads, 2 REC outcomes, 4 handovers, %d frames OK\n",Total);
}
