// №77 → №78 → №79. Реальные TickChapters, TickDuo и формат диска.
// Не подставляем владельца руля в активную сцену, переключение только с парковки.
void SpoolRuns(const fs::path& Root)
{
    namespace X=PosadkaSpool;
    using P=X::Phase;
    FPaths::Root=(Root/"spool78").string();
    assert(fs::create_directories(Root/"spool78"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"spool-runs.csv");
    Csv<<"hz,pick77,tape,engineer,pick78,interrupted,trial,window_frames,hit_frame,marked,loads,slot_bytes,pick79,options82\n";
    int Runs=0,Marks=0,Blank=0,Direct=0,Loads=0,Failed=0,Bad=0,Legacy=0;
    for (double T:{1.49999,1.5,1.50001,2.19999,2.2,2.20001})
    {
        X::Take Probe;Probe.Now=P::Listen;Probe.T=T;
        const bool On=T>=1.5 && T<2.2;
        assert(Probe.Window()==On);
        Probe.Advance(.65,0,true);
        assert(Probe.Caught==On && Probe.Hit==(On ? T:-1.));
    }
    for (bool Engineer:{false,true}) for (int Path:{1,2,3})
    {
        const bool Recorded=Path==1,Tape=Path==3;
        const auto Studio=SpoolReview::Book(Recorded,Engineer,Tape);
        auto Hotel=Studio;
        assert(Hotel.Undo() && Hotel.Page==77 && !Hotel.LotTape);
        const PosadkaLot::Order Prior{true,true,Tape,Recorded ? 1:2};
        const auto Prefix=Prior.Save(Hotel,"");
        const auto Disk=Studio.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.SpoolOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"SP78/","SP78/010/","SP78/011/","SP78/101/","SP78/120/","SP78/112/",
                              "SP78/411/","SP78/110-","SP78/00/","SP78/a10/"})
            Reject(Part+Disk);
        if (!Engineer) Reject("SP78/310/"+Disk);
        Reject("SP78/110/"+Hotel.Encode());Reject("SP78/000/"+Prefix);
        Reject("SP78/111/"+Disk+"x");Reject("SP78/100/"+Disk.substr(0,Disk.size()-1));
        for (int Pick=1;Pick<=2+Engineer;++Pick)
        {
            X::Reading Old,Keep;
            assert(Old.Decode(Disk) && Old.Record(Pick,true));
            const auto Unmarked=Old.Encode();
            assert(Keep.Decode(Unmarked) && !Keep.RailMark && Keep.OptionsNow().Count()==2);
            assert(!Keep.Record(3,true) && !Keep.Decode(Unmarked.substr(0,Unmarked.size()-1)+"3."));
            assert(Keep.Encode()==Unmarked);
            if (!Engineer) Reject(Disk.substr(0,Disk.size()-1)+"c.");
            ++Legacy;
            for (int Hz:{30,60,120}) for (bool Interrupt:{false,true}) for (int Trial:{0,1,2,3})
            {
                const int Beat=14*Hz/5,Start=3*Hz/2,End=11*Hz/5,Before=Loads;
                const int Hit=Trial==1 ? Start:Trial==2 ? End-1:-1;
                const bool Caught=Hit>=0;
                auto Next=Old;Next.RailMark=Caught;
                const auto Saved=Next.Encode();
                assert(Saved.size()==Disk.size()+1 && Saved[Saved.size()-2]==(Caught ? 'a'+Pick-1:'0'+Pick));
                Store(Prefix);
                APosadkaMode M;
                auto& B=M.Chapters.Book;auto& V=M.Motel.Spool;auto& O=M.SpoolOrder;
                const auto Begin=[&]()
                {
                    B={};O={};M.BeginChapters();
                    M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                    assert(M.ChapterWarning.IsEmpty() && M.ChapterRole());
                };
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Key=Press;M.User.Chord=Chord;
                    const auto At=M.Auto.At;
                    const bool Active=V.Active();
                    if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                    M.User.Key=M.User.Chord=K::None;
                    assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
                    assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
                };
                const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
                const auto Resume=[&](P Expected)
                {
                    assert(!V.Active() && M.SpoolCues.empty() && O.Valid(B));
                    const auto Was=O;
                    assert(Read()==O.Save(B,"") && Read().size()<=128);
                    M.Story.Lead=Hero::Tsarev;Begin();
                    assert(O==Was && !M.LotOrder.Active() && B.LotTape==Tape && !B.RailMark);
                    assert(B.Encode()==Disk && M.Story.Lead==Hero::Utyug);
                    Key(K::E);assert(V.Now==Expected && !V.T && V.Caught==O.Caught && V.Pick==O.Pick);
                    assert(V.Recorded==Recorded && V.Engineer==Engineer);
                    ++Loads;
                };
                Begin();assert(M.LotOrder==Prior && !O.Active() && M.Story.Lead==Hero::Tsarev);
                M.Auto.At={100.*PosadkaLot::Venue.X,100.*PosadkaLot::Venue.Y,0.};
                Key(K::E);Wait(5*Beat);Key(K::E);
                assert(B.Page==78 && B.Encode()==Disk && Read()==Disk && !M.ChapterRole());
                assert(!M.Motel.Lot.Active() && !M.LotOrder.Active() && M.LotCues.empty());
                const int Starts=M.MotelStarts;
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                Key(K::E);assert(!V.Active());
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                if (Interrupt)
                {
                    Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
                    Key(K::E);Key(K::E,K::Tab);assert(!V.Active() && M.Story.Lead==Hero::Tsarev);
                    Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                    M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                    M.Steady=false;Key(K::E);M.Steady=true;
                    M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                    M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                    M.Walker=true;Key(K::E);M.Walker=false;
                    M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                    Key(K::E,K::One);Key(K::E,K::R);
                    assert(!V.Active() && M.MotelStarts==Starts && Read()==Disk);
                    M.Stage=false;Key(K::E);M.Stage=true;
                    assert(M.bSpoolMissing && !V.Active() && M.SpoolCues.empty());
                    Key(K::E);Wait(3*Beat-1);Key(K::M);
                    assert(!V.Active() && !O.Active() && Read()==Disk);
                    Key(K::E);M.VoiceTail.Arm(3*X::Seconds);Wait(3*Beat+1);
                    assert(V.Now==P::Entry && M.VoiceTail.Held>0.);
                    Key(K::R);assert(!V.T && V.Now==P::Entry && !M.VoiceTail.End && !O.Active());
                }
                else Key(K::E);
                assert(V.Now==P::Entry && !M.bSpoolMissing && V.Recorded==Recorded && V.Engineer==Engineer);
                assert(std::string_view(V.Say().Id)==(Recorded ? "m78_promise":"m78_delay"));
                Wait(3*Beat);assert(V.Now==P::Choice && O.Entered && !O.Pick && Read()=="SP78/000/"+Disk);
                if (Interrupt)
                {
                    Key(K::One,K::Three);Key(K::Two,K::E);Key(K::Tab,K::One);
                    if (!Engineer) Key(K::Three);
                    assert(!O.Pick && V.Now==P::Choice);
                    Key(K::BackSpace);
                    Key(K::Tab);assert(!M.ChapterRole());
                    Key(K::BackSpace);Key(K::E);
                    assert(O.Entered && !O.Pick && !V.Active() && Read()=="SP78/000/"+Disk);
                    Resume(P::Choice);
                    Wait(6*Hz);assert(V.Now==P::Choice && V.WashCycle()==1);
                }
                Key(Digit(Pick));assert(V.Now==P::Source && O.Pick==Pick && !O.Done);
                assert(std::string_view(V.Say().Id)==(Pick==3 ? "m78_stem":Pick==2 ? "m78_call":Recorded ? "m78_turn":"m78_blank"));
                Wait(2*Beat);assert(V.Now==P::Listen);
                if (Interrupt)
                {
                    const auto Sounds=M.SpoolCues.size();
                    assert(M.TickChapters(2.4f) && V.T==0. && V.Repeated && !V.Caught);
                    assert(M.SpoolCues.size()==Sounds+1 && M.SpoolCues.back()==P::Listen);
                    auto Stuck=V;Stuck.Advance(4.,0,false);assert(Stuck.Now==P::After && !Stuck.Caught);
                    Wait(Start);Key(K::E,K::Tab);Key(K::E,K::One);assert(!V.Caught);
                    Key(K::E);assert(V.Caught && !O.Caught);
                    M.Camera=false;Key(K::None);M.Camera=true;
                    Resume(P::Source);Wait(2*Beat);
                    M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                    Resume(P::Source);Wait(2*Beat);
                }
                int Lit=0;
                for (int I=0;I<4*Hz;++I)
                {
                    assert(V.Now==P::Listen && !V.Audible());
                    assert(V.Window()==(I>=Start && I<End && !V.Caught));
                    Lit+=V.Window();
                    M.User.HoldingE=Trial==3 && I>=Start-1 && I<End-1;
                    const bool Press=I==Hit || (Trial==2 && I==Start-1) || (Trial==3 && (I==Start-1 || I==End));
                    Key(Press ? K::E:K::None);
                    if (I==Start-1 && Press) assert(V.Early>0. && !V.Caught);
                    assert(V.Caught==(Caught && I>=Hit));
                }
                assert(V.Now==P::After && O.Done && O.Caught==Caught && (Caught || V.Hit==-1.));
                assert(!Caught || std::abs(V.Hit-double(Hit)/Hz)<1.e-6);
                assert(Lit==(Trial==1 ? 1:End-Start));
                assert(std::string_view(V.Say().Id)==(Pick==3 ? "m78_tail":Pick==1 && Recorded ? "m78_rhyme":"m78_debt"));
                if (Interrupt) {Wait(5*Beat-1);Key(K::BackSpace);Resume(P::After);}
                Wait(2*Beat);assert(std::string_view(V.Say().Id)==(Caught ? "m78_knock":"m78_miss"));
                Wait(3*Beat);assert(V.Ready() && O.Done && B.Encode()==Disk);
                if (Interrupt)
                {
                    Key(K::Tab);assert(V.Now==P::Choice && !V.Caught && !O.Pick && !O.Done && V.Hit<0.);
                    Key(Digit(Pick));Wait(2*Beat+Start);if (Caught) Key(K::E);
                    Wait(4*Hz-Start-int(Caught)+5*Beat);
                    assert(V.Ready() && V.Caught==Caught);
                    if (Hz==60)
                    {
                        const auto Current=Read();
                        IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                        assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                        M.SaveChapters();assert(Read()==Current);
                        M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                        Key(K::E);Wait(5*Beat);assert(V.Ready());++Failed;
                    }
                }
                else ++Direct;
                Key(K::E);
                assert(B.Page==79 && B.Encode()==Saved && Read()==Saved && B.LotTape==Tape && B.RailMark==Caught);
                assert(!V.Active() && !O.Active() && M.SpoolCues.empty() && M.ChapterWarning.IsEmpty());
                Begin();assert(B.OptionsNow().Count()==2+Caught);
                Key(K::I);Key(K::Three);
                if (!Caught) {assert(B.Page==79);Key(K::One);}
                assert(B.Page==80 && B.Extra(79)==Caught);
                assert((std::string_view(B.Recall()).find("на ладони")!=std::string_view::npos)==Caught);
                Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
                Key(K::One);Key(K::One);assert(B.Page==82 && B.OptionsNow().Count()==2+Tape);
                Csv<<Hz<<','<<(Recorded ? 1:2)<<','<<Tape<<','<<Engineer<<','<<Pick<<','<<Interrupt
                   <<','<<Trial<<','<<Lit<<','<<Hit<<','<<Caught<<','<<Loads-Before
                   <<','<<Saved.size()<<','<<int(B.Choice[79])<<','<<B.OptionsNow().Count()<<'\n';
                for (int I=0;I<3;++I) Key(K::BackSpace);
                assert(B.Page==79 && Read()==Saved && B.RailMark==Caught);
                Key(K::BackSpace);assert(B.Page==78 && Read()==Disk && !B.RailMark && B.LotTape==Tape);
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                if (Interrupt)
                {
                    Key(K::I);Key(K::E);Wait(3*Beat);Key(K::One);Key(K::R);
                    assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
                    Wait(3*Beat);Key(K::BackSpace);Key(K::BackSpace);
                    assert(!O.Active() && !V.Active() && Read()==Disk);
                    Key(K::I);
                }
                Key(Digit(Pick));assert(B.Page==79 && Read()==Unmarked && !B.RailMark);
                ++Runs;Marks+=Caught;Blank+=Pick==1 && !Recorded;
            }
        }
    }
    assert(Runs==360 && Direct==180 && Marks==180 && Failed==60 && Loads==720 && Blank==96 && Legacy==15);
    std::printf("Spool: %d journeys, %d direct, %d marks, %d blank tapes, %d restores, %d malformed saves, %d failed moves, %d legacy paths\n",
        Runs,Direct,Marks,Blank,Loads,Bad,Failed,Legacy);
}
