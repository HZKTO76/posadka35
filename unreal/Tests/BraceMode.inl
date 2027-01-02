// №56. Исполняем TickChapters с настоящим файлом журнала и ошибками игровой камеры.
void BraceRuns(const fs::path& Root)
{
    namespace X=PosadkaBrace;
    using P=X::Phase;
    FPaths::Root=(Root/"bank56").string();
    assert(fs::create_directories(Root/"bank56"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"brace-runs.csv");
    Csv<<"hz,buddy36,guard55,priority,input,restores,pick56,assisted,bag_lost,cash59,bytes\n";
    int Runs=0,Bad=0,Resumed=0,Lost=0;
    for (int Friend:{1,2}) for (int Guard:{1,2})
    {
        auto Start=AdvanceReview::Book(1);
        Start.Choice[36]=static_cast<unsigned char>(Friend);
        assert(Start.Record(1,true) && Start.Record(1,true) && Start.Record(1,true));
        const auto Before=Start.Encode();
        assert(Start.Record(Guard,true));
        const auto Original=Start.Encode();
        auto Old=Start;assert(Old.Record(1,true));
        PosadkaChapters::Reading Prev;
        assert(Prev.Decode(Old.Encode()) && !Prev.ExitedFirst && Prev.Encode()==Old.Encode());
        const auto Protect=[&](const std::string& State)
        {
            Store(State);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.BraceOrder.Active() && Read()==State);++Bad;
        };
        for (const auto* Prefix:{"P56/","P56/A00/","P56/B00/","P56/C10/","P56/D00/","P56/E01/",
            "P56/E31/","P56/F10/","P56/F24/","P56/G00/","P56/H10/","P56/I00/","P56/J01/","P56/K30/",
            "P56/L03/","P56/M11/","P56/C00-","P56/C00/P55/A00/"}) Protect(Prefix+Original);
        Protect("P56/C00/"+Before);Protect("P56/C00/"+Old.Encode());
        if (Friend==1) Protect("P56/F20/"+Original);
        Protect(Original.substr(0,Original.size()-1)+"T.");
        Protect(Before.substr(0,Before.size()-1)+"P.");
        for (int Priority:{1,2}) for (int Input:{0,1,2,3,4})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& Book=M.Chapters.Book;
                auto& V=M.Motel.Brace;
                auto& Order=M.BraceOrder;
                const auto Key=[&](K Press){M.Key(Press,Hz);};
                const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==56 && M.BraceCues.empty());
                    APosadkaMode Cold;Cold.BeginChapters();
                    assert(Cold.BraceOrder==Saved && Cold.Chapters.Book.Encode()==Original);
                    assert(Cold.Story.Lead==Hero::Utyug && Cold.ChapterRole());
                    Cold.Auto.At=M.Auto.At;Cold.Key(K::E,Hz);
                    assert(Cold.Motel.Brace.Now==Phase && Cold.Motel.Brace.Progress()==Saved);
                    Cold.Key(K::BackSpace,Hz);assert(Read()==Disk);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.CourtesyOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    if (Phase==P::Review) BankChords(M,Hz,V,Order);
                    Key(K::Tab);Key(K::E);assert(!V.Active() && Order==Saved);Key(K::Tab);
                    Key(K::E);assert(V.Now==Phase && V.T==0. && V.Progress()==Order && Read()==Disk);
                    ++Restarts;
                };
                assert(Book.Page==56 && M.Story.Lead==Hero::Utyug);
                M.Auto.At={X::Venue.X*100.,X::Venue.Y*100.,0.};
                BankChords(M,Hz,V,Order);
                Key(K::Tab);Key(K::E);assert(!V.Active() && !M.ChapterRole());Key(K::Tab);
                M.Steady=false;Key(K::E);M.Steady=true;assert(!V.Active());
                M.Auto.At.X+=401.;Key(K::E);assert(!V.Active());M.Auto.At.X-=401.;
                M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bBraceMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Buddy==(Friend==1) && V.GuardHelp==(Guard==1));
                Wait(6*Hz);Resume(K::G,P::Ready);Wait(Hz);assert(!V.Pick);
                BankChords(M,Hz,V,Order);
                Key(K::E);Wait(Hz/3);Resume(K::M,P::Ready);Key(K::E);
                const int Open=int(std::ceil(.55*Hz)),Close=int(std::floor(1.65*Hz));
                const int Frame=Input==0 ? Open-1:Input==1 ? Open:Input==2 ? Close:Input==3 ? Close+1:2*Hz;
                const bool Caught=Input==1 || Input==2;
                const int Check=std::min(Frame-1,Hz);
                Wait(Check);BankChord(M,Hz,V,Order,K::E,K::One);Wait(Frame-Check-1);
                assert(V.Focus()==Caught);
                if (Input!=4) Key(K::E);
                assert(V.Pick==(Caught ? 1:2) && V.Now==P::Fall);
                const bool Help=!Caught && Friend==1,Drop=!Caught && Friend==2;
                assert(V.Assisted()==Help && V.Lost()==Drop);
                assert(std::count(M.BraceCues.begin(),M.BraceCues.end(),P::Fall)==2);
                if (Input==2) Resume(K::BackSpace,P::Result);
                else
                {
                    Wait(4*Hz-Frame-(Input!=4));assert(V.Now==P::Result);
                    Resume(K::I,P::Result);
                }
                assert(V.Height()==(Drop ? 46.:Help ? 170.:185.));
                Wait(4*Hz);
                if (Drop)
                {
                    ++Lost;
                    assert(V.Now==P::Lift);
                    M.User.HoldingE=true;BankChords(M,Hz,V,Order);M.User.HoldingE=false;
                    assert(V.Held==0. && M.Clicks.empty());
                    for (int J=1;J<=3;++J)
                    {
                        M.User.HoldingE=true;Wait(Hz/2);M.User.HoldingE=false;
                        const double Height=V.Height();Wait(Hz);assert(V.Height()==Height && Order.Quarter==J);
                        Resume(K::BackSpace,P::Lift);assert(std::abs(V.Height()-Height)<.001);
                    }
                    M.User.HoldingE=true;Wait(Hz/2);M.User.HoldingE=false;
                }
                if (Drop) assert((M.Clicks==std::vector<int>{1,2,3,4}));
                else assert(M.Clicks.empty());
                assert(V.Now==P::Choose && V.Height()==(Help ? 170.:185.));
                Resume(K::G,P::Choose);Key(K::Three);assert(!V.Priority);
                BankChords(M,Hz,V,Order);
                Key(Priority==1 ? K::One:K::Two);
                assert(V.Now==P::First && V.Senior()==(Priority==2));
                Wait(Hz);Resume(K::F,P::First);Wait(4*Hz);
                Resume(K::M,P::Next);Key(K::Two);assert(V.Now==P::Next);
                Key(K::E);assert(V.Now==P::Second && V.Senior()==(Priority==1));
                Wait(Hz);Resume(K::BackSpace,P::Second);Wait(4*Hz);Resume(K::I,P::Exit);
                Wait(4*Hz-1);Key(K::E);assert(V.Ready() && Book.Page==56);
                Resume(K::G,P::Review);
                BankChords(M,Hz,V,Order);
                const auto Locked=Read();
                if (Input==0)
                {
                    M.Camera=false;Key(K::E);M.Camera=true;assert(!V.Active() && Read()==Locked && Book.Page==56);
                    Key(K::E);assert(V.Ready());
                }
                if (Input==4)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original);
                    Wait(6*Hz);Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Store(Locked);M.BeginChapters();Key(K::E);assert(V.Ready());
                }
                Key(K::E);assert(Book.Page==57 && !Order.Active() && !V.Active() && Read()==Book.Encode());
                assert(Book.Choice[56]==(Caught ? 1:2) && Book.ExitedFirst==Priority);
                assert(M.BraceCues.empty() && M.Story.Lead==Hero::Utyug && !M.ChapterRole());
                APosadkaMode Cold;Cold.BeginChapters();auto Bank=Cold.Chapters.Book;
                assert(Bank.Encode()==Read() && Bank.ExitedFirst==Priority && Cold.ChapterRole());
                assert(std::string_view(Bank.Recall()).find(Priority==1 ? "туфл":"окн")!=std::string_view::npos);
                while (Bank.Page<60) assert(Bank.Record(1,true));
                const auto Cash=Bank.History().GarageDollars;
                assert(Cash==(Drop ? 2000000:2050000));
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Friend<<','<<Guard<<','<<Priority<<','<<Input<<','<<Restarts<<','
                   <<int(Book.Choice[56])<<','<<Help<<','<<Drop<<','<<Cash<<','<<Expected.size()<<'\n';
                ++Runs;Resumed+=Restarts;
                // С №57 за Tab отвечает TickDuo. Проверяем передачу команды из TickChapters.
                M.User.Key=K::Tab;assert(!M.TickChapters(1.f/Hz) && M.PassKey() && M.ChapterRole());M.User.Key=K::None;
                Key(K::I);Key(K::BackSpace);assert(Book.Page==56 && !Book.ExitedFirst && Read()==Original);
            }
        }
    }
    assert(Runs==120 && Lost==36 && Bad==90 && Csv);
    std::printf("Brace: %d runs, %d restores, %d dropped bags, %d protected files\n",Runs,Resumed,Lost,Bad);
}
