// node tools/test/unreal-style.mjs ./RimCards
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaTill.h"
#include "../Source/Posadka35/PosadkaWheelPath.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaStyle;
constexpr int Count=23;
constexpr auto Skip=[](auto...){};

struct Tile
{
    int Image;
    float X,Y,W,H;
};

// Прямоугольники берём с холста. Адрес детали проверяем отдельно через Pick.
std::vector<Tile> Images(const Card& UI,const Catalog& C)
{
    std::vector<Tile> Result;
    UI.Draw(C,{},Skip,Skip,[&](int Id,float X,float Y,float W,float H,float U,float Len)
    {
        if (Id<Card::FirstRim || X<472) return;
        assert(Id<Card::FirstRim+120 && W>0 && H>0 && U==0 && Len==1);
        assert(X>=UI.Width/2 && X+W<=UI.Width && Y>=0 && Y+H<UI.Height-66);
        for (const auto& P:Result) assert(P.X>=X+W || P.X+P.W<=X || P.Y>=Y+H || P.Y+P.H<=Y);
        Result.push_back({Id-Card::FirstRim,X,Y,W,H});
    });
    return Result;
}

Hit Point(Card UI,const Catalog& C,const Tile& T)
{
    UI.X=T.X+T.W/2;
    UI.Y=T.Y+T.H/2;
    assert(UI.OverRims(C));
    std::string Caption;
    const auto Hover=UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,auto...)
    {
        if (X>UI.Width-235 && Y>UI.Height/2+240 && Y<UI.Height/2+285) Caption=Text;
    },Skip);
    const auto Pick=UI.Pick(C);
    assert(Pick.Command==Action::PickOption && Hover.Command==Pick.Command && Hover.Row==Pick.Row);
    assert(Caption==C.Current().Options.at(Pick.Row).Name);
    return Pick;
}

void Click(Card UI,Catalog& C,int Option)
{
    const auto Tiles=Images(UI,C);
    assert(Tiles.size()==Count);
    const auto H=Point(UI,C,Tiles[Option]);
    assert(H.Row==Option);
    C.Do(H.Command,H.Row);
    assert(C.Index==Option && C.Current().Id=="rims");
}

void Borders(Card UI,const Catalog& C)
{
    // Штатный вариант занимает первые две клетки. Проверяем также вход со сдвигом.
    constexpr float Step=66;
    for (float Offset:{0.f,24.5f})
    {
        UI.Entrance={Offset ? .5f : 1.f,Offset};
        const auto At=[&](float X,float Y,int Option)
        {
            UI.X=UI.Width-36-3*Step+X;
            UI.Y=(UI.Height-720)/2+76+Offset+Y;
            assert(UI.OverRims(C)==(Option>=0));
            const auto H=UI.Pick(C);
            if (Option<0) assert(H.Command!=Action::PickOption);
            else assert(H.Command==Action::PickOption && H.Row==Option);
        };
        for (int I=0;I<24;++I)
        {
            const int N=std::max(0,I-1);
            At(I%3*Step,I/3*Step,N);
            At((I%3+1)*Step-.1f,(I/3+1)*Step-.1f,N);
        }
        At(-.1f,0,-1);
        At(0,-.1f,-1);
        At(3*Step,0,-1);
        At(0,8*Step,-1);
    }
}

// Максимальная ширина mod_tyre_2, четыре наружных сечения P35M в сантиметрах.
// У переднего левого колеса теснее у стрелки, у правого — у витрины.
void Clearance(Catalog C)
{
    constexpr double Rows[][2]={{3.1,28.48},{9.3,28.4},{10.,27.8},{10.5,26.732}};
    C.Installed.at("tyre")=2;
    C.Target=Axle::Front;
    C.Do(Action::OpenWheels);
    const auto Hub=C.WheelCenters[0];
    for (int Side:{-1,1}) for (double Tilt:{0.,.20})
    {
        auto Plan=C.View();
        Plan.Yaw*=Side;
        PosadkaOrbit::Camera Rig;
        Rig.ShowCard(true,PosadkaRail::WheelPath::CardShift);
        Rig.Look(Plan);
        const auto Shot=Rig.Tick(2.,16./9.,true);
        const double S=std::sin(Tilt),K=std::cos(Tilt);
        double Height=0.;
        for (auto [D,R]:Rows) Height=std::max(Height,R*K+D*S-.4);
        std::vector<PosadkaPins::Anchor> Boundary;
        for (auto [D,R]:Rows) for (double Y:{-D,D}) for (int I=0;I<1024;++I)
        {
            const double A=2*PosadkaOrbit::Pi*I/1024,Z=R*std::sin(A);
            Boundary.push_back({0,-1,{Hub.X+R*std::cos(A),Side*(Hub.Y+Y*K-Z*S),Height+Y*S+Z*K},true});
        }
        const auto Points=PosadkaPins::Project(Boundary,Shot,1280,720,0);
        assert(!Points.empty());
        for (const auto& P:Points)
        {
            assert(P.X>424 && P.X<1046);
            if (P.X<472 && P.Y>=206 && P.Y<262)
                assert((Card{1280,720,float(P.X),float(P.Y)}.Pick(C).Command==Action::None));
        }
    }
}

void Gallery(Card UI,Catalog C)
{
    C.Do(Action::OpenWheels);
    Borders(UI,C);
    const auto Tiles=Images(UI,C);
    assert(Tiles.size()==Count);
    const auto Stock=C.Installed;
    for (auto A:{Action::All,Action::Front,Action::Rear})
    {
        C.Do(A);
        for (int I=0;I<Count;++I)
        {
            const auto& T=Tiles[I];
            assert(T.Image==I);
            const auto H=Point(UI,C,T);
            assert(H.Row==I);
            C.Do(H.Command,H.Row);
            int Logos=0;
            UI.Draw(C,{},Skip,Skip,[&](int Id,float X,auto...)
            {
                if (X>472) return;
                ++Logos;
                const auto& Part=C.Current().Options[I];
                const int Expected=Part.Brand=="ВОЛГРА" ? Card::FirstRimBrand :
                    Part.Brand=="ЯРКОВ" ? Card::FirstRimBrand+1 : Part.Logo;
                assert(Expected>=0 && Id==Expected);
            });
            assert(Logos==1);
            auto Draft=Stock;
            if (A!=Action::Rear) Draft["rims"]=I;
            if (A!=Action::Front) Draft["rims.rear"]=I;
            assert(C.Visible()==Draft && C.Installed==Stock && C.Pending()==(I!=0));
            assert(C.IsFitted(0) && C.IsFitted(I)==(I==0));
        }
    }
    const auto Hidden=[&]()
    {
        assert(Images(UI,C).empty());
        for (const auto& P:Tiles)
        {
            UI.X=P.X+P.W/2;
            UI.Y=P.Y+P.H/2;
            assert(!UI.OverRims(C) && UI.Pick(C).Command!=Action::PickOption);
        }
    };
    C.Comparing=true;
    Hidden();
    C.Comparing=false;
    C.Do(Action::Magnify);
    assert(C.Magnified);
    Hidden();
    C.Do(Action::Magnify);
    C.Do(Action::List);
    Hidden();
    C.Do(Action::List);
    UI.Entrance.Alpha=0;
    Hidden();
    UI.Entrance={};
    for (const char* Key:{"tyre","disc","caliper","rimFace","rimLip","rimSize"})
    {
        C.Do(Action::Open,C.SectionOf(Key));
        Hidden();
    }
    C.Close();
    assert(C.Installed==Stock);
    Hidden();
    C.Do(Action::OpenWheels);
    C.Slots[C.Section].Options.pop_back();
    Hidden();
}

void Factory(const Catalog& Source,int Id)
{
    // Номера ячеек в атласе независимы от порядка машин в каталоге.
    constexpr int Standard[]={0,23,28,28,24,28,24,28,24,29,23,23,28,28,28,28,30,29,29,24,25,23,26,27};
    static_assert(std::size(Standard)==PosadkaLineup::Count);
    FleetWheels F;
    const auto Center=[&](int AxleIndex)
    {
        const auto P=Source.WheelCenters[AxleIndex];
        return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
    };
    assert(F.Init(Source,PosadkaLineup::Cars[Id].Base,Center(0),Center(1),false,Id==PosadkaLineup::Matiz,
                  Id==PosadkaNiva::Model,PosadkaLineup::PressedDisc(Id) ? Id : 0,true,PosadkaLineup::Offroad(Id)));
    auto& C=F.Menu;
    Card UI{1280,720};
    UI.VehicleIndex=Id;
    UI.CanPaintBody=true;
    UI.Charge=0;
    for (int Size=0;Size<4;++Size)
    {
        C.Installed["rimSize.rear"]=Size;
        C.Installed["rims"]=2;
        C.Installed["rims.rear"]=5;
        C.Do(Action::OpenWheels);
        C.Do(Action::All);
        assert(C.Index==-1 && C.IsFittedAxle(2,false) && C.IsFittedAxle(5,true));
        assert(!C.IsFitted(2) && !C.IsFitted(5));
        int Expected=Standard[Id];
        if (Id==PosadkaLineup::Twelve && Size) Expected=28;
        if ((Id==20 || Id==22 || Id==23) && (Size==1 || Size==3)) Expected=31;
        const auto Both=Images(UI,C);
        const bool Split=Expected!=Standard[Id];
        assert(Both.size()==Count+unsigned(Split) && Both.front().Image==Standard[Id]);
        if (Split) assert(Both[1].Image==Expected && Both[1].Y==Both[0].Y);
        for (int I=0;I<int(Both.size());++I)
            assert(Point(UI,C,Both[I]).Row==std::max(0,I-int(Split)));
        std::string Marks;
        UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,auto...)
        {
            if (Text!="П" && Text!="З") return;
            const auto& T=Both[(Text=="П" ? 2 : 5)+int(Split)];
            assert(X>T.X && X<T.X+T.W && Y>T.Y && Y<T.Y+T.H);
            Marks+=Text;
        },Skip);
        assert(Marks=="ПЗ");
        C.Do(Action::PickOption,Point(UI,C,Both[int(Split)]).Row);
        assert(!C.Visible().at("rims") && !C.Visible().at("rims.rear"));
        C.Do(Action::Front);
        assert(C.IsFitted(2) && !C.IsFitted(5));
        const bool Niva=Id==9 || Id==17 || Id==18, Daewoo=Id==20 || Id==22;
        const std::string Pcd=Niva ? "5 × 139,7 мм" : Daewoo ? "4 × 114,3 мм" : Id==23 ? "4 × 100 мм" : "4 × 98 мм";
        const std::string Bore=Niva ? "98 мм" : Daewoo ? "69,1 мм" : Id==23 ? "56,6 мм" : "58,6 мм";
        int Fields=0;
        UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,auto...)
        {
            if (Text==Pcd || Text==Bore)
            {
                assert(Y>500 && Y<540 && (Text==Pcd ? X<260 : X>=260));
                ++Fields;
            }
        },Skip);
        assert(Fields==2);
        auto Tiles=Images(UI,C);
        assert(Tiles.size()==Count && Tiles.front().Image==Standard[Id]);
        C.Do(Action::Rear);
        assert(!C.IsFitted(2) && C.IsFitted(5));
        Tiles=Images(UI,C);
        assert(Tiles.size()==Count && Tiles.front().Image==Expected);
        const int Start=Niva ? 32 : Id==20 ? 54 : Id==22 ? 76 : Id==23 ? 98 : 1;
        for (int I=1;I<Count;++I) assert(Tiles[I].Image==Start+I-1);
        Click(UI,C,0);
        assert(C.Visible().at("rims")==2 && C.Visible().at("rims.rear")==0);
        C.Do(Action::Apply);
        assert(C.IsFitted(0) && C.IsFittedAxle(2,false) && C.Installed.at("rimSize.rear")==Size);
        C.Close();
    }
    // У 2112 при замене только покрышки ставится обычная штамповка «Самары».
    if (Id==PosadkaLineup::Twelve)
    {
        C.Installed["rimSize.rear"]=0;
        C.Installed["tyre.rear"]=1;
        C.Do(Action::OpenWheels);
        C.Do(Action::All);
        const auto Both=Images(UI,C);
        assert(Both.size()==Count+1 && Both[0].Image==30 && Both[1].Image==28);
        C.Do(Action::PickOption,Point(UI,C,Both[1]).Row);
        assert(F.Mesh(C.Current(),1)==PosadkaFactory::TwelveRim(1));
        assert(F.Mesh(C.Current(),3)==PosadkaFactory::Samara(3,2));
    }
}

void BrakeCards(Card UI,Catalog C)
{
    C.Do(Action::OpenWheels);
    for (std::string Id:{"disc","caliper"})
    {
        C.Do(Action::Open,C.SectionOf(Id));
        C.Installed[Id]=1;
        C.Installed[Id+".rear"]=2;
        for (auto Side:{Action::All,Action::Front,Action::Rear})
        {
            C.Do(Side);
            std::vector<Tile> Icons;
            int Large=0;
            UI.Draw(C,{},Skip,Skip,[&](int Icon,float X,float Y,float W,float H,float U,float Len)
            {
                if (Icon<Card::FirstRim) return;
                if (H==128)
                {
                    assert(X>=84 && X+W<=424 && W>0 && U>=0 && U+Len<=1.0001f);
                    assert(std::abs(Len*128-W)<.001);
                    ++Large;
                    return;
                }
                assert(Icon==Card::FirstRim+(Id=="disc" ? 120 : 124)+int(Icons.size()));
                assert(U==0 && Len==1 && W==H);
                Icons.push_back({Icon,X,Y,W,H});
            });
            assert(Icons.size()==4 && (C.Index<0 ? Large==0 : Large>0));
            for (int I=0;I<4;++I)
            {
                UI.X=Icons[I].X+24;
                UI.Y=Icons[I].Y+24;
                const auto HitTest=UI.Pick(C);
                assert(HitTest.Command==Action::PickOption && HitTest.Row==I);
                C.Do(HitTest.Command,I);
                assert(C.Visible().at(Id)==(Side==Action::Rear ? 1 : I));
                assert(C.Visible().at(Id+".rear")== (Side==Action::Front ? 2 : I));
            }
        }
    }
}

void Purchase(Catalog C,PosadkaStickers::Editor& Stamps)
{
    using namespace PosadkaShop;
    PosadkaPerf::Editor Motor;
    PosadkaStance::Editor Ride;
    Till T;
    T.Wallet.Cash=T.Budget=50000;
    int Writes=0;
    const auto Buy=[&](bool Confirm=false)
    {
        return T.Submit(Job::Body,Confirm,C,Stamps,Motor,Ride,[&](const std::string& Bytes)
        {
            assert(!Bytes.empty());
            ++Writes;
            return true;
        });
    };
    Card UI{1280,720};
    C.Do(Action::OpenWheels);
    Click(UI,C,5);
    const auto Quote=Style(T.Wallet,C);
    assert(Quote.Valid && Quote.Cost==7000 && Quote.Parts.size()==1);
    UI.Charge=Quote.Cost;
    bool Found=false;
    UI.Draw(C,{},Skip,[&](const std::string& Text,float X,float Y,auto...)
    {
        if (Text!="Enter    Купить") return;
        auto Cursor=UI;
        Cursor.X=X;
        Cursor.Y=Y;
        assert(Cursor.Pick(C).Command==Action::Apply);
        Found=true;
    },Skip);
    assert(Found && Buy()==Result::Review && !Writes && T.Wallet.Cash==T.Budget);
    assert(Buy(true)==Result::Installed && Writes==1 && T.Wallet.Cash==43000);
    assert(C.Installed.at("rims")==5 && C.Installed.at("rims.rear")==5 && T.Wallet.Owned.contains({"rims",5}));
    T.Dialog.Tick(.5);
    UI.Charge=0;
    C.Do(Action::OpenWheels);
    C.Do(Action::Rear);
    Click(UI,C,0);
    assert(Buy()==Result::Installed && C.Installed.at("rims")==5 && !C.Installed.at("rims.rear"));
    T.Dialog.Tick(.5);
    C.Do(Action::OpenWheels);
    Click(UI,C,5);
    assert(Buy()==Result::Installed && T.Wallet.Cash==43000 && Writes==3);
}
}

int main()
{
    static_assert(Card::FirstRim==1024);
    PosadkaStickers::Editor Stamps;
    const auto C=PosadkaFixture::Read(Stamps);
    if (Stamps.Stamps.empty()) Stamps.Stamps.push_back({"sketch","Эскиз","Знаки",false,.4,.2});
    assert(Stamps.Init());
    Clearance(C);
    for (auto UI:{Card{1280,720},Card{1280,960},Card{1680,720},Card{2560,720}})
    {
        Gallery(UI,C);
        BrakeCards(UI,C);
    }
    for (int Id=1;Id<PosadkaLineup::Count;++Id) Factory(C,Id);
    Purchase(C,Stamps);
    std::cout<<"RimCards OK, 23 rims, 8 brake tiles, 24 cars, 4 sizes, both axles and checkout\n";
}
