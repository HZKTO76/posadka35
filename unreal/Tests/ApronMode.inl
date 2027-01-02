// №73. Последняя реплика у чемодана, переход к Царёву на перроне,
// последствия в №74–76. Реальные TickChapters и журнал, камера из ChapterMode.
void ApronRuns(const fs::path& Root)
{
    namespace X=PosadkaApron;
    using P=X::Phase;
    static_assert(X::Venue.X==PosadkaCargo::Venue.X && X::Venue.Y==PosadkaCargo::Venue.Y);
    static_assert(X::Radius==PosadkaCargo::Radius);
    FPaths::Root=(Root/"apron73").string();
    assert(fs::create_directories(Root/"apron73"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Button=[](int N){assert(N==1 || N==2);return N==1 ? K::One:K::Two;};
    std::ofstream Csv(Root/"apron-runs.csv");
    Csv<<"hz,city,notice,choice71,mechanic,exit,mute,pick,window74_ms,strap75,track76,memory76,loads,slot_bytes\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Tracks=0,Memories=0,Calls=0;
    for (bool City:{false,true}) for (int Notice:{0,1,2})
    for (int Radio:{1,2}) for (bool Mechanic:{false,true})
    {
        const bool Offer=!City && Notice;
        const int Strap=Radio;
        auto Prev=MidnightReview::Book(City ? 1:4);
        assert(Prev.Record(City ? 1:2,true));
        Prev.ShowNotice=Notice;
        assert(Prev.Record(Radio,true));
        Prev.RadioMark=Radio==2;
        const PosadkaCargo::Order Case{true,Strap,3,true,Mechanic ? 1:2};
        const auto Prefix=Case.Save(Prev,"");
        assert(Prefix.starts_with("C72/"));
        auto Book=Prev;
        assert(Book.Record(Case.Pick,true));
        Book.TowStrap=Strap;
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.ApronOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"A73/","A73/00000/","A73/13000/","A73/10100/","A73/11010/",
            "A73/11101/","A73/11113/","A73/11210/","A73/11120/","A73/1a000/","A73/10000-"})
            Reject(Part+Disk);
        Reject("A73/10000/"+Prev.Encode());
        if (!Offer) Reject("A73/11112/"+Disk);
        for (int Pick=1;Pick<=(Offer ? 2:1);++Pick) for (int Mute:{1,2}) for (int Hz:{30,60,120})
        {
            auto After=Book;
            assert(After.Record(Pick,true));
            After.LastCall=Mute==1;
            const int Beat=12*Hz/5,Start=Loads;
            Store(Prefix);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Apron;
            auto& O=M.ApronOrder;
            const auto Begin=[&]()
            {
                B={};O={};M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.ChapterRole());
            };
            const auto Restore=[&]()
            {
                const auto Was=O;
                assert(!V.Active() && M.ApronCues.empty());
                assert(O.Valid(B) && Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Utyug;Begin();
                assert(!M.Auto.DriverSeat.Partner && O==Was && !M.CargoOrder.Active());
                assert(B.Encode()==Disk && !B.LastCall && B.TowStrap==Strap && B.ShowNotice==Notice);
                ++Loads;
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const bool Active=V.Active();
                const auto At=M.Auto.At;
                if (!M.TickChapters(1.f/Hz))
                {
                    assert(!Active && !V.Active());M.TickDuo();
                }
                M.User.Key=M.User.Chord=K::None;
                assert(At.X==M.Auto.At.X && At.Y==M.Auto.At.Y && At.Z==M.Auto.At.Z);
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};

            Begin();assert(M.Auto.DriverSeat.Partner && M.CargoOrder==Case);
            M.Auto.At={100.*PosadkaCargo::Venue.X,100.*PosadkaCargo::Venue.Y,0.};
            Key(K::E);assert(M.Motel.Cargo.Now==PosadkaCargo::Phase::After);
            Wait(6*Beat);Key(K::E);
            assert(!M.Motel.Cargo.Active() && !M.CargoOrder.Active() && !M.ChapterRole());
            assert(Read()==Disk && B.Encode()==Disk && B.Page==73);
            const auto Starts=M.MotelStarts;
            HangarPairs(M,V,O,Key,Read);
            Key(K::E);Key(K::Tab,K::E);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=true;Key(K::Tab);assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
            M.Steady=false;Key(K::E);M.Steady=true;
            M.Walker=true;Key(K::E);M.Walker=false;
            M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
            M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
            Key(K::E,K::One);Key(K::E,K::R);
            assert(M.MotelStarts==Starts && !V.Active() && Read()==Disk);
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bApronMissing && M.ApronCues.empty());
            Key(K::E);assert(V.Now==P::Entry && !M.bApronMissing);
            assert(V.City==City && V.Mechanic==Mechanic && V.Notice==Notice && V.Warned==B.First(69));
            Wait(3*Beat-1);Key(K::M);assert(!V.Active() && !O.Active() && Read()==Disk);
            Key(K::E);Watch();assert(V.Now==P::Standby && O.Entered);
            Key(K::E,K::Tab);assert(V.Now==P::Standby && M.ChapterRole());
            HangarPairs(M,V,O,Key,Read);
            Key(K::E);Key(K::R);assert(V.Now==P::Entry && Read()==Disk);
            Watch();Key(K::E);Wait(Hz);Key(K::BackSpace);Restore();
            M.Auto.At.X-=600.;Key(K::E);assert(!V.Active());M.Auto.At.X+=600.;
            Key(K::E);assert(V.Now==P::Standby && !O.Mute);
            Key(K::E);assert(V.Now==P::Signal && !V.T);
            // По каждому кадру лампы, включая нажатие в первый кадр
            // после гашения. На нём игрок отвечает на прошлый видимый кадр.
            auto Lamp=V;
            for (int I=1;I<=Beat;++I)
            {
                auto Press=Lamp;
                Press.Advance(1.f/Hz,0,true);
                const bool InTime=(I-1)*1000>=800*Hz && (I-1)*1000<1850*Hz;
                assert(Press.Mute==(InTime ? 1:I==Beat ? 2:0));
                Lamp.Advance(1.f/Hz,0,false);
                assert(Lamp.Window()==(I*1000>=800*Hz && I*1000<1850*Hz));
            }
            assert(Lamp.Mute==2 && Lamp.Now==P::Cut);
            if (Mute==1)
            {
                Wait(4*Hz/5-1);assert(!V.Window());Key(K::E);
                assert(V.Window() && !V.Mute);Key(K::E);
            }
            else
            {
                Wait(Hz);assert(V.Window());Wait(Hz);assert(!V.Window());
                Wait(Beat-2*Hz-1);assert(!O.Mute);Key(K::None);
            }
            assert(V.Now==P::Cut && O.Mute==Mute);
            Wait(3*Beat-1);Key(K::I);Restore();Key(K::E);assert(V.Now==P::Cut);Watch();
            assert(V.Now==P::Guide && !O.Guided);
            const int Exit=V.Exit();
            assert(Exit==(Mechanic ? 1:2) && V.Tape==(Radio==2) && V.Convoy()==Offer);
            Key(K::One,K::Two);Key(K::E,K::One);assert(V.Now==P::Guide);
            Key(Button(3-Exit));assert(V.Now==P::Turn && !V.Right());
            Wait(Beat/2);assert(V.Now==P::Guide && !O.Guided);
            Key(Button(3-Exit));assert(V.Now==P::Guide && !O.Guided);
            Key(Button(Exit));assert(V.Now==P::Turn && V.Right() && V.WasWrong);
            Wait(Beat/2-1);M.Camera=false;Key(K::None);M.Camera=true;
            assert(!O.Guided);Restore();Key(K::E);
            assert(V.Now==P::Cut);Watch();
            assert(V.Now==P::Guide && V.Exit()==Exit);
            Key(Button(Exit));Wait(Beat/2);
            assert(V.Now==P::Call && O.Guided && !O.Heard);
            Wait(4*Beat-1);Key(K::BackSpace);Restore();Key(K::E);
            assert(V.Now==P::Call && V.Side==Exit && !O.Heard);Watch();
            assert(V.Now==P::Choose && O.Heard);
            Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Choose);
            Key(K::One,K::Two);Key(K::Three);assert(V.Now==P::Choose);
            if (Offer)
            {
                Key(K::E);assert(V.Now==P::Choose);Key(Button(3-Pick));
            }
            else
            {
                Key(K::Two);assert(V.Now==P::Choose);Key(K::E);
            }
            Watch();assert(V.Ready() && B.Encode()==Disk);
            Key(K::Tab);assert(V.Now==P::Choose && !O.Pick && O.Heard && M.ChapterRole());
            Key(Button(Pick));Wait(5*Beat-1);Key(K::BackSpace);Restore();Key(K::E);
            assert(V.Now==P::After && V.Pick==Pick && O.Mute==Mute);Watch();
            Key(K::E,K::Tab);assert(V.Ready() && B.Page==73 && !M.ApronCues.empty() && M.ApronCues.back()==P::After);
            HangarPairs(M,V,O,Key,Read);
            M.Camera=false;Key(K::E);M.Camera=true;
            Restore();Key(K::E);Watch();assert(V.Ready());
            if (Hz==60)
            {
                const auto PrevSlot=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(!M.ChapterWarning.IsEmpty() && B.Encode()==After.Encode());
                M.SaveChapters();assert(Read()==PrevSlot);
                M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                Key(K::E);Watch();assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(!V.Active() && !O.Active() && M.ApronCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.Page==74 && !M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
            const bool Access=Strap==2 || Mechanic,Track=Radio==2 && Mechanic,Memory=!Track && Mute==1;
            const int Cue=Pick==2 ? 450:650;
            Csv<<Hz<<','<<City<<','<<Notice<<','<<Radio<<','<<Mechanic<<','<<Exit<<','<<Mute<<','
               <<Pick<<','<<Cue<<','<<Access<<','<<Track<<','<<Memory<<','<<Loads-Start<<','<<Read().size()<<'\n';
            Key(K::Tab);assert(M.ChapterRole());Key(K::I);assert(M.Chapters.Open);
            Key(K::Enter);assert(M.Chapters.Running() && std::abs(1000.*M.Chapters.CueStart()-Cue)<1.e-6);
            Wait(Hz/2-1);Key(K::E);
            if (Pick!=2) {assert(B.Page==74);Wait(Hz/5);Key(K::E);}
            assert(B.Page==75 && B.First(74) && !M.ChapterRole());
            Key(K::Tab);assert(B.OptionsNow().Count()==(Access ? 2:1));Key(Access ? K::Two:K::Enter);
            assert(B.Page==76 && B.FamilyTake()==Track && B.OptionsNow().Count()==(Track || Memory ? 3:2));
            if (Track || Memory)
            {
                const std::string_view Choice=B.OptionsNow().Label(3);
                assert((Choice.find("трек")!=Choice.npos)==Track);
                assert((Choice.find("тишины")!=Choice.npos)==Memory);
            }
            Key(Track || Memory ? K::Three:K::One);assert(B.Page==77 && B.Extra(76)==(Track || Memory));
            PosadkaChapters::Reading Loaded;
            assert(Loaded.Decode(Read()) && Loaded.Encode()==B.Encode() && Loaded.LastCall==(Mute==1));
            assert(Loaded.FamilyTake()==Track && std::string_view(Loaded.Recall())==B.Recall());
            for (int N=77;N>74;--N) Key(K::BackSpace);
            assert(B.Page==74 && B.LastCall==(Mute==1) && Read()==After.Encode());
            Key(K::BackSpace);assert(B.Page==73 && !B.LastCall && Read()==Disk);
            Key(K::I);assert(M.ChapterRole());Key(K::E);Watch();
            Key(K::BackSpace);assert(O.Active() && !V.Active());Key(K::BackSpace);
            assert(!O.Active() && Read()==Disk && B.Page==73);
            ++Runs;
            if (Pick==2) ++Calls;
            if (Track) ++Tracks;
            if (Memory) ++Memories;
        }
    }
    assert(Runs==192 && Loads==1344 && Bad==304 && Failed==64);
    assert(Calls==48 && Tracks==48 && Memories==72 && Csv.good());
    std::printf("Apron: %d runs, %d restores, %d malformed journals, %d save failures, %d calls, %d tracks, %d memories\n",
        Runs,Loads,Bad,Failed,Calls,Tracks,Memories);
}
