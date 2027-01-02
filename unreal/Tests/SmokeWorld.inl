// Настоящий UpdateSmokeWorld на тех же компонентах, что и тест у моста.
void CheckYard()
{
    using PosadkaSmoke::Wicket;
    using PosadkaSmoke::Step;
    using PosadkaSmoke::PullIn;
    int Checks=0;
    for (int Hz:{30,60,120}) for (int Bad=0;Bad<=10;++Bad)
    {
        APosadkaMode M;
        auto& V=M.AshYard;
        auto& W=M.Scene;
        const auto Frame=[&](){M.UpdateSmokeWorld(1.f/Hz);M.PoseSmokeGate();};
        M.Drive(19);
        M.Car->Location=Point(Wicket,2.,14.);
        Frame();
        assert(!M.YardFence && !W.Live() && !V.Ready);
        M.Car->Location=Point(PullIn,0.,11.);
        M.Car->Front={std::cos(PullIn.Yaw),std::sin(PullIn.Yaw),0.};
        if (Bad==1) W.FailSpawn=1;
        if (Bad>=2 && Bad<=4) W.FailMesh=Bad-1;
        if (Bad>=5)
        {
            W.FailRay=1+(Bad-5)%4;
            W.Error=Bad<8 ? Fault::Miss:Bad==8 ? Fault::Inside:Bad==9 ? Fault::Wall:Fault::NaN;
        }
        Frame();
        if (Bad)
        {
            assert(!V.Ready && !M.YardFence && !M.YardLeaf && !M.YardGrip && !W.Live());
            Frame();
        }
        auto* Fence=M.YardFence;
        assert(V.Ready && IsValid(Fence) && W.Live()==1 && M.Lit && M.Audio);
        assert(Fence->Meshes.size()==3 && Fence->Boxes.size()==4);
        for (const auto& Part:Fence->Meshes) assert(Part.Visible && Part.Triangles>0);
        assert(M.YardLeaf->Parent==Fence->Root && M.YardGrip->Parent==M.YardLeaf);
        assert(M.YardLeaf->At.Y==-56. && M.YardGrip->At.Y==106. && M.YardGrip->At.Z==100.);
        assert(Fence->Boxes.back().Parent==M.YardLeaf && Fence->Boxes.back().Query);
        assert(Fence->Boxes.back().Extent.Y==55. && Fence->Box.Extent.Y==56.);
        assert(std::hypot(M.Source.X-217.4311,M.Source.Y-547.78586)<.001);
        M.bMap=true;
        Frame();
        assert(!M.Lit && !M.Audio && !V.Ready && M.YardFence==Fence);
        M.bMap=false;
        M.Chapters.Book.Page=20;
        M.User.Pawn=M.Walker=&M.Player;
        M.Player.Location={21623.4008,55718.2241,90.};
        M.User.View.Yaw=FMath::RadiansToDegrees(.195392);
        Frame();
        assert(V.Foot && V.AtDoor && !V.AtGate);
        M.Player.Grounded=false;Frame();assert(!V.Foot && !V.AtDoor);
        M.Player.Grounded=true;
        M.Player.Location={21662.2309,55032.719,92.};
        M.User.View.Yaw=FMath::RadiansToDegrees(-1.375405);
        Frame();
        assert(V.AtGate && !V.AtDoor && !V.Blocked);
        V.Start(Step::Hold);
        V.T=1.;
        Frame();
        assert(M.YardGrip->Angle.Roll==-26.);
        V.Outcome=3;
        V.Start(Step::Swing);
        M.Player.Location=Point(Wicket,1.,90.);
        V.T=.2;
        Frame();
        assert(V.Blocked && M.YardLeaf->Angle.Yaw==0.);
        M.Player.Location={21662.2309,55032.719,92.};
        for (int I=0;I<=8*Hz/10;++I)
        {
            V.T=double(I)/Hz;
            Frame();
            assert(!V.Blocked && M.YardLeaf->Angle.Yaw==V.Angle() && M.YardGrip->Angle.Roll==V.Roll());
            ++Checks;
        }
        assert(M.YardLeaf->Angle.Yaw==-98. && M.YardGrip->Angle.Roll==0.);
        V.Start(Step::Lead);
        V.Along=8.;
        M.Player.Location=Point(PosadkaSmoke::Outside,-1.,91.);
        Frame();
        assert(V.Walking && V.AtExit && M.Source.Y<541.);
        M.Chapters.Book.Page=21;V={};
        Frame();
        assert(!V.Ready && M.Lit && M.YardLeaf->Angle.Yaw==-98.);
        M.Car->Location=Point(Wicket,142.,11.);
        Frame();
        assert(W.Live()==1);
        M.Walker=nullptr;M.User.Pawn=M.Car;
        Frame();
        assert(!M.Lit && !M.Audio && !M.YardFence && !W.Live());
        M.ClearSmokeWorld();
    }
    std::fprintf(stderr,"Yard: 33 arrivals, 30 retries, %d gate and grip poses, exit and cleanup OK\n",Checks);
}
