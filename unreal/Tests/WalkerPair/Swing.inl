// Real exit search and possession requests. Only the services and actor spawn
// are simulated here.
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
        for (int Wall=0;Wall<2;++Wall)
        {
            Pair P;
            PanelComponent Door[4];
            for (int I=0;I<4;++I) P.Car.Skin[8+I]=Door+I;
            auto& W=P.Car.Outside;
            if (Wall) W.LeftWall=123.;
            else W.RightWall=123.;
            // Both actors must use the free side. The second capsule
            // belongs at the rear, even before the first one spawns.
            const unsigned Front=Wall ? 2u:1u;
            assert(P.Mode.DoorTargets(true,false)==Front);
            assert(P.Mode.DoorTargets(true,true)==(Front|(Front<<2)));
            auto& M=P.Mode;
            M.World.LeftWall=W.LeftWall;
            M.World.RightWall=W.RightWall;
            M.Walker=M.Companion=nullptr;
            P.PC.Possess(&P.Car);
            P.PC.SetViewTarget(&P.Car);
            P.PC.Keys=0;
            P.Car.SetParked(false);
            for (int I=0;I<2*Hz/5;++I)
            {
                const auto Prev=M.Boarding;
                M.Boarding={};
                M.TickDoorExit(Dt,Prev,!I,true);
                M.UpdateDoorPanels(Dt);
            }
            assert(std::abs(Door[Wall].Pose.Turn.Yaw)>14.);
            assert(std::abs(Door[Wall+2].Pose.Turn.Yaw)>20.);
            assert(!Door[1-Wall].Changes && !Door[3-Wall].Changes);
            M.ResetDoorPanels();
            assert(!Door[Wall].Pose.Turn.Yaw && !Door[Wall+2].Pose.Turn.Yaw);
            W.LeftWall=W.RightWall=123.;
            assert(!P.Mode.DoorTargets(true,true));
            W.LeftWall=W.RightWall=1000.;
            W.Floor=false;
            assert(!P.Mode.DoorTargets(true,true));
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

// Chapter 5 processes F before TickBoarding. Only a second press may
// start boarding the player's car after cancelling the rescue.
static void CheckRescueCancel()
{
    int runs=0;
    for (int Hz:{30,60,120}) for (int Tenths:{12,28,32})
    {
        Pair P;
        auto& M=P.Mode;
        auto& D=M.Ditch;
        D.Ear.Ready=D.Ear.Standing=true;
        D.Ear.Door=0.;
        M.Chapters.Book.Page=5;
        const float Dt=1.f/Hz;
        P.PC.Keys=EKeys::E;
        assert(M.TickDitch(Dt) && D.Pull);
        for (int I=1;I<=Hz*Tenths/10;++I)
        {
            if (I==2*Hz) P.PC.Keys=0;
            assert(M.TickDitch(Dt));
        }
        assert(D.Pull && D.Hit==(Tenths>20));
        const auto PressF=[&]()
        {
            P.PC.Keys=EKeys::F;
            if (!M.TickDitch(Dt)) M.TickBoarding(Dt,{},true);
            P.PC.Keys=0;
        };
        PressF();
        assert(!D.Pull && !D.Freed && !M.ChapterSaves && M.AudioStarts==1 && M.AudioStops==1);
        assert(M.Boarding.Now==PosadkaDoorway::Phase::Idle);
        assert(!M.TickDitch(Dt));
        PressF();
        assert(M.Boarding.Now==PosadkaDoorway::Phase::Approach);
        assert(M.AudioStops==1);
        ++runs;
    }
    std::printf("Ditch F: %d rescue cancellations with independent boarding OK\n",runs);
}

// Start a short stroke while the previous wide door is still moving.
// Both panels must follow the new gesture without reopening to 65 degrees.
static void CheckSillRestart(int Hz,int Full,bool Abort)
{
    Pair P(PosadkaLineup::Torp,true);
    auto& M=P.Mode;
    PanelComponent Panels[2];
    for (int I=0;I<2;++I) P.Car.Skin[8+I]=Panels+I;
    P.First.Rotation.Yaw=P.Second.Rotation.Yaw=0.;
    P.First.Position.X=P.Second.Position.X=8.;
    P.PC.Keys=0;
    const float Dt=1.f/Hz;
    const auto Tick=[&](bool Press)
    {
        const auto Prev=M.Boarding;
        M.Boarding={};
        if (M.Walker) M.TickBoarding(Dt,Prev,Press);
        else if (Press || Prev.Now==PosadkaDoorway::Phase::Unlatch)
            M.TickDoorExit(Dt,Prev,Press,true);
        M.UpdateDoorPanels(Dt);
    };
    const int Stop=Abort ? 23*Hz/10:Full;
    for (int I=0;I<=Stop;++I)
    {
        if (Abort && I==Stop) P.PC.Keys=EKeys::W;
        Tick(!I);
    }
    P.PC.Keys=0;
    assert(!M.Boarding.Through && bool(M.Walker)==Abort);
    if (Abort) assert(P.First.ToggleView() && !P.First.ThirdPerson());
    else
    {
        // The spawn stub reuses the two actors released by Return.
        P.First.Alive=P.Second.Alive=true;
        ExitPair=&P;
    }
    double Last=Panels[0].Pose.Turn.Yaw;
    assert(Last>64.);
    const int Transfer=Abort ? Hz:2*Hz/5;
    for (int I=0;I<=Transfer+Hz;++I)
    {
        Tick(!I);
        const double Angle=Panels[0].Pose.Turn.Yaw;
        assert(std::abs(Angle+Panels[1].Pose.Turn.Yaw)<.001);
        assert(Angle>=0. && Angle<=std::max(15.,Last)+.001);
        if (!Abort) assert(Angle<=Last+.001);
        if (I<Transfer) assert(bool(M.Walker)==Abort);
        if (I==Transfer)
        {
            assert(bool(M.Walker)!=Abort && P.Car.Exits==int(!Abort));
            // On a successful entry the same tick already starts closing.
            const double Open=Abort ? Last:Angle;
            assert(Open>14.5 && Open<=15.001);
        }
        Last=Angle;
    }
    assert(!Last);
    ExitPair=nullptr;
}

static void CheckSill()
{
    using Action=PosadkaDoorway::Action;
    int Scenarios=0;
    for (int Hz:{30,60,120}) for (int Case=0;Case<24;++Case)
    {
        Pair P(PosadkaLineup::Torp,true);
        auto& Mode=P.Mode;
        PanelComponent Panels[2];
        // Begin at the real exit marks. An idealised hard-coded pair of
        // locations can hide an unreachable animation after a cabin change.
        P.First.Rotation.Yaw=P.Second.Rotation.Yaw=P.Car.GetActorRotation().Yaw;
        assert(APosadkaWalker::PlanExit(&P.Car,false,P.First.Position,nullptr));
        assert(APosadkaWalker::PlanExit(&P.Car,true,P.Second.Position,&P.First.Position));
        assert(P.First.Position.Y<0. && P.Second.Position.Y>0.);
        for (int I=0;I<2;++I) P.Car.Skin[8+I]=Panels+I;
        if (Case==1) Mode.Companion=nullptr;
        if (Case==2) Mode.World.LeftWall=135.;
        if (Case==3) P.First.Rotation.Yaw=120.;
        if (Case==4) P.Car.Damaged=true;
        if (Case==5) P.First.ToggleView();
        if (Case==6) P.First.Position.X=17.;
        if (Case==8) Mode.World.Floor=false;
        if (Case==9) Mode.World.Probe.ImpactPoint.Z=8.;
        if (Case==10) Mode.World.Probe.ImpactNormal.Z=.80;
        if (Case==11) Mode.World.RightWall=155.;
        const bool Long=Case<2 || Case==7 || Case>=12;
        // During the turn onto the cushion: reverse, reverse/resume, walk,
        // lose clearance on the passenger side or lose ground support.
        const bool TurnAbort=Case>=21;
        const bool Cancel=Case==7 || Case==12 || Case==13 || Case==15 || Case==16 ||
            Case==18 || Case==19 || TurnAbort;
        P.PC.Keys=0;
        const float Dt=1.f/Hz;
        const int Full=int(std::lround(Hz*(Action::Reach+Action::Crossing)));
        const int End=(Case==14 || Case==17 || Case==20) ? Full+2*Hz/5+1:Long ? Full:Hz;
        const int InSeat=Full-Hz/2;
        const int Turn=int(std::lround(Hz*(Action::Reach+Action::Interior+.20)));
        // A late F retraces nearly the whole path. Allow both doors to close.
        for (int I=0;I<=2*Full+Hz;++I)
        {
            const auto Prev=Mode.Boarding;
            Mode.Boarding={};
            // Lose clearance after one leg is through. Neither actor may
            // complete the transfer alone or recover without another press.
            if (I==23*Hz/10)
            {
                if (Case==12) Mode.World.RightWall=155.;
                if (Case==13) Mode.World.Floor=false;
                if (Case==15) P.PC.Keys=EKeys::W;
            }
            if (Case>=19 && I==Turn)
            {
                assert(Prev.Through && Prev.Across()>Action::Interior && Prev.Across()<Action::Interior+.25);
                if (Case==21) P.PC.Keys=EKeys::W;
                if (Case==22) Mode.World.RightWall=155.;
                if (Case==23) Mode.World.Floor=false;
            }
            if (TurnAbort && I==Turn+1)
            {
                // Clearing the interruption must not restart boarding.
                P.PC.Keys=0;
                Mode.World.RightWall=1000.;
                Mode.World.Floor=true;
            }
            if (Case>=16 && Case<=18 && I==InSeat)
            {
                assert(Prev.Across()>Action::Interior);
                if (Case==18) Mode.World.LeftWall=100.;
            }
            const bool Reverse=((Case==7 || Case==14) && I==2*Hz) ||
                ((Case==16 || Case==17) && I==InSeat) || ((Case==19 || Case==20) && I==Turn);
            const bool Resume=(Case==14 && I==22*Hz/10) || (Case==17 && I==InSeat+Hz/5) ||
                (Case==20 && I==Turn+Hz/5);
            if (Mode.Walker) Mode.TickBoarding(Dt,Prev,I==0 || Reverse || Resume);
            if (Reverse) assert(Mode.Boarding.Reversing && Mode.Boarding.Across()<Prev.Across());
            if (Resume) assert(Prev.Reversing && Mode.Boarding.Through && !Mode.Boarding.Reversing);
            if (Case==19 && I==Turn+Hz/2)
                assert(Mode.Boarding.Reversing && Mode.Boarding.Across()<Action::Interior);
            if (TurnAbort && I>=Turn)
                assert(Mode.Boarding.Now==PosadkaDoorway::Phase::Idle && !Mode.Boarding.Through &&
                    Mode.Walker==&P.First && Mode.Companion==&P.Second && P.PC.Pawn==&P.First);
            if (Case==16 && I==InSeat+Hz)
                assert(Mode.Boarding.Reversing && Mode.Boarding.Across()<Action::Interior);
            if (((Case==12 || Case==13 || Case==15) && I>=23*Hz/10) || (Case==18 && I>=InSeat))
                assert(!Mode.Boarding.Through && Mode.Walker==&P.First && Mode.Companion==&P.Second);
            Mode.UpdateDoorPanels(Dt);
            if (!I) assert(Mode.Boarding.Through==Long);
            if (Long && I==2*Hz)
            {
                assert(std::abs(Panels[0].Pose.Turn.Yaw-65.)<.001);
                if (Case==1) assert(!Panels[1].Changes);
                else assert(std::abs(Panels[1].Pose.Turn.Yaw+65.)<.001);
            }
            if (I<End) assert(Mode.Walker);
            if (I==End && !Cancel) assert(!Mode.Walker && P.PC.Pawn==&P.Car);
            if (I==End && Long && !Cancel) assert(Panels[0].Pose.Turn.Yaw>64.);
            if (Case==7 && I==3*Hz) assert(Mode.Boarding.Reversing);
            if (!Long) assert(Panels[0].Pose.Turn.Yaw<=15.);
        }
        assert((Mode.Walker!=nullptr)==Cancel);
        assert(Mode.Boarding.Now==PosadkaDoorway::Phase::Idle && !Mode.Boarding.Reversing);
        if (Long) assert(!Panels[0].Pose.Turn.Yaw && !Panels[1].Pose.Turn.Yaw);
        ++Scenarios;
    }
    for (int Hz:{30,60,120}) for (bool Abort:{false,true})
    {
        CheckSillRestart(Hz,int(std::lround(Hz*(Action::Reach+Action::Crossing))),Abort);
        ++Scenarios;
    }
    std::printf("Sill: %d manual transfers, paired and solo, cancellation and short paths OK\n",Scenarios);
}
