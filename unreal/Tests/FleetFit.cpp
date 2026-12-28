// c++ -std=c++20 -O2 unreal/Tests/FleetFit.cpp -o /tmp/fleet-fit
// node tools/test/unreal-style.mjs /tmp/fleet-fit
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include "ReadCatalog.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaStance;
using PosadkaOrbit::Vec;

Vec Center(int Id,bool Rear)
{
    constexpr Vec Front[]={{},{.691510737,.280800008,1.27},{.701519765,.280800008,1.29},
        {.707212260,.280800008,1.295},{.717848379,.280800008,1.305},{.727474455,.280800008,1.30},
        {.727769193,.280800008,1.305}};
    constexpr Vec Back[]={{},{.692722920,.280800008,-1.15},{.704660990,.280800008,-1.17},
        {.710060015,.280800008,-1.175},{.720410243,.280800008,-1.185},{.730199906,.280800008,-1.18},
        {.730361555,.280800008,-1.185}};
    if (PosadkaLineup::CustomHubs(Id))
    {
        const auto P=PosadkaLineup::Hub(Rear ? 3 : 1,Id);
        return Vec{P.Y,P.Z,P.X}*.01;
    }
    return (Rear ? Back : Front)[PosadkaLineup::Cars[Id].Source];
}

// Независимая проверка опоры кастомной покрышки и ниши Нивы / M150.
// Переводим реальные сечения в локальную систему кузова. Угол берём
// между выборками FleetFit, обе стороны и обе оси проверяем раздельно.
void Verify(const Motion& Ride,const PosadkaStyle::Catalog& C,const Fit& Map,int Id)
{
    const double Scale=PosadkaLineup::WheelScale(Id);
    for (int I=0;I<4;++I)
    {
        const int Side=I%2 ? 1 : -1;
        const auto Hub=C.WheelCenters[I>=2];
        const auto Profile=Map.WheelProfile(C.WheelMesh(*C.Find("tyre"),I));
        assert(!Profile.empty());
        const double A=Ride.Angle(I),B=Ride.Camber(I);
        double Bottom=100;
        for (auto [Width,R]:Profile)
        {
            Width*=PosadkaLineup::WheelWidthScale(Id);
            const double Radius=R*Scale;
            Bottom=std::min(Bottom,Hub.Z+Ride.Lift[I]+Side*Width*std::sin(B)-Radius*std::cos(B));
            for (int K=0;K<64;++K)
            {
                const double Phase=PosadkaOrbit::Pi*(K+.5)/64;
                const double X=Radius*std::cos(Phase),Z=Radius*std::sin(Phase);
                const double D=Side*Width*std::cos(B)-Z*std::sin(B);
                const auto P=Ride.Body({
                    Hub.X+X*std::cos(A)-D*std::sin(A),
                    Side*Hub.Y+Ride.Side(I)+X*std::sin(A)+D*std::cos(A),
                    Hub.Z+Ride.Lift[I]+Side*Width*std::sin(B)+Z*std::cos(B)},true);
                const double Gap=std::hypot(P.X-Hub.X,std::max(0.,P.Z-Hub.Z));
                if (PosadkaLineup::Offroad(Id)) assert(Gap<=40.8);
                else if (Id==PosadkaLineup::Tico) assert(Gap<=29.6);
                else if (Id==PosadkaLineup::Lanos) assert(Gap<=33.3);
                else if (Id==PosadkaLineup::Matiz) assert(Gap<=31.8);
                else if (PosadkaLineup::TenFamily(Id) && I>=2)
                {
                    assert(Gap<=35.65);
                    if (std::abs(P.Y)>78.35)
                    {
                        const double DX=P.X-Hub.X;
                        assert(P.Z<=(Id==PosadkaLineup::Priora ? 61.4-.0142*DX*DX : 52.38-.0034*DX*DX));
                    }
                }
                else assert(Gap<=35.65);
            }
        }
        assert(std::abs(Bottom+.4*Scale)<1.e-4);
    }
}

// В координатах HUD панель заканчивается на x=427, правый край экрана — 1280.
// Для общего плана и профиля проверяем габариты, включая свесы и рейлинги.
void Framing(const PosadkaStyle::Catalog& Menu,int Id)
{
    Editor E;
    E.Open(Menu,Id);
    const auto Box=PosadkaLineup::Layout(Id).Parked;
    for (bool Detail : {false,true})
    {
        E.Follow=Detail;
        PosadkaOrbit::Camera Camera;
        Camera.ShowCard(true,E.PanelShift);
        Camera.Look(E.View(Menu));
        const auto Frame=Camera.Tick(2.,16./9.,true);
        const Vec Axis=Frame.Target-Frame.Eye;
        const Vec Forward=Axis*(1./Axis.Length());
        const double Flat=std::hypot(Axis.X,Axis.Y);
        const Vec Right{-Axis.Y/Flat,Axis.X/Flat,0.};
        const double Focal=640./std::tan(Frame.Fov*PosadkaOrbit::Pi/360.);
        for (double X:{-Box.X,Box.X}) for (double Y:{-Box.Y,Box.Y}) for (double Z:{0.,2.*Box.Z})
        {
            const auto Ray=Vec{X,Y,Z}-Frame.Eye;
            assert(Ray.Dot(Forward)>0.);
            const double Pixel=640.+Focal*Ray.Dot(Right)/Ray.Dot(Forward);
            assert(Pixel>450. && Pixel<1250.);
        }
    }
}

// Два комплекта для проверки на настоящих треугольниках диска и шины.
// Те же файлы читают TyreClearance.mjs и garage_review.py.
void Review(const PosadkaStyle::Catalog& Source,Fit& Map,int Id,int Kit,const std::filesystem::path& Output)
{
    using namespace PosadkaStyle;
    const bool Tico=Id==PosadkaLineup::Tico,Lanos=Id==PosadkaLineup::Lanos;
    const bool Daewoo=Tico || Lanos;
    assert(PosadkaLineup::TenFamily(Id) || Daewoo);
    FleetWheels Wheels;
    assert(Wheels.Init(Source,PosadkaLineup::Cars[Id].Base,Center(Id,false),Center(Id,true),false,false,false,Id));
    auto& C=Wheels.Menu;
    const auto FitPart=[&](const char* Key,int Option)
    {
        C.Do(Action::Open,C.SectionOf(Key));
        assert(C.Editing && C.Current().Id==Key && C.Target==Axle::Both);
        C.Pick(Option);
        C.Do(Action::Apply);
        assert(C.IsFitted(Option) && !C.Pending());
    };
    FitPart("kit",Kit);
    if (Daewoo) FitPart("headlights",Kit);
    FitPart("rims",Tico ? (Kit==1 ? 8 : 20) : Lanos || PosadkaLineup::Rim14(Id) ? (Kit==1 ? 16 : 18) : (Kit==1 ? 5 : 21));
    if (Tico) FitPart("rimSize",Kit==1 ? 2 : 3);
    if (Lanos) FitPart("rimSize",Kit==1 ? 3 : 0);
    FitPart("tyre",Daewoo ? Kit : 1);
    FitPart("disc",1);
    FitPart("caliper",1);
    C.Close();
    for (const auto& Part:PosadkaSamara::Parts) assert(C.Installed.at(Part.Id)==Kit);
    const int Height=Tico ? (Kit==1 ? 154 : 148) : Lanos ? (Kit==1 ? 143 : 132) : (Kit==1 ? 135 : 120);
    const int Track=Tico ? 1 : Lanos ? 2 : 0;
    const Setup Tune{{Height,0,Track,Track,3,Kit==1 ? 4 : 5}};
    Motion Ride;
    Ride.Step(FleetFit{Id,&Map},C,Tune,0.,0,true);
    if (Daewoo)
    {
        std::cout<<(Tico ? "Tico " : "Lanos ")<<Kit<<" drop "<<Ride.Drop*10<<" / "<<Ride.Limit*10<<" mm"<<std::endl;
        Verify(Ride,C,Map,Id);
    }
    assert(Ride.Drop==Tune.Drop() && Ride.Limit>Ride.Drop);
    std::filesystem::create_directories(Output);
    std::ofstream Recipe(Output/"wheels.txt"),Trace(Output/"views.txt");
    for (int K=0;K<4;++K)
    {
        Recipe<<C.Lateral(K,true)-C.Lateral(K,false);
        for (auto Key:{"rims","tyre","disc","caliper"}) Recipe<<" "<<Wheels.Mesh(*C.Find(Key),K);
        Recipe<<"\n";
    }
    Trace<<std::setprecision(12);
    constexpr const char* Standard[]={"0 430 406 151 0 0 71 48","1 -412 465 138 0 0 71 49","2 0 617 78 0 0 72 46"};
    constexpr const char* Compact[]={"0 367 346 143 0 0 70 48","1 -351 397 134 0 0 70 49","2 0 524 78 0 0 70 46"};
    for (const auto* Camera:(Tico ? Compact : Standard))
    {
        Trace<<Camera<<" "<<Ride.Drop<<" "<<Ride.Applied.Pitch();
        for (int K=0;K<4;++K)
            Trace<<" "<<Ride.Side(K)<<" "<<Ride.Lift[K]<<" "<<Ride.Camber(K)<<" "<<Ride.Angle(K);
        Trace<<"\n";
    }
    assert(Recipe.flush() && Trace.flush());
}

void Check(const PosadkaStyle::Catalog& Source,Fit& Map,int Id)
{
    const FleetFit Body{Id,&Map};
    PosadkaStyle::FleetWheels Wheels;
    assert(Wheels.Init(Source,PosadkaLineup::Cars[Id].Base,Center(Id,false),Center(Id,true),false,Id==PosadkaLineup::Matiz,Id==PosadkaNiva::Model,
                       PosadkaStyle::FleetWheels::BodyIndex(Id),true,PosadkaLineup::Offroad(Id)));
    auto& C=Wheels.Menu;
    if (Id==PosadkaLineup::Matiz)
    {
        assert(!C.FactoryAlloy && C.FactoryHubs && C.FactorySize==2);
        const auto& Rim=*C.Find("rims");
        const auto& Rubber=*C.Find("tyre");
        for (int I=0;I<4;++I)
        {
            assert(Wheels.Mesh(Rim,I)==PosadkaFactory::Compact(I,2));
            assert(Wheels.Mesh(Rubber,I).empty());
        }
        C.Installed.at("rimFace")=2;
        assert(Wheels.Mesh(Rubber,1)==PosadkaFactory::Compact(1));
        assert(Wheels.Mesh(Rubber,3).empty());
        for (int Size=1;Size<4;++Size)
        {
            C.Installed.at("rimSize")=Size;
            assert(Wheels.Mesh(Rim,0)==PosadkaFactory::Compact(0,Size));
            assert(Wheels.Mesh(Rim,2)==PosadkaFactory::Compact(2,2));
        }
        C.Installed.at("rimSize")=C.Installed.at("rimFace")=0;
        assert(Wheels.Original(0) && Wheels.Original(1));
    }
    if (PosadkaLineup::PressedDisc(Id))
    {
        const bool Samara=PosadkaLineup::SamaraRim(Id);
        const bool Twelve=PosadkaLineup::Rim14(Id);
        const auto Disc=[&](int K,int Size) { return Twelve && Size==2 ? PosadkaFactory::TwelveRim(K) :
            Samara ? PosadkaFactory::Samara(K,Size) :
            PosadkaFactory::Daewoo(Id==PosadkaLineup::Tico,K,Size); };
        assert(C.FactoryTint==(Samara ? 0xb7bbbc : -1));
        assert(!C.FactoryAlloy && C.FactoryHubs && C.FactorySize==2 && C.HasBodyKit()==PosadkaLineup::SamaraKit(Id));
        const auto& Rim=*C.Find("rims");
        const auto& Rubber=*C.Find("tyre");
        const double Base=C.WheelCenters[0].X-C.WheelCenters[1].X;
        assert(std::abs(Base-PosadkaLineup::Cars[Id].Spec.Base*100)<.01);
        if (Samara)
        {
            const bool Kalina=Id==PosadkaLineup::Kalina,Priora=Id==PosadkaLineup::Priora;
            assert(C.WheelCenters[0].Y==(Kalina ? 71.5 : Priora ? 70.5 : 70.) && C.WheelCenters[1].Y==(Kalina ? 70.5 : Priora ? 69. : 68.5));
            const bool Ten=PosadkaLineup::TenFamily(Id);
            assert(PosadkaLineup::WheelWidthScale(Id)==(Kalina || Ten ? 17.5 : 16.5)/17.85);
            assert(PosadkaFactory::PressedTyre(Id,1)==(Twelve ? "stock_vaz2112_tyre_r" :
                   Kalina || Ten ? "stock_lanos_tyre_r" : "stock_samara_tyre_r"));
            const auto CarLayout=PosadkaLineup::Layout(Id);
            assert(CarLayout.Parked.X==(Kalina ? 202. : Priora ? 218.4 : Id==13 ? 213. : (Id==3 || Id==PosadkaLineup::Eleven) ? 215. : Id==15 ? 218. : Ten ? 213.5 : 207.5) &&
                   CarLayout.Parked.Y==(Kalina ? 83.8 : Ten ? 84. : 82.5));
            assert(CarLayout.Driver.X==PosadkaFleet::Cabin(PosadkaLineup::Cars[Id].Source).Driver.X);
        }
        for (int K=0;K<4;++K)
        {
            assert(Wheels.Mesh(Rim,K)==Disc(K,2));
            assert(Wheels.Mesh(Rubber,K).empty());
        }
        C.Installed.at("rimFace")=2;
        assert(Wheels.Mesh(Rubber,1)==PosadkaFactory::PressedTyre(Id,1) && Wheels.Mesh(Rubber,3).empty());
        if (Twelve)
        {
            assert(C.Find("rimSize")->Options[0].Name=="Штатный R14");
            assert(Rim.Options[0].Description.find("175/65 R14")!=std::string::npos);
            assert(Wheels.Mesh(Rim,0)=="stock_vaz2112_rim2_l" && Wheels.Mesh(Rim,1)=="stock_vaz2112_rim2_r");
            C.Installed.at("tyre")=1;
            assert(Wheels.Mesh(Rim,0)=="stock_samara_rim2_l" && Wheels.Mesh(Rim,3)=="stock_vaz2112_rim2_r");
            assert(Wheels.Mesh(Rubber,0)==C.WheelMesh(Rubber,0));
            C.Installed.at("tyre")=0;
        }
        for (int Size=1;Size<4;++Size)
        {
            C.Installed.at("rimSize")=Size;
            assert(Wheels.Mesh(Rim,1)==(Twelve ? PosadkaFactory::Samara(1,Size) : Disc(1,Size)));
            if (Twelve) assert(Wheels.Mesh(Rubber,1)==C.WheelMesh(Rubber,1));
            assert(Wheels.Mesh(Rim,3)==Disc(3,2));
        }
        C.Installed.at("rimSize")=C.Installed.at("rimFace")=0;
        assert(Wheels.Original(0) && Wheels.Original(1));
    }
    Framing(C,Id);
    const auto Standard=Body.Solve({},C,0,0);
    assert(Standard.Drop==0 && Standard.MaxDrop>(Id==PosadkaLineup::Tico ? 2.7 : 3.6) && Standard.MaxDrop<8.);
    for (auto Lift:Standard.Lift) assert(Lift==0.);
    Setup Low{{50,0,0,0,0,0}},Wide{{50,0,20,20,0,0}},Lean{{50,0,20,20,20,20}};
    assert(Body.Solve(Low,C,0,0).Drop==Standard.MaxDrop);
    assert(Body.Solve(Wide,C,0,0).Drop<Standard.MaxDrop);
    if (PosadkaLineup::TenFamily(Id))
    {
        // С заводской колеёй скат проходит за кромкой. С большими
        // задними проставками край колеса выходит под сам фальц.
        const Setup Out{{50,0,0,20,0,0}};
        const auto Extended=Body.Solve(Out,C,0,0);
        if (Id==PosadkaLineup::Priora) assert(Extended.Drop>4.0 && Extended.Drop<4.25);
        else assert(Extended.Drop> -5. && Extended.Drop< -4.7);
        assert(Standard.MaxDrop>6.8 && Standard.MaxDrop<7.1);
    }
    const auto Angled=Body.Solve(Lean,C,0,0);
    assert(Angled.Drop<Standard.MaxDrop && Angled.Lift[0]>(Id==PosadkaLineup::Tico ? .31 : .35) && Angled.Lift[0]<1.1);
    Map.Bent[0]={1.,1.,2.,.12};
    const auto Hit=Body.Solve(Low,C,0,0);
    assert(Hit.MaxDrop<Standard.MaxDrop && Hit.MaxDrop>=Standard.MaxDrop-3.);
    Map.Bent={};
    assert(Body.Solve(Low,C,0,0).Drop==Standard.MaxDrop);
    const auto Turn=Body.Solve(Lean,C,-.73,-.52);
    assert(std::abs(Turn.Drop-Body.Solve(Lean,C,.52,.73).Drop)<1.e-6);

    // Первая ось с другим комплектом. Наклон заднего колеса и его опора не меняются.
    double Min=100,Max=-100;
    for (int Tyre=0; Tyre<11; ++Tyre)
    for (int Size=0; Size<4; ++Size)
    for (int P:{-10,0,10})
    {
        C.Installed.at("tyre")=Tyre;
        C.Installed.at("rimSize")=Size;
        C.Installed.at("rims")=(Tyre+11*Size)%23;
        Lean.Value[1]=P;
        const auto M=Body.Solve(Lean,C,.52,.73);
        assert(M.Lift[2]==Angled.Lift[2] && M.Lift[3]==Angled.Lift[3]);
        assert(M.Lift[0]>(Id==PosadkaLineup::Tico ? .24 : .3) && M.Lift[0]<1.6);
        // На 2110 при полном выносе колеса низкий фальц даёт
        // дополнительный подъём, особенно с наклоном кузова на нос.
        const double MinDrop=PosadkaLineup::TenFamily(Id) ? -8.8 : -3.;
        assert(std::isfinite(M.MaxDrop) && M.Drop==M.MaxDrop && M.Drop>MinDrop && M.Drop<8.);
        Min=std::min(Min,M.Drop);
        Max=std::max(Max,M.Drop);
    }
    Motion Ride;
    for (const char* Key:{"tyre","tyre.rear"}) C.Installed.at(Key)=3;
    for (const char* Key:{"rims","rims.rear"}) C.Installed.at(Key)=5;
    for (int Frame=0;Frame<=90;++Frame)
    {
        Lean.Value[1]=Frame<30 ? 10 : -10;
        Ride.Step(Body,C,Frame<60 ? Lean : Low,1./30,Frame<45 ? 1 : -1);
        assert(Ride.Drop<=Ride.Limit && Ride.Pivot==C.WheelCenters[0].Z);
        Verify(Ride,C,Map,Id);
    }
    std::cout<<Id<<" lift "<<Angled.Lift[0]<<" factory "<<Standard.MaxDrop<<" wide "<<Body.Solve(Wide,C,0,0).Drop
             <<" extreme "<<Min<<".."<<Max<<std::endl;
}
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stamps;
    const auto C=PosadkaFixture::Read(Stamps);
    std::ifstream File(Argc>1 ? Argv[1] : "unreal/Content/PosadkaData/runtime/stance.bin",std::ios::binary);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>{File},{});
    PosadkaStance::Fit Map;
    assert(Map.Load(Bytes));
    if (Argc>2)
    {
        const std::filesystem::path Output=Argv[2];
        const int Id=Argc>3 ? std::stoi(Argv[3]) : PosadkaLineup::Ten;
        Review(C,Map,Id,1,Output/"line");
        Review(C,Map,Id,2,Output/"sprint");
    }
    Framing(C,0);
    for (int I=1;I<PosadkaLineup::Count;++I) Check(C,Map,I);
}
