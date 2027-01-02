// №62. Игровой TickChapters на подставных устройствах ввода. Журнал настоящий.
void TourRuns(const fs::path& Root)
{
    namespace X=PosadkaTour;
    using P=X::Phase;
    FPaths::Root=(Root/"hall62").string();
    assert(fs::create_directories(Root/"hall62"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    int Loads=0,Protected=0,Passed=0,Refunds=0;
    std::ofstream Csv(Root/"tour-runs.csv");
    Csv<<"hz,knock,clip,complete,ledger_first,pick,stamp,restores,refund,trust_change,bytes\n";
    for (int Car:{1,2}) for (bool Full:{false,true}) for (bool Knock:{false,true})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<62) assert(Book.Record(Book.Page==61 ? Car:1,true));
        Book.FullReel=Full;Book.SuiteKnock=Knock;
        const auto Disk=Book.Encode();
        const auto Protect=[&](const std::string& Text)
        {
            Store(Text);APosadkaMode Bad;Bad.BeginChapters();
            assert(!Bad.ChapterWarning.IsEmpty() && !Bad.TourOrder.Active() && !Bad.Chapters.Book.Page);
            Bad.SaveChapters();assert(Read()==Text);++Protected;
        };
        for (auto* Prefix:{"T62/","T62/0000/","T62/8000/","T62/1100/","T62/3010/","T62/3001/",
                          "T62/3102/","T62/3131/","T62/3140/","T62/3113/","T62/3x10/","T62/3111-"})
            Protect(Prefix+Disk);
        if (!Full) Protect("T62/7131/"+Disk);
        auto Prev=Book;assert(Prev.Undo());Protect("T62/1000/"+Prev.Encode());
        auto Next=Book;assert(Next.Record(1,true));Protect("T62/3111/"+Next.Encode());
        for (bool LedgerFirst:{false,true}) for (int Pick:{1,2,3}) for (bool Good:{false,true})
        {
            if (Pick==3 && !Full) continue;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                const int Start=Loads;
                Store(Disk);APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Tour;
                auto& B=M.Chapters.Book;
                auto& O=M.TourOrder;
                M.Auto.At={100.*PosadkaSuite::Venue.X,100.*PosadkaSuite::Venue.Y,0.};
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int Frames){for (int J=0;J<Frames;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Audible());Wait(V.Parts()*12*Hz/5);};
                const auto Resume=[&](P Phase,K Exit)
                {
                    const auto Check=O;const auto Saved=Read();
                    assert(Check.Valid(B) && Saved==O.Save(B,"") && Saved.size()<=128);
                    Key(Exit);
                    assert(!V.Active() && M.TourCues.empty() && Read()==Saved && O==Check);
                    BankChords(M,Hz,V,O);
                    O={};B={};M.Story.Lead=Hero::Tsarev;M.BeginChapters();
                    assert(O==Check && B.Encode()==Disk && M.Story.Lead==Hero::Utyug);
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O && V.Reel==Full && V.Knock==Knock);
                    ++Loads;
                };
                assert(!M.ChapterRole());Key(K::E);assert(!V.Active());
                BankChords(M,Hz,V,O);
                M.User.Key=K::Tab;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=K::None;
                assert(M.ChapterRole() && M.Auto.DriverSeat.Partner);
                BankChords(M,Hz,V,O);
                M.Auto.At.X+=281.;Key(K::E);M.Auto.At.X-=281.;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Pursuit.Stars=3;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;Key(K::E,K::One);
                assert(!V.Active() && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bTourMissing && M.TourCues.empty());
                Key(K::E);assert(V.Now==P::Entry && !M.bTourMissing);
                M.Camera=false;Key(K::None);M.Camera=true;assert(!V.Active() && Read()==Disk);
                Key(K::E);Watch();assert(V.Now==P::Desk && !O.Active());
                BankChords(M,Hz,V,O);
                Key(K::E);assert(V.Now==P::Desk);
                Key(LedgerFirst ? K::Two:K::One);Watch();Key(K::E);assert(!O.Enough() && V.Now==P::Desk);
                Resume(P::Desk,K::M);
                Key(LedgerFirst ? K::One:K::Two);Watch();assert(O.Enough());
                Key(K::E);assert(V.Now==P::Match);
                BankChords(M,Hz,V,O);
                Key(K::One);assert(V.Now==P::Wrong);Watch();assert(V.Now==P::Desk && !O.Found);
                Key(K::E);Key(K::Two);Watch();assert(V.Now==P::Decide);
                Key(K::Three);assert(V.Now==P::Decide && !O.Pick);
                Key(K::Tab);Key(K::Three);
                if (Full) {assert(V.Now==P::Phone);Watch();assert(O.JointProof());}
                else assert(V.Now==P::Desk && !O.JointProof());
                Key(K::E);Resume(P::Decide,K::BackSpace);
                BankChords(M,Hz,V,O);
                Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
                assert(O.Pick==Pick && V.Now==V.Answer());
                Watch();assert(V.Now==P::Stamp && M.TourCues.back()==P::Stamp);
                Wait(Hz/3);Resume(V.Answer(),K::F6);
                Watch();Wait(Hz*9/10-3);
                assert(V.OnBeat());
                BankChord(M,Hz,V,O,K::E,K::Enter);
                BankChord(M,Hz,V,O,K::E,K::R);
                assert(V.OnBeat() && !V.Pressed);
                Key(K::E);
                assert(V.Pressed && V.Hit && !O.Slip);
                Wait(Hz/2);assert(V.Now==P::Torn && O.Slip==1);
                Watch();Watch();assert(V.Ready());
                Key(K::One);Watch();assert(V.Now==P::Stamp);
                if (!Good) Key(K::E);
                Wait(Hz*9/10-1-int(!Good));Key(K::E);
                assert(V.Pressed && V.Hit==Good);
                Wait(Hz/2);assert(O.Slip==(Good ? 1:2));
                Resume(Good ? P::Torn:P::Lost,K::BackSpace);
                Watch();assert(V.Now==P::Review);
                Key(K::E);Wait(24*Hz/5-1);assert(V.Ready() && B.Page==62);
                BankChords(M,Hz,V,O);
                Key(K::E);
                assert(B.Page==63 && B.Choice[62]==Pick && B.TicketStub==Good && B.FullReel==Full);
                assert(!O.Active() && !V.Active() && !M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                assert(M.TourCues.empty() && B.Encode()==Read() && M.ChapterWarning.IsEmpty());
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);
                const bool Eligible=Good && Pick!=2;
                X::Reading R;
                assert(R.Decode(Read()) && R.OptionsNow().Count()==2+int(Eligible));
                assert(R.Record(3,true)==Eligible);
                const int Gain=R.Friendship()-B.Friendship();
                assert(Gain==int(Eligible) && R.History().GarageDollars==B.History().GarageDollars);
                if (Eligible) {assert(R.Decode(R.Encode()) && R.Extra(63) && R.Undo());++Refunds;}
                assert(R.Undo() && !R.TicketStub && R.Encode()==Disk);
                Csv<<Hz<<','<<Knock<<','<<Car<<','<<Full<<','<<LedgerFirst<<','<<Pick<<','<<Good<<','
                   <<Loads-Start<<','<<Eligible<<','<<Gain<<','<<Read().size()<<'\n';
                ++Passed;
            }
        }
    }
    assert(Passed==240 && Loads==960 && Protected==116 && Refunds==72);
    std::printf("Tour: %d runs, %d restores, %d malformed journals, %d refunds\n",Passed,Loads,Protected,Refunds);
}
