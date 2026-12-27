// Трасса камеры, реальные команды на стенд и проверка редактора «Мотор и ходовая».
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaMotorTour.h"
#include "../Source/Posadka35/PosadkaDyno.h"
#include "../Source/Posadka35/PosadkaPerfPanel.h"
#include "../Source/Posadka35/PosadkaFit.h"
#include <fstream>
#include <iterator>

using namespace PosadkaPerf;

static void Trace(PosadkaStyle::Catalog& C,double Drop,bool Show)
{
    PosadkaOrbit::Camera Camera;
    Camera.Reset();
    Camera.Look(PosadkaOrbit::WrapView(0,PosadkaOrbit::Overview));
    Camera.Tick(2.);
    Camera.ShowCard(true);
    Editor E;
    E.Open(C);
    Bonnet Hood;
    Stand Test;
    Test.Load(C,Drop);
    std::cout<<std::setprecision(11);
    int Changes=0;
    PosadkaOrbit::Shot PriorShot{};
    std::array<int,4> SeenAir{}, SeenBoost{};
    for (int I=0;I<MotorTour::Frames;++I)
    {
        const auto Plan=E.Plan();
        const int Prior=E.Variant();
        const int PrevTab=E.Tab;
        MotorTour::Pose(E,I);
        assert(E.Visible(C).Valid() && E.Focus>=0 && E.Focus<E.Count());
        if (E.Tab!=PrevTab) E.First=0;
        E.First=Panel::FirstFor(E.Tab,E.Focus,E.First);
        if (!I || Plan!=E.Plan()) { Camera.Look(E.View()); ++Changes; }
        else if (Prior!=E.Variant()) { Camera.Look(E.View(true)); ++Changes; }
        Hood.Move(E.OpenHood(),1./24);
        const auto S=Camera.Tick(1./24,16./9.,true);
        if (I && (I==229 || I==246))
        {
            assert((PriorShot.Eye-S.Eye).Length()<1e-6);
            assert((PriorShot.Target-S.Target).Length()<1e-6);
            assert(E.Visible(C).Level[4]==(I==229 ? 0 : 3));
        }
        PriorShot=S;
        if (!E.Tab && !Camera.Flying() && !E.Comparing && Hood.Angle()>63.)
        {
            if (E.Focus==0) ++SeenAir[E.Variant()];
            if (E.Focus==4) ++SeenBoost[E.Variant()];
        }
        Test.Refresh(C,E.Draft);
        assert(Hood.Angle()>=0. && Hood.Angle()<=64.);
        if (I==54) assert(Hood.Angle()==64.);
        if (I==190+MotorTour::Extra) assert(Hood.Angle()==0.);
        if (I==110) assert(Test.After.Horsepower>Test.Before.Horsepower);
        if (I==390+MotorTour::Extra) assert(Test.After.Sprint<Test.Before.Sprint && Test.After.Braking<Test.Before.Braking);
        if (Show)
        {
            std::cout<<I;
            for (auto P:{S.Eye,S.Target}) std::cout<<' '<<P.X<<' '<<P.Y<<' '<<P.Z;
            std::cout<<' '<<S.Fov<<' '<<Hood.Angle()<<' '<<E.Tab<<' '<<E.Focus<<' '<<E.First<<' '<<E.Comparing;
            for (auto L:E.Visible(C).Level) std::cout<<' '<<L;
            for (auto V:E.Visible(C).Tune) std::cout<<' '<<V;
            for (const auto& A:{Test.Before,Test.After})
                std::cout<<' '<<A.Horsepower<<' '<<A.Sprint<<' '<<A.Braking<<' '<<A.Top;
            std::cout<<'\n';
        }
    }
    for (int L=0; L<4; ++L) assert(SeenAir[L]>=10 && SeenBoost[L]>=10);
    assert(Changes==10 && E.Close(C,true) && C.Performance.Level[15]==3);
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stickers;
    auto C=PosadkaFixture::Read(Stickers);
    if ((Argc!=4 && Argc!=5) || std::string(Argv[1])!="--layers") return 1;
    std::ifstream Save(Argv[2],std::ios::binary), In(Argv[3],std::ios::binary);
    const std::string Config(std::istreambuf_iterator<char>(Save),{});
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    PosadkaStance::Fit F;
    if (!PosadkaGarageSave::Restore(Config,C,Stickers) || !F.Load(Bytes)) return 2;
    if (Argc==4)
    {
        using namespace PosadkaPerf;
        const auto Initial=C.Performance;
        Editor E;
        E.Open(C);
        E.SetTab(1);
        E.Focus=10;
        E.Change(8);
        assert(E.Draft.Tune[10]==0);
        E.SetTab(0);
        E.Focus=16;
        E.Change(3);
        E.SetTab(1);
        E.Focus=10;
        E.Change(8);
        assert(E.Draft.Tune[10]==8);
        E.Comparing=true;
        E.Change(1);
        assert(E.Visible(C)==Initial && E.Draft.Tune[10]==8 && !E.Close(C,true));
        E.Open(C);
        E.Step(1);
        assert(!E.Close(C,false) && C.Performance==Initial);
        for (int Rate:{24,30,60,144})
        {
            auto Copy=C;
            MotorTour Tour;
            Tour.Running=true;
            E.Open(Copy);
            int Shots=0;
            while (Tour.Running)
            {
                const auto Previous=E.Plan();
                const bool Done=Tour.Advance(E,1./Rate);
                if (E.Plan()!=Previous) ++Shots;
                if (Done) assert(E.Close(Copy,true));
            }
            assert(Shots==3 && !E.Active && Copy.Performance.Level[4]==3 && Copy.Performance.Tune[3]==4);
        }
        for (int I=0; I<4; ++I)
        {
            Build B;
            B.Level.fill(I);
            const auto Result=Measure({},B,0.);
            assert(Result.Sprint>4. && Result.Sprint<7. && Result.Top>165. && Result.Top<225.);
            std::cout<<"Stage "<<I<<" hp "<<Result.Horsepower<<" 0-100 "<<Result.Sprint
                     <<" 100-0 "<<Result.Braking<<" top "<<Result.Top<<"\n";
        }
    }
    Trace(C,F.Solve(C.Ride,C,0,0).Drop,Argc==5);
    if (Argc==4) std::cout<<"Performance OK, 534 frames, 10 shots, air filter, boost, tyres, brakes, kit, grip, response, compare, apply\n";
}
