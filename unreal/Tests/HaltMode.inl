// №78 → №79 → №80. Настоящие TickChapters, TickDuo и журнал на диске.
// Проверяем обоих водителей, вызов с дороги и сохранность корешка билета.
void HaltRuns(const fs::path& Root)
{
    namespace X=PosadkaHalt;
    using P=X::Phase;
    FPaths::Root=(Root/"halt79").string();
    assert(fs::create_directories(Root/"halt79"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"halt-runs.csv");
    Csv<<"hz,rail_mark,utug,pick79,interrupted,trial,window_frames,hit_frame,steady_lift,loads,slot_bytes,options80,pick80,trust_delta\n";
    int Runs=0,Direct=0,Calls=0,Steady=0,Loads=0,Failed=0,Bad=0,Legacy=0;
    static_assert(X::CallDistance==75.);
    for (double T:{.99999,1.,1.00001,1.69999,1.7,1.70001})
    {
        X::Take Probe;Probe.Now=P::Lift;Probe.T=T;
        const bool On=T>=1. && T<1.7;
        assert(Probe.Window()==On);
        Probe.Advance(.65,0,true);
        assert(Probe.Caught==On && Probe.Hit==(On ? T:-1.));
    }
    for (bool Mark:{false,true})
    {
        const auto Hut=HaltReview::Book(Mark);
        auto Studio=Hut;
        assert(Studio.Undo() && Studio.Page==78 && !Studio.RailMark);
        const PosadkaSpool::Order Prior{true,true,Mark,1};
        const auto Prefix=Prior.Save(Studio,"");
        const auto Disk=Hut.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.HaltOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"HT79/","HT79/0000/","HT79/1000/","HT79/2000/","HT79/3010/","HT79/4100/",
                              "HT79/1200/","HT79/1120/","HT79/1102/","HT79/1101-","HT79/011/","HT79/a100/"})
            Reject(Part+Disk);
        if (!Mark) {Reject("HT79/3001/"+Disk);Reject(Disk.substr(0,Disk.size()-1)+"f.");}
        Reject("HT79/1101/"+Studio.Encode());Reject("HT79/0100/"+Prefix);
        Reject("HT79/1110/"+Disk+"x");Reject("HT79/0101/"+Disk.substr(0,Disk.size()-1));
        Reject(Disk.substr(0,Disk.size()-1)+"g.");
        for (int Pick=1;Pick<=2+Mark;++Pick)
        {
            const bool Called=Pick==3;
            const auto Old=Disk.substr(0,Disk.size()-1)+char('0'+Pick)+'.';
            X::Reading LegacyBook;
            assert(LegacyBook.Decode(Old) && LegacyBook.Encode()==Old && !LegacyBook.SteadyLift);
            assert(LegacyBook.OptionsNow().Count()==2 && !LegacyBook.Record(3,true));
            assert(!LegacyBook.Decode(Old.substr(0,Old.size()-1)+"3.") && LegacyBook.Encode()==Old);
            ++Legacy;
            for (int Hz:{30,60,120}) for (bool Utug:{false,true})
            for (bool Interrupt:{false,true}) for (int Trial:{0,1,2,3})
            {
                const int Start=Hz,End=17*Hz/10,Span=36*Hz/10,Before=Loads;
                const int Hit=Trial==1 ? Start:Trial==2 ? End-1:-1;
                const bool Caught=Hit>=0;
                const auto Saved=Disk.substr(0,Disk.size()-1)+char((Caught ? 'd'-1:'0')+Pick)+'.';
                Store(Prefix);
                APosadkaMode M;
                auto& B=M.Chapters.Book;auto& V=M.Motel.Halt;auto& O=M.HaltOrder;
                const auto Begin=[&]()
                {
                    B={};O={};M.BeginChapters();
                    M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                    assert(M.ChapterWarning.IsEmpty());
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
                const auto Park=[&](double D){M.Auto.At={100.*(X::Venue.X+D),100.*X::Venue.Y,0.};};
                const auto Reload=[&]()
                {
                    assert(!V.Active() && M.HaltCues.empty() && O.Valid(B));
                    const auto Was=O;
                    assert(Read()==O.Save(B,"") && Read().size()<=128);
                    M.Story.Lead=O.Partner ? Hero::Tsarev:Hero::Utyug;
                    Begin();
                    assert(O==Was && !M.SpoolOrder.Active() && B.Encode()==Disk && !B.SteadyLift);
                    assert(!V.Speaker.Active());
                    assert(M.ChapterRole() && (M.Story.Lead==Hero::Utyug)==O.Partner);
                    ++Loads;
                };
                const auto Resume=[&](P Expected)
                {
                    Reload();Key(K::E);
                    assert(V.Now==Expected && !V.T && V.Progress()==O && V.Partner==Utug);
                    assert(V.Called==Called && M.HaltCues.back()==Expected);
                };
                // Начинаем со студии. На дорогу уезжает Утюг. До входа можно передать руль.
                Begin();assert(M.SpoolOrder==Prior && M.Story.Lead==Hero::Utyug);
                M.Auto.At={100.*PosadkaSpool::Venue.X,100.*PosadkaSpool::Venue.Y,0.};
                Key(K::E);Wait(14*Hz);Key(K::E);
                assert(B.Page==79 && B.Encode()==Disk && Read()==Disk && M.ChapterRole());
                assert(!M.Motel.Spool.Active() && !M.SpoolOrder.Active() && M.SpoolCues.empty());
                if (!Utug) Key(K::Tab);
                assert((M.Story.Lead==Hero::Utyug)==Utug && M.ChapterRole());
                const int Starts=M.MotelStarts;
                if (Interrupt)
                {
                    Park(74.99);Key(K::Three);
                    Park(75.01);M.Steady=false;Key(K::Three);Key(K::Tab);M.Steady=true;
                    M.Pursuit.Stars=1;Key(K::Three);Key(K::Tab);M.Pursuit.Stars=0;
                    Key(K::Three,K::One);Key(K::Three,K::E);Key(K::Three,K::Tab);
                    if (!Mark) Key(K::Three);
                    assert(!O.Active() && Read()==Disk && (M.Story.Lead==Hero::Utyug)==Utug);
                }
                assert(!M.RoadCalls && !V.Speaker.Active());
                Park(Interrupt ? 75.:115.);
                if (Called)
                {
                    Key(K::Three);
                    assert(O.Called && O.Pick==3 && !O.Done && O.Partner==Utug && !V.Active());
                    assert(Read()==std::string("HT79/300")+char('0'+Utug)+"/"+Disk);
                    assert(M.RoadCalls==1 && V.Speaker.Active() && V.Speaker.Partner==Utug);
                    Key(K::Three);assert(M.RoadCalls==1 && !M.VoiceTail.End);
                    const auto Ring=V.Speaker.Age;
                    Key(K::Enter,K::BackSpace);Key(K::Tab,K::M);Key(K::I,K::Three);
                    assert(O.Called && O.Partner==Utug && Read()==O.Save(B,Disk));
                    assert(M.RoadCalls==1 && !M.Chapters.Open && V.Speaker.Active());
                    assert(std::abs(V.Speaker.Age-Ring-3./Hz)<1.e-6);
                    if (!Interrupt)
                    {
                        // Вызов не забирает управление. При трогании взгляд
                        // возвращается на дорогу и не уходит снова к консоли.
                        Wait(Hz/3);
                        M.Steady=false;
                        assert(!M.TickChapters(1.f/Hz) && !V.Active());
                        assert(V.Speaker.Departure>=0.);
                        M.Steady=true;Wait(Hz);
                        assert(V.Speaker.Answered());
                        Wait(Hz);assert(!V.Speaker.Active() && O.Called && M.RoadCalls==1);
                    }
                    if (Interrupt)
                    {
                        Reload();Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                        Key(K::Three);Key(K::Tab);assert(O.Partner!=Utug && !V.Speaker.Active());
                        Reload();Key(K::Tab);assert(O.Partner==Utug);Reload();
                    }
                }
                Key(K::E);assert(!V.Active());
                if (Interrupt)
                {
                    Park(X::Radius+.01);Key(K::E);
                    Park(0.);Key(K::Three);assert(O.Active()==Called);
                    M.Steady=false;Key(K::E);M.Steady=true;
                    M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                    M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                    M.Walker=true;Key(K::E);M.Walker=false;
                    M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                    Key(K::E,K::One);Key(K::E,K::R);
                    assert(!V.Active() && M.MotelStarts==Starts);
                    M.Stage=false;Key(K::E);M.Stage=true;
                    assert(M.bHaltMissing && !V.Active() && M.HaltCues.empty());
                    Key(K::E);Wait(9*Hz-1);Key(K::M);
                    assert(!V.Active() && O.Active()==Called && Read()==O.Save(B,Disk));
                    Key(K::E);M.VoiceTail.Arm(9.);Wait(9*Hz+1);
                    assert(V.Now==P::Entry && M.VoiceTail.Held>0.);
                    Key(K::R);assert(!V.T && V.Now==P::Entry && !M.VoiceTail.End && !O.Done);
                }
                else {Park(0.);Key(K::E);}
                assert(V.Now==P::Entry && !M.bHaltMissing && V.Called==Called && V.Partner==Utug);
                assert(std::string_view(V.Say().Id)==(Called ? "m79_soon":"m79_hut"));
                Wait(9*Hz);assert(V.Now==P::Lift);
                if (Interrupt)
                {
                    const auto Sounds=M.HaltCues.size();
                    assert(M.TickChapters(2.f) && V.T==0. && V.Repeated && !V.Caught);
                    assert(M.HaltCues.size()==Sounds+1 && M.HaltCues.back()==P::Lift);
                    auto Stuck=V;Stuck.Advance(4.,0,false);assert(Stuck.Done && !Stuck.Caught);
                    Wait(Start);Key(K::E,K::Tab);Key(K::E,K::One);assert(!V.Caught);
                    Key(K::E);assert(V.Caught && !O.Caught);
                    M.Camera=false;Key(K::None);M.Camera=true;
                    assert(!V.Active() && !O.Done && Read()==O.Save(B,Disk));
                    if (Called) Reload();
                    Key(K::E);Wait(9*Hz);assert(V.Now==P::Lift && !V.Caught);
                }
                int Lit=0;
                for (int I=0;I<Span;++I)
                {
                    assert(V.Now==P::Lift && !V.Audible());
                    assert(V.Window()==(I>=Start && I<End && !V.Caught));
                    Lit+=V.Window();
                    M.User.HoldingE=Trial==3 && I>=Start-1 && I<End-1;
                    const bool Press=I==Hit || (Trial==2 && I==Start-1) || (Trial==3 && (I==Start-1 || I==End));
                    Key(Press ? K::E:K::None);
                    if (I==Start-1 && Press) assert(V.Early>0. && !V.Caught);
                    assert(V.Caught==(Caught && I>=Hit));
                }
                assert(O.Done && O.Caught==Caught && O.Partner==Utug && !B.SteadyLift);
                assert(Caught ? std::abs(V.Hit-double(Hit)/Hz)<1.e-6:V.Hit==-1.);
                assert(Lit==(Trial==1 ? 1:End-Start) && Read()==O.Save(B,""));
                if (!Called)
                {
                    assert(V.Now==P::Choice && !O.Pick);
                    if (Interrupt)
                    {
                        Key(K::Three);Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::Two);
                        assert(V.Now==P::Choice && !O.Pick);
                        Key(K::BackSpace);Resume(P::Choice);
                        Wait(6*Hz);assert(V.WashCycle()==1 && M.HaltCues.back()==P::Choice);
                    }
                    Key(Digit(Pick));
                }
                assert(V.Now==P::Source && O.Pick==Pick && V.Progress()==O && Read()==O.Save(B,""));
                assert(std::string_view(V.Say().Id)==(Caught ? "m79_hold":"m79_catch"));
                const auto Queues=M.HaltCues.size();
                Wait(9*Hz);assert(V.Now==P::Listen && !V.Audible());
                assert(M.HaltCues.size()==Queues+(Pick!=1));
                assert(M.HaltCues.back()==(Pick==1 ? P::Source:P::Listen));
                if (Interrupt)
                {
                    Wait(Hz);M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                    Key(K::Tab);assert(O.Partner!=Utug);Reload();
                    Key(K::Tab);Resume(P::Source);Wait(9*Hz);
                }
                const int Listen=Pick==1 ? 65*Hz/10:Span;
                Wait(Listen);assert(V.Now==P::After && !B.SteadyLift);
                assert(std::string_view(V.Say().Id)==(Called ? "m79_twice":Pick==1 ? "m79_return":"m79_stay"));
                Wait(12*Hz);assert(V.Ready() && B.Encode()==Disk);
                if (Interrupt)
                {
                    Key(K::Tab);
                    if (Called) assert(V.Ready() && O.Pick==3);
                    else
                    {
                        assert(V.Now==P::Choice && O.Done && O.Caught==Caught && !O.Pick);
                        Key(Digit(Pick));Wait(21*Hz+Listen);assert(V.Ready());
                    }
                    Key(K::BackSpace);Resume(P::Source);Wait(21*Hz+Listen);
                    assert(V.Ready() && V.Caught==Caught);
                    // Полный повтор убирает результат подъёма. Звонок с дороги остаётся.
                    if (Hz==120)
                    {
                        Key(K::R);
                        assert(V.Now==P::Entry && !V.T && !O.Caught && !O.Done && O.Active()==Called);
                        assert(V.Called==Called && O.Called==Called && Read()==O.Save(B,Disk));
                        Wait(9*Hz+Start);
                        if (Caught) Key(K::E);
                        Wait(Span-Start-int(Caught));
                        if (!Called) Key(Digit(Pick));
                        Wait(21*Hz+Listen);assert(V.Ready() && V.Caught==Caught && O.Pick==Pick);
                    }
                    if (Hz==60)
                    {
                        const auto Current=Read();
                        IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                        assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                        M.SaveChapters();assert(Read()==Current);
                        M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                        Key(K::E);Wait(21*Hz+Listen);assert(V.Ready());++Failed;
                    }
                }
                else ++Direct;
                Key(K::E);
                assert(B.Page==80 && B.Encode()==Saved && Read()==Saved && B.SteadyLift==Caught);
                assert(!V.Active() && !O.Active() && M.HaltCues.empty() && M.ChapterWarning.IsEmpty());
                Begin();assert(B.CanReply()==Called && B.OptionsNow().Count()==2+Caught);
                const int Base=B.Friendship(),Options=B.OptionsNow().Count();
                for (int Normal:{1,2})
                {
                    auto Standard=B;
                    assert(Standard.Record(Normal,true) && Standard.Friendship()==Base);
                }
                Key(K::I);if (Utug) Key(K::Tab);
                assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Key(K::Three);
                if (!Caught) {assert(B.Page==80 && Read()==Saved);Key(K::One);}
                assert(B.Page==81 && B.Extra(80)==Caught && B.Friendship()==Base+Caught);
                Begin();assert(B.Page==81 && B.Friendship()==Base+Caught && B.SteadyLift==Caught);
                Csv<<Hz<<','<<Mark<<','<<Utug<<','<<Pick<<','<<Interrupt<<','<<Trial<<','<<Lit<<','<<Hit
                   <<','<<Caught<<','<<Loads-Before<<','<<Saved.size()<<','<<Options<<','<<int(B.Choice[80])
                   <<','<<B.Friendship()-Base<<'\n';
                Key(K::BackSpace);assert(B.Page==80 && Read()==Saved && B.Friendship()==Base);
                Key(K::BackSpace);assert(B.Page==79 && Read()==Disk && !B.SteadyLift && B.RailMark==Mark);
                Key(Digit(Pick));assert(B.Page==80 && Read()==Old && !B.SteadyLift);
                Key(K::BackSpace);Key(K::BackSpace);
                assert(B.Page==78 && Read()==Studio.Encode() && !B.RailMark && !B.SteadyLift);
                ++Runs;Calls+=Called;Steady+=Caught;
            }
        }
    }
    // На другой машине и пешком Tab принимает общий TickDuo. Загружаем
    // результат в новый экземпляр режима с заведомо другим героем.
    const auto Road=HaltReview::Book(true);
    int Transfers=0;
    for (int Hz:{30,60,120}) for (bool Utug:{false,true}) for (bool Walking:{false,true})
    for (auto Order:{X::Order{true,false,false,3,Utug},X::Order{false,true,true,2,Utug}})
    {
        Store(Order.Save(Road,""));
        APosadkaMode M;M.BeginChapters();
        assert(M.HaltOrder==Order && (M.Story.Lead==Hero::Utyug)==Utug);
        M.Auto.DriverSeat.Partner=Utug;
        M.Walker=Walking;
        M.Variant=Walking ? PosadkaLineup::Torp:PosadkaLineup::Troyka;
        const auto SwapLead=[&](K Chord,bool Expected)
        {
            M.User.Key=K::Tab;M.User.Chord=Chord;
            const bool Handled=M.TickChapters(1.f/Hz);
            assert(!Handled && M.TickDuo()==Expected);
            M.User.Key=M.User.Chord=K::None;
            if (Expected) Order.Partner=!Order.Partner;
            assert(M.HaltOrder==Order && (M.Story.Lead==Hero::Utyug)==Order.Partner);
            assert(M.Auto.DriverSeat.Partner==Order.Partner && Read()==Order.Save(Road,""));
        };
        for (auto Chord:{K::M,K::I,K::G,K::E,K::One,K::Two,K::Three,K::BackSpace,K::F,K::F6,K::PageDown,K::R})
            SwapLead(Chord,false);
        M.Auto.DriverSeat.Ready=false;SwapLead(K::None,false);M.Auto.DriverSeat.Ready=true;
        M.Pursuit.Stars=1;SwapLead(K::None,false);M.Pursuit.Stars=0;
        M.Steady=false;SwapLead(K::None,false);M.Steady=true;
        SwapLead(K::None,true);
        APosadkaMode Cold;
        Cold.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
        Cold.BeginChapters();
        assert(Cold.ChapterWarning.IsEmpty() && Cold.HaltOrder==Order && Cold.Chapters.Book.Encode()==Road.Encode());
        assert(Cold.Story.Lead==M.Story.Lead && Cold.ChapterRole());
        Cold.Auto.DriverSeat.Partner=Order.Partner;
        Cold.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
        Cold.Key(K::E,Hz);
        assert(Cold.Motel.Halt.Now==(Order.Called ? P::Entry:P::Source) && Cold.Motel.Halt.Progress()==Order);
        ++Transfers;
    }
    assert(Transfers==24);
    std::printf("Halt: %d transfers outside the hut with cold restores\n",Transfers);
    Csv.close();assert(Csv.good());
    assert(Runs==240 && Direct==120 && Calls==48 && Steady==120 && Loads==552 && Bad==36 && Failed==40 && Legacy==5);
    std::printf("Halt: %d journeys, %d direct, %d calls, %d steady lifts, %d restores, %d malformed saves, %d failed moves, %d legacy paths\n",
        Runs,Direct,Calls,Steady,Loads,Bad,Failed,Legacy);
}
