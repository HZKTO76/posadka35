// Tab swaps possession before TickReunion. A replies, B takes the first line.
// Check the actual UE-facing call site with two different local yaw frames.
void CheckGaze()
{
    int Cases=0;
    for (int Hz:{30,60,120}) for (bool Reverse:{false,true})
    for (int Side:{-1,1}) for (int Rise:{-13,13})
    {
        APosadkaMode M;
        if (Reverse) M.Story.Lead=M.Story.Partner();
        M.A.Here={310.,-125.,89.};
        M.B.Here=M.A.Here+FVector(100.*Side,240.,double(Rise));
        M.A.Facing={0,1,0};
        M.B.Facing={-1,0,0};
        const float Dt=1.f/Hz;
        M.Level.Hidden=true;
        for (int I=0;I<90*Hz;++I) M.TickReunion(Dt,false);
        const auto& A=M.A.Model;
        const auto& B=M.B.Model;
        assert(A.Looks==0 && B.Looks==0);
        M.Level.Hidden=false;
        M.Pass();
        const auto& Shot=M.Reunion.Now();
        assert(Shot.Pair && Shot.Utug!=Reverse && !A.Pose->bFirst && B.Pose->bFirst);
        // The 100/240/260 triangle gives a signed pitch of atan(±1/20).
        const double Turn=Side*std::atan(5./12.);
        const double Elevation=std::atan(Rise/260.);
        for (int I=0;I<6*Hz;++I)
        {
            assert(Shot.Active() && A.Looks==I+1 && B.Looks==I+1);
            assert(A.Pose->TalkTime==float(Shot.Seconds) && B.Pose->TalkTime==A.Pose->TalkTime);
            assert(std::abs(A.Pose->TalkPitch-Elevation)<1.e-6 && std::abs(B.Pose->TalkPitch+Elevation)<1.e-6);
            assert(std::abs(A.Pose->TalkYaw+Turn)<1.e-6);
            const double Expected=I<3*Hz ? std::acos(0.)-Turn:-Turn;
            assert(std::abs(B.Pose->TalkYaw-Expected)<1.e-6);
            // B turns to listen. A new target direction must reach the pose.
            if (I+1==3*Hz) M.B.Facing={0,-1,0};
            M.TickReunion(Dt,false);
        }
        assert(!Shot.Active() && A.Looks==6*Hz && B.Looks==6*Hz);
        ++Cases;
    }
    // A large vertical step alone can satisfy the minimum 3D gap.
    // With little horizontal separation the yaw is ill-conditioned.
    for (int Run:{0,45,46})
    {
        APosadkaMode M;
        M.B.Here=M.A.Here+FVector(double(Run),0.,110.);
        M.Level.Hidden=true;
        for (int I=0;I<90*30;++I) M.TickReunion(1.f/30,false);
        M.Level.Hidden=false;
        M.Pass();
        assert(M.Reunion.Now().Pair);
        assert(M.A.Model.Looks==(Run>45) && M.B.Model.Looks==(Run>45));
        ++Cases;
    }
    std::printf("%d partner gaze runs: local yaw, pitch, timing and vertical separation OK\n",Cases);
}

// W interrupts a reply in progress. Keep the last target while the layer
// fades to zero, then clear it when the next solo action starts.
void CheckRelease(APosadkaMode& M,int Hz)
{
    const float Dt=1.f/Hz;
    for (auto* Who:{M.Walker,M.Companion})
    {
        auto& Hero=*Who->Hero;
        const auto& State=*Hero.Pose;
        assert(!State.bActing && State.Weight==1.f && std::abs(State.TalkTime-4.f)<1.e-5f);
        // A regular walk must discard the previous door-pull overlay.
        Hero.Advance(0.f,0,0,false,{},0,2.8f,true);
        assert(State.Latch==2.8f && State.bFreed);
        for (int I=1;I<=Hz/6+1;++I)
        {
            Hero.Advance(Dt,0,0,false,{},0);
            assert(State.Latch==-1.f && !State.bFreed);
            assert(std::abs(State.TalkTime-4.f)<1.e-5f);
            const float Expected=std::max(0.f,1.f-6.f*I*Dt);
            assert(std::abs(State.Weight-Expected)<1.e-5f);
        }
        assert(State.Weight==0.f);
        Who->PlayMoment((State.Moment+1)%6,true,0.f,nullptr);
        assert(State.bActing && State.Weight==1.f && State.TalkTime<0.f);
    }
}
