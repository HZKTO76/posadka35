// Other camera modes do not own the view in these walking checks.
bool APosadkaWalker::WestCamera(FMinimalViewInfo&){return false;}
bool APosadkaWalker::WardCamera(FMinimalViewInfo&){return false;}
bool APosadkaWalker::YardCamera(FMinimalViewInfo&){return false;}
bool APosadkaWalker::RiverCamera(FMinimalViewInfo&){return false;}
bool APosadkaWalker::DitchCamera(FMinimalViewInfo&){return false;}
bool APosadkaWalker::MomentCamera(FMinimalViewInfo&){return false;}

// Room at both doors. Feet are 2 cm above the plane, as in FindExit.
struct Pair
{
    APosadkaWalker First{},Second{};
    APosadkaCar Car;
    APlayerController PC;
    UPosadkaHero A,B;
    UBoxComponent Box;
    APosadkaMode Mode{&First,&Second,&Car,&PC};

    Pair(int model=PosadkaLineup::Torp,bool third=false)
    {
        Car.Model=model;
        const double side=PosadkaLineup::Layout(model).Parked.Y+66.;
        First.Position={0,-side,91};
        Second.Position={0,side,91};
        First.Rotation.Yaw=-43;
        Second.Rotation.Yaw=159;
        First.Hero=&A;
        Second.Hero=&B;
        First.bFreshExit=Second.bFreshExit=false;
        Box.Owner=&Car;
        First.ParkedCollision=&Box;
        Second.bWaiting=true;
        Second.Watch(&First);
        B.Visible=true;
        PC.Possess(&First);
        PC.SetViewTarget(&First);
        PC.View={-17,83,0};
        if (third)
        {
            assert(First.ToggleView());
            First.Zoom=.375f;
            First.ZoomTarget=.75f;
            First.ArmFraction=.56f;
        }
        else assert(Second.ToggleView()); // force an actual view change on handover
    }

    void Handover()
    {
        auto* from=Mode.Walker;
        auto* to=Mode.Companion;
        const auto view=PC.View;
        const auto a=from->Position,b=to->Position;
        const auto yaw=from->ThirdPerson()?view.Yaw:to->Rotation.Yaw;
        from->Jumping=from->Input=true;
        const int Expected=from->Hero->Refreshes+int(!from->Hero->Visible);
        assert(from->CanHandOver(to,&PC));
        assert(from->HandOver(to,&PC));
        std::swap(Mode.Walker,Mode.Companion);
        assert(from->bWaiting && !to->bWaiting && !from->ParkedCollision && to->ParkedCollision==&Box);
        assert(Car.Parked && Box.Alive && !from->Controller && to->Controller==&PC);
        assert(from->Partner==to && !to->Partner);
        assert(!from->Jumping && !from->Input && from->Move.Stopped);
        assert(PC.Pawn==to && PC.Target==to && PC.View.Pitch==view.Pitch && PC.View.Yaw==yaw);
        assert(to->ThirdPerson()==from->ThirdPerson() && to->Hero->Visible==to->ThirdPerson());
        assert(from->Hero->Refreshes==Expected);
        assert(from->Hero->Visible && to->Zoom==from->Zoom && to->ZoomTarget==from->ZoomTarget);
        assert(to->ArmFraction==from->ArmFraction && to->bUseControllerRotationYaw==!to->ThirdPerson());
        assert(FVector::DistSquared(from->Position,a)==0 && FVector::DistSquared(to->Position,b)==0);
        assert(First.Hero==&A && Second.Hero==&B);
    }

    void Board()
    {
        assert(Mode.CanBoard() && Mode.TryReturn(false));
        assert(!Mode.Walker && !Mode.Companion && !First.Alive && !Second.Alive);
        assert(!Box.Alive && !Car.Parked && Car.Controller==&PC && PC.Pawn==&Car && PC.Target==&Car);
    }
};

#include "Swing.inl"
#include "Switch.inl"
#include "Proof.inl"

static void CheckBoarding()
{
    using PosadkaDoorway::Phase;
    int done=0,cancel=0;
    for (int Hz:{30,60,120})
        for (bool swap:{false,true})
        {
            const auto tick=[Hz](Pair& p,int keys)
            {
                auto& m=p.Mode;
                const auto before=m.Boarding;
                m.Boarding={};
                p.PC.Keys=keys;
                m.TickBoarding(1.f/Hz,before,(keys&EKeys::F)!=0);
            };
            for (int model=0;model<PosadkaLineup::Count;++model)
                for (bool coasting:{false,true})
                {
                    Pair p(model,true);
                    if (swap) p.Handover();
                    auto* const lead=p.Mode.Walker;
                    if (coasting) lead->Velocity.X=140.;
                    tick(p,EKeys::F);
                    if (coasting)
                    {
                        for (int i=1;i<Hz/5;++i) tick(p,0);
                        assert(p.Mode.Boarding.Now==Phase::Braking);
                        lead->Velocity.X=0.;
                        tick(p,0);
                    }
                    for (int i=1;i<3*Hz/5;++i) tick(p,0);
                    assert(p.Mode.Boarding.Now==Phase::Approach && p.PC.Pawn==lead && p.Box.Alive);
                    tick(p,0);
                    assert(!p.Mode.Walker && !p.Mode.Companion && !p.Box.Alive && !p.Car.Parked);
                    assert(p.PC.Pawn==&p.Car && p.PC.Target==&p.Car && !p.First.Alive && !p.Second.Alive);
                    ++done;
                }

            // Interrupt on the frame when possession would actually change.
            using namespace EKeys;
            const int cases[]={F,W,A,S,D,SpaceBar,R,PageDown,Tab,F6,Q,O,E,-1,-2,-3,-4,-5,-6,-7};
            for (int reason:cases)
            {
                Pair p;
                if (swap) p.Handover();
                auto* const lead=p.Mode.Walker;
                auto* const mate=p.Mode.Companion;
                tick(p,F);
                for (int i=1;i<3*Hz/5;++i) tick(p,0);
                assert(p.Mode.Boarding.Now==Phase::Approach);
                if (reason==-1) mate->World.Wall=true;
                if (reason==-2) lead->Move.Falling=true;
                if (reason==-3) mate->Velocity.Y=100.;
                if (reason==-4) lead->Velocity.X=100.;
                if (reason==-5) p.PC.Reject=&p.Car;
                if (reason==-6) p.PC.Target=mate;
                if (reason==-7) mate->Position.X=900.;
                tick(p,std::max(0,reason));
                assert(p.Mode.Boarding.Now==Phase::Idle && p.PC.Pawn==lead && p.Car.Parked);
                mate->World.Wall=lead->Move.Falling=false;
                mate->Velocity.Y=lead->Velocity.X=mate->Position.X=0.;
                p.PC.Reject=nullptr;
                p.PC.Target=lead;
                for (int i=0;i<Hz;++i) tick(p,0);
                assert(p.Mode.CanBoard() && p.PC.Pawn==lead && lead->HoldsCar(&p.Car));
                ++cancel;
            }
        }
    std::printf("F boarding %d transfers, %d interruptions\n",done,cancel);
}

int main()
{
    CheckBoarding();
    CheckDoorSwing();
    CheckSill();
    CheckRescueCancel();
    for (int side:{-1,1}) for (bool rear:{false,true})
    {
        Pair p;
        const auto mark=PosadkaDoorway::Locate(p.Car.Model,rear ? -91.:8.,side*148.5);
        const int leaf=(rear ? 10:8)+int(side>0);
        assert(mark.Leaf()==leaf && !p.Mode.FixedDoor(mark));
        p.Car.Skin[leaf]=&p.Box;
        for (int mask:{0,1,2,4,7,0})
        {
            p.Car.Bodies.Bits[leaf]=mask;
            assert(p.Mode.FixedDoor(mark)==(mask==0));
            assert(p.Mode.CanBoard());
        }
    }
    Pair camera;
    FMinimalViewInfo aim{};
    aim.Location={20,30,170};
    aim.Rotation={8,42,0};
    const auto fixed=camera.PC.View;
    camera.First.DoorDip=1.f;
    camera.First.CalcCamera(1.f/30,aim);
    assert(aim.Location.Z==166 && aim.Rotation.Pitch==1 && aim.Rotation.Yaw==42);
    assert(camera.PC.View.Pitch==fixed.Pitch && camera.PC.View.Yaw==fixed.Yaw);
    for (int Hz:{30,60,120})
    {
        Pair p(PosadkaLineup::Torp,true);
        p.PC.View={};
        auto& W=p.First;
        W.Zoom=0.f;
        FMinimalViewInfo View{};
        const auto Camera=[&](float Limit)
        {
            W.World.CameraLimit=Limit;
            W.CalcCamera(1.f/Hz,View);
            assert(View.FOV==75.f);
        };
        const int Before=p.A.Refreshes;
        Camera(.10f); // 29 cm, inside the coat
        assert(!p.A.Visible);
        for (int I=0;I<Hz;++I) Camera(.18f); // 52 cm, hysteresis
        assert(!p.A.Visible && p.A.Refreshes==Before);
        for (int I=0;I<Hz/3;++I) Camera(1.f);
        assert(p.A.Visible && p.A.Refreshes==Before+1);
        Camera(.18f);
        assert(p.A.Visible && p.A.Refreshes==Before+1);
        // The cockpit cut may follow an occluded shoulder camera.
        Camera(.10f);
        assert(!p.A.Visible);
        W.CabinEye={24.,29.,110.};
        W.CabinAngle={-4.,-122.,0.};
        W.CabinFov=73.f;
        const auto Control=p.PC.View;
        W.CalcCamera(1.f/Hz,View);
        assert(p.A.Visible && View.FOV==73.f && View.Rotation.Yaw==-122.);
        assert(FVector::DistSquared(View.Location,W.CabinEye)==0.);
        assert(p.PC.View.Yaw==Control.Yaw && p.PC.View.Pitch==Control.Pitch);
        W.CabinFov=0.f;
        Camera(1.f);
    }
    CheckSwitch();
    CheckProof();
    // Each model and both camera modes: board as either hero after one or two switches.
    int runs=0;
    for (int model=0;model<PosadkaLineup::Count;++model)
        for (bool third:{false,true})
            for (bool back:{false,true})
            {
                Pair p(model,third);
                assert(p.Mode.CanBoard());
                p.Handover();
                if (back) p.Handover();
                p.Board();
                ++runs;
            }

    // Within reach stays true while slowing down. Neither actor may board
    // until both are standing still, even after a transfer at the other door.
    constexpr double Limit=100./3.6;
    for (bool switched:{false,true})
    {
        Pair p;
        if (switched) p.Handover();
        auto* lead=p.Mode.Walker;
        auto* mate=p.Mode.Companion;
        const auto refuse=[&]()
        {
            assert(lead->CanReturn(&p.Car) && mate->CanReturn(&p.Car));
            assert(!p.Mode.CanBoard() && !p.Mode.TryReturn(false));
            assert(p.Mode.Walker==lead && p.Mode.Companion==mate && lead->Alive && mate->Alive);
            assert(p.PC.Pawn==lead && p.PC.Target==lead && p.Car.Parked && lead->HoldsCar(&p.Car));
        };
        for (auto* who:{lead,mate})
        {
            who->Velocity.X=550.;
            refuse();
            who->Velocity.X=-Limit;
            refuse();
            who->Velocity.X=0.;
            who->Move.Falling=true;
            refuse();
            who->Move.Falling=false;
            who->Velocity.X=Limit-.001;
            assert(p.Mode.CanBoard());
        }
        p.Board();

        Pair forced;
        if (switched) forced.Handover();
        forced.Mode.Walker->Velocity.X=550.;
        forced.Mode.Walker->Move.Falling=true;
        assert(!forced.Mode.TryReturn(false) && forced.Mode.TryReturn(true));
        assert(forced.PC.Pawn==&forced.Car && !forced.Box.Alive && !forced.Car.Parked);
        assert(!forced.First.Alive && !forced.Second.Alive);
    }

    Pair solo;
    solo.Mode.Companion=nullptr;
    solo.First.Velocity.Y=Limit;
    assert(!solo.Mode.CanBoard() && !solo.Mode.TryReturn(false));
    solo.First.Velocity.Y=0.;
    assert(solo.Mode.CanBoard() && solo.Mode.TryReturn(false));
    assert(solo.PC.Pawn==&solo.Car && !solo.Box.Alive && !solo.First.Alive);

    Pair away;
    const FVector left=away.First.Position,right=away.Second.Position;
    away.First.Position.X=1500;
    assert(!away.Mode.CanBoard() && !away.Mode.TryReturn(false));
    away.Handover();
    assert(!away.Mode.CanBoard() && !away.Mode.TryReturn(false));
    away.Second.Position.X=1800;
    assert(!away.First.CanReturn(&away.Car) && !away.Second.CanReturn(&away.Car));
    away.Handover();
    away.First.Position=left;
    assert(!away.Mode.TryReturn(false)); // the other hero is still 18 m away
    away.Handover();
    away.Second.Position=right;
    away.Board();

    Pair exit;
    exit.First.bFreshExit=true;
    exit.First.Move.Grounded=false;
    assert(exit.First.Supported()); // movement component hasn't ticked yet
    exit.First.World.Floor=false;
    assert(!exit.First.Supported());
    exit.First.World.Floor=true;
    exit.First.bFreshExit=false;
    assert(!exit.First.Supported());
    exit.First.Move.Grounded=true;
    exit.Second.World.Probe.ImpactPoint.Z=14.; // 91 - 14 = 77
    assert(exit.Second.Supported());
    exit.Second.World.Probe.ImpactPoint.Z=14.1;
    assert(!exit.Second.Supported());
    exit.Second.World.Probe.ImpactPoint.Z=0;
    exit.Second.Position={0,exit.First.Position.Y+3000.,91};
    assert(exit.First.CanHandOver(&exit.Second,&exit.PC));
    exit.Second.Position.Y+=.01;
    assert(!exit.First.CanHandOver(&exit.Second,&exit.PC));

    int refused=0;
    auto blocked=[&](auto reason)
    {
        Pair p;
        reason(p);
        auto* target=p.PC.Target;
        auto* owner=p.PC.Pawn;
        auto* active=p.First.ParkedCollision;
        auto* waiting=p.Second.ParkedCollision;
        assert(!p.First.CanHandOver(&p.Second,&p.PC) && !p.First.HandOver(&p.Second,&p.PC));
        assert(p.PC.Target==target && p.PC.Pawn==owner && p.First.ParkedCollision==active);
        assert(p.Second.ParkedCollision==waiting && p.Car.Parked && p.Box.Alive);
        ++refused;
    };
    blocked([](Pair& p){p.PC.Authority=false;});
    blocked([](Pair& p){p.PC.Pawn=&p.Car;});
    blocked([](Pair& p){p.PC.Target=&p.Car;});
    blocked([](Pair& p){p.Second.Controller=&p.PC;});
    blocked([](Pair& p){p.First.ParkedCollision=nullptr;});
    blocked([](Pair& p){p.Second.ParkedCollision=&p.Box;});
    blocked([](Pair& p){p.Second.bWaiting=false;});
    blocked([](Pair& p){p.A.Loaded=false;});
    blocked([](Pair& p){p.B.Loaded=false;});
    blocked([](Pair& p){p.First.Velocity.Z=100./3.6;});
    blocked([](Pair& p){p.Second.Velocity.Y=-28;});
    blocked([](Pair& p){p.First.Move.Grounded=false;});
    blocked([](Pair& p){p.Second.World.Floor=false;});
    blocked([](Pair& p){p.Second.World.Probe.ImpactNormal.Z=.74;});
    blocked([](Pair& p){p.Second.World.Probe.bStartPenetrating=true;});
    blocked([](Pair& p){p.Second.Position.X=3100;});

    Pair reset;
    reset.Second.Position.X=6000;
    assert(!reset.Mode.TryReturn(false) && reset.Mode.TryReturn(true));
    assert(reset.PC.Pawn==&reset.Car && !reset.Box.Alive && !reset.First.Alive && !reset.Second.Alive);

    Pair fail;
    fail.PC.Reject=&fail.Second;
    assert(!fail.First.HandOver(&fail.Second,&fail.PC));
    assert(fail.PC.Pawn==&fail.First && fail.PC.Target==&fail.First);
    assert(fail.PC.View.Pitch==-17 && fail.PC.View.Yaw==83);
    assert(!fail.First.Partner && fail.Second.Partner==&fail.First);
    assert(fail.First.ParkedCollision==&fail.Box && !fail.Second.ParkedCollision);
    assert(!fail.First.bWaiting && fail.Second.bWaiting);
    for (auto* pawn:{&fail.First,&fail.Second})
    {
        pawn->World.Wall=true;
        assert(!fail.Mode.CanBoard() && !fail.Mode.TryReturn(false));
        pawn->World.Wall=false;
    }
    fail.Box.Owner=nullptr;
    assert(!fail.Mode.TryReturn(false) && !fail.Mode.TryReturn(true));
    fail.Box.Owner=&fail.Car;
    fail.PC.Reject=&fail.Car;
    assert(!fail.Mode.TryReturn(false));
    assert(fail.PC.Pawn==&fail.First && fail.PC.Target==&fail.First);
    assert(fail.PC.View.Pitch==-17 && fail.PC.View.Yaw==83 && fail.Box.Alive);
    fail.PC.Reject=nullptr;
    fail.Board();
    std::printf("WalkerPair mock: %d boarding runs, %d handover guards, both remote heroes, floor, walls, camera and possession rollback OK\n",runs,refused);
}
