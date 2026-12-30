// Exercise both sides of the handover while an ambient gesture is in flight.
void CheckIdle()
{
    using namespace PosadkaReunion;
    int Cases=0;
    for (int Hz:{30,60,120}) for (bool Reverse:{false,true}) for (bool Free:{false,true})
    for (bool Wet:{false,true}) for (int Reason=0;Reason<=11;++Reason)
    {
        APosadkaMode M;
        M.bFreeDuo=Free;
        M.bStory=!Free;
        if (Reverse) M.Story.Lead=M.Story.Partner();
        M.Level.Hidden=true;
        M.Weather.Rain.Wet=Wet ? .5:0.;
        auto& P=M.Downtime.Town.Points[0];
        P.Valid=true;P.X=5300.;P.Y=0.;
        // Inside the club radius by the waiting man's position only.
        M.A.Here.X=1600.;
        M.B.Here.X=1900.;
        M.Downtime.Seed(Free ? 18:687);
        M.B.Ground=Reason!=9;
        M.B.Follow=Reason==10;
        const float Dt=1.f/Hz;
        const auto Before=M.Story.Encode();
        FMinimalViewInfo View;
        const int Delay=Reason==1 ? 0:90;
        const auto& Action=M.Downtime.LastAction();
        int Started=0;
        for (int I=1;I<=135*Hz;++I)
        {
            M.TickReunion(Dt,false);
            assert(!M.A.MomentCamera(View) && !M.B.MomentCamera(View));
            assert(M.User.Pawn==&M.A && M.A.Hero->ActiveBeat()<0 && !M.Reunion.Now().Active());
            if (Action.Playing())
            {
                assert(Action.Start.Near==Place::Club && Action.Start.Rain==Wet && Action.Start.Utug!=Reverse);
                assert(M.B.Hero->ActiveBeat()==Action.Beat && M.B.Hero->Pose->bFirst);
                if (Action.Elapsed<Dt*.5) ++Started;
                if (I>=Delay*Hz && Action.Elapsed>=1.1) break;
            }
            else assert(M.B.Hero->ActiveBeat()<0);
        }
        ++Cases;
        assert(M.A.Model.Looks==0 && M.B.Model.Looks==0);
        assert(M.Story.Encode()==Before && !M.A.bMomentVisible && !M.B.bMomentVisible);
        if (Reason==9 || Reason==10) {assert(!Started && Action.Beat<0);continue;}
        assert(Action.Playing() && Started>=(Delay ? 3:1));
        const int Beat=Action.Beat;
        const float Time=M.B.Hero->Pose->MomentTime;
        if (Reason==11)
        {
            M.ToggleCompanion();
            assert(!Action.Playing() && Action.Beat<0 && M.B.Hero->ActiveBeat()<0);
            M.B.Follow=false;
            M.Pass();
            assert(M.Reunion.Now().Active() && M.Reunion.Now().Entry==0.);
            continue;
        }
        if (Reason>=3)
        {
            if (Reason==3) M.B.Follow=true;
            if (Reason==4) M.B.Motion.X=70;
            if (Reason==5) M.bMap=true;
            if (Reason==6) M.Pursuit.Stars=1;
            if (Reason==7) M.Story.Mode=PosadkaStory::Phase::Brake;
            if (Reason==8) M.User.Pawn=M.Car;
            M.TickReunion(Dt,false);
            assert(!Action.Playing() && Action.Beat<0 && M.B.Hero->ActiveBeat()<0);
            continue;
        }
        M.Level.Hidden=Reason==2;
        M.Weather.Rain.Wet=Wet ? 0.:.5;
        M.Pass();
        assert(!Action.Playing() && M.User.Pawn==&M.B && M.B.Here.X==1900. && M.A.Here.X==1600.);
        const auto& Shot=M.Reunion.Now();
        if (Reason==1)
        {
            assert(!Shot.Active() && !M.B.MomentCamera(View) && M.B.Hero->ActiveBeat()<0);
            continue;
        }
        assert(Shot.Active() && Shot.Beat==Beat && Shot.Utug!=Reverse && Shot.Pair==(Reason==0));
        assert(M.B.Hero->ActiveBeat()==Beat && M.B.Hero->Pose->MomentTime==Time && M.B.MomentCamera(View));
        assert(M.A.Model.Looks==int(Shot.Pair) && M.B.Model.Looks==int(Shot.Pair));
        if (Shot.Pair) assert(M.B.Model.Pose->TalkTime==0 && M.A.Model.Pose->TalkTime==0);
        const double Duration=Shot.Duration();
        for (int I=1;I<=6*Hz && Shot.Active();++I)
        {
            M.TickReunion(Dt,false);
            if (Shot.Active())
            {
                assert(M.B.MomentCamera(View));
                if (Shot.Pair) assert(M.B.Model.Pose->TalkTime==float(Shot.Seconds) && M.A.Model.Pose->TalkTime==M.B.Model.Pose->TalkTime);
                else assert(M.A.Model.Looks==0 && M.B.Model.Looks==0);
                assert(std::abs(M.B.Hero->Pose->MomentTime-Time-I*Dt)<.00001);
                assert(Shot.Reply()==(Reason==0 && I>=3*Hz));
            }
            else assert(std::abs(I*Dt-Duration)<Dt+.00001);
        }
        assert(!Shot.Active() && M.B.Hero->ActiveBeat()<0 && M.A.Hero->ActiveBeat()<0);
    }
    std::printf("%d waiting actor runs: clock, eyes, weather, place, follow, floor and interruption OK\n",Cases);
}
