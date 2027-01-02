// №51. Вход с обоих мест, прослушивание в любом порядке и передача наушников.
void StudioRuns(const fs::path& Root)
{
    namespace X=PosadkaStudio;
    using P=X::Phase;
    FPaths::Root=(Root/"booth51").string();
    assert(fs::create_directories(Root/"booth51"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"studio-runs.csv");
    Csv<<"hz,deal,driver,credits,method,assisted,restores,trust,air,bytes\n";
    int Runs=0,Bad=0,Resumes=0;
    for (int Deal:{1,2,3})
    {
        auto B=WindowReview::Book(Deal);assert(B.Record(Deal,true));
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        for (const auto& Prefix:{"S51/","S51/00000/","S51/31120/","S51/02000/","S51/30001/","S51/10010/",
            "S51/20100/","S51/40000/","S51/30014/","S51/3/010/","S51/3:000/","S51/3001./","S51/30010-"})
        {
            const auto Entry=std::string(Prefix)+Original;
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.StudioOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (const auto& Other:{Prev,Next})
        {
            const auto Entry="S51/30110/"+Other.Encode();
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty());Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        assert(B.OptionsNow().Count()==2+(Deal==2));
        for (bool Friend:{false,true}) for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        for (int Method=0;Method<5;++Method)
        {
            const K Choose=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Studio;
                auto& Book=M.Chapters.Book;
                auto& Order=M.StudioOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==51 && M.StudioCues.empty());
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.WindowOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order);
                    assert(Read()==Disk);++Restarts;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                if (Friend) Key(K::Tab);
                const auto Driver=M.Story.Lead;
                assert(M.ChapterRole() && (Driver==Hero::Utyug)==Friend);
                M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
                M.Auto.At.X+=(X::Radius+.01)*100.;Key(K::E);assert(!V.Active());
                M.Auto.At.X-=2.;M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bStudioMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Deal==Deal && !M.bStudioMissing);
                Key(K::Tab);Wait(8*Hz-1);
                assert(V.Now==P::Desk && V.Friend==Friend && !Order.Active());
                Key(K::Two);assert(V.Now==P::Desk);
                Key(K::E);Wait(4*Hz-1);assert(V.Now==P::Listen && !V.Heard);
                Wait(1);assert(V.Now==P::Desk && V.Heard==V.Bit());
                Resume(K::M,P::Desk);Key(K::One);assert(V.Now==P::Desk);
                Key(K::E);Wait(4*Hz);assert(V.Heard==V.Bit());
                Key(K::Tab);assert(V.Friend!=Friend && M.Story.Lead==Driver);
                Key(K::E);Wait(2*Hz);Resume(K::BackSpace,P::Desk);
                assert(V.Friend!=Friend && !(V.Heard&V.Bit()));
                Key(K::E);Wait(4*Hz);assert(V.Heard==3 && !V.Mixed);
                if (Method<4)
                {
                    Key(K::One);assert(V.Now==P::Cue);
                    if (Method)
                    {
                        if (Method==3) Wait(3*Hz);
                        else {Wait(Method==1 ? Hz:5*Hz/2);Key(K::E);}
                        assert(V.Now==P::Miss && V.Assisted);
                        Wait(2*Hz);Resume(K::I,P::Desk);
                        Key(K::One);Wait(3*Hz/2);
                    }
                    else Wait(2*Hz);
                    assert(V.InRange(V.T));Key(K::E);
                }
                else Key(K::Two);
                assert(V.Now==P::Mix && V.Assisted==bool(Method));
                Wait(8*Hz);assert(V.Now==P::Choose && V.Mixed);
                Key(K::E);Wait(2*Hz);Resume(K::M,P::Choose);
                if (Deal!=2) {Key(K::Three);assert(V.Now==P::Choose && !V.Pick);}
                Key(K::Two);Wait(8*Hz);Key(K::One);
                assert(V.Now==P::Review && V.Pick==2 && Order.Pick==2);
                Wait(4*Hz-1);
                assert(V.Now==P::Choose && !Order.Pick && Book.Encode()==Original);
                Key(Choose);Resume(K::BackSpace,P::Answer);
                Wait(12*Hz-1);assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==51);
                if (!Method)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original && !Order.Active());
                    Wait(8*Hz);Key(K::E);Wait(4*Hz);
                    Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Key(K::I);assert(M.Chapters.Open);
                    for (K Other:{K::BackSpace,K::I,K::Tab,K::E,K::Two})
                    {
                        M.User.Chord=Other;Key(K::One);M.User.Chord=K::None;
                        assert(M.Chapters.Open && Read()==Original);
                    }
                    Key(Choose);
                }
                else Key(K::E);
                assert(Book.Page==52 && Book.Choice[51]==Pick && !V.Active() && !Order.Active());
                assert(M.StudioCues.empty() && M.Story.Lead==Driver && Book.Friendship()==B.Friendship()+(Pick==3));
                assert(Read()==Book.Encode());
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Deal<<','<<Friend<<','<<Pick<<','<<Method<<','<<bool(Method)<<','
                    <<Restarts<<','<<Book.Friendship()<<','<<(Book.OptionsNow().Count()==3)<<','<<Expected.size()<<'\n';
                if (!M.Chapters.Open) Key(K::I);
                Key(K::BackSpace);assert(Book.Page==51 && Book.Encode()==Original && Read()==Original);
                ++Runs;Resumes+=Restarts;
            }
        }
    }
    assert(Runs==210 && Resumes==966 && Bad==45 && Csv);
    std::printf("Studio: %d runs, %d restores, %d protected files\n",Runs,Resumes,Bad);
}
