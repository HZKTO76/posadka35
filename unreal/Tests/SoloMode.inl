// №63. Реальные функции TickChapters и SaveChapters, подставные машина, ввод и сцена.
void SoloRuns(const fs::path& Root)
{
    namespace X=PosadkaSolo;
    using P=X::Phase;
    FPaths::Root=(Root/"concert63").string();
    assert(fs::create_directories(Root/"concert63"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    int Runs=0,Restores=0,Bad=0,Shared=0,Refunds=0;
    std::ofstream Csv(Root/"solo-runs.csv");
    Csv<<"hz,knock,order,stub,pick,plan,shared,loads,delta_usd,delta_trust,bytes\n";
    for (int Order:{1,2,3}) for (bool Stub:{false,true}) for (bool Knock:{false,true})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<62) assert(Book.Record(1,true));
        Book.FullReel=Order==3;Book.SuiteKnock=Knock;
        assert(Book.Record(Order,true));Book.TicketStub=Stub;
        const auto Disk=Book.Encode();
        const bool Allowed=Stub && Order!=2;
        const auto Reject=[&](const std::string& Text)
        {
            Store(Text);
            APosadkaMode Invalid;Invalid.BeginChapters();
            assert(!Invalid.ChapterWarning.IsEmpty() && !Invalid.SoloOrder.Active() && !Invalid.Chapters.Book.Page);
            Invalid.SaveChapters();assert(Read()==Text);++Bad;
        };
        for (const char* Head:{"S63/","S63/1101/","S63/1011/","S63/0110/","S63/4000/","S63/1200/",
                              "S63/3100/","S63/1x01/","S63/1001-","S63/1009/","S63/10x0/"})
            Reject(Head+Disk);
        if (!Allowed) Reject("S63/3111/"+Disk);
        auto Prior=Book;assert(Prior.Undo());Reject("S63/1000/"+Prior.Encode());
        auto Next=Book;assert(Next.Record(1,true));Reject("S63/1000/"+Next.Encode());
        for (int Pick:{1,2,3}) for (int Plan:{0,1,2})
        {
            if (Pick==3 && (!Allowed || Plan==0)) continue;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Disk);
                APosadkaMode M;
                M.Story.Lead=Hero::Utyug;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Solo;
                auto& O=M.SoloOrder;
                const int Start=Restores;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Audible());Wait(V.Parts()*12*Hz/5);};
                const auto Choice=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
                const auto Restore=[&](P Phase,K Stop)
                {
                    const auto Check=O;
                    const auto File=Read();
                    assert(Check.Valid(B) && File==O.Save(B,"") && File.size()<=128);
                    Key(Stop);
                    assert(!V.Active() && M.SoloCues.empty() && O==Check && Read()==File);
                    BankChords(M,Hz,V,O);
                    O={};B={};M.Story.Lead=Hero::Utyug;M.BeginChapters();
                    assert(M.ChapterRole() && B.Encode()==Disk && O==Check && M.Story.Lead==Hero::Tsarev);
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O);
                    ++Restores;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(M.ChapterRole());
                BankChords(M,Hz,V,O);
                Key(K::Tab);assert(!M.ChapterRole());
                BankChords(M,Hz,V,O);
                Key(K::E);assert(!V.Active());Key(K::Tab);assert(M.ChapterRole());
                M.Auto.At.X+=221.;Key(K::E);M.Auto.At.X-=221.;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Pursuit.Stars=3;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;Key(K::E,K::One);
                assert(!V.Active() && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bSoloMissing && !V.Active() && M.SoloCues.empty());
                Key(K::E);assert(V.Now==P::Entry && !M.bSoloMissing && V.Refund()==Allowed);
                M.Camera=false;Key(K::None);M.Camera=true;assert(!V.Active() && Read()==Disk);
                Key(K::E);Watch();assert(V.Now==P::Choose);
                BankChords(M,Hz,V,O);
                if (!Allowed) Key(K::Three);
                assert(!O.Active() && V.Now==P::Choose);
                Key(Choice);assert(O.Pick==Pick && V.Now==P::Till);
                Key(K::BackSpace);Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                Key(K::E);Watch();Key(Choice);Watch();assert(V.Now==P::Count);
                Restore(P::Count,K::M);Watch();assert(V.Now==P::Live);
                Key(K::E);assert(V.Now==P::Miss && M.SoloCues.back()==P::Miss);
                Watch();assert(V.Now==P::Retry);
                BankChords(M,Hz,V,O);
                Key(K::Two);
                assert(V.Now==P::Choose && !O.Active() && Read()==Disk);
                Key(Choice);Watch();Watch();
                for (auto Chord:{K::Tab,K::One,K::Two,K::Three})
                {
                    Wait(Hz*9/10-1);Key(K::E);Wait(Hz*24/10-1);Key(K::E,Chord);
                    assert(V.Now==P::Miss && V.Waiting==(Chord==K::Tab) && V.MessageSeen && V.Hits==1);
                    assert(!V.Shared && M.ChapterRole() && !O.Passed);
                    Watch();Key(K::E);Watch();assert(V.Now==P::Live);
                }
                Wait(Hz*9/10-1);Key(K::E);Wait(Hz*24/10-4);
                assert(V.Window());
                BankChord(M,Hz,V,O,K::E,K::Enter);
                BankChord(M,Hz,V,O,K::Tab,K::R);
                BankChord(M,Hz,V,O,K::Tab,K::BackSpace);
                assert(V.Window() && V.Hits==1 && !V.Shared);
                Key(K::Tab);
                assert(V.Shared && V.Hits==2 && !O.Shared && M.ChapterRole());
                Restore(P::Count,K::F6);assert(!V.Shared && !V.Hits);Watch();
                Wait(Hz*12/10);assert(V.Now==P::Miss);Watch();
                Key(Plan==2 ? K::One:K::E);assert(O.Assist==(Plan==2));
                Restore(P::Count,K::I);Watch();
                assert(V.Now==P::Live && M.SoloCues.back()==P::Live && !O.Passed);
                for (int I=1;I<=72*Hz/10;++I)
                {
                    const bool Middle=I==33*Hz/10;
                    const bool Pulse=Middle || I==9*Hz/10 || I==57*Hz/10;
                    Key(Plan==2 || !Pulse ? K::None:Middle && Plan==1 ? K::Tab:K::E);
                    assert(M.Story.Lead==Hero::Tsarev);
                }
                assert(V.Now==P::Verse && O.Passed && O.Shared==(Plan!=0) && V.Hits==3);
                Watch();assert(V.Now==P::Call);Restore(P::Verse,K::BackSpace);
                Watch();assert(V.Say(2).Actor==X::Voice::Victoria);Watch();assert(V.Ready());
                BankChords(M,Hz,V,O);
                Key(K::E);
                assert(!V.Active() && M.SoloCues.empty() && !O.Active() && B.Page==64);
                assert(B.SharedMic==(Plan!=0) && B.Choice[63]==Pick && B.Encode()==Read());
                // Переход в кинозал не требует новой передачи руля и не меняет журнал.
                Key(K::I);assert(M.Chapters.Open && M.ChapterRole() && *B.Recall());
                const std::string Echo=B.Recall();
                Key(K::I);assert(!M.Chapters.Open && B.Page==64 && B.Encode()==Read());
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read() && M.ChapterWarning.IsEmpty());
                X::Reading Result;
                assert(Result.Decode(Read()) && Result.Encode()==Read() && Result.SharedMic==B.SharedMic);
                assert(Result.Page==64 && Echo==Result.Recall());
                const auto Gain=Result.History().GarageDollars-Book.History().GarageDollars;
                const int Trust=Result.Friendship()-Book.Friendship();
                assert(Gain==(Pick==1 ? 100000:0) && Trust==(Pick==3));
                assert(Result.Undo() && Result.Encode()==Disk && !Result.SharedMic);
                Csv<<Hz<<','<<Knock<<','<<Order<<','<<Stub<<','<<Pick<<','<<Plan<<','<<B.SharedMic<<','
                   <<Restores-Start<<','<<Gain<<','<<Trust<<','<<Read().size()<<'\n';
                ++Runs;Shared+=B.SharedMic;Refunds+=Pick==3;
            }
        }
    }
    assert(Runs==240 && Shared==168 && Refunds==24 && Restores==960 && Bad==164);
    std::printf("Solo: %d runs, %d shared, %d refunds, %d restores, %d malformed journals\n",
        Runs,Shared,Refunds,Restores,Bad);
}
