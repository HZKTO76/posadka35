// Автономная проверка установки и hit-test. Данные поступают из настоящего world.json через unreal-style.mjs.
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaEstateParts.h"
#include "../Source/Posadka35/PosadkaGarageSave.h"
#include <cassert>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace PosadkaStyle;

#include "ReadCatalog.h"
using PosadkaFixture::Read;

static int Number(const Catalog& C, const std::string& Id)
{
    assert(C.Find(Id));
    return int(C.Find(Id)-C.Slots.data());
}

static void CheckSplitters(const Catalog& C)
{
    auto Parts=C.Installed;
    const auto& Options=C.Find("splitter")->Options;
    assert(Options.size()==6 && C.Find("fbumper")->Options.size()==8);
    for (int B=0;B<8;++B)
    for (int S=0;S<6;++S)
    {
        Parts.at("fbumper")=B;
        Parts.at("splitter")=S;
        const auto& Name=FittedMesh(Options[S],Parts);
        const auto Mesh=PosadkaEstate::SplitterMesh(Name,B);
        if (S==5 || (!S && (B==2 || B==5))) assert(Mesh.empty());
        else if (!B) assert(Mesh==Options[S].Mesh && PosadkaEstate::SharedSplitter(Mesh));
        else if (!S || B==1 || B==7) assert(Mesh==Options[S].Mesh+"_low");
        else assert(Mesh==Name && Name.find("_fit")!=std::string::npos);
    }
}

static void CheckFleet(Catalog C)
{
    C.Performance.Level.fill(3);
    const auto Skip=[](auto&&...){};
    for (float W:{1280.f,1680.f}) for (int I=0; I<Card::VehicleCount; ++I)
    for (bool Paint:{false,true})
    {
        const auto& Car=PosadkaLineup::Cars[I].Spec;
        const int Hp=int(std::lround(Car.Hp*(I ? 1. : C.Performance.Power())));
        Card P{W,720,-1,-1,true,true,true,-1,I};
        assert(!P.CanPaintBody);
        P.CanPaintBody=Paint;
        auto At=[&](float X,float Y)
        {
            P.X=X;
            P.Y=Y;
            return P.Pick(C).Command;
        };
        assert(At(70,674)==Action::PreviousCar && At(144,674)==Action::NextCar);
        assert(At(W-144,674)==Action::Leave);
        assert(At(W-144,626)==Action::Repair);
        assert(At(W-144,578)==Action::CrashTest);
        P.Bench=false;
        assert(At(W-144,578)==Action::None);
        P.Damaged=false;
        assert(At(W-144,626)==Action::None);
        if (I)
        {
            for (float X:{85.f,305.f,W-144})
                for (float Y:{482.f,530.f,578.f,626.f})
                    assert(At(X,Y)==(Paint && X<180 && Y==626 ? Action::OpenWheels :
                        Paint && X>=193 && X<425 && Y==626 ? Action::OpenStickers :
                        Paint && X<180 && Y==578 ? Action::OpenRide :
                        Paint && X>=193 && X<425 && Y==578 ? Action::TogglePins : Action::None));
            for (float X:{184.f,250.f,424.f}) assert(At(X,674)==(Paint ? Action::OpenPaint : Action::None));
            assert(At(183,674)==Action::None && At(425,674)==Action::None);
        }
        else assert(At(250,674)==Action::Open && At(250,482)==Action::OpenPaint);
        P.Damaged=P.Bench=true;
        std::vector<std::string> Labels;
        P.Draw(C,Car.Type,Skip,
            [&](const std::string& S,float X,float Y,int Size,unsigned,float Limit,bool Center)
            {
                const float Left=Center ? X-Limit/2 : X;
                assert(Left>=0 && Left+Limit<=W && Y-Size/2>=0 && Y+Size/2<=720);
                Labels.push_back(S);
            },Skip);
        const auto Has=[&](const std::string& S){ return std::find(Labels.begin(),Labels.end(),S)!=Labels.end(); };
        assert(Has(Car.Type) && Has(std::to_string(I+1)+" / "+std::to_string(Card::VehicleCount)));
        assert(Has(std::to_string(Hp)+" л.с.") && Has(std::to_string(int(Car.Kg))+" кг"));
        assert(Has(PosadkaLineup::Offroad(I) ? "Полный привод" : Car.FrontDrive ? "Передний привод" : "Задний привод"));
        assert(Has("G    Выехать в город") && Has("Заводская комплектация")==(I && !Paint));
        assert(Has("C    Окраска кузова и дисков")==(I==0));
        assert(Has("C    Кузов и диски")==(I && Paint));
        // Здесь у тестового каталога нет доступных обвесов парка.
        // Подсказка ведёт к ближайшей другой модели с комплектами.
        assert(Has("Обвес доступен на «Ниве»")==((I==16 || I==18) && Paint));
        assert(Has("Обвесы доступны на «Тройке»")==(I==20 && Paint));
        assert(Has("Обвесы доступны на Lanos")==(I==22 && Paint));
        assert(Has("Обвесы доступны на Tico SX")==(I==21 && Paint));
        assert(Has("Обвесы доступны на Matiz")==(I==19 && Paint));
        assert(Has("Обвесы доступны на «Шестёрке»")==(I==2 && Paint));
        assert(Has("Обвесы доступны на «Приоре»")==(I==5 && Paint));
        assert(Has("Обвесы доступны на «Калине»")==((I==6 || I==7) && Paint));
        assert(Has("Обвесы доступны на 2111")==(I==8 && Paint));
        assert(Has("Обвесы доступны на «Пятёрке»")==((I==9 || I==11) && Paint));
        assert(Has("Обвесы доступны на «Семёрке»")==((I==10 || I==12) && Paint));
        assert(Has("Обвесы доступны на «Самаре»")==((I==3 || I==4 || I==13 || I==14) && Paint));
        assert(Has("Обвесы доступны на «Десятке»")==(I==15 && Paint));
        assert(Has("Обвесы доступны на «Двенашке»")==(I==17 && Paint));
        assert(Has("Обвесы доступны на «Сарае»")==((I==1 || I==23) && Paint));
        assert(Has("W    Колёса")==(!I || Paint));
        assert(Has("X    Наклейки")==(!I || Paint));
        assert(Has("H    Выбор на машине")==(!I || Paint));
        assert(Has("P    Посадка")==(!I || Paint));
        assert(Has("Для тюнинга выберите «Сарай»")==(I && !Paint));
        assert(Has("R    Ремонт кузова") && Has("F6    Краш-тест"));
        assert(Has("Enter    Тюнинг «Сарая»")==(I==0));
    }
    std::cout<<"Garage HUD OK: "<<Card::VehicleCount<<" cars, Q/E, drive, repair, tuning availability\n";
}

static void Check(const Catalog& Source)
{
    for (int Case=0; Case<3; ++Case)
    {
        auto Broken=Source;
        const auto Hood=Number(Broken,"hood");
        if (Case==0) Broken.Slots.erase(Broken.Slots.begin()+Hood);
        if (Case==1) Broken.Slots[Hood].Options.resize(6);
        if (Case==2) Broken.Slots[Hood].Options[6].Mesh.clear();
        assert(!Broken.Init());
    }
    Catalog C = Source;
    const auto Factory = C.Installed;
    int Count=0, Rules=0;
    for (int I=0; I<int(C.Slots.size()); ++I)
    {
        C.Focus(I);
        const auto& S=C.Current();
        assert(C.Index==0 && !C.Pending());
        C.Do(Action::PrevOption);
        assert(C.Index==int(S.Options.size())-1 && C.Pending());
        C.Do(Action::NextOption);
        assert(!C.Pending());
        for (int K=0; K<int(S.Options.size()); ++K)
        {
            C.Pick(K);
            const auto& O=C.Selected();
            assert(!O.Name.empty() && (K==0 || C.Pending()));
            const auto After=C.Visible();
            C.Comparing=true;
            C.Do(Action::Apply);
            assert(C.Installed==Factory && C.Visible()==Factory);
            C.Comparing=false;
            assert(C.Visible()==After);
            C.Do(Action::Apply);
            C.Close();
            assert(C.Visible()==After && !C.Pending());
            for (const auto& F:O.Fits)
            {
                auto Assembly=After;
                for (const auto& [Id,V]:F.When) Assembly[Id]=V;
                assert(FittedMesh(O,Assembly)==F.Mesh);
                ++Rules;
            }
            C.Installed=Factory;
            C.Focus(I);
            C.Pick(K);
            for (float W : {1280.f,1720.f})
            {
                const Card Panel{W,720};
                Panel.Draw(C,"", [=](float X,float Y,float A,float B,unsigned,float) {
                    assert(X>=0 && Y>=0 && X+A<=W && Y+B<=720);
                },[&](const std::string& T, float, float Y, int Size,unsigned,float,bool Centered) {
                    if (!Centered && Y>=413 && Size==17) assert(Y<540);
                    assert(!T.empty());
                },[&](int L,float,float,float,float,float U,float Len) {
                    assert(L>=0 && U>=0 && U+Len<=1.001);
                    if (C.Gallery()) assert(L>=Card::FirstWrap && L<Card::FirstWrap+int(S.Options.size()));
                    else if (L>=Card::FirstRim)
                    {
                        const int Tile=L-Card::FirstRim;
                        assert((S.Id=="rims" && Tile<RimCards::Count) ||
                               (S.Id=="disc" && Tile>=120 && Tile<124) ||
                               (S.Id=="caliper" && Tile>=124 && Tile<128));
                    }
                    else if (L>=Card::FirstRimBrand)
                        assert(S.Id=="rims" && L==Card::FirstRimBrand+(O.Brand=="ЯРКОВ"));
                    else assert(L<Card::FirstWrap);
                });
                if (C.Gallery())
                {
                    assert((Card{W,720,W/2+583,589}.Pick(C).Command==Action::NextOption));
                    if (K) assert((Card{W,720,120,675}.Pick(C).Command==Action::Apply));
                    continue;
                }
                assert((Card{W,720,463,224}.Pick(C).Command==Action::NextOption));
                if (K) assert((Card{W,720,213,565}.Pick(C).Command==Action::Apply));
            }
            C.Close();
            assert(C.Visible()==Factory);
            C.Focus(I);
            ++Count;
        }
    }
    C.Focus(Number(C,"kit"));
    C.Pick(5);
    assert(std::abs(C.Lateral(0,false)+9.4)<1e-5 && std::abs(C.Lateral(3,false)-9.4)<1e-5);
    C.Do(Action::Apply);
    C.Focus(Number(C,"rims"));
    C.Pick(1);
    assert(std::abs(C.Lateral(0,true)+7.8)<1e-5);
    C.Do(Action::Apply);
    C.Focus(Number(C,"color")); C.Pick(2); C.Do(Action::Apply);
    C.Focus(Number(C,"finish")); C.Pick(3); C.Do(Action::Apply);
    const auto North=C.Installed;
    C.TogglePreset();
    assert(Matches(C.Installed,C.Preset) && C.Installed.at("color")==2);
    C.TogglePreset();
    assert(C.Installed==North);
    C.Focus(Number(C,"kit")); C.Pick(0); C.Do(Action::Apply);
    assert(C.Installed.at("rims")==0 && C.Installed.at("color")==2 && C.Installed.at("finish")==3);
    C.Focus(Number(C,"hood")); C.Pick(1); C.Do(Action::Apply);
    C.Focus(Number(C,"kit"));
    assert(C.Index<0 && !C.Pending());
    C.Do(Action::NextOption);
    assert(C.Index==1 && C.Pending());
    C.Do(Action::NextSlot);
    assert(!C.Pending());
    C.Do(Action::List);
    assert((Card{1280,720,174,123}.Pick(C).Row==0));
    assert((Card{1280,720,1100,670}.Pick(C).Command==Action::List));
    C.Close();
    assert((Card{1280,720,302,525}.Pick(C).Command==Action::OpenPerformance));
    assert((Card{1280,720,120,525}.Pick(C).Command==Action::OpenRide));
    assert((Card{1280,720,215,675}.Pick(C).Command==Action::Open));
    assert((Card{1280,720,1100,570,false,true}.Pick(C).Command==Action::CrashTest));
    assert((Card{1280,720,1100,625,true,false}.Pick(C).Command==Action::Repair));
    assert((Card{1280,720,1100,570,true,false}.Pick(C).Command==Action::None));
    assert((Card{1280,720,1100,625,false,true}.Pick(C).Command==Action::None));
    C.Focus(Number(C,"rims"));
    for (int I=0; I<2400; ++I)
    {
        C.Strip.Tick(.027+(I%10)*.006);
        double At = 0;
        int Held = C.Index;
        if (!C.Strip.Tiles.empty())
        {
            const auto& Last = C.Strip.Tiles.back();
            At = Last.Place + C.Strip.Offset();
        }
        C.Do(I%7<2?Action::PrevOption:Action::NextOption);
        assert(C.Strip.Tiles.size()<=3);
        if (std::abs(At)<1)
        {
            bool Seen=false;
            for (const auto& T:C.Strip.Tiles) if (T.Index==Held)
                Seen=std::abs(At-T.Place-C.Strip.Offset())<1e-5;
            assert(Seen);
        }
    }
    C.Strip.Tick(.3);
    assert(C.Strip.Tiles.empty());
    std::cout<<"Style OK: "<<Count<<" options, "<<Rules<<" fit rules\n";
}

// Проверяем три области применения, независимые цвета, выбор размеров и подстановку
// всех вариантов шины и тормозов при сохранении комплектации соседней оси.
static void CheckPairs(Catalog C)
{
    const auto Stock=C.Installed;
    auto Click=[&](float X,float Y)
    {
        const auto H=Card{1280,720,X,Y}.Pick(C);
        assert(H.Command!=Action::None);
        C.Do(H.Command,H.Row);
    };
    Click(81,620);
    assert(C.Current().Id=="rims" && C.Target==Axle::Both);
    Click(270,40);
    assert(C.Target==Axle::Front && C.View().T.Z>0);
    const auto& Rims=*C.Find("rims");
    C.Pick(1);
    assert(C.Lateral(0,true)>1.59 && C.Lateral(3,true)==0);
    Click(200,572);
    Click(368,43);
    assert(C.Target==Axle::Rear && C.View().T.Z<0);
    C.Pick(10);
    assert(C.Lateral(3,true)<-3.09 && C.Lateral(1,true)>-1.61);
    C.Comparing=true;
    assert(C.Lateral(3,true)==0 && C.Visible().at("rims")==1);
    C.Comparing=false;
    C.Do(Action::Apply);
    C.Do(Action::NextAxle);
    assert(C.Target==Axle::Both && C.Index==-1 && !C.Pending());
    C.Do(Action::NextOption);
    assert(C.Index==1 && C.Visible().at("rims.rear")==1);
    C.Do(Action::Rear);
    assert(C.Index==10 && !C.Pending());
    Click(201,673);
    assert(C.Current().Id=="rimFace");
    Click(111,220);
    assert(C.Index==5 && C.Visible().at("rimFace")==0 && C.Visible().at("rimFace.rear")==5);
    C.Do(Action::Apply);
    Click(275,677);
    assert(C.Current().Id=="rimLip");
    Click(178,171);
    assert(C.Index==1 && C.Visible().at("rimLip.rear")==1);
    C.Do(Action::Apply);
    Click(367,676);
    assert(C.Current().Id=="rimSize");
    for (int I=0; I<4; ++I)
    {
        Click(126+79*I,267);
        bool Numbered=false;
        auto Skip=[](auto&&...){};
        Card{1280,720}.Draw(C,"",Skip,[&](const std::string& Label,auto...){
            if (Label==std::to_string(I+1)+" / 4") Numbered=true;
        },Skip);
        assert(Numbered);
    }
    Click(126,267);
    Click(367,676);
    assert(C.Pending());
    assert(C.Index==2 && C.Visible().at("rimSize.rear")==2 && C.Visible().at("rimSize")==0);
    C.Do(Action::Apply);
    const auto Saved=C.Installed;
    C.TogglePreset();
    C.TogglePreset();
    assert(C.Installed==Saved);
    C.Focus(C.SectionOf("kit")); C.Pick(0); C.Do(Action::Apply);
    assert(C.Installed==Stock);

    int WheelTests=0;
    for (int Front=0; Front<4; ++Front)
    for (int Rear=0; Rear<4; ++Rear)
    {
        C.Focus(C.SectionOf("rimSize"));
        C.Do(Action::Front); C.Pick(Front); C.Do(Action::Apply);
        C.Do(Action::Rear); C.Pick(Rear); C.Do(Action::Apply);
        for (const auto& S:C.Slots)
        {
            if (!S.Wheel()) continue;
            C.Focus(C.SectionOf(S.Id));
            for (int I=0; I<int(S.Options.size()); ++I)
            {
                for (const auto A:{Action::Front, Action::Rear, Action::All})
                {
                    C.Do(A);
                    C.Pick(I);
                    for (int K=0; K<4; ++K)
                    {
                        const auto Key=WheelKey(S.Id,K>=2);
                        const bool Selected=A==Action::All || (K>=2)==(A==Action::Rear);
                        assert(C.Visible().at(Key)==(Selected ? I : C.Installed.at(Key)));
                        if (!S.Options.front().BySize.empty())
                        {
                            const int Size=K>=2 ? Rear : Front;
                            const auto& Option=S.Options[Selected ? I : C.Installed.at(Key)];
                            assert(C.WheelMesh(S,K)==Option.BySize[Size][K]);
                            assert(C.WheelPart(S,K).FixedToHub==(S.Id=="disc" || S.Id=="caliper"));
                        }
                        if (S.Id=="rimSize" && Selected) assert(C.WheelMesh(Rims,K)==Rims.Options[0].BySize[I][K]);
                        ++WheelTests;
                    }
                }
            }
        }
    }
    std::cout<<"Axles OK: "<<WheelTests<<" corner checks\n";
}

static void CheckPins(Catalog C)
{
    // У «Сарая» прежняя одиночная категория. Метка пары 2110/2111/2112
    // не должна перехватывать ни фару, ни соседнюю метку капота.
    assert(!C.PairedHeadlights() && !C.Find("headlights"));
    PosadkaRail::Cursor Selector;
    assert(Selector.Focus(C,PosadkaRail::Headlight,false) && Selector.Section==Number(C,"headlight"));
    assert(Selector.Focus(C,PosadkaRail::Hood,false) && Selector.Section==Number(C,"hood"));
    const auto Command=Card{1280,720,280,628}.Pick(C);
    assert(Command.Command==Action::TogglePins);
    C.Do(Command.Command);
    assert(C.PinMode);
    const auto Positions=C.Points();
    assert(Positions.size()==22);
    for (const auto& Pin:Positions)
    {
        if (Pin.Section==C.SectionOf("kit")) assert(std::abs(Pin.Point.Z-147)<1);
        if (Pin.Section==C.SectionOf("splitter")) assert(Pin.Point.Z>16 && Pin.Point.Z<19);
    }
    const auto Marks=PosadkaPins::Project(Positions,PosadkaOrbit::Camera{}.Tick(0),1280,720);
    int Wheels=0;
    for (int I=0; I<int(Marks.size()); ++I)
    {
        const auto& M=Marks[I];
        assert(PosadkaPins::Pick(Marks,M.X,M.Y)==I);
        if (M.Axle>=0) { ++Wheels; C.Target=M.Axle ? Axle::Rear : Axle::Front; }
        C.Do(Action::Open,M.Section);
        assert(C.Editing && !C.Pending() && C.Section==M.Section);
        if (M.Axle>=0) assert((C.View().T.Z<0)==bool(M.Axle));
        C.Do(Action::Close);
    }
    assert(Wheels==2);
    std::cout<<"Pins OK: "<<Positions.size()<<" anchors, "<<Marks.size()<<" selectable in overview\n";
}

static void CheckGallery(Catalog C)
{
    auto Click=[&](float X,float Y)
    {
        const auto H=Card{1280,720,X,Y}.Pick(C);
        assert(H.Command!=Action::None);
        C.Do(H.Command,H.Row);
    };
    Click(92,570);
    assert(C.Gallery() && C.Index==0 && !C.Pending());
    const auto Original=C.Installed;
    Click(1046,594);
    assert(C.Index==9 && WrapAt(C.Draft,0)==9);
    Click(420,682);
    assert(C.Draft.at("wrapOpacity")==55);
    C.Do(Action::Fainter);
    assert(C.Draft.at("wrapOpacity")==50);
    C.Do(Action::Stronger);
    Click(467,50);
    assert(C.WrapZone()==1 && C.Index==9);
    Click(1148,594);
    assert(C.Index==10);
    C.Do(Action::NextView);
    assert(C.WrapZone()==2 && C.Index==9);
    Click(130,592);
    assert(C.Index==0 && C.Draft.at("wrapOpacity")==55);
    Click(1195,44);
    assert(C.WrapZone()==5 && C.Index==9);
    Click(948,584);
    assert(C.Index==8);
    Click(460,44);
    assert(!C.ByZone && C.Index==-1 && C.WrapView==0);
    assert((Prints(C.Draft)==PrintSet{10,0,9,9,8}));
    const auto Combo=C.Draft;
    C.Comparing=true;
    assert(C.Visible()==Original);
    C.Do(Action::Apply);
    assert(C.Installed==Original);
    C.Comparing=false;
    Click(155,675);
    assert(C.Installed==Combo && !C.Pending());
    C.Do(Action::Close);
    C.Do(Action::OpenWrap);
    assert(C.Index==-1 && C.Visible()==Combo);
    C.Do(Action::PrevOption);
    assert(C.Pending() && C.Index==10);
    C.Do(Action::Close);
    assert(C.Visible()==Combo);
    C.TogglePreset();
    C.TogglePreset();
    assert(C.Visible()==Combo);
    C.Focus(C.SectionOf("kit"));
    C.Pick(0);
    assert(Prints(C.Visible())==Prints(Combo));
    C.Do(Action::OpenWrap);
    C.Do(Action::Zones);
    int Checks=0;
    for (int Zone=1; Zone<=5; ++Zone)
    {
        C.Do(Action::Inspect,Zone);
        for (int I=0; I<11; ++I)
        {
            const auto Before=Prints(C.Draft);
            const bool Enabled=(C.Current().Options[I].Panels & (1<<(Zone-1)))!=0;
            C.Do(Action::PickOption,I);
            const auto After=Prints(C.Draft);
            for (int K=0; K<5; ++K)
            {
                assert(After[K]==(Enabled && K==Zone-1 ? I : Before[K]));
                ++Checks;
            }
            const auto Hit=Card{1280,720,131.f+I*102,580}.Pick(C);
            assert(Hit.Command==Action::None);
        }
        for (int I=0; I<22; ++I)
        {
            C.Do(I<11?Action::NextOption:Action::PrevOption);
            assert(C.Available(C.Index));
        }
        const auto Pose=C.View();
        PosadkaOrbit::Camera Camera;
        Camera.Look(Pose);
        const auto Shot=Camera.Tick(2);
        if (Zone==1) assert(Shot.Eye.Y>350);
        if (Zone==2) assert(Shot.Eye.X< -350);
        if (Zone==3) assert(Shot.Eye.Y< -350);
        if (Zone==4) assert(Shot.Eye.X>350);
        if (Zone==5) assert(Shot.Eye.Z>400);
    }
    C.Do(Action::Inspect,0);
    C.Pick(0);
    assert(C.Draft.at("wrapOpacity")==100 && WrapAt(C.Draft,0)==0);
    C.Do(Action::Apply);
    assert(C.Installed==Original);
    C.Pick(1);
    for (int I=0; I<=19; ++I)
    {
        Click(320.f+I*10,686);
        assert(C.Draft.at("wrapOpacity")==5+I*5);
    }
    std::cout<<"Gallery OK: 5 panels, "<<Checks<<" assignments, compare, undo, 20 opacity steps\n";
}

static void CheckSave(Catalog C)
{
    using namespace PosadkaGarageSave;
    using PosadkaStickers::Editor;
    using Edit = PosadkaStickers::Action;
    Editor E;
    E.Stamps={{"square","Квадрат","Фигуры",false,.5,.5},{"north_35","Север","Текст",true,.7,.25}};
    assert(E.Init());
    Catalog D=C;
    Editor F=E;
    const auto Factory=Encode(C,E);
    assert(Factory.starts_with("P35GARAGE 1 ") && Restore(Factory,D,F) && D.Installed==C.Installed && F.Installed.empty());

    // Все семь настроек колёс различаются на осях. Винил независим в пяти зонах.
    for (const auto& S:C.Slots)
    {
        if (S.Id=="kit") continue;
        C.Focus(C.SectionOf(S.Id));
        if (S.Wheel()) C.Do(Action::Front);
        C.Pick(1);
        C.Do(Action::Apply);
        if (S.Wheel())
        {
            C.Do(Action::Rear);
            C.Pick(int(S.Options.size())-1);
            C.Do(Action::Apply);
        }
    }
    C.Do(Action::OpenWrap);
    C.Pick(9);
    C.Do(Action::Zones);
    for (int I=1; I<=5; ++I)
    {
        C.Do(Action::Inspect,I);
        C.Do(Action::NextOption);
        for (int K=1; K<I; ++K) C.Do(Action::NextOption);
    }
    C.Do(Action::Strength,55);
    C.Do(Action::Apply);
    assert(WrapAt(C.Installed,0)==-1 && C.Installed.at("wrapOpacity")==55);
    E.Installed={{0,6,0,0,.5,.5,0,0,16777215,100,false,false,true},
                 {1,5,-1,1,.01,8,PosadkaOrbit::Pi,-2,0,0,true,true,false}};
    for (int I=2; I<Editor::Limit; ++I)
        E.Installed.push_back({I%2,I%6+1,std::sin(I),std::cos(I),.22,.07,I*.01,1.99,
                               unsigned(I*12345),I%101,bool(I%2),I%3==0,I%5==0});
    const auto Text=Encode(C,E);
    assert(Text.size()>Factory.size() && Text.size()<MaxBytes);
    C.Focus(C.SectionOf("color"));
    C.Pick(0);
    E.Open();
    E.Do(Edit::Remove);
    assert(C.Pending() && E.CanUndo() && Encode(C,E)==Text);

    // Ни поздняя ошибка в последней строке, ни испорченный заголовок не закрывают примерку.
    D.TogglePreset();
    D.Focus(D.SectionOf("color"));
    D.Pick(2);
    F.Open();
    F.Add(0);
    const auto Before=Encode(D,F);
    const auto Draft=D.Draft;
    const auto Layers=F.Draft.Layers;
    auto Reject=[&](const std::string& Bad)
    {
        assert(!Restore(Bad,D,F));
        assert(Encode(D,F)==Before && D.Editing && D.Draft==Draft);
        assert(F.Active && F.CanUndo() && F.Draft.Layers==Layers);
    };
    // Старые сборки читаются с заводской посадкой. Новая секция должна
    // проходить проверку пределов даже при корректной контрольной сумме.
    auto Custom=C;
    Custom.Ride.Value={64,-7,2,14,5,15};
    const auto Lowered=Encode(Custom,E);
    assert(Lowered.find("P35GARAGE 2 ")==0 && Lowered.find("ride 64 -7 2 14 5 15\n")!=std::string::npos);
    auto Loaded=C;
    auto EditorCopy=E;
    assert(Restore(Lowered,Loaded,EditorCopy) && Loaded.Ride==Custom.Ride && Encode(Loaded,EditorCopy)==Lowered);
    assert(Restore(Text,Loaded,EditorCopy) && Loaded.Ride==PosadkaStance::Setup{} && Encode(Loaded,EditorCopy)==Text);
    for (const auto Bad:{"ride 49 -7 2 14 5 15","ride 171 0 1 1 1 1","ride 64 -11 2 14 5 15",
        "ride 64 -7 21 14 5 15","ride 64 -7 2 -1 5 15","ride 64 -7 2 14 5 21","ride 64 -7 2 14 5"})
    {
        auto Payload=Lowered.substr(0,Lowered.rfind("end "));
        const auto I=Payload.find("ride ");
        Payload.replace(I,Payload.find('\n',I)-I,Bad);
        Reject(Payload+"end "+std::to_string(Detail::Checksum(Payload))+"\n");
    }
    Custom.Performance.Level.fill(2);
    Custom.Performance.Level[14]=0;
    Custom.Performance.Adjust(0,-8);
    Custom.Performance.Adjust(3,10);
    const auto Fast=Encode(Custom,E);
    assert(Fast.find("P35GARAGE 3 ")==0);
    assert(Restore(Fast,Loaded,EditorCopy) && Loaded.Performance==Custom.Performance &&
        Loaded.Ride==Custom.Ride && Encode(Loaded,EditorCopy)==Fast);
    assert(Loaded.Performance.H(8)==0 && Loaded.Performance.Tune[8]>0);
    // В одном рисунке соседствуют пользовательский текст, шаблон с надписью и фигуры.
    // Даже при штатной механике версия 4 содержит все три строки настроек.
    auto Signs=E;
    auto& First=Signs.Installed.front();
    First.Stamp=-1;
    First.Lettering=true;
    First.Font=2;
    First.Text="Я 35";
    const std::string Token="@2:d0af203335";
    const auto Standard=Encode(C,Signs);
    assert(Standard.starts_with("P35GARAGE 4 ") && Standard.find(Token+" 6 ")!=std::string::npos);
    assert(Restore(Standard,Loaded,EditorCopy) && Encode(Loaded,EditorCopy)==Standard);
    assert(Loaded.Ride==PosadkaStance::Setup{} && Loaded.Performance==PosadkaPerf::Build{} &&
           EditorCopy.Installed==Signs.Installed);
    const auto Mixed=Encode(Custom,Signs);
    assert(Restore(Mixed,Loaded,EditorCopy) && Loaded.Performance==Custom.Performance &&
           Loaded.Ride==Custom.Ride && EditorCopy.Installed==Signs.Installed && Encode(Loaded,EditorCopy)==Mixed);
    auto Corrupt=[&](const std::string& Saved,const std::string& From,const std::string& To)
    {
        auto Payload=Saved.substr(0,Saved.rfind("end "));
        const auto Start=Payload.find(From);
        assert(Start!=std::string::npos);
        Payload.replace(Start,From.size(),To);
        Reject(Payload+"end "+std::to_string(Detail::Checksum(Payload))+"\n");
    };
    Corrupt(Mixed,"P35GARAGE 4","P35GARAGE 3");
    Corrupt(Mixed,"P35GARAGE 4","P35GARAGE 04");
    Corrupt(Mixed,"P35GARAGE 4","P35GARAGE 5");
    Corrupt(Fast,"P35GARAGE 3","P35GARAGE 4");
    Corrupt(Standard,"ride ","");
    Corrupt(Standard,"performance ","");
    Corrupt(Standard,"handling ","");
    for (const auto* Bad:{"@","@:41","@02:41","@6:41","@-1:41","@2;41","@2:","@2:0","@2:gg","@2:41 42","@2:d0AF",
                          "@2:2020","@2:410042","@2:410a42","@2:c080","@2:d0","@2:eda080","@2:f4908080"})
        Corrupt(Mixed,Token,Bad);
    Corrupt(Mixed,Token,"@2:"+std::string(2*(PosadkaType::MaxLength+1),'4'));
    auto Damaged=Mixed;
    Damaged.replace(Damaged.find(Token)+1,1,"3");
    Reject(Damaged); // Другая допустимая гарнитура, но старая контрольная сумма.
    Signs.Stamps[0].Id=Token;
    assert(Encode(Custom,Signs).empty() && !Restore(Mixed,Loaded,Signs));
    Signs.Stamps[0].Id="square";
    Signs.Installed[1].Font=1; assert(Encode(Custom,Signs).empty());
    Signs.Installed[1].Font=0;
    First.Stamp=0; assert(Encode(Custom,Signs).empty());
    First.Stamp=-1;
    First.Lettering=false; assert(Encode(Custom,Signs).empty());
    First.Lettering=true;
    for (const int Font : {-1,int(PosadkaType::Faces)})
    {
        First.Font=Font;
        assert(Encode(Custom,Signs).empty());
    }
    First.Font=0;
    for (const auto* Bad:{"","  ","Я\n35","\xc0\x80"})
    {
        First.Text=Bad;
        assert(Encode(Custom,Signs).empty());
    }
    std::string Longest;
    for (int I=0;I<PosadkaType::MaxLength;++I) Longest+="★";
    for (int I=0;I<Editor::Limit;++I)
    {
        auto& L=Signs.Installed[I];
        L.Text=I ? Longest : " Ёж @35: «Север» ";
        L.Font=I%PosadkaType::Faces;
        L.Stamp=-1;
        L.Lettering=true;
    }
    const auto Full=Encode(Custom,Signs);
    assert(Full.size()>Mixed.size() && Full.size()<=MaxBytes && Restore(Full,Loaded,EditorCopy) &&
           EditorCopy.Installed==Signs.Installed && Encode(Loaded,EditorCopy)==Full);
    Signs.Installed.back().Text+="Я";
    assert(Encode(Custom,Signs).empty());
    std::cout<<"Garage v4 OK: "<<Editor::Limit<<" text layers, "<<Full.size()<<" bytes\n";
    for (const auto& Key : {"performance ","handling "})
    {
        for (const auto& Bad : {"-11","11","","3 1","nan"})
        {
            auto Payload=Fast.substr(0,Fast.rfind("end "));
            const auto I=Payload.find(Key)+std::string(Key).size();
            Payload.replace(I,Payload.find(' ',I)-I,Bad);
            Reject(Payload+"end "+std::to_string(Detail::Checksum(Payload))+"\n");
        }
    }
    assert(Restore(Lowered,Loaded,EditorCopy) && Loaded.Performance==PosadkaPerf::Build{});
    assert(Restore(Fast,Loaded,EditorCopy) && Restore(Text,Loaded,EditorCopy) && Loaded.Performance==PosadkaPerf::Build{});
    Custom.Performance.Level[18]=4;
    assert(Encode(Custom,E).empty());
    Custom.Performance={};
    Custom.Ride.Value[4]=21;
    assert(Encode(Custom,E).empty());
    Reject("");
    Reject(Text.substr(0,Text.size()-1));
    Reject(Text+"\n");
    Reject(std::string(MaxBytes+1,'x'));
    auto Broken=Text;
    Broken.replace(Broken.find("color 1"),7,"color 2");
    Reject(Broken); // Все поля допустимы, контрольная сумма больше не совпадает.
    auto Replace=[&](const std::string& From,const std::string& To)
    {
        Corrupt(Text,From,To);
    };
    Replace("P35GARAGE 1","P35GARAGE 2");
    Replace("saray_base","other");
    Replace("rims.rear 22","rims.rear 23");
    Replace("rims.rear 22","rims 2");
    Replace("rimSize.rear 3\n","");
    Replace("color 1","color 1\nkit 1");
    Replace("wrap.front ","wrap.front 777");
    Replace("wrapOpacity 55","wrapOpacity 0");
    Replace("layers 300","layers 301");
    Replace("layers 300","layers 299");
    Replace("square 6","missing 6");
    Replace("square 6","square 7");
    Replace("square 6 0","square 6 1.001");
    Replace("square 6 0","square 6 nan");
    Replace("square 6 0","square 6 1e9999");
    Replace("square 6 0","square 6 1oops");
    Replace("0.5 0.5","0.5 -1");
    Replace("0.5 0.5","9 0.5");
    Replace("0.5 0.5 0 0","0.5 0.5 4 0");
    Replace("0.5 0.5 0 0","0.5 0.5 0 3");
    Replace("16777215 100 0 1","16777216 100 0 1");
    Replace("16777215 100 0 1","16777215 101 0 1");
    Replace("16777215 100 0 1","16777215 100 2 1");

    assert(Restore(Text,D,F) && Encode(D,F)==Text);
    assert(!D.Editing && D.BeforePreset.empty() && D.Draft==C.Installed && D.Installed==C.Installed);
    assert(!F.Active && !F.CanUndo() && F.Installed==E.Installed);
    std::swap(F.Stamps[0],F.Stamps[1]);
    assert(F.Init() && Restore(Text,D,F) && Encode(D,F)==Text);
    for (auto& L:F.Installed) L.Stamp=1-L.Stamp;
    assert(F.Installed==E.Installed);
    F.Stamps[1].Id=F.Stamps[0].Id;
    assert(Encode(D,F).empty() && !Restore(Text,D,F));
    E.Installed.push_back(E.Installed.front());
    assert(Encode(C,E).empty());
    E.Installed.pop_back();
    E.Installed.front().Stamp=-1;
    assert(Encode(C,E).empty());
    assert(Restore(Factory,C,E) && Encode(C,E)==Factory);
    std::cout<<"Garage save OK: "<<C.Installed.size()<<" keys, 300 layers, "<<Text.size()<<" bytes, atomic rejection\n";
}

int main(int Argc, char** Argv)
{
    PosadkaStickers::Editor E;
    Catalog C=Read(E);
    if (Argc==3 && std::string(Argv[1])=="--layers")
    {
        if (!E.Init()) return 3;
        std::ifstream File(Argv[2],std::ios::binary);
        std::ostringstream Bytes;
        Bytes<<File.rdbuf();
        if (!File || !PosadkaGarageSave::Restore(Bytes.str(),C,E)) return 4;
        std::cout<<std::setprecision(17);
        for (const auto& L:E.Installed)
        {
            std::cout<<L.Stamp<<' '<<L.Zone<<' '<<L.X<<' '<<L.Y<<' '<<L.W<<' '<<L.H<<' '
                     <<L.Angle<<' '<<L.Skew<<' '<<L.Color<<' '<<L.Opacity<<' '<<L.Lettering<<' '
                     <<L.Hidden<<' '<<L.Flip;
            // Только у надписей (Stamp=-1) ещё две колонки — гарнитура и UTF-8 в hex.
            if (!L.Text.empty()) std::cout<<' '<<L.Font<<' '<<PosadkaGarageSave::Detail::TextToken(L).substr(3);
            std::cout<<'\n';
        }
        return 0;
    }
    if (Argc==1) { CheckSplitters(C); CheckFleet(C); Check(C); CheckPairs(C); CheckPins(C); CheckGallery(C); CheckSave(C); return 0; }
    if (Argc<4) return 2;
    if (Argc>7)
    {
        C.Focus(Number(C,"kit"));
        C.Pick(std::stoi(Argv[7]));
        C.Do(Action::Apply);
    }
    C.Focus(Number(C,Argv[1]));
    if (Argc>5) C.Do(std::string(Argv[5])=="rear" ? Action::Rear : Action::Front);
    C.Pick(std::stoi(Argv[2]));
    if (C.Gallery() && Argc>8) C.Do(Action::Inspect,std::stoi(Argv[8]));
    if (C.Gallery() && Argc>9) C.Do(Action::Strength,std::stoi(Argv[9]));
    if (C.Gallery() && Argc>10)
    {
        C.Do(Action::Zones);
        C.Do(Action::Inspect,5);
        C.Do(Action::PickOption,std::stoi(Argv[10]));
        if (C.WrapView!=std::stoi(Argv[8])) C.Do(Action::Inspect,std::stoi(Argv[8]));
    }
    std::string State=Argv[3];
    if (State=="apply") C.Do(Action::Apply);
    if (State=="list") C.Do(Action::List);
    if (State=="before") C.Comparing=true;
    if (State=="home" || State=="pins") C.Close();
    if (State=="pins") C.Do(Action::TogglePins);
    if (Argc>4 && std::stod(Argv[4])>=0)
    {
        C.Strip.Move(Argc>6 ? std::stoi(Argv[6]) : C.Index-1,C.Index,1);
        C.Strip.Tick(std::stod(Argv[4]));
    }
    Card Panel{1280,720};
    auto Emit=[](const auto&... V) { ((std::cout << V << '\t'), ...); std::cout << '\n'; };
    Panel.Draw(C,"ТАЗ «Сарай»",
        [&](auto... V) { Emit("box",V...); },
        [&](auto... V) { Emit("text",V...); },
        [&](auto... V) { Emit("logo",V...); });
    if (State=="pins")
    {
        const auto Marks=PosadkaPins::Project(C.Points(),PosadkaOrbit::Camera{}.Tick(0),1280,720);
        for (const auto& M : Marks) if (M.Axle==0) { Panel.X=float(M.X); Panel.Y=float(M.Y); }
        Panel.DrawPins(C,Marks,
            [&](auto... V){ Emit("box",V...); },
            [&](auto... V){ Emit("text",V...); },
            [&](auto... V){ Emit("line",V...); });
    }
}
