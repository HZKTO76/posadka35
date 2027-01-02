// №73–76. Сцена начинается у тех же ворот. Утюг принимает штурвал,
// затем передаёт управление Царёву. Трос и спасательный круг независимы.
void BackwaterRuns(const fs::path& Root)
{
    namespace X=PosadkaBackwater;
    using P=X::Phase;
    static_assert(X::Venue.X==PosadkaApron::Venue.X && X::Venue.Y==PosadkaApron::Venue.Y);
    static_assert(X::Radius==PosadkaApron::Radius);
    FPaths::Root=(Root/"backwater74").string();
    assert(fs::create_directories(Root/"backwater74"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){assert(N==1 || N==2);return N==1 ? K::One:K::Two;};
    std::ofstream Csv(Root/"backwater-runs.csv");
    Csv<<"hz,convoy,mechanic,strap,last_call,course,roll_deg,window_ms,brace_frame,pick74,ring,pick75,loads,slot_bytes\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Rings=0,Tows=0,Direct=0;
    for (bool Convoy:{false,true}) for (bool Help:{false,true})
    for (int Strap:{0,1,2}) for (bool Last:{false,true})
    {
        const int Course=Help ? 1:2,Start=Convoy ? 450:650;
        auto Airport=MidnightReview::Book(Convoy ? 4:1);
        assert(Airport.Record(Convoy ? 2:1,true));
        Airport.ShowNotice=Convoy ? (Last ? 1:2):0;
        assert(Airport.Record(Strap==2 ? 2:1,true));
        assert(Airport.Record(Help ? 1:2,true));
        Airport.TowStrap=Strap;
        const PosadkaApron::Order Earlier{true,Last ? 1:2,true,true,Convoy ? 2:1};
        const auto Prefix=Earlier.Save(Airport,"");
        assert(Prefix.starts_with("A73/"));
        auto Plane=Airport;
        assert(Plane.Record(Earlier.Pick,true));
        Plane.LastCall=Last;
        const auto Disk=Plane.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.BackwaterOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"B74/","B74/0000/","B74/1010/","B74/1001/","B74/1102/",
            "B74/1200/","B74/1120/","B74/1113/","B74/1a00/","B74/1000-"}) Reject(Part+Disk);
        Reject("B74/1000/"+Airport.Encode());
        Reject("B74/1111/"+Prefix);
        for (int Pick:{1,2}) for (int Hz:{30,60,120})
        {
            const bool Interrupted=Strap!=0;
            const int Beat=12*Hz/5,End=(145*Hz+99)/100,Before=Loads;
            auto Shore=Plane;
            assert(Shore.Record(Pick,true));
            const auto Saved=Shore.Encode();
            assert(Saved.size()==Disk.size()+1 && Saved[Saved.size()-2]=='0'+Pick);
            Store(Prefix);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Backwater;
            auto& O=M.BackwaterOrder;
            const auto Begin=[&]()
            {
                B={};O={};M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.ChapterRole());
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const bool Active=V.Active();
                const auto At=M.Auto.At;
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int N,K Held=K::None){for (int I=0;I<N;++I) Key(Held);};
            const auto Resume=[&](P Expected)
            {
                const auto Was=O;
                assert(!V.Active() && M.BackwaterCues.empty() && O.Valid(B));
                assert(Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Tsarev;Begin();
                assert(O==Was && !M.ApronOrder.Active() && M.Auto.DriverSeat.Partner);
                assert(B.Encode()==Disk && B.TowStrap==Strap && B.LastCall==Last);
                Key(K::E);assert(V.Now==Expected && !V.T);
                ++Loads;
            };
            Begin();assert(!M.Auto.DriverSeat.Partner && M.ApronOrder==Earlier);
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            Key(K::E);assert(M.Motel.Apron.Now==PosadkaApron::Phase::After);
            Wait(5*Beat);Key(K::E);
            assert(B.Page==74 && !M.ChapterRole() && Read()==Disk && B.Encode()==Disk);
            assert(!M.Motel.Apron.Active() && !M.ApronOrder.Active() && M.ApronCues.empty());
            const auto Starts=M.MotelStarts;
            HangarPairs(M,V,O,Key,Read);
            Key(K::E);Key(K::Tab,K::E);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=true;Key(K::Tab);
            assert(M.ChapterRole() && M.Auto.DriverSeat.Partner);
            if (Interrupted)
            {
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                Key(K::E,K::One);Key(K::E,K::R);
                assert(!V.Active() && M.MotelStarts==Starts && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bBackwaterMissing && !V.Active() && M.BackwaterCues.empty());
                Key(K::E);Wait(3*Beat-1);Key(K::M);
                assert(!V.Active() && !O.Active() && Read()==Disk);
            }
            Key(K::E);assert(V.Now==P::Entry && !M.bBackwaterMissing);
            assert(V.Convoy==Convoy && V.SafeSide()==Course && V.Mechanic==Help && V.LastCall==Last);
            Wait(3*Beat);assert(V.Now==P::Course && O.Entered && !O.Aimed);
            HangarPairs(M,V,O,Key,Read);
            if (Interrupted)
            {
                Key(K::One,K::Two);Key(K::E,K::One);Key(K::Three);
                assert(V.Now==P::Course);
                Key(Digit(3-Course));assert(V.Now==P::Turn && !V.Right());
                Wait(Beat);assert(V.Now==P::Course && !O.Aimed && !V.Roll);
                Key(Digit(Course));Wait(Beat-1);Key(K::BackSpace);
                assert(!O.Aimed);Resume(P::Course);
            }
            Key(Digit(Course));Wait(Beat);assert(V.Now==P::Approach && O.Aimed && V.Right());
            Wait(2*Beat);assert(V.Now==P::Level && !O.Levelled && !V.Aligned());
            if (Interrupted)
            {
                Key(K::E);assert(V.Now==P::Level);
                Wait(Hz,Digit(Course));assert(std::abs(V.Roll)==24.);
                Key(K::I);Resume(P::Approach);Wait(2*Beat);
                assert(V.Now==P::Level && std::abs(V.Roll)==15.);
                Wait(Hz,Digit(3-Course));assert(V.Aligned());
                M.Camera=false;Key(K::E);M.Camera=true;
                assert(!O.Levelled);Resume(P::Approach);Wait(2*Beat);
            }
            Wait(5*Hz/4,Digit(3-Course));
            const double Roll=V.Roll;
            assert(V.Now==P::Level && std::abs(Roll)<.21);
            Key(K::E);assert(V.Now==P::Final && O.Levelled && !O.Pick);
            if (Interrupted)
            {
                Wait(Beat+Hz-1);Key(K::E);assert(V.Braced && V.Now==P::Brace && !O.Pick);
                M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
                Resume(P::Final);assert(!V.Braced);
                Wait(Beat);assert(V.Now==P::Brace);Key(K::R);
                assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
                Wait(3*Beat);Key(Digit(Course));Wait(3*Beat);
                Wait(Hz,Digit(3-Course));Key(K::E);assert(V.Now==P::Final);
                // Сначала получаем другой исход. Tab возвращает к последнему предупреждению.
                Wait(Beat);Wait(Hz-1);Key(Pick==2 ? K::E:K::None);Wait(End-Hz+6*Beat);
                assert(V.Ready() && O.Pick==3-Pick && B.Encode()==Disk);
                Key(K::Tab);assert(V.Now==P::Final && !O.Pick && !V.Braced && M.ChapterRole());
            }
            Wait(Beat);
            assert(V.Now==P::Brace && std::abs(V.Start()*1000.-Start)<1.e-6);
            const int PreviousClicks=M.BeltClicks;
            int Frame=0;
            for (int I=1;I<=End;++I)
            {
                const bool Press=Pick==1 && (I==Hz/2 || I==7*Hz/10);
                Key(Press ? K::E:K::None);
                if (!Frame && V.Braced) Frame=I;
                if (I<End) assert(!O.Pick && V.Now==P::Brace && V.Window()==(1000*I>=Start*Hz));
            }
            assert(Frame==(Pick==1 ? (Convoy ? Hz/2:7*Hz/10):0));
            assert(V.Now==P::Splash && O.Pick==Pick && B.Encode()==Disk);
            assert(M.BeltClicks==PreviousClicks+(Pick==1));
            assert(Read()==O.Save(B,"") && Read().starts_with("B74/111"));
            if (Interrupted)
            {
                Wait(2*Beat-1);Key(K::BackSpace);Resume(P::Splash);
                Wait(6*Beat-1);Key(K::BackSpace);Resume(P::Splash);
            }
            Wait(2*Beat);assert(V.Now==P::After && !M.BackwaterCues.empty() && M.BackwaterCues.back()==P::After);
            assert(M.BeltClicks==PreviousClicks+(Pick==1));
            Wait(4*Beat);Key(K::E,K::Tab);
            assert(V.Ready() && B.Encode()==Disk && Read()==O.Save(B,""));
            HangarPairs(M,V,O,Key,Read);
            if (Interrupted && Hz==60)
            {
                const auto Current=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                M.SaveChapters();assert(Read()==Current);
                M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                Key(K::E);Wait(6*Beat);assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(B.Page==75 && B.Encode()==Saved && Read()==Saved && !M.ChapterRole());
            assert(!O.Active() && !V.Active() && M.BackwaterCues.empty() && M.ChapterWarning.IsEmpty());
            Key(K::Tab);assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            Key(K::I);assert(M.Chapters.Open && M.Chapters.NeedsRing()==(Pick==2));
            const bool Rope=Strap==2 || (Strap==1 && Help);
            const K Boat=Rope ? K::Two:K::Enter;
            if (Pick==2)
            {
                Key(Boat);assert(B.Page==75 && Read()==Saved);
                for (int I=0;!M.Chapters.Ring.InReach(Help);++I) {assert(I<6*Hz);Key(K::None);}
                Key(K::E);Wait(Hz);assert(M.Chapters.Ring.Caught() && Read()==Saved);
                ++Rings;
            }
            Key(Boat);
            assert(B.Page==76 && B.Choice[75]==1+Rope && B.OptionsNow().Count()==2+(Last || (Help && Strap==2)));
            assert(B.Encode()==Read() && B.LastCall==Last);
            Csv<<Hz<<','<<Convoy<<','<<Help<<','<<Strap<<','<<Last<<','<<Course<<','<<Roll<<','
               <<Start<<','<<Frame<<','<<Pick<<','<<(Pick==2)<<','<<B.Choice[75]+0<<','<<Loads-Before<<','<<Saved.size()<<'\n';
            Key(K::BackSpace);Key(K::BackSpace);
            assert(B.Page==74 && B.Encode()==Disk && Read()==Disk && !M.ChapterRole());
            if (Interrupted)
            {
                Key(K::Tab);Key(K::I);Key(K::E);Wait(3*Beat);Key(K::BackSpace);
                assert(!V.Active() && O.Active());Key(K::BackSpace);
                assert(!O.Active() && B.Page==74 && Read()==Disk);
            }
            else ++Direct;
            if (Rope) ++Tows;
            ++Runs;
        }
    }
    assert(Runs==144 && Direct==48 && Loads==576 && Bad==288 && Failed==32);
    assert(Rings==72 && Tows==72 && Csv.good());
    std::printf("Backwater: %d runs (%d uninterrupted), %d restores, %d malformed slots, %d save failures, %d rings, %d tows\n",
        Runs,Direct,Loads,Bad,Failed,Rings,Tows);
}
