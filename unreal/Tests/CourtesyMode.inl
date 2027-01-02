// №55. Настоящие TickChapters, Campaign::Transfer, файлы журнала и последствия в №58/59.
void CourtesyRuns(const fs::path& Root)
{
    namespace X=PosadkaCourtesy;
    using P=X::Phase;
    FPaths::Root=(Root/"bank55").string();
    assert(fs::create_directories(Root/"bank55"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"courtesy-runs.csv");
    Csv<<"hz,way53,pick54,pick55,misses,reconsider,restores,guard58,cash59,bytes\n";
    // Самостоятельный запуск банка. Никакой зависимости от файла основного слота.
    for (int Slot:{0,1,2}) for (int Hz:{30,60,120})
    {
        const auto Original=Slot==1 ? AdvanceReview::Book(1).Encode():std::string("broken-profile");
        if (Slot) Store(Original);
        APosadkaMode Trial;
        Trial.bBankTrial=true;
        Trial.BeginChapters();
        assert(Trial.Chapters.Book.Page==55 && Trial.ChapterRole() && !Trial.ChapterWarning.IsEmpty());
        Trial.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
        Trial.Key(K::E,Hz);
        assert(Trial.Motel.Courtesy.Now==P::Entry);
        for (int I=0;I<10*Hz;++I) Trial.Key(K::None,Hz);
        Trial.Key(K::Tab,Hz);
        assert(Trial.Story.Lead==Hero::Utyug && Trial.CourtesyOrder.Active());
        Trial.ChapterWarning={};
        Trial.SaveChapters();
        assert(Trial.ChapterDisk.empty() && Trial.ChapterWarning.IsEmpty());
        if (Slot) assert(Read()==Original);
        else assert(!fs::exists(ChapterFile().c_str()));
        APosadkaMode Again;
        Again.bBankTrial=true;
        Again.BeginChapters();
        assert(Again.Chapters.Book.Page==55 && Again.Story.Lead==Hero::Tsarev && !Again.CourtesyOrder.Active());
    }
    int Runs=0,Bad=0,Resumed=0,Told=0;
    for (int Way:{1,2}) for (int Prior:{1,2,3})
    {
        auto Start=AdvanceReview::Book(1);
        Start.Waiver=Prior==3;
        assert(Start.Record(1,true) && Start.Record(Way,true));
        const auto Before=Start.Encode();
        assert(Start.Record(Prior,true));
        const auto Original=Start.Encode();
        const bool Whole=Prior==3 || (Prior==2 && Way==2);
        auto After=Start;assert(After.Record(1,true));
        const auto Protect=[&](const std::string& State)
        {
            Store(State);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.CourtesyOrder.Active() && Read()==State);++Bad;
        };
        for (const auto* Prefix:{"P55/","P55/A00/","P55/B00/","P55/D10/","P55/E01/","P55/F03/",
            "P55/G00/","P55/H11/","P55/I20/","P55/J10/","P55/K00/","P55/K21/","P55/L10/","P55/C00-",
            "P55/C00/B54/900/"}) Protect(Prefix+Original);
        Protect("P55/C00/"+Before);Protect("P55/C00/"+After.Encode());
        for (int Pick:{1,2}) for (int Mistakes=0;Mistakes<=2;++Mistakes) for (bool Rethink:{false,true})
        {
            if (!Rethink && Pick==2 && Mistakes) continue;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& Book=M.Chapters.Book;
                auto& V=M.Motel.Courtesy;
                auto& Order=M.CourtesyOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Friend=[&](){return M.Story.Lead==Hero::Utyug;};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==55 && M.CourtesyCues.empty());
                    APosadkaMode Cold;
                    Cold.BeginChapters();
                    const bool Partner=X::Partner(Phase);
                    assert(Cold.CourtesyOrder==Saved && Cold.Chapters.Book.Encode()==Original);
                    assert((Cold.Story.Lead==Hero::Utyug)==Partner);
                    // RestoreLead назначает пилота после BeginChapters.
                    assert(Cold.Auto.DriverSeat.SetPartner(Partner));
                    Cold.Auto.At=M.Auto.At;Cold.Key(K::E,Hz);
                    assert(Cold.Motel.Courtesy.Now==Phase && Cold.Motel.Courtesy.Progress()==Saved);
                    Cold.Key(K::BackSpace,Hz);assert(Read()==Disk);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.BusStopOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    if (Phase==P::Review) BankChords(M,Hz,V,Order);
                    assert(Friend()==X::Partner(Phase));
                    Key(K::Tab);Key(K::E);assert(!V.Active() && Order==Saved);Key(K::Tab);
                    Key(K::E);assert(V.Now==Phase && V.T==0. && V.Progress()==Order && Read()==Disk);
                    ++Restarts;
                };
                assert(Book.Page==55 && !Friend());
                M.Auto.At={X::Venue.X*100.,X::Venue.Y*100.,0.};
                BankChords(M,Hz,V,Order);
                Key(K::Tab);Key(K::E);assert(!V.Active() && Friend());Key(K::Tab);
                M.Steady=false;Key(K::E);M.Steady=true;assert(!V.Active());
                M.Auto.At.X+=401.;Key(K::E);assert(!V.Active());M.Auto.At.X-=401.;
                M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bCourtesyMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Whole==Whole);
                Key(K::Tab);Wait(6*Hz-1);assert(V.Now==P::Blackout && !Friend());
                Wait(Hz);Resume(K::G,P::Blackout);Wait(4*Hz);Resume(K::BackSpace,P::Switch);
                BankChords(M,Hz,V,Order);
                const auto Frozen=Read();
                if (!Rethink && !Mistakes)
                {
                    M.Camera=false;Key(K::Tab);M.Camera=true;
                    assert(!V.Active() && !Friend() && Read()==Frozen && !M.Auto.DriverSeat.Partner);
                    Key(K::E);assert(V.Now==P::Switch);
                }
                M.Auto.DriverSeat.Partner=true;Key(K::Tab);M.Auto.DriverSeat.Partner=false;
                assert(!Friend() && Read()==Frozen);
                M.Auto.Pilot=nullptr;Key(K::Tab);M.Auto.Pilot=&M.Auto.DriverSeat;
                assert(!Friend() && Read()==Frozen);
                M.Auto.DriverSeat.Ready=false;Key(K::Tab);M.Auto.DriverSeat.Ready=true;
                assert(M.bCourtesyMissing && !M.Auto.DriverSeat.Partner && !Friend());
                Wait(Hz);assert(M.bCourtesyMissing && V.Now==P::Switch);
                M.User.Authority=false;Key(K::Tab);M.User.Authority=true;
                M.Auto.bGrounded=false;Key(K::Tab);M.Auto.bGrounded=true;
                M.Auto.Speed.X=55.;Key(K::Tab);M.Auto.Speed.X=0.;
                Key(K::One);Key(K::E);assert(V.Now==P::Switch && !Friend() && Read()==Frozen);
                Key(K::Tab);assert(V.Now==P::Listen && Friend() && M.Auto.DriverSeat.Partner);
                Wait(Hz);Resume(K::I,P::Listen);Wait(4*Hz);Resume(K::M,P::Choose);
                Key(K::Three);assert(!V.Pick && V.Now==P::Choose);
                BankChords(M,Hz,V,Order);
                if (Pick==1 || Rethink)
                {
                    Key(K::One);assert(V.Now==P::Grip && !V.Focus());
                    if (Mistakes)
                    {
                        Key(K::E);assert(V.Now==P::Slip && V.Misses==1);
                        Wait(2*Hz);Resume(K::F,P::Grip);
                    }
                    if (Mistakes==2)
                    {
                        Wait(int(std::ceil(V.Close()*Hz))+1);assert(V.Now==P::Slip && V.Misses==2);
                        Resume(K::BackSpace,P::Grip);Wait(6*Hz);assert(V.Focus());
                    }
                    if (Rethink)
                    {
                        Key(K::Tab);assert(V.Now==P::Choose && Friend() && V.Misses==Mistakes);
                        Resume(K::BackSpace,P::Choose);
                        if (Pick==1) Key(K::One);
                    }
                    if (Pick==1)
                    {
                        Wait(Hz-1);assert(V.Focus());
                        BankChord(M,Hz,V,Order,K::E,K::Tab);
                        assert(V.Focus());Key(K::E);
                    }
                }
                if (Pick==2) Key(K::Two);
                const auto Branch=Pick==1 ? P::Help:P::Leave;
                assert(V.Now==Branch && V.Pick==Pick && !V.Misses);
                Wait(3*Hz);Resume(K::G,Branch);Wait(8*Hz-1);
                assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==55);
                Resume(K::BackSpace,P::Review);assert(M.CourtesyCues.empty());
                BankChords(M,Hz,V,Order);
                if (!Mistakes && Pick==2 && !Rethink)
                {
                    M.Auto.DriverSeat.Ready=false;Key(K::R);M.Auto.DriverSeat.Ready=true;
                    assert(V.Ready() && Friend() && M.bCourtesyMissing && M.Auto.DriverSeat.Partner);
                    Key(K::R);assert(V.Now==P::Entry && !Friend() && !M.Auto.DriverSeat.Partner && Read()==Original);
                    Wait(6*Hz);Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Key(K::E);Wait(10*Hz);Key(K::Tab);Wait(4*Hz);Key(K::Two);Wait(8*Hz);assert(V.Ready());
                }
                Key(K::E);assert(Book.Page==56 && Book.Choice[55]==Pick && !Order.Active() && !V.Active());
                assert(M.CourtesyCues.empty() && Friend() && Read()==Book.Encode());
                APosadkaMode Next;Next.BeginChapters();
                assert(Next.Chapters.Book.Page==56 && Next.ChapterRole() && Next.Story.Lead==Hero::Utyug);
                assert(std::string_view(Book.Recall()).find("перила")!=std::string_view::npos);
                auto Bank=Book;
                assert(Bank.Record(1,true) && Bank.Record(1,true) && Bank.Page==58);
                const bool Witness=std::string_view(Bank.Recall()).find("Сторож")!=std::string_view::npos;
                assert(Witness==(Pick==1));
                while (Bank.Page<60) assert(Bank.Record(1,true));
                const auto Cash=Bank.History().GarageDollars;
                assert(Cash==(Whole ? 2100000:2050000));
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Way<<','<<Prior<<','<<Pick<<','<<Mistakes<<','<<Rethink<<','<<Restarts<<','
                   <<Witness<<','<<Cash<<','<<Expected.size()<<'\n';
                ++Runs;Resumed+=Restarts;Told+=Witness;
                Key(K::I);Key(K::BackSpace);assert(Book.Page==55 && Read()==Original);
            }
        }
    }
    assert(Runs==180 && Bad==102 && Told==108 && Csv);
    std::printf("Courtesy: %d runs, %d restores, %d witnesses, %d protected files\n",Runs,Resumed,Told,Bad);
}
