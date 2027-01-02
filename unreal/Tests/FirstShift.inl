// No reader shortcuts. The fixture supplies positions, actors and pressed keys.
// Story roles, routes, choices, timings and the journal come from TickChapters.
void CheckFirstShift(const fs::path& Root,int StopPage)
{
    using Stop=PosadkaCafe::Stop;
    const auto Old=FPaths::Root;
    int Runs=0,Reloads=0,Conflicts=0;
    fs::create_directories(Root);
    const bool Concert=StopPage>=15;
    const char* Report=nullptr;
    const char* Profile=nullptr;
    switch (StopPage)
    {
    case 10: Report="first-shift.csv";Profile="first-shift-";break;
    case 15: Report="two-mics.csv";Profile="mics-shift-";break;
    case 19: Report="bus-route.csv";Profile="bus-shift-";break;
    case 23: Report="clinic-journey.csv";Profile="clinic-shift-";break;
    case 28: Report="motel-journey.csv";Profile="motel-shift-";break;
    case 55: Report="advance-trip.csv";Profile="advance-shift-";break;
    case 60: Report="bank-trip.csv";Profile="bank-shift-";break;
    case 64: Report="hotel-trip.csv";Profile="hotel-shift-";break;
    case 85: Report="wharf-trip.csv";Profile="wharf-shift-";break;
    case 81: Report="signal-trip.csv";Profile="signal-shift-";break;
    case 77: Report="silence-trip.csv";Profile="silence-shift-";break;
    case 74: Report="airfield-trip.csv";Profile="airfield-shift-";break;
    case 69: Report="cinema-trip.csv";Profile="cinema-shift-";break;
    case 52: Report="studio-trip.csv";Profile="studio-shift-";break;
    case 49: Report="openair-trip.csv";Profile="openair-shift-";break;
    case 46: Report="latch-trip.csv";Profile="latch-shift-";break;
    case 43: Report="letter-trip.csv";Profile="letter-shift-";break;
    case 40: Report="warm-trip.csv";Profile="warm-shift-";break;
    case 37: Report="spot-trip.csv";Profile="spot-shift-";break;
    case 34: Report="home-route.csv";Profile="return-shift-";break;
    case 31: Report="dawn-journey.csv";Profile="dawn-shift-";break;
    default: assert(false);return;
    }
    std::ofstream Stops(Root/Report);
    Stops<<"route,hz,page,point,driver,x_m,y_m,poi_distance_m,reader,decisions\n";
    Stops<<std::fixed<<std::setprecision(3);
    for (int Path:{0,1,2})
    {
        std::string Reference,After;
        const bool Receipt=Path==0,Kasper=Path!=1;
        for (int Hz:{30,60,120})
        {
            FPaths::Root=(Root/(Profile+std::to_string(++Runs))).string();
            APosadkaMode M;
            M.BeginChapters();
            const auto& B=M.Chapters.Book;
            assert(!B.Page && M.ChapterDisk.empty() && M.Story.Lead==Hero::Tsarev);
            // Metres from FirstJobs/debt-stops, Freight/freight-stops,
            // Ditch/ditch-stops, Gates/gate-stops and Kubena/stops. The
            // vehicle pose is sampled at stops, no road physics between them.
            const auto StopAt=[&](double X,double Y,double ParkX,double ParkY)
            {
                M.StoryPoints.Here={100.*X,100.*Y};
                M.Car->At={100.*ParkX,100.*ParkY};
            };
            const auto Step=[&](K Key)
            {
                M.User.Key=Key;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=K::None;
                assert(!M.Chapters.Open && M.ChapterWarning.IsEmpty());
                assert(M.Car->Pilot->HasRole(M.Story.Lead==Hero::Utyug));
            };
            const auto RejectChords=[&]()
            {
                const auto Saved=M.ChapterDisk;
                const auto Page=B.Page;
                constexpr K Buttons[]={K::One,K::Two,K::Three,K::E};
                for (K Key:Buttons) for (K Extra:Buttons)
                    if (Key!=Extra)
                    {
                        M.User.Chord=Extra;
                        Step(Key);
                        M.User.Chord=K::None;
                        assert(B.Page==Page && M.ChapterDisk==Saved);
                        ++Conflicts;
                    }
            };
            const auto Check=[&](int Page,std::string_view Point)
            {
                assert(B.Page==Page && M.ChapterPoint() && Point==M.ChapterPoint());
                if (Point=="гараж")
                {
                    if (Page==10) StopAt(63.17,-1469.35,PosadkaBox::EntryX,PosadkaBox::EntryY);
                    else StopAt(63.17,-1469.35,82.44,-1462.19);
                }
                else if (Point=="привокзал")
                    StopAt(400.19675,396.20748,Page==7 ? 385.54736:400.197,Page==7 ? 387.16769:396.207);
                else if (Point=="дк") StopAt(51.56,-644.661,51.56,-644.661);
                else if (Point=="стадион") StopAt(-434.995,-54.84,-434.995,-54.84);
                else if (Point=="азс") StopAt(-3.19,-1301.111,-3.19,-1301.111);
                else if (Point=="леспром") StopAt(-519.91313,284.49199,-509.65706,275.8977);
                else if (Point=="полиция")
                    StopAt(-302.01763,101.57116,Page==9 ? -301.51:-314.83464,Page==9 ? 99.38:97.67556);
                else if (Point=="продукты") StopAt(28.18106,47.19876,31.64574,10.63725);
                else if (Point=="запчасти") StopAt(-182.15,69.43,-169.11,71.91);
                else if (Point=="площадь") StopAt(-228.81,-60.27,-228.81,-60.27);
                else assert(false);
                const double Metres=M.ChapterDistance();
                assert(Metres>=0. && Metres<=(M.CafeRoad.Active() ? 35.:45.));
                Stops<<Path<<','<<Hz<<','<<Page<<','<<Point<<','
                    <<(M.Story.Lead==Hero::Utyug ? "Утюг":"Царёв")<<','
                    <<M.Car->At.X*.01<<','<<M.Car->At.Y*.01<<','<<Metres<<','<<M.Chapters.Open<<','<<B.Encode()<<'\n';
                APosadkaMode Copy;
                Copy.BeginChapters();
                assert(!Copy.Chapters.Open && Copy.ChapterWarning.IsEmpty());
                assert(Copy.ChapterDisk==M.ChapterDisk && Copy.Chapters.Book.Encode()==B.Encode());
                assert(Copy.ChapterPoint() && Point==Copy.ChapterPoint());
                assert(Copy.Gate.Handoff==M.Gate.Handoff && Copy.CafeRoad.Next==M.CafeRoad.Next);
                assert(Copy.Story.Lead==M.Story.Lead);
                ++Reloads;
            };

            StopAt(28.18106,47.19876,31.64574,10.63725);
            Step(K::Tab);
            Step(K::E);
            RejectChords();
            assert(M.bCafeMenu && !M.Cafe.Open);
            Step(Receipt ? K::Three:Kasper ? K::One:K::Two);
            for (int I=0;I<10*Hz;++I) Step(I==5*Hz/2 ? K::E:K::None);
            Check(1,"гараж");
            for (int Page:{1,2})
            {
                Step(K::Tab);
                assert(M.Story.Lead==Hero::Tsarev);
                Step(K::E);
                RejectChords();
                assert(M.Debt.Now==PosadkaDebt::Phase::Offer);
                if (Kasper)
                {
                    Step(K::Three);
                    for (int I=0;I<6*Hz;++I)
                        Step(M.Debt.Window()>=0 ? K::E:K::None);
                    if (Page==2)
                    {
                        assert(M.Debt.Original);
                        // The original receipt precedes the train horn.
                        Step(M.Debt.Receipt(1)<M.Debt.Receipt(2) ? K::One:K::Two);
                    }
                    assert(M.Debt.Now==PosadkaDebt::Phase::Ready);
                    Step(K::E);
                }
                else Step(K::Two);
                Check(Page+1,"привокзал");
                assert(B.Choice[Page]==(Kasper ? 3:2));
            }

            Step(K::E);
            RejectChords();
            assert(M.Freight.Offer && !M.Freight.Moving());
            Step(Receipt ? K::One:K::Two);
            Check(3,Receipt ? "дк":"стадион");
            Step(K::None);
            Check(3,"азс");
            Step(K::E);
            Check(4,"привокзал");
            Step(K::E);
            RejectChords();
            assert(M.Verse.Now==PosadkaVerse::Recording::State::Choose);
            Step(Kasper ? K::One:K::Two);
            assert(M.Verse.Live());
            for (int I=0;I<8*Hz;++I) Step(M.Verse.Window() ? K::E:K::None);
            Step(K::E);
            Check(5,"дк");
            assert(B.Extra(4)==Kasper);

            auto& Ear=M.Ditch.Ear;
            Ear.Ready=true;
            const bool Main=B.First(3);
            const auto Site=PosadkaDitch::NearClub(Main);
            M.Car->At=Main ? FVector2D{4879.925,-69091.6062}:FVector2D{4993.9046,-74582.976};
            Ear.Locate(Site,.01*M.Car->At.X,.01*M.Car->At.Y,-1.550043);
            assert(Ear.M>7. && Ear.M<10.);
            if (Kasper) Step(K::Three);
            assert(M.Ditch.Called==Kasper);
            M.Walker=true;
            Ear.Standing=true;
            Ear.Locate(Site,Site.DoorX()+.01,Site.DoorY(),Site.Yaw);
            Step(K::E);
            assert(M.Ditch.Pull);
            for (int I=1;I<=4*Hz;++I)
            {
                M.User.HoldingE=I<2*Hz;
                Step(K::None);
            }
            assert(M.Ditch.Freed);
            RejectChords();
            Step(Kasper ? K::E:K::One);
            M.Walker=false;
            Check(6,"леспром");
            Step(K::E);
            RejectChords();
            assert(M.Gate.Menu==PosadkaGate::Desk::Pay);
            Step(Receipt ? K::Three:K::Two);
            if (Receipt) Step(K::Two);
            Check(7,"привокзал");
            assert(B.LotPaid()==Receipt);

            Step(K::E);
            assert(M.Gate.Boarding());
            RejectChords();
            assert(M.Gate.Menu==PosadkaGate::Desk::Ticket);
            Step(Kasper ? K::Three:K::Two);
            Check(8,"полиция");
            Step(K::E);
            assert(M.Gate.Scene.Open && M.Gate.Scene.Lie==!Kasper);
            for (int I=0;I<10*Hz;++I) Step(Kasper && I==3*Hz ? K::E:K::None);
            assert(M.Gate.Handoff==(Kasper ? 3:2));
            Check(8,"полиция");
            Step(K::Tab);
            Check(9,"продукты");
            assert(M.Story.Lead==Hero::Utyug);
            Step(K::E);
            assert(M.Cafe.Open && M.Cafe.Return && M.Cafe.Help==Kasper);
            for (int I=0;I<10*Hz;++I) Step(I==5*Hz/2 ? K::E:K::None);
            // With cash, Kasper can pick up the advance only if we helped him.
            assert(M.CafeRoad.Next==(Receipt || Kasper ? Stop::Lot:Stop::Advance));
            if (M.CafeRoad.Next==Stop::Advance)
            {
                Step(K::Tab);
                Check(9,"запчасти");
                Step(K::E);
                Step(K::Tab);
            }
            Check(9,"полиция");
            Step(K::E);
            M.User.HoldingE=true;
            for (int I=0;I<6*Hz/5;++I) Step(K::None);
            assert(M.Starter.Window());
            M.User.HoldingE=false;
            Step(K::None);
            assert(M.Fires==1 && M.CafeRoad.Next==Stop::Square);
            Step(K::Tab);
            Check(9,"площадь");
            Step(K::E);
            Check(10,"гараж");
            assert(!M.CafeRoad.Active() && M.Story.Lead==Hero::Tsarev);
            if (Hz==30) Reference=M.ChapterDisk;
            else assert(M.ChapterDisk==Reference);
            M.BoxRun.Ready=true;
            if (Concert) M.Here.B=-.68;
            Step(K::E);
            assert(M.BoxRun.Running() && M.Spotters && B.Page==10);
            if (!Concert) continue;
            M.Steady=false;
            for (int I=1;I<=12*Hz;++I)
            {
                const double S=2.*I/Hz;
                M.Here={S,1.36*PosadkaBox::Smooth((S-10.)/5.)-.68,1.,0.,7.2,108.};
                Step(K::None);
            }
            M.Steady=true;
            M.Here.Kmh=0.;
            Step(K::E);
            Check(11,"гараж");
            Step(K::E);
            RejectChords();
            if (Kasper)
            {
                Step(K::Three);
                assert(M.CheckSet.Active);
                for (int I=0;I<10*Hz;++I) Step(M.CheckSet.Window() ? K::E:K::None);
                assert(M.CheckSet.Success());
                Step(K::E);
            }
            else Step(K::Two);
            Check(12,"гараж");
            Step(K::E);
            RejectChords();
            Step(Receipt ? K::Three:Kasper ? K::One:K::Two);
            for (int I=0;I<16*Hz;++I) Step(I==8*Hz ? K::E:K::None);
            assert(M.GarageTake.Now==PosadkaChapters::GarageTake::Part::Review);
            RejectChords();
            Step(K::E);
            Check(13,"дк");
            assert(B.TwoMics()==Kasper && B.Extra(12)==Receipt);
            if (Kasper) Step(K::Tab);
            Step(K::E);
            RejectChords();
            Step(Receipt ? K::Three:K::One);
            assert(M.RowScene.Live() && M.RowScene.Scene.Refusal==!Kasper);
            for (int I=0;I<12*Hz;++I) Step(I==6*Hz ? K::E:K::None);
            Step(K::E);
            if (Kasper) Step(K::Tab);
            Check(14,"дк");
            Step(K::E);
            Step(Receipt ? K::Three:Kasper ? K::One:K::Two);
            for (int I=0;I<10*Hz;++I) Step(I==6*Hz ? K::E:K::None);
            Step(K::E);
            assert(B.Page==15 && B.Extra(14)==Receipt && M.Story.Lead==Hero::Tsarev);
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.ChapterDisk==M.ChapterDisk && Copy.Chapters.Book.Encode()==B.Encode());
            ++Reloads;
            Stops<<Path<<','<<Hz<<",15,дк,Царёв,51.560,-644.661,,0,"<<B.Encode()<<'\n';
            if (StopPage>=19) ToHospital(M,Hz,Path,Reloads,Stops,Step);
            if (StopPage>=23) ToMotel(M,Hz,Path,Reloads,Stops,Step);
            if (StopPage>=28) ThroughMotel(M,Hz,Path,Reloads,Stops,Step);
            if (StopPage>=31) ThroughDawn(M,Hz,Path,Reloads,Stops,Step);
            if (StopPage>=34) ThroughCheckout(M,Hz,Path,Reloads,Stops,Step);
            if (StopPage>=37) ThroughSpot(M,Hz,Path,Reloads,Stops,Step,StopPage);
            if (Hz==30) After=M.ChapterDisk;
            else assert(M.ChapterDisk==After);
        }
    }
    FPaths::Root=Old;
    Stops.close();
    assert(Stops);
    std::printf("Early choices: %d conflicting inputs ignored across %d decisions per run\n",Conflicts,Concert ? 12:8);
    std::printf("First shift: %d continuous runs from prologue into #%d, %d journal reloads, same choices at 30/60/120 Hz\n",Runs,StopPage,Reloads);
}

// Real-time route progress under the map must never consume dialog keys.
void CheckShiftMap(const fs::path& Root)
{
    const auto Old=FPaths::Root;
    using Leg=PosadkaFreight::Trip::Leg;
    int Runs=0;
    for (int Hz:{30,60,120})
    {
        for (bool OpenMap:{false,true})
        {
            FPaths::Root=(Root/("bus-map-"+std::to_string(++Runs))).string();
            APosadkaMode M;
            for (int I=0;I<7;++I) assert(M.Chapters.Book.Record(1,true));
            M.SaveChapters();
            M.StoryPoints.Here={40000.,38900.};
            M.Car->At={10000.,38900.};
            const auto Step=[&]()
            {
                if (OpenMap) M.TickChapterMap(1.f/Hz);
                else M.Key(K::None,Hz);
            };
            M.User.Key=K::E;
            M.User.Chord=K::Three;
            Step();
            assert(M.Gate.Travel==0.);
            M.Car->At={38555.,38717.};
            for (int I=1;I<55*Hz;++I) Step();
            assert(M.Gate.Boarding() && !M.Gate.Missed);
            Step();
            assert(M.Gate.Missed && M.Gate.Travel==55. && !M.Gate.Boarding());
            assert(M.Gate.Menu==PosadkaGate::Desk::Closed && M.Chapters.Book.Page==7);
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.Gate.Missed && Copy.Chapters.Book.Page==7);
            Copy.Key(K::E);
            Copy.Key(K::Three);
            assert(Copy.Chapters.Book.Page==7);
            Copy.Key(K::Two);
            assert(Copy.Chapters.Book.Page==8);
        }
        for (int Route:{1,2})
        {
            FPaths::Root=(Root/("freight-map-"+std::to_string(++Runs))).string();
            APosadkaMode M;
            auto& F=M.Freight;
            auto& Book=M.Chapters.Book;
            for (int I=0;I<3;++I) assert(Book.Record(1,true));
            M.Key(K::E);
            M.Key(Route==1 ? K::One:K::Two);
            assert(F.Next==Leg::Half);
            M.User.Key=K::E;
            M.User.Chord=K::BackSpace;
            M.Car->At.X=4500.;
            M.Pursuit.Stars=1;
            M.TickChapterMap(1.f/Hz);
            assert(F.Next==Leg::Half);
            M.Pursuit.Stars=0;
            M.Car->At.X=4500.1;
            for (int I=0;I<Hz;++I) M.TickChapterMap(1.f/Hz);
            assert(F.Next==Leg::Half && F.Talk==0.);
            M.Car->At.X=4500.;
            M.User.Chord=K::None;
            M.Key(K::M,Hz);
            assert(F.Next==Leg::Pump && !F.Bumped);
            APosadkaMode Pump;
            Pump.BeginChapters();
            assert(Pump.Freight.Next==Leg::Pump && Pump.Freight.Route==Route);
            F.Crate.Loose=true;
            M.User.Key=K::E;
            for (int I=0;I<Hz;++I) M.TickChapterMap(1.f/Hz);
            assert(Book.Page==3 && F.Crate.Loose && F.Bumped);
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.Freight.Crate.Loose && Copy.Freight.Bumped);
            Copy.Key(K::E);
            assert(!Copy.Freight.Crate.Loose && Copy.Chapters.Book.Page==3);
            Copy.User.Key=K::E;
            Copy.TickChapterMap(1.f/Hz);
            assert(Copy.Chapters.Book.Page==3);
            Copy.Key(K::E);
            assert(Copy.Chapters.Book.Page==4 && Copy.Chapters.Book.DemoDamaged);
        }
    }
    FPaths::Root=Old;
    std::printf("Shift map: %d runs, bus leaves at 55 s, both cargo routes, no hidden confirmations\n",Runs);
}
