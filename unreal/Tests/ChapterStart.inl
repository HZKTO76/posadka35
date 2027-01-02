// Player route through the prologue. Keep TickSession's input priority:
// a key that completed a chapter must not also switch the driver in TickDuo.
void CheckChapterStart(const fs::path& Root)
{
    const auto Old=FPaths::Root;
    int Count=0;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Hit:{false,true})
        for (int Fault:{0,1,2,3})
    {
        FPaths::Root=(Root/("prologue-"+std::to_string(++Count))).string();
        APosadkaMode M;
        M.BeginChapters();
        auto& Book=M.Chapters.Book;
        auto Step=[&](K Key)
        {
            M.User.Key=Key;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=K::None;
            assert(M.Car->Pilot->HasRole(M.Story.Lead==Hero::Utyug));
        };
        assert(!Book.Page && M.Story.Lead==Hero::Tsarev && M.ChapterWarning.IsEmpty());
        Step(K::E);
        assert(!M.bCafeMenu);
        M.Steady=false;
        Step(K::Tab);
        assert(M.Story.Lead==Hero::Tsarev);
        M.Steady=true;
        Step(K::Tab);
        assert(M.Story.Lead==Hero::Utyug);
        M.Car->At.X=4500.1;
        Step(K::E);
        assert(!M.bCafeMenu);
        M.Car->At.X=4500.;
        Step(K::E);
        assert(M.bCafeMenu);
        Step(Pick==1?K::One:Pick==2?K::Two:K::Three);
        assert(M.Cafe.Open && M.Lives==1);
        M.ActorReady=Fault==0;
        for (int I=0;I<10*Hz;++I)
            Step(Hit && I==Hz*5/2 ? K::E:K::None);
        assert(!M.Cafe.Open && !M.Lives);
        const int Actual=Hit ? Pick:2;
        if (Fault)
        {
            assert(!Book.Page && M.CafeHandoff==Actual && M.Story.Lead==Hero::Utyug);
            Step(K::Tab);
            assert(!Book.Page && !fs::exists(ChapterFile().c_str()));
            M.ActorReady=true;
            if (Fault==2 || Fault==3)
            {
                if (Fault==3) M.Pursuit.Stars=1;
                Step(Fault==2 ? K::BackSpace:K::Tab);
                assert(!M.CafeHandoff && !Book.Page && M.Story.Lead==Hero::Utyug);
                assert(!fs::exists(ChapterFile().c_str()));
                continue;
            }
            Step(K::Tab);
        }
        assert(Book.Page==1 && Book.Choice[0]==Actual && !M.CafeHandoff);
        assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
        Step(K::Tab);
        assert(M.Story.Lead==Hero::Tsarev);
        APosadkaMode Again;
        Again.BeginChapters();
        assert(Again.ChapterWarning.IsEmpty() && Again.Chapters.Book.Encode()==Book.Encode());
        assert(Again.Story.Lead==Hero::Tsarev && !Again.CafeHandoff);
        Step(K::E);
        assert(M.Debt.Active());
        Step(K::BackSpace);
        assert(!M.Debt.Active());
        // A packaged test may run on a PC with an existing campaign.
        APosadkaMode Probe;
        Probe.bChapterProbe=true;
        Probe.BeginChapters();
        assert(Probe.ChapterDisk.empty() && Probe.ChapterWarning.IsEmpty() && !Probe.Chapters.Book.Page);
        assert(Probe.Chapters.Book.Record(Actual==1?2:1,true));
        Probe.SaveChapters();
        assert(Probe.ChapterWarning.IsEmpty() && Probe.ChapterDisk.empty());
        std::string After;
        assert(ReadChapters(After) && After==Again.ChapterDisk);
    }
    // Real packaged launch flow, simulated actors and viewport.
    FPaths::Root=(Root/"prologue-1").string();
    std::string Prior;
    assert(ReadChapters(Prior) && !Prior.empty());
    for (int Fault=0;Fault<=76;++Fault)
    {
        APosadkaMode M;
        M.bChapterProbe=M.bLeadPending=true;
        M.BeginChapters();
        M.Stage=Fault!=1;
        M.Steady=Fault!=2;
        M.StoryPoints.Valid=Fault!=3;
        if (Fault==4) M.bStory=true;
        int Calls=0;
        do
        {
            ++Calls;
            if (Calls==180 && Fault==5) M.Guest.Partner=false;
            if (Calls==470 && Fault==6) M.User.View=M.Car;
            if (Calls==600 && Fault==7) M.ActorReady=false;
            if (Calls==100 && Fault==8) M.Guest.Outfit=0;
            if (Calls==500 && Fault==9) M.CafeAuthor.Outfit=0;
            if (Calls==1 && Fault==10) M.Car->Pilot=nullptr;
            if (Calls==600 && Fault==11) M.Car->HidePilot=true;
            if (Calls==601 && Fault==12) M.Stage=false;
            if (Calls==630 && Fault==13) M.Guest.Outfit=0;
            if (Calls==680 && Fault==14) M.User.View=M.Car;
            if (Calls==820 && Fault==15) M.FirstCut=5;
            if (Calls==880 && Fault==16) M.CafeAuthor.Visible=false;
            if (Calls==1500 && Fault==17) M.Remix.Sampled=false;
            if (Calls==1560 && Fault==18) M.Car->HidePilot=true;
            if (Calls==1560 && Fault==19) M.Camera=false;
            if (Calls==1561 && Fault==20) M.Stage=false;
            if (Calls==1639 && Fault==21) M.Camera=false;
            if (Calls==1642 && Fault==22) M.Motel.Studio.NextChannel=PosadkaStudio::Phase::Idle;
            if (Calls==1666 && Fault==23) M.Motel.Studio.TransferStart=-1.;
            if (Calls==1667 && Fault==24) M.Motel.Studio.Friend=false;
            if (Calls==1716 && Fault==25) M.Car->HidePilot=true;
            if (Calls==1717 && Fault==26) M.Stage=false;
            if (Calls==1782 && Fault==27) M.Camera=false;
            if (Calls==1888 && Fault==28) M.Motel.Fund.Pick=1;
            if (Calls==1900 && Fault==29) M.Motel.Fund.Seen=2;
            if (Calls==1996 && Fault==30) M.Motel.Fund.T=6.;
            if (Calls==2076 && Fault==31) M.Car->HidePilot=true;
            if (Calls==2077 && Fault==32) M.ActorReady=false;
            if (Calls==2077 && Fault==33) M.Stage=false;
            if (Calls==2084 && Fault==34) M.Motel.Courtesy.Pick=2;
            if (Calls==2121 && Fault==35) M.Camera=false;
            if (Calls==2294 && Fault==36) M.Motel.Courtesy.T=8.;
            if (Calls==2442 && Fault==37) M.Auto.DriverSeat.Partner=false;
            if (Calls==2556 && Fault==38) M.ActorReady=false;
            if (Calls==2557 && Fault==39) M.Stage=false;
            if (Calls==2567 && Fault==40) M.Motel.Suite.Pick=2;
            if (Calls==2579 && Fault==41) M.Motel.Suite.T=.91;
            if (Calls==2662 && Fault==42) M.Camera=false;
            if (Calls==2780 && Fault==43) M.Auto.DriverSeat.Partner=true;
            if (Calls==2856 && Fault==44) M.Motel.Suite.Reply=2;
            if (Calls==2901 && Fault==45) M.Motel.Suite.Cut(PosadkaSuite::Phase::Review);
            if (Calls==2988 && Fault==46) M.Car->HidePilot=true;
            if (Calls>2988 && Calls<=4141)
            {
                using P=PosadkaApron::Phase;
                auto& V=M.Motel.Apron;
                const int Frame=Calls-2989;
                assert(M.ApronProbeFrame==Frame);
                if (Frame==0 && Fault==47) M.Stage=false;
                if (Frame==13 && Fault==48) V.T=.8;
                if (Frame==48 && Fault==49) M.Camera=false;
                if (Frame==71 && Fault==50) V.Mute=2;
                if (Frame==72 && Fault==51) V.RunoutSeconds=0.;
                if (Frame==220 && Fault==52) V.Mute=2;
                if (Frame==340 && Fault==53) M.Auto.DriverSeat.Partner=true;
                if (Frame==504 && Fault==54) V.Mechanic=false;
                if (Frame==517 && Fault==55) V.Side=2;
                if (Frame==577 && Fault==56) V.Guided=false;
                if (Frame==591 && Fault==57) V.City=false;
                if (Frame==721 && Fault==58) V.Cut(P::Choose);
                if (Frame==865 && Fault==59) V.Heard=true;
                if (Frame==1152 && Fault==60) M.Car->HidePilot=true;
                if (!Fault && Frame==1152)
                    assert((M.ApronCues==std::vector<P>{P::Signal,P::Cut,P::Turn,P::Call}));
            }
            if (Calls>4141)
            {
                using P=PosadkaLot::Phase;
                auto& V=M.Motel.Lot;
                const int Frame=Calls-4142;
                assert(M.LotProbeFrame==Frame);
                if (Frame==0 && Fault==61) M.Stage=false;
                if (Frame==12 && Fault==62) M.LotFriend.Partner=false;
                if (Frame==168 && Fault==63) M.LotWriter.Partner=true;
                if (Frame==336 && Fault==64) V.T=8.;
                if (Frame==504 && Fault==65) V.Entered=false;
                if (Frame==564 && Fault==66) M.Camera=false;
                if (Frame==576 && Fault==67) V.Muted=true;
                if (Frame==577 && Fault==68) V.Hit=1.1;
                if (Frame==622 && Fault==69) V.Repeated=true;
                if (Frame==672 && Fault==70) V.Muted=false;
                if (Frame==839 && Fault==71) V.Clock+=.5;
                if (Frame==840 && Fault==72) V.Cut(P::Choice);
                if (Frame==961 && Fault==73) M.Auto.DriverSeat.Partner=true;
                if (Frame==1008 && Fault==74) V.Done=true;
                if (Frame==1100 && Fault==75) V.Pick=1;
                if (Frame==1175 && Fault==76) M.Car->HidePilot=true;
                if (!Fault && Frame==1175)
                    assert((M.LotCues==std::vector<P>{P::Entry,P::Buzz,P::Reveal}));
            }
            assert(Calls<=5317);
        } while (!M.TickChapterProbe());
        std::string After;
        assert(ReadChapters(After) && After==Prior);
        assert(M.Error.IsEmpty()==(Fault==0) && M.ApronCues.empty() && !M.ApronOrder.Active());
        assert(M.LotCues.empty() && !M.LotOrder.Active());
        assert(!M.Lives && !M.Cafe.Open && !M.Motel.Active() && M.Car->Ticking && M.ChapterDisk.empty());
        if (!Fault)
            assert(Calls==5317 && M.LotProbeFrame==1176 && M.ApronProbeFrame==1153 && M.SuiteProbeFrame==432 && M.CourtesyProbeFrame==480 && M.AdvanceProbeFrame==360 && M.StudioProbeFrame==156 && M.ChapterProbeCuts==63 && M.EncoreProbeCuts==127 && M.Chapters.Book.Page==1 &&
                   M.Car->Pilot->HasRole(false) && M.User.View==M.Car);
        else if (Fault>=11) assert(M.Chapters.Book.Page==1 && !M.Remix.Open() && !M.FirstRoom);
        else assert(!M.Chapters.Book.Page);
    }
    FPaths::Root=Old;
    std::puts("Packaged probe mock: 6 cafe and 7 garage shots, studio handoff, pawn receipt, guard rescue, hotel knocks, apron signal and call (1153 frames), room 405 phone and confession (1176 frames), 76 failures, no profile writes");
    std::printf("Prologue: %d runs, 30/60/120 Hz, driver, QTE, failed handover, replay, saves OK\n",Count);
}
