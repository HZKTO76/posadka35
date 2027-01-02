// №60. Проверяем через TickChapters с настоящим файловым журналом.
void SuiteRuns(const fs::path& Root)
{
    namespace X=PosadkaSuite;
    using P=X::Phase;
    using Hero=PosadkaStory::Hero;
    FPaths::Root=(Root/"desk60").string();
    assert(fs::create_directories(Root/"desk60"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"suite-runs.csv");
    Csv<<"hz,club,echo,utug_first,room,knock,loads,trust_before,trust_after,dollars,bytes\n";
    int Loads=0,Protected=0,Passed=0;
    for (int Club:{1,2,3}) for (bool Echo:{false,true})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<60) assert(Book.Record(Book.Page==59 ? Club:1,true));
        Book.DawnEcho=Echo;
        const auto Disk=Book.Encode();
        const auto Protect=[&](const std::string& Data)
        {
            Store(Data);APosadkaMode Bad;Bad.BeginChapters();
            assert(!Bad.ChapterWarning.IsEmpty() && !Bad.SuiteOrder.Active() && !Bad.Chapters.Book.Page);
            Bad.SaveChapters();assert(Read()==Data);++Protected;
        };
        for (const auto* Key:{"S60/","S60/0000/","S60/1000/","S60/2010/","S60/1100/","S60/3120/",
            "S60/3300/","S60/3012/","S60/3203/","S60/4212/","S60/31x0/","S60/3101-"})
            Protect(Key+Disk);
        auto Prev=Book;assert(Prev.Undo());
        auto Next=Book;assert(Next.Record(1,true));
        Protect("S60/3100/"+Prev.Encode());Protect("S60/3100/"+Next.Encode());
        Protect(Prev.Encode().substr(0,Prev.Encode().size()-1)+"V.");
        Protect(Next.Encode().substr(0,Next.Encode().size()-1)+"W.");
        for (bool Partner:{false,true}) for (int Room:{1,2}) for (bool Knock:{false,true})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Disk);APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Suite;
                auto& O=M.SuiteOrder;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
                const int Two=24*Hz/5,Three=36*Hz/5;
                const auto Driver=Partner ? Hero::Utyug:Hero::Tsarev;
                int Restores=0;
                const auto Resume=[&](K Stop,P NextPhase)
                {
                    const auto Saved=Read();
                    const auto Before=O;
                    assert(O.Valid(B) && Saved==O.Save(B,"") && Saved.size()<=128);
                    Key(Stop);
                    assert(!V.Active() && M.SuiteCues.empty() && B.Page==60 && Saved==Read());
                    BankChords(M,Hz,V,O);
                    M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
                    assert(O==Before && M.Story.Lead==Driver && Saved==Read());
                    Key(K::Tab);
                    assert(O.Swapped && O.Utug==Before.Utug && M.Story.Lead!=Driver && Read()!=Saved);
                    O={};B={};M.Story.Lead=Driver;M.BeginChapters();
                    assert(O.Swapped && O.Utug==Before.Utug && M.Story.Lead!=Driver && O.UtugDrives()!=Partner);
                    ++Restores;
                    Key(K::E);assert(V.Now==NextPhase && V.Utug==Before.Utug && V.Progress()==O);
                    Key(K::BackSpace);Key(K::Tab);assert(O==Before && Read()==Saved);
                    O={};B={};M.BeginChapters();
                    assert(O==Before && B.Encode()==Disk && M.Story.Lead==Driver && !M.FundOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==NextPhase && !V.T && V.Progress()==O);
                    assert(V.Club==Club && V.Echo==Echo && V.InRoom()==!M.Motel.Lobby());++Restores;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(M.ChapterRole() && B.Encode()==Disk);
                BankChords(M,Hz,V,O);
                if (Partner) Key(K::Tab);
                assert(M.Story.Lead==Driver);
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                Key(K::E,K::One);
                assert(!V.Active() && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bSuiteMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Club==Club && V.Echo==Echo && !M.bSuiteMissing);
                assert(V.Say().Actor==X::Voice::Vika && V.Utug==Partner);
                Key(K::R);Wait(Three);assert(V.Now==P::Desk && !O.Active());
                for (int I:{0,1})
                {
                    assert(V.Utug==(Partner!=bool(I)) && M.Story.Lead==Driver);
                    const auto Right=V.Utug ? K::Two:K::One;
                    const auto Wrong=V.Utug ? K::One:K::Two;
                    BankChords(M,Hz,V,O);
                    assert(V.Now==P::Desk && V.Utug==(Partner!=bool(I)));
                    const auto Old=Read();
                    Key(Wrong);assert(V.Now==P::Wrong);
                    Wait(Two);assert(V.Now==P::Desk && Read()==Old);
                    Key(Right);Wait(Two-1);assert(V.Now==P::Card && Read()==Old);
                    Wait(1);assert(V.Now==(I ? P::Choose:P::Desk));
                    Resume(I ? K::M:K::BackSpace,V.Now);
                }
                assert(O.Seen==3 && !O.Pick);
                BankChords(M,Hz,V,O);
                Key(K::Three);assert(V.Now==P::Choose);
                const auto Plan=Room==1 ? K::One:K::Two;
                Key(Plan);assert(V.Now==P::Answer && O.Pick==Room);
                Wait(Three);assert(V.Now==P::Night && V.Say().Silent==(Room==2) && V.InRoom());
                Wait(Three);assert(V.Now==P::Signal && !V.Tapping);
                BankChords(M,Hz,V,O);
                assert(!V.Tapping && !V.Miss);
                Key(K::E);Key(K::E);assert(V.Miss && !V.Tapping);
                Key(K::E);Wait(Hz);assert(V.Miss && !V.Tapping);
                Key(K::E);Wait(Hz/2);Resume(K::F,P::Answer);
                Wait(2*Three);assert(!V.Miss && !V.Tapping);
                Key(K::One);assert(V.Now==P::Night);Wait(Three);
                for (const K Command:{K::One,K::Tab})
                {
                    Key(K::Two);assert(V.Now==P::Support && !V.Helped);
                    M.WithOutput=Partner;
                    Wait(Three);assert(V.Now==P::Review && V.Audible());
                    const auto Saved=Read();
                    // Первая половина прогонов меняет решение во время речи.
                    // Вторая попадает в нулевой шаг на 80 мс резерва очереди.
                    if (Partner) Wait(Two+1);
                    const double Before=V.T;
                    Key(Command);
                    assert(V.Now==P::Review && V.Audible() && O.Pick==Room && O.Reply==2 && Read()==Saved);
                    assert(V.ReturnToChoice==(Command==K::Tab) && V.RepeatNight==(Command==K::One));
                    if (Partner) assert(M.VoiceTail.Held>0. && V.T==Before);
                    M.WithOutput=false;
                    for (int Frame=0;Frame<5*Hz && V.Now==P::Review;++Frame) Wait(1);
                    assert(!O.Reply && !V.ReturnToChoice && !V.RepeatNight && !M.VoiceTail.End);
                    if (Command==K::One)
                    {
                        assert(V.Now==P::Night && O.Pick==Room);
                        Wait(Three);assert(V.Now==P::Signal);
                    }
                    else assert(V.Now==P::Choose && !O.Pick);
                }
                Key(Plan);Wait(2*Three);
                if (Knock)
                {
                    Key(K::E);Wait(4*Hz/5-1);
                    BankChord(M,Hz,V,O,K::E,K::Enter);
                    BankChord(M,Hz,V,O,K::Tab,K::BackSpace);
                    assert(V.OnBeat() && !V.Miss);Key(K::E);
                }
                else Key(K::Two);
                assert(V.Now==P::Support && V.Helped==Knock && O.Reply==(Knock ? 1:2));
                Resume(K::G,P::Support);
                assert(V.Say(1).Silent==(Room==2) && V.Helped==Knock);
                if (Knock) assert((std::string_view(V.Say(1).Id).find("ward")!=std::string_view::npos)==Echo);
                Wait(Three);assert(V.Now==P::Review);
                Key(K::E);Wait(Two-1);assert(V.Ready() && B.Page==60);
                BankChords(M,Hz,V,O);
                Key(K::E);
                assert(B.Page==61 && !O.Active() && !V.Active() && B.Choice[60]==Room);
                assert(B.SuiteKnock==Knock && B.Friendship()==Book.Friendship()+int(Knock));
                assert(B.History().GarageDollars==Book.History().GarageDollars && Read()==B.Encode());
                assert(M.Story.Lead==Driver && M.ChapterRole()==!Partner);
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);
                PosadkaChapters::Reading Check;
                assert(Check.Decode(Expected) && Check.SuiteKnock==Knock);
                assert(Check.Friendship()==B.Friendship() && std::string_view(Check.Recall())==B.Recall());
                assert(Check.Undo() && !Check.SuiteKnock && Check.Encode()==Disk);
                Csv<<Hz<<','<<Club<<','<<Echo<<','<<Partner<<','<<Room<<','<<Knock<<','<<Restores<<','
                   <<Book.Friendship()<<','<<B.Friendship()<<','<<B.History().GarageDollars<<','<<Read().size()<<'\n';
                ++Passed;Loads+=Restores;
            }
        }
    }
    assert(Passed==144 && Loads==1152 && Protected==96);
    std::printf("Suite: %d runs, %d restores, %d malformed saves protected\n",Passed,Loads,Protected);
}
