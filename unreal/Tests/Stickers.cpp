// c++ -std=c++20 -O2 unreal/Tests/Stickers.cpp -o stickers
// node tools/test/unreal-editor.mjs ./stickers
#include "../Source/Posadka35/PosadkaStickerPanel.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>

using namespace PosadkaStickers;
using A=Action;

static void Projection()
{
    using namespace PosadkaOrbit;
    for (int Face=1; Face<=5; ++Face)
    for (int Width : {1280,1720,2560})
    for (double Orbit : {0.,.18})
    {
        Camera C;
        auto View=StickerView(Face);
        View.Yaw+=Orbit;
        C.Look(View);
        Shot S{};
        for (int F=0; F<86; ++F) S=C.Tick(.016,Width/720.,true);
        assert(!C.Flying());
        const Vec D=S.Target-S.Eye, V=D*(1/D.Length());
        const double H=std::hypot(V.X,V.Y), Focal=Width*.5/std::tan(S.Fov*Pi/360);
        const Vec R{-V.Y/H,V.X/H,0}, U{-V.Z*V.X/H,-V.Z*V.Y/H,H};
        for (int Tilt : {-10,-3,0,5,10})
        for (double X : {-.91,.1,.87})
        for (double Y : {-.55,-.1,.62})
        {
            // Как в LookAround, передаём в Project камеру в координатах кузова.
            // Экранную точку считаем независимо, преобразуя саму наклейку
            // в координаты шасси, где горизонт камеры не наклонён.
            PosadkaStance::Motion Ride;
            Ride.Applied.Value[1]=Tilt;
            Ride.Drop=Tilt ? 10.5 : 0.;
            const Shot Local{Ride.Body(S.Eye,true),Ride.Body(S.Target,true),S.Fov};
            const Vec Body[]={{},{220*X,80,80+70*Y},{-210,90*X,65+55*Y},
                                {-220*X,-80,80+70*Y},{210,-90*X,65+55*Y},{220*Y,90*X,Y>.4 ? 90. : 146.}};
            const Vec Q=Ride.Body(Body[Face])-S.Eye;
            const double PX=Width*.5+Focal*Q.Dot(R)/Q.Dot(V), PY=360-Focal*Q.Dot(U)/Q.Dot(V);
            Point P;
            assert(Project(Local,Face,Width,720,PX,PY,P,Ride.Applied.Pitch()));
            assert(std::hypot(P.X-X,P.Y-Y)<1e-6);
            if (!Tilt)
            {
                assert(Project(S,Face,Width,720,PX,PY,P));
                assert(std::hypot(P.X-X,P.Y-Y)<1e-6);
            }
        }
    }
}

static void Test(Editor& E)
{
    Projection();
    assert(E.Stamps.size()==110 && E.Groups.size()==8);
    E.Open();
    auto Click=[&](float X,float Y,A Act)
    {
        auto Hit=Panel{1280,720,X,Y}.Pick(E);
        assert(Hit.Command==Act);
        E.Do(Act,Hit.Row);
    };
    std::set<int> Added;
    for (int G=0; G<int(E.Groups.size()); ++G)
    {
        for (int I=0; I<E.PageCount(); ++I)
        {
            for (int J=0; J<Editor::PageSize; ++J)
            {
                if (I*Editor::PageSize+J>=int(E.Pages[E.Group].size())) break;
                Click(337+77.5f*J,611,A::Add);
                const auto& L=*E.Current();
                assert(Added.insert(L.Stamp).second && E.Stamps[L.Stamp].Lettering==L.Lettering);
            }
            if (I<E.PageCount()-1) Click(266,658,A::Page);
        }
        Click(263,600,A::Group);
    }
    assert(Added.size()==110 && E.Visible().size()==110);
    for (int I=0; I<85; ++I) E.Do(A::Undo);
    assert(E.Visible().size()==30 && !E.CanUndo());
    for (int I=0; I<320; ++I) E.Add(1);
    assert(E.Visible().size()==300 && !E.CanRedo());
    E.Do(A::Duplicate);
    assert(E.Visible().size()==300);
    Click(998,546,A::Close);
    assert(E.Visible().empty() && !E.Active);
    E.Open();
    E.Add(68);
    const auto Base=E.Visible();
    assert(Base.size()==1 && E.Zone==6 && E.Face==1);
    E.BeginDrag({.2,.05},0);
    for (int I=1;I<11;++I) E.Drag({.2+.04*I,.05+.01*I});
    assert(std::abs(E.Current()->X+.4)<1e-7 && std::abs(E.Current()->Y+.22)<1e-7);
    const auto Moved=E.Visible();
    Click(562,546,A::Undo);
    assert(E.Visible()==Base);
    Click(674,546,A::Redo);
    assert(E.Visible()==Moved);
    Click(1100,84,A::OtherSide);
    assert(E.Face==3 && E.Zone==6);
    Click(335,548,A::Tab);
    Click(41+69*9+14,604,A::Paint);
    Click(894,658,A::Opacity);
    assert(E.Current()->Color==0xffbe19 && E.Current()->Opacity==95);
    Click(453,548,A::Tab);
    Click(309,604,A::Scale);
    Click(609,604,A::Width);
    Click(906,604,A::Height);
    Click(1201,604,A::Rotate);
    Click(302,655,A::Skew);
    assert(E.Current()->Angle>0 && E.Current()->Skew>0 && E.Current()->W>.49 && E.Current()->H>.49);
    Click(197,546,A::Tab);
    Click(1156,602,A::Duplicate);
    Click(1052,602,A::Lower);
    assert(E.Draft.Selected==0 && E.Visible().size()==2);
    Click(901,602,A::Raise);
    assert(E.Draft.Selected==1);
    Click(889,666,A::Hide);
    Click(1023,666,A::Mirror);
    assert(E.Current()->Hidden && E.Current()->Flip);
    Click(110,605,A::Select);
    Click(1116,659,A::Remove);
    assert(!E.Current()->Hidden && !E.Current()->Flip && E.Draft.Selected==0);
    Click(1026,52,A::Side);
    assert(E.Face==5 && E.Current()->Zone==5);
    E.Comparing=true;
    assert(E.Visible().empty());
    E.Do(A::Remove);
    E.Do(A::Apply);
    E.Comparing=false;
    assert(E.Active && E.Visible().size()==1);
    Click(1120,550,A::Apply);
    assert(!E.Active && E.Visible().size()==1 && !E.CanUndo());
    const auto Applied=E.Installed;
    E.Open();
    E.Do(A::Remove);
    assert(E.Visible().empty());
    E.Close(false);
    assert(E.Visible()==Applied);
    std::cout<<"Stickers OK, 110 stamps, 8 groups, 300 layers, undo, cancel, 1350 projections with pitch, 16:9 to 32:9\n";
}

// Тот же C++ макет можно наложить на контрольный кадр из Blender.
static void Draw(Editor& E, const char* File, int Tab, int Selected, bool Compare)
{
    std::ifstream In(File);
    E.Open();
    Layer L;
    while (In>>L.Stamp>>L.Zone>>L.X>>L.Y>>L.W>>L.H>>L.Angle>>L.Skew>>L.Color>>L.Opacity>>L.Lettering>>L.Hidden>>L.Flip)
    {
        E.Add(L.Stamp);
        E.Draft.Layers.back()=L;
    }
    E.Do(A::Select,Selected<0 ? int(E.Draft.Layers.size())-1 : Selected);
    if (Selected==-2) E.Do(A::Side,5);
    E.Do(A::Tab,Tab);
    E.Comparing=Compare;
    Panel{1280,720}.Draw(E,
        [](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { std::cout<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [](const std::string& Title,float X,float Y,float Size,unsigned Color,float Width,bool Center)
        { std::cout<<"text\t"<<Title<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<Width<<'\t'<<Center<<'\n'; },
        [](int J,float X,float Y,float W,float H)
        { std::cout<<"icon\t"<<J<<'\t'<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\n'; });
}

int main(int Argc, char** Argv)
{
    Editor E;
    Stamp S;
    while (std::cin>>S.Id>>S.Lettering>>S.W>>S.H)
    {
        std::cin.get();
        std::getline(std::cin,S.Group,'\t');
        std::getline(std::cin,S.Name);
        E.Stamps.push_back(S);
    }
    if (!E.Init()) return 1;
    if (Argc==1) Test(E);
    else if (Argc==6 && std::string(Argv[1])=="--panel")
        Draw(E,Argv[2],std::stoi(Argv[3]),std::stoi(Argv[4]),std::stoi(Argv[5])!=0);
    else return 2;
}
