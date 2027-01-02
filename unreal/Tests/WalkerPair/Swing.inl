// Simulate only spawning, exit search and world queries. The production
// mode methods own the clocks, body-local poses and the possession calls.
bool APosadkaWalker::PlanExit(APosadkaCar*,bool Other,FVector& P)
{
    P={8.,Other ? 148.5:-148.5,91.};
    return true;
}
static Pair* ExitPair=nullptr;
APosadkaWalker* APosadkaWalker::Leave(APosadkaCar* Car,APlayerController* PC,APosadkaWalker** Second,bool)
{
    ++Car->Exits;
    if (Car->Refuse) return nullptr;
    assert(ExitPair && &ExitPair->Car==Car);
    auto& P=*ExitPair;
    PC->Possess(&P.First);
    PC->SetViewTarget(&P.First);
    Car->SetParked(true);
    if (Second) *Second=&P.Second;
    return &P.First;
}

static void CheckDoorSwing()
{
    int runs=0;
    for (int Hz:{30,60,120})
    {
        const float Dt=1.f/Hz;
        for (int Case=0;Case<10;++Case)
        {
            Pair P;
            APosadkaMode& M=P.Mode;
            PanelComponent Door[4];
            for (int I=0;I<4;++I) P.Car.Skin[8+I]=Door+I;
            P.First.Position.X=P.Second.Position.X=8.;
            P.PC.Keys=0;
            if (Case==1) M.World.LeftWall=104.;
            if (Case==2) M.World.LeftWall=83.;
            if (Case==3) P.Car.Bodies.Bits[8]=1;
            if (Case==4) P.First.Position.X=P.Second.Position.X=-91.;
            const int K=Case==4 ? 2:0;
            const auto Mark=PosadkaDoorway::Locate(P.Car.Model,P.First.Position.X,-148.5);
            FVector N;
            const auto Start=M.DoorHandle(Mark,N);
            const auto Tick=[&](bool Press)
            {
                const auto Prev=M.Boarding;
                M.Boarding={};
                if (M.Walker) M.TickBoarding(Dt,Prev,Press);
                M.UpdateDoorPanels(Dt);
            };
            Tick(true);
            for (int I=1;I<Hz;++I)
            {
                if (Case==5 && I==Hz*4/5) P.PC.Keys=EKeys::W;
                if (Case==6 && I==Hz*4/5) M.World.LeftWall=83.;
                if (Case==7 && I==Hz*4/5)
                {
                    P.Car.Bodies.Mode[8]=2;
                    P.Car.Bodies.Bits[8]=7;
                    Door[0].Pose.Turn.Yaw=91.; // solver took ownership
                }
                if (Case==8 && I==Hz*4/5) M.Boarding={}; // map or scripted camera
                if (Case==9 && I==Hz*4/5)
                {
                    assert(Door[0].Pose.Turn.Yaw>1.);
                    M.ResetDoorPanels();
                    assert(!Door[0].Pose.Turn.Yaw && !Door[1].Pose.Turn.Yaw);
                }
                Tick(false);
                assert(P.PC.Pawn==&P.First);
                if (I<=3*Hz/5) assert(Door[K].Changes==0);
            }
            const auto End=M.DoorHandle(Mark,N);
            if (Case==0 || Case==4)
            {
                const auto Axis=PosadkaDoorway::TorpAxis(K+8);
                assert(Door[K].Pose.Turn.Yaw>Axis.Degrees(.97));
                assert(End.Y<Start.Y-15. && N.X<-.2 && N.Y>.90);
                assert(std::abs(Door[K].Pose.Turn.Yaw+Door[K+1].Pose.Turn.Yaw)<.001);
                const auto Pin=FVector{Axis.Pin.X,Axis.Pin.Y,Axis.Pin.Z};
                assert((Door[K].Pose.TransformPosition(Pin)-Pin).Size()<.0001);
                P.Car.Damaged=true;
                P.Car.Bodies.Offset={0,0,1.5};
                assert(std::abs(M.DoorHandle(Mark,N).Z-End.Z-1.5)<.0001);
            }
            if (Case==1) assert(Door[K].Pose.Turn.Yaw>9. && Door[K].Pose.Turn.Yaw<12.);
            if (Case==2 || Case==3 || Case==6) assert(Door[K].Pose.Turn.Yaw==0);
            Tick(false);
            const bool Aborted=Case==5 || Case==8 || Case==9;
            assert(bool(M.Walker)==Aborted);
            for (int I=0;I<Hz;++I) Tick(false);
            assert(Door[K].Pose.Turn.Yaw==(Case==7 ? 91.:0.));
            assert(Door[K+1].Pose.Turn.Yaw==0.);
            const int Before=M.World.Volumes;
            Tick(false);
            assert(M.World.Volumes==Before);
            ++runs;
        }
        for (int Case=0;Case<5;++Case)
        {
            Pair P;
            P.First.Position.X=P.Second.Position.X=8.;
            ExitPair=&P;
            auto& M=P.Mode;
            PanelComponent Door[2];
            P.Car.Skin[8]=Door;P.Car.Skin[9]=Door+1;
            M.Walker=M.Companion=nullptr;
            P.PC.Possess(&P.Car);
            P.PC.SetViewTarget(&P.Car);
            P.Car.SetParked(false);
            P.Car.Refuse=Case==3;
            P.PC.Keys=0;
            for (int I=0;I<=2*Hz/5;++I)
            {
                if (Case==1 && I==Hz/5) P.PC.Keys=EKeys::W;
                const auto Prev=M.Boarding;
                M.Boarding={};
                if (!I || Prev.Now==PosadkaDoorway::Phase::Unlatch)
                    M.TickDoorExit(Dt,Prev,!I || (Case==2 && I==Hz/5),Case!=4);
                M.UpdateDoorPanels(Dt);
                if (I<2*Hz/5) assert(!P.Car.Exits && !M.Walker);
            }
            assert(P.Car.Exits==int(Case!=1 && Case!=2));
            const bool Walk=Case==0 || Case==4;
            assert(bool(M.Walker)==Walk);
            if (Walk)
            {
                assert(Door[0].Pose.Turn.Yaw>14.99);
                assert(M.Boarding.Progress()==1.f);
            }
            if (Case==4) assert(!M.Companion && !Door[1].Changes);
            for (int I=0;I<Hz;++I)
            {
                const auto Before=M.Boarding;
                M.Boarding={};
                if (M.Walker) M.TickBoarding(Dt,Before,false);
                M.UpdateDoorPanels(Dt);
            }
            assert(!Door[0].Pose.Turn.Yaw && !Door[1].Pose.Turn.Yaw);
            ExitPair=nullptr;
            ++runs;
        }
    }
    std::printf("Door swing %d transfers, obstructions, interrupts and exit checks\n",runs);
}
