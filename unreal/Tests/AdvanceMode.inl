// №52. Две вещи, четыре площадки, два отказа в эфире.
void AdvanceRuns(const fs::path& Root)
{
    namespace X=PosadkaAdvance;
    using P=X::Phase;
    FPaths::Root=(Root/"bench52").string();
    assert(fs::create_directories(Root/"bench52"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Number=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"advance-runs.csv");
    Csv<<"hz,route,first,pick,replay,failed_gain,restores,box,lift,bytes\n";
    int Runs=0,Bad=0,Resumes=0;
    for (int Route=1;Route<=6;++Route)
    {
        const auto B=AdvanceReview::Book(Route);
        const auto Original=B.Encode();
        const auto Protect=[&](const std::string& Entry)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.AdvanceOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        };
        for (const auto* Prefix:{"A52/","A52/00020/","A52/31010/","A52/11120/","A52/32021/","A52/30020/",
            "A52/33120/","A52/41020/","A52/31420/","A52/31340/","A52/31222/","A52/31120-"})
            Protect(Prefix+Original);
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        Protect("A52/31120/"+Prev.Encode());Protect("A52/31120/"+Next.Encode());
        Protect((Route==2 ? "A52/31321/":"A52/31311/")+Original);
        for (int First:{1,2}) for (int Pick=1;Pick<=B.OptionsNow().Count();++Pick)
        for (int Miss=0;Miss<=(Pick==3 ? 3:1);++Miss)
        {
            if (Pick==3 && Miss==X::Level(X::From(B))) continue;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Fund;
                auto& Book=M.Chapters.Book;
                auto& Order=M.AdvanceOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==52 && M.AdvanceCues.empty());
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.StudioOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order);
                    assert(Read()==Disk);++Restarts;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(M.ChapterRole());Key(K::Tab);Key(K::E);
                assert(!M.ChapterRole() && !V.Active());Key(K::Tab);
                M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
                M.Auto.At.X+=(X::Radius+.01)*100.;Key(K::E);assert(!V.Active());
                M.Auto.At.X-=2.;M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bAdvanceMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Source==X::From(B) && !M.bAdvanceMissing);
                assert(V.Sorry==(Route==1) && V.Solo==(Route==5));
                Key(K::Tab);Wait(6*Hz-1);
                assert(V.Now==P::Bench && V.Item==1 && !Order.Active());
                if (First==2) Key(K::Tab);
                Key(K::One);assert(V.Now==P::Bench && V.Item==First);
                Key(K::E);Wait(4*Hz-1);assert(V.Now==P::Inspect && !V.Seen);
                Wait(1);assert(V.Now==P::Bench && V.Seen==First && V.Item!=First);
                Resume(K::M,P::Bench);
                Key(K::Tab);Key(K::E);Wait(4*Hz);assert(V.Seen==First && V.Item!=First);
                Key(K::E);Wait(2*Hz);Resume(K::BackSpace,P::Bench);
                Key(K::E);Wait(4*Hz);assert(V.Now==P::Choose && V.Seen==3);
                Key(K::E);assert(V.Now==P::Bench);Key(K::One);Resume(K::I,P::Choose);
                Key(K::Three);
                if (Route>=5) assert(V.Now==P::Choose && !V.Pick);
                else {assert(V.Now==P::Tune);Key(K::Tab);assert(V.Now==P::Choose && !V.Pick);}
                Key(K::Two);Wait(6*Hz);Key(K::One);
                assert(V.Now==P::Review && V.Reconsider && Order.Pick==2);
                Wait(4*Hz-1);
                assert(V.Now==P::Choose && !Order.Pick && Book.Encode()==Original);
                Key(Number(Pick));
                if (Pick==3)
                {
                    assert(V.Now==P::Tune && V.Gain==2);
                    if (Miss)
                    {
                        Key(Number(Miss));Key(K::E);Wait(3*Hz);
                        assert(V.Now==P::Trial && V.Peak()!=-6 && !V.Tuned);
                        assert(std::string_view(V.Key())==(Miss<V.Need() ? "m52_low":"m52_high"));
                        Wait(Hz);assert(V.Now==P::Tune && !V.Tuned && V.Gain==Miss);
                    }
                    Key(Number(V.Need()));Key(K::E);Wait(Hz);Resume(K::M,P::Tune);
                    assert(V.Peak()==-6 && !V.Tuned);
                    Key(K::E);Wait(4*Hz);assert(V.Now==P::Live && V.Tuned);
                }
                Resume(K::BackSpace,Pick==3 ? P::Live:P::Answer);
                Wait(10*Hz-1);assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==52);
                if (Miss && Pick!=3)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original && !Order.Active());
                    Wait(6*Hz);Key(K::E);Wait(4*Hz);
                    Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Key(K::I);assert(M.Chapters.Open);Key(Number(Pick));
                }
                else Key(K::E);
                assert(Book.Page==53 && Book.Choice[52]==Pick && !V.Active() && !Order.Active());
                assert(M.AdvanceCues.empty() && M.Story.Lead!=Hero::Utyug && Book.Friendship()==B.Friendship());
                assert(Book.CrewLift()==(Route==1 && Pick!=2));
                assert(Book.OpenBox()==(Route<=2 && Pick==3) && Read()==Book.Encode());
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Route<<','<<First<<','<<Pick<<','<<(Pick!=3 && Miss)<<','<<(Pick==3 ? Miss:0)<<','
                    <<Restarts<<','<<Book.OpenBox()<<','<<Book.CrewLift()<<','<<Expected.size()<<'\n';
                if (!M.Chapters.Open) Key(K::I);
                Key(K::BackSpace);assert(Book.Page==52 && Book.Encode()==Original && Read()==Original);
                ++Runs;Resumes+=Restarts;
            }
        }
    }
    assert(Runs==216 && Resumes==936 && Bad==90 && Csv);
    std::printf("Advance: %d runs, %d restores, %d protected files\n",Runs,Resumes,Bad);
}
