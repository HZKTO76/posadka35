// №48. Без прямой подмены результата. Проходим через TickChapters и диск.
void OpenAirRuns(const fs::path& Root)
{
    namespace X=PosadkaOpenAir;
    using P=X::Phase;
    FPaths::Root=(Root/"air48").string();
    assert(fs::create_directories(Root/"air48"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"openair-runs.csv");
    Csv<<"hz,route47,coin45,pick48,method,deal,first_frame,misses,help,resumes,options49,bytes\n";
    int Cases=0,Bad=0,Resumes=0;
    for (int Route:{1,2,3}) for (bool Coin:{false,true})
    {
        auto B=OpenAirReview::Book(Route);B.CoinTake=Coin;
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        std::vector<std::string> Broken{"A48/","A48/100/","A48/110/"+Prev.Encode(),"A48/100/"+Next.Encode(),
            "A48/101/"+Original,"A48/113/"+Original,"A48/300/"+Original,"A48/120/"+Original,
            "A48/000/"+Original,Original+"M",Original+"13"};
        if (!Coin) {Broken.push_back(Original+"L");Broken.push_back("A48/200/"+Original);}
        for (const auto& Entry:Broken)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.ConcertOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=1+Coin;++Pick) for (int Method=0;Method<6;++Method) for (int Deal:{1,2})
        {
            const K Choose=Pick==2 ? K::Two:K::One;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Concert;
                auto& Book=M.Chapters.Book;
                auto& Order=M.ConcertOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                int Restarts=0,Misses=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);
                    assert(!V.Active() && Read()==Disk && Book.Page==48 && M.ConcertCues.empty());
                    M.Steady=false;Key(K::BackSpace);M.Steady=true;
                    assert(Order==Saved && Read()==Disk);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.ConvoyOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order && !V.Assist);
                    assert(Read()==Disk && !Book.BothNamed);
                    ++Restarts;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Key(K::Tab);assert(!M.ChapterRole());Key(K::E);assert(!V.Active());
                M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
                Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                M.Auto.At.X+=(X::Radius+.01)*100.;Key(K::E);assert(!V.Active());
                M.Auto.At.X-=2.;M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bConcertMissing);
                Key(K::E);assert(V.Now==P::Entrance && !M.bConcertMissing);
                Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && Frame()==1);
                assert(V.Coin==Coin && V.Tow==(Route==3) && V.Single==(Route==2));
                Wait(6*Hz-Frame());assert(V.Now==P::Choose && M.ConcertCues.empty());
                if (!Coin) {Key(K::Two);assert(!V.Pick && V.Now==P::Choose);}
                Key(Choose);assert(V.Now==P::Check && V.Pick==Pick && M.ConcertCues.back()==P::Check);
                Wait(Hz);Resume(K::M,P::Check);
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && Order.Pick==Pick && !Order.Passed && M.ConcertCues.empty());
                Key(K::E);Wait(4*Hz);assert(V.Now==P::Drop && M.ConcertCues.back()==P::Drop);
                Wait(2*Hz);assert(V.Now==P::Answer);
                Key(K::Tab);assert(Frame()==1 && !V.Hits && M.Story.Lead==Hero::Tsarev);
                if (Method>=3)
                {
                    if (Method==3) {Wait(Hz*8/10-2);assert(!V.Window());Key(K::E);}
                    else Wait(Hz*13/10-1);
                    assert(V.Now==P::Miss && !Order.Passed);++Misses;
                    Key(K::One);assert(V.Now==P::Miss);
                    Key(Method==3 ? K::E:Method==4 ? K::One:K::Two);
                    Wait(2*Hz-3);assert(V.Now==P::Miss && !Order.Passed);
                    Key(K::None);
                    if (Method==5)
                    {
                        assert(V.Now==P::Choose && !Order.Active() && Read()==Original);
                        Key(Choose);Wait(4*Hz);
                    }
                    assert(V.Now==P::Drop && V.Assist==(Method==4));Wait(2*Hz);
                }
                const int At=Method==1 ? Hz*8/10:Method==2 ? Hz*13/10-1:Hz;
                if (Method!=4) for (int I=0;I<3;++I)
                {
                    Wait(2*I*Hz+At-Frame());assert(V.Window() && V.Hits==I);
                    Key(K::E);assert(V.Hits==I+1);
                }
                Wait(6*Hz-Frame());assert(V.Now==P::Play && V.Hits==3 && V.Assist==(Method==4));
                Resume(K::I,P::Play);Wait(8*Hz);assert(V.Now==P::Offer);
                Key(K::Two);assert(!V.Deal);
                Wait(6*Hz-1);assert(V.Decision());
                Key(K::One);assert(V.Now==P::Review && !V.Ready() && !Book.BothNamed);
                Key(K::One);assert(V.Deal==1 && V.Now==P::Review && Order.Deal==1);
                Wait(2*Hz-1);assert(!V.Deal && V.Now==P::Offer && !Order.Deal);
                Wait(6*Hz);Key(Deal==1 ? K::One:K::Two);
                Resume(K::BackSpace,P::Review);
                Wait(2*Hz-1);assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==48);
                if (Method==0)
                {
                    Key(K::R);assert(!Order.Active() && Read()==Original && V.Now==P::Entrance);
                    Key(K::BackSpace);Key(K::E);Wait(6*Hz);Key(Choose);
                    Key(K::BackSpace);Key(K::BackSpace);assert(!Order.Active() && Read()==Original);
                    Key(K::I);assert(M.Chapters.Open);
                    Key(Coin ? Choose:K::Enter);
                }
                else Key(K::E);
                assert(Book.Page==49 && !Order.Active() && !V.Active() && M.ConcertCues.empty());
                assert(Book.BothNamed==(Deal==1 && Method!=0) && Book.CoinMix()==(Pick==2));
                assert(!M.ChapterRole() && Book.OptionsNow().Count()==2+Book.BothNamed);
                assert(Read()==Book.Encode());
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);
                if (M.Chapters.Open) Key(K::I);
                Key(K::Tab);
                if (!M.ChapterRole()) assert(M.PassKey());
                assert(M.Story.Lead==Hero::Utyug);
                Key(K::I);Key(K::Three);
                if (!Book.BothNamed) {assert(Book.Page==49);Key(K::One);}
                assert(Book.Page==50 && Book.Extra(49)==Book.BothNamed);
                Key(K::BackSpace);assert(Book.Page==49 && Book.Encode()==Expected);
                Csv<<Hz<<','<<Route<<','<<Coin<<','<<Pick<<','<<Method<<','<<Deal<<','<<At<<','<<Misses<<','
                    <<(Method==4)<<','<<Restarts<<','<<Book.OptionsNow().Count()<<','<<Expected.size()<<'\n';
                Key(K::BackSpace);assert(Book.Page==48 && !Book.BothNamed && Read()==Original);
                ++Cases;Resumes+=Restarts;
            }
        }
    }
    assert(Cases==324 && Resumes==972 && Bad==72 && Csv);
    std::printf("OpenAir: %d runs, %d restores, %d protected files\n",Cases,Resumes,Bad);
}
