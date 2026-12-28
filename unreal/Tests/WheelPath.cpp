// node tools/test/unreal-style.mjs ./wheel [unreal/Content/PosadkaData --trace]
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaWheelPath.h"
#include "../Source/Posadka35/PosadkaCard.h"
#include "../Source/Posadka35/PosadkaPaintStudio.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaFleetPaint.h"
#include "../Source/Posadka35/PosadkaFleetOrbit.h"

namespace
{
using namespace PosadkaRail;
using PosadkaStyle::Action;
using PosadkaStyle::Catalog;
using PosadkaOrbit::Camera;
using PosadkaPins::Mark;

void Fitted(Catalog C)
{
    using PosadkaStyle::Axle;
    for (const auto& S:C.Slots) if (S.Wheel())
    {
        auto& Front=C.Installed.at(S.Id);
        auto& Rear=C.Installed.at(S.Id+".rear");
        Front=0;
        Rear=1;
        C.Target=Axle::Both;
        C.Do(Action::Open,C.SectionOf(S.Id));
        assert(C.IsFittedAxle(0,false) && C.IsFittedAxle(1,true));
        assert(!C.IsFitted(0) && !C.IsFitted(1) && C.Index==-1);
        C.Do(Action::PrevOption);
        assert(C.Index==1 && !C.IsFitted(1));
        C.Do(Action::Front);
        assert(C.IsFitted(0) && !C.IsFitted(1));
        C.Do(Action::Rear);
        assert(!C.IsFitted(0) && C.IsFitted(1));
        Rear=0;
        C.Do(Action::All);
        assert(C.Index==0 && C.IsFitted(0));
        C.Close();
    }
    for (int Channel:{0,1}) for (bool Rear:{false,true})
    {
        const std::string Id=Channel ? "rimLip" : "rimFace";
        C.Installed.at(Id)=1;
        C.Installed.at(Id+".rear")=4;
        C.WheelLacquer={};
        const int I=2*int(Rear)+Channel;
        C.WheelLacquer[I]={0x47a6e3,{55,64,95}};
        C.Target=Rear ? Axle::Rear : Axle::Front;
        for (auto Arrow:{Action::PrevOption,Action::NextOption})
        {
            C.Do(Action::Open,C.SectionOf(Id));
            assert(C.Index==-1 && !C.IsFitted(Rear ? 4 : 1));
            assert(C.IsFittedAxle(Rear ? 1 : 4,!Rear));
            C.Do(Arrow);
            assert(C.Index==(Rear ? 4 : 1) && C.Visible()==C.Installed);
            assert(C.VisibleWheels()[I].Tint==-1 && C.VisibleWheels()[I].Surface==C.WheelLacquer[I].Surface);
            C.Close();
            assert(C.VisibleWheels()[I].Tint==0x47a6e3);
        }
    }
}

void Directions(const Catalog& C,const WheelPath& Wheel,const std::vector<Mark>& Pins)
{
    int Reach[4]={1,2,4,8};
    for (int I=0;I<4;++I) for (int D=0;D<4;++D)
    {
        auto Move=Wheel;
        Move.Focus(C,I);
        assert(Move.Arrow(C,D,Pins) && Move.Item!=I);
        Reach[I]|=1<<Move.Item;
        const auto Step=[&](const Mark& M)
        {
            return (D<2 ? M.X-Pins[I].X : M.Y-Pins[I].Y)*(D%2 ? 1 : -1);
        };
        // На краю ряда переходим на противоположный край.
        if (Step(Pins[Move.Item])<0) for (const auto& M:Pins)
            assert(Step(M)<=0 && Step(M)>=Step(Pins[Move.Item]));
    }
    // Из каждой кнопки доступны все остальные, в том числе за тормозным диском.
    for (int K=0;K<4;++K) for (auto& Mask:Reach) if (Mask&(1<<K)) Mask|=Reach[K];
    for (int Mask:Reach) assert(Mask==15);
}

void Check(Catalog& C,int Axle,bool Flip,int Size,double Aspect,int Model=0)
{
    C.Installed[PosadkaStyle::WheelKey("rimSize",Axle!=0)]=std::max(0,Size);
    // Значение 0 со штатной штамповкой использует её родной диаметр.
    if (Model) C.Installed[PosadkaStyle::WheelKey("rims",Axle!=0)]=Size<0 ? 0 : 1;
    C.Close();
    assert(C.Diameter(Axle!=0)==(Size<0 ? C.FactorySize : Size));
    const auto Saved=C.Installed;
    C.Target=Axle ? PosadkaStyle::Axle::Rear : PosadkaStyle::Axle::Front;
    Cursor Body;
    WheelPath Wheel;
    assert(!Wheel.Enter(C,Body));
    assert(Body.Focus(C,Axle ? RearRim : FrontRim,Flip));
    Camera Rig;
    PosadkaOrbit::SetVehicle(Rig,Model,true);
    Rig.Look(Body.ViewFor(C));
    Rig.Tick(2.,Aspect,true);
    assert(Wheel.Enter(C,Body));
    auto Hub=C.WheelCenters[Axle];
    Hub.Y+=C.Lateral(1+2*Axle,false)+C.Ride.Track(Axle!=0);
    const double Scale=PosadkaLineup::WheelScale(Model), Width=PosadkaLineup::WheelWidthScale(Model);
    const double Tilt=C.Ride.Camber(Axle!=0), Side=Flip ? -1. : 1.;
    // Тот же порядок преобразований, что в APosadkaMode::LookAround и HubAngle.
    const auto Mount=[&](PosadkaOrbit::Vec P)
    {
        const double Y=P.Y*Width,Z=P.Z*Scale;
        return PosadkaOrbit::Vec{Hub.X+P.X*Scale,Side*(Hub.Y+Y*std::cos(Tilt)-Z*std::sin(Tilt)),
                                 Hub.Z+Z*std::cos(Tilt)+Y*std::sin(Tilt)};
    };
    const double W=std::max(1280.,720.*Aspect), H=W/Aspect;
    for (const bool Finish:{false,true})
    {
        assert(Wheel.Inner()==Finish);
        auto V=Wheel.Plan(C);
        assert(V.Duration==(Finish ? .56 : .8));
        Rig.ShowCard(true,Wheel.CardShift);
        Rig.Look(V);
        std::vector<Mark> Pins;
        // Стрелки работают уже во время наезда. В момент раскрытия других
        // кнопок метка шины или суппорта не должна прыгать на длину выноски.
        for (int I=0;I<4;++I)
        {
            auto Flight=Rig;
            auto Path=Wheel;
            Path.Focus(C,I);
            Mark Last{};
            for (int F=0;F<144;++F)
            {
                const auto Frame=Flight.Tick(1./144,Aspect,true);
                Path.Mounted(C,Frame,Flight,W,H,1./144,Mount,Pins);
                assert(Pins.size()==(Flight.Progress()>.68 ? 4u : 1u));
                const auto M=Pins.at(Path.Pointer.Selected);
                assert(M.Section==Path.Pointer.Section && M.Axle==Axle);
                if (F) assert(std::hypot(M.X-Last.X,M.Y-Last.Y)<8.);
                Last=M;
            }
        }
        for (int Frame=0; Frame<60; ++Frame)
        {
            const auto P=Rig.Tick(1./60,Aspect,true);
            Wheel.Mounted(C,P,Rig,W,H,1./60,Mount,Pins);
            assert(!Pins.empty() && Wheel.Pointer.Selected>=0);
            assert((P.Eye.Y<0)==Flip);
        }
        assert(Pins.size()==4 && Wheel.Pointer.ShowLabel && !Rig.Flying());
        Directions(C,Wheel,Pins);
        // Проверяем фактический радиус метки с учётом развала. На Ниве
        // повторный масштаб перемещал метку шины за внешний край протектора.
        constexpr double Seats[]={21.9,23.7,18.9,21.3};
        const double Seat=Seats[C.Diameter(Axle!=0)]*Scale;
        int Part=0;
        Wheel.Mounted(C,Rig.Tick(0.,Aspect,true),Rig,W,H,0.,[&](PosadkaOrbit::Vec P)
        {
            const auto At=Mount(P);
            const double Z=(At.Z-Hub.Z)*std::cos(Tilt)-(Side*At.Y-Hub.Y)*std::sin(Tilt);
            const double R=std::hypot(At.X-Hub.X,Z);
            if (!Finish && Part==1) assert(R>Seat+1.5 && R<Hub.Z-1.);
            if (Finish && Part==3) assert(std::abs(R-Seat)<.5);
            ++Part;
            return At;
        },Pins);
        assert(Part==4);
        for (int I=0;I<4;++I)
        {
            auto T=Wheel;
            T.Over(C,Pins[I]);
            assert(T.Item==I && T.Pointer.Section==Pins[I].Section && T.Pointer.Axle==Axle);
            auto P=Rig.Tick(.3,Aspect,true);
            std::vector<Mark> Now;
            T.Mounted(C,P,Rig,W,H,.3,Mount,Now);
            if (I!=Wheel.Item)
            {
                assert(!T.Pointer.ShowLabel);
                assert(std::hypot(T.Pointer.X-Now[I].X,T.Pointer.Y-Now[I].Y)>1.);
                T.Mounted(C,P,Rig,W,H,.2,Mount,Now);
            }
            assert(Now.size()==4 && T.Pointer.Selected==I && T.Pointer.ShowLabel);
            for (int J=0;J<4;++J)
            {
                assert(PosadkaPins::Pick(Now,Pins[J].X,Pins[J].Y)==J);
                assert(Now[J].X>21 && Now[J].X<W-21 && Now[J].Y>100 && Now[J].Y<H-96);
                for (int K=0;K<J;++K)
                    assert(std::hypot(Now[J].X-Now[K].X,Now[J].Y-Now[K].Y)>47.9);
                auto Move=T;
                assert(Move.Arrow(C,J) && Move.Item!=I);
            }
            bool Caption=false;
            PosadkaStyle::Card{float(W),float(H)}.DrawPins(C,Now,
                [&](double X,double Y,double B,double D,unsigned,float) {
                    if (B!=228) return;
                    for (const auto& M:Now)
                        assert(M.X<X-20 || M.X>X+B+20 || M.Y<Y-20 || M.Y>Y+D+20);
                },
                [&](const std::string& Text,auto...) { assert(Text==T.Name(I)); Caption=true; },
                [](auto...){},&T.Pointer,T.Name(I));
            assert(Caption);
            const auto Cmd=T.Confirm(C);
            if (!Finish && !I) assert(Cmd==WheelPath::Command::Move && T.Inner());
            else if (Finish && (I==1 || I==2))
            {
                assert(Cmd==WheelPath::Command::Paint && T.Zone()==2*Axle+I);
                PosadkaLacquer::Studio Paint;
                if (Model) Paint.OpenFleet(C,{},Model<PosadkaLineup::Original ?
                    PosadkaLacquer::FleetPaint::Factory(Model) : PosadkaLineup::Cars[Model].RGB);
                else Paint.Open(C);
                Paint.Select(T.Zone());
                assert(Paint.Active && Paint.Zone==T.Zone());
                auto Lens=Rig;
                const auto HomeShot=Lens.Tick(0,Aspect,true);
                Lens.ShowCard(true,Wheel.CardShift);
                const auto PaintView=T.PaintPlan(C,Paint.Zone);
                assert((PaintView.Yaw>0)==Flip);
                Lens.Look(PaintView);
                assert(!Lens.Flying());
                const auto Open=Lens.Tick(.8,Aspect,true);
                assert(!Lens.Flying() && (Open.Eye-HomeShot.Eye).Length()<1e-6);
                assert((Open.Target-HomeShot.Target).Length()<1e-6);
                Lens.Look(Wheel.Plan(C));
                const auto Return=Lens.Tick(.8,Aspect,true);
                assert((Return.Eye-HomeShot.Eye).Length()<1e-6 && (Return.Target-HomeShot.Target).Length()<1e-6);
                Paint.Close();
            }
            else
            {
                assert(Cmd==WheelPath::Command::Catalog);
                C.Do(Action::Open,T.Pointer.Section);
                assert(C.Current().Id==T.Keys[Finish][I]);
                C.Do(Action::NextOption);
                assert(C.Visible()!=Saved && C.Installed==Saved);
                auto Parent=Body;
                C.Do(Action::NextAxle);
                if (Axle)
                {
                    T.FollowAxle(C,Parent,Flip);
                    assert(C.Target==PosadkaStyle::Axle::Both && Parent.Axle==Axle && T.Pointer.Axle==Axle);
                    C.Do(Action::NextAxle);
                }
                T.FollowAxle(C,Parent,Flip);
                assert(Parent.Axle==1-Axle && T.Pointer.Axle==Parent.Axle && T.Pointer.Flip==Flip);
                assert(T.Pointer.Section==C.Section && T.Item==I && !C.Pending());
                assert((T.Plan(C).T.Z<0)==!Axle);
                C.Do(Action::NextOption);
                assert(C.Pending() && C.Installed==Saved);
                C.Do(Action::Close);
                C.Target=Axle ? PosadkaStyle::Axle::Rear : PosadkaStyle::Axle::Front;
            }
            assert(C.Visible()==Saved && C.PinMode && !C.Editing);
        }
        if (!Finish) assert(Wheel.Confirm(C)==WheelPath::Command::Move);
    }
    Rig.ShowCard(true,Wheel.CardShift);
    const auto First=Rig.Tick(.18,Aspect,true);
    Rig.ShowCard(false);
    Wheel.Back(C);
    assert(!Wheel.Inner() && Wheel.Active() && Wheel.Item==0);
    Rig.Look(Wheel.Plan(C));
    const auto Reverse=Rig.Tick(0.,Aspect,true);
    assert((First.Eye-Reverse.Eye).Length()<1.e-7 && (First.Target-Reverse.Target).Length()<1.e-7);
    Rig.Tick(.12,Aspect,true);
    Wheel.Back(C);
    Rig.Look(Body.ViewFor(C));
    Rig.Tick(2.,Aspect,true);
    assert(!Wheel.Active() && !Rig.Flying() && C.Installed==Saved);
}

// Контрольные точки для tools/unreal/preview.py garage --trace.
void Trace(Catalog& C)
{
    Cursor Body;
    WheelPath Wheel;
    Camera Rig;
    assert(Body.Focus(C,FrontRim,false));
    Rig.Look(Body.ViewFor(C));
    for (int F=0; F<=144; ++F)
    {
        if (F==1) { assert(Wheel.Enter(C,Body)); Rig.ShowCard(true,Wheel.CardShift); Rig.Look(Wheel.Plan(C)); }
        if (F==61) { assert(Wheel.Confirm(C)==WheelPath::Command::Move); Rig.Look(Wheel.Plan(C)); }
        if (F==109)
        {
            assert(Wheel.Confirm(C)==WheelPath::Command::Catalog);
            C.Target=PosadkaStyle::Axle::Front;
            C.Do(Action::Open,Wheel.Pointer.Section);
            Rig.Look(C.View());
            Rig.ShowCard(true,Wheel.CardShift);
        }
        auto P=Rig.Tick(F ? 1./60 : 2.,16./9.,true);
        if (F==0 || F==25 || F==60 || F==77 || F==108 || F==119 || F==144)
            std::cout<<F/60.<<' '<<P.Eye.X<<' '<<P.Eye.Y<<' '<<P.Eye.Z<<' '
                <<P.Target.X<<' '<<P.Target.Y<<' '<<P.Target.Z<<' '<<P.Fov<<'\n';
    }
}
}
int main(int argc,char** argv)
{
    PosadkaStickers::Editor E;
    auto C=PosadkaFixture::Read(E);
    C.PinMode=true;
    if (argc>1 && std::string(argv[1])=="--trace") { Trace(C); return 0; }
    Fitted(C);
    for (int A:{0,1}) for (bool Flip:{false,true}) for (int Size=0;Size<4;++Size)
        for (double Aspect:{4./3.,16./9.,21./9.,32./9.}) Check(C,A,Flip,Size,Aspect);
    for (int Model=1;Model<PosadkaLineup::Count;++Model)
    {
        PosadkaStyle::FleetWheels Wheels;
        const auto Centre=[&](int I)
        {
            // Остальные варианты берут ступицы из исходного кузова world.json.
            constexpr PosadkaOrbit::Vec Front[]={{},{.69151,.2808,1.27},{.70152,.2808,1.29},{.70721,.2808,1.295},
                {.71785,.2808,1.305},{.72747,.2808,1.30},{.72777,.2808,1.305}};
            constexpr PosadkaOrbit::Vec Rear[]={{},{.69272,.2808,-1.15},{.70466,.2808,-1.17},{.71006,.2808,-1.175},
                {.72041,.2808,-1.185},{.73020,.2808,-1.18},{.73036,.2808,-1.185}};
            if (!PosadkaLineup::CustomHubs(Model)) return (I<2 ? Front : Rear)[PosadkaLineup::Cars[Model].Source];
            const auto P=PosadkaLineup::Hub(I,Model);
            return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
        };
        assert(Wheels.Init(C,PosadkaLineup::Cars[Model].Base,Centre(1),Centre(3),false,Model==PosadkaLineup::Matiz,
                           Model==PosadkaNiva::Model,PosadkaLineup::PressedDisc(Model) ? Model : 0,true,PosadkaLineup::Offroad(Model)));
        Wheels.Menu.PinMode=true;
        Wheels.Menu.Ride.Value={120,0,4,6,10,15};
        for (int A:{0,1}) for (bool Flip:{false,true}) for (int Size=-1;Size<4;++Size)
            for (double Aspect:{4./3.,16./9.,21./9.,32./9.}) Check(Wheels.Menu,A,Flip,Size,Aspect,Model);
    }
    std::cout<<"WheelPath OK, "<<PosadkaLineup::Count<<" кузова, обе оси, штатные и сменные колёса, развал, эмаль и возврат в движении\n";
}
