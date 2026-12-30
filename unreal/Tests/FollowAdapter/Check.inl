// Parked car deliberately outside the 9 m planning window unless testing doors.
struct Scene
{
    APosadkaWalker Leader{},Mate{};
    APlayerController PC;
    APosadkaCar Car;
    UBoxComponent Box;
    UPosadkaHero Driver,Passenger;

    Scene()
    {
        Car.Position={-2000.,0.,0.};
        Box.Owner=&Car;
        PC.Possess(&Leader);
        PC.SetViewTarget(&Leader);
        Leader.Position={275.,0.,91.};
        Leader.Hero=&Driver;
        Leader.World.Self=&Leader;
        Leader.ParkedCollision=&Box;
        Leader.bFreshExit=false;
        Mate.Position={0.,0.,91.};
        Mate.Hero=&Passenger;
        Mate.bFreshExit=false;
        Mate.bWaiting=true;
        Mate.Watch(&Leader);
        Mate.World.Self=&Mate;
        Mate.World.Leader=&Leader;
        Mate.CallPartner();
        assert(Mate.Follows());
    }
    void tick(float dt)
    {
        const auto old=Mate.Position;
        Mate.GuideCompanion(dt,&Leader);
        assert(FVector::DistSquared(Mate.Position,old)==0.);
    }
    void moving(float dt)
    {
        tick(dt);
        assert(Mate.Commands==1 && Mate.Pending.X==1. && Mate.Pending.Y==0.);
        assert(Mate.Move.MaxWalkSpeed==364.f); // (275 - 135) * 2.6
        assert(Mate.World.Traces>=6 && Mate.World.Sweeps==1);
    }
};

void check(int hz)
{
    const float dt=1.f/hz;
    Scene stop;
    stop.moving(dt);
    stop.Mate.Velocity.X=120.;
    // Toggle and loss of target can arrive before movement consumes its input.
    stop.Mate.CallPartner();
    assert(!stop.Mate.Follows() && !stop.Mate.Pending.SizeSquared());
    stop.tick(dt);
    assert(stop.Mate.Move.bRunPhysicsWithNoController && stop.Mate.Commands==1);
    stop.Mate.Velocity={};
    stop.tick(dt);
    assert(!stop.Mate.Move.bRunPhysicsWithNoController && stop.Mate.Commands==1);

    Scene lost;
    lost.moving(dt);
    lost.Mate.GuideCompanion(dt,nullptr);
    assert(!lost.Mate.Follows() && !lost.Mate.Pending.SizeSquared());
    assert(!lost.Mate.Move.bRunPhysicsWithNoController);
    Scene invalid;
    invalid.moving(dt);
    invalid.Box.Alive=false;
    invalid.tick(dt);
    assert(!invalid.Mate.Follows() && !invalid.Mate.Pending.SizeSquared());

    Scene far;
    far.moving(dt);
    far.Leader.Position.X=4001.;
    far.tick(dt);
    assert(!far.Mate.Move.bRunPhysicsWithNoController && !far.Mate.Pending.SizeSquared());
    Scene jump;
    jump.Mate.Move.Falling=true;
    jump.tick(dt);
    assert(!jump.Mate.Commands);

    // Ground heights are independent of the capsule sweep. These two probes
    // test the inclusive vertical threshold alone, not UE stair climbing.
    for (double sign:{-1.,1.})
    {
        Scene limit;
        limit.Mate.World.Height=sign*36.;
        limit.Leader.Position.Z+=limit.Mate.World.Height;
        limit.moving(dt);
    }
    const auto denied=[&](auto setup)
    {
        Scene s;
        setup(s);
        for (int i=0;i<hz;++i) s.tick(dt);
        assert(!s.Mate.Commands && !s.Mate.Pending.SizeSquared() && s.Mate.PathBlocked());
        assert(s.Mate.World.Traces>0);
    };
    denied([](Scene& s){s.Mate.World.NoBase=true;});
    denied([](Scene& s){s.Mate.World.Hole=true;});
    denied([](Scene& s){s.Mate.World.Normal=.74;});
    denied([](Scene& s){s.Mate.World.Overlap=true;});
    denied([](Scene& s){s.Mate.World.Surface=&s.Car;});
    for (double h:{36.05,-36.05,37.,-37.})
        denied([=](Scene& s){s.Mate.World.Height=h;s.Leader.Position.Z+=h;});

    Scene wall;
    wall.Mate.World.Wall=true;
    for (int i=0;i<hz;++i) wall.tick(dt);
    assert(!wall.Mate.Commands && wall.Mate.PathBlocked() && wall.Mate.World.Sweeps>0);
    wall.Mate.World.Wall=false;
    for (int i=0;i<hz && !wall.Mate.Commands;++i) wall.tick(dt);
    assert(wall.Mate.Commands==1 && !wall.Mate.PathBlocked());

    Scene doors;
    doors.Car.Position={};
    doors.Leader.Position={0.,-151.,91.};
    doors.Mate.Position={0.,151.,91.};
    assert(doors.Leader.CanReturn(&doors.Car) && doors.Mate.CanReturn(&doors.Car));
    doors.tick(dt);
    assert(!doors.Mate.Commands);

    Scene swap;
    swap.moving(dt);
    assert(swap.Leader.HandOver(&swap.Mate,&swap.PC));
    assert(!swap.Mate.Pending.SizeSquared() && !swap.Mate.Move.bRunPhysicsWithNoController);
    assert(!swap.Mate.Route.Following() && !swap.Leader.Follows() && swap.PC.Pawn==&swap.Mate);
    swap.Mate.Pending={0.,-1.,0.}; // new player input cannot be deleted by the old order
    swap.Mate.CallPartner();
    swap.tick(dt);
    assert(swap.Mate.Pending.Y==-1. && swap.Mate.Commands==1);
}

int main()
{
    for (int hz:{30,60,120}) check(hz);
    std::puts("FollowAdapter mock: 30/60/120 Hz, movement, floor, steps, wall, stop, loss, doors and handover OK");
}
