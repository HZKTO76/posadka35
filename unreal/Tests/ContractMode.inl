// №49. Два осмотра, проба с печатью и решение за Утюга через настоящий TickChapters.
void ContractRuns(const fs::path& Root)
{
    namespace X=PosadkaContract;
    using P=X::Phase;
    FPaths::Root=(Root/"sign49").string();
    assert(fs::create_directories(Root/"sign49"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"contract-runs.csv");
    Csv<<"hz,route47,named48,answer,method,stamp,first_frame,resumes,bytes\n";
    // Пробный запуск не должен зависеть от состояния пользовательского слота.
    for (int Slot:{0,1,2}) for (int Hz:{30,60,120})
    {
        const auto Original=Slot==2 ? std::string("broken-data"):Slot==1 ? ContractReview::Book(2).Encode():std::string{};
        if (Slot) Store(Original);
        APosadkaMode M;
        M.bStudioTrial=true;
        M.BeginChapters();
        assert(M.Chapters.Book.Page==49 && M.Chapters.Book.BothNamed && M.ChapterRole());
        assert(M.Story.Lead==Hero::Utyug && M.ChapterDisk.empty() && !M.ChapterWarning.IsEmpty());
        M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
        M.Key(K::E,Hz);
        assert(M.Motel.Contract.Now==P::Entry);
        for (int I=0;I<6*Hz;++I) M.Key(K::None,Hz);
        M.Key(K::One,Hz);
        for (int I=0;I<4*Hz;++I) M.Key(K::None,Hz);
        assert(M.ContractOrder.Seen==1 && M.ChapterDisk.empty());
        M.Key(K::BackSpace,Hz);M.Key(K::E,Hz);
        assert(M.Motel.Contract.Now==P::Desk && M.Motel.Contract.Seen==1);
        // Даже если UI очистит уведомление о режиме, запись остаётся заблокирована.
        M.ChapterWarning={};M.SaveChapters();
        assert(M.ChapterDisk.empty() && M.ChapterWarning.IsEmpty());
        if (Slot) assert(Read()==Original);
        else assert(!fs::exists(ChapterFile().c_str()));
        APosadkaMode Again;
        Again.bStudioTrial=true;Again.BeginChapters();
        assert(Again.Chapters.Book.Page==49 && !Again.ContractOrder.Active());
    }
    int Cases=0,Bad=0,Resumes=0;
    for (int Route:{1,2,3}) for (bool Public:{false,true})
    {
        auto B=ContractReview::Book(Route);B.BothNamed=Public;
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        std::vector<std::string> Broken{"D49/","D49/110/","D49/100/"+Prev.Encode(),"D49/100/"+Next.Encode(),
            "D49/101/"+Original,"D49/313/"+Original,"D49/800/"+Original,"D49/320/"+Original,
            "D49/000/"+Original,"D49/110/"+Original,"D49/20:/"+Original,Original.substr(0,Original.size()-1)+"P."};
        if (!Public) {Broken.push_back(Original.substr(0,Original.size()-1)+"O.");Broken.push_back("D49/400/"+Original);}
        for (const auto& Entry:Broken)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.ContractOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        // Читка, ранний и поздний промахи, обе границы окна, повтор, отказ от печати.
        for (int Pick=1;Pick<=2+Public;++Pick) for (int Method=0;Method<7;++Method)
        {
            const K Choose=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Contract;
                auto& Book=M.Chapters.Book;
                auto& Order=M.ContractOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                int Restarts=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);
                    assert(!V.Active() && Read()==Disk && Book.Page==49 && M.ContractCues.empty());
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.ConcertOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order && !V.Marked);
                    assert(Read()==Disk && !Book.Waiver);
                    ++Restarts;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(!M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Key(K::E);assert(!V.Active());
                M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
                Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                M.Auto.At.X+=(X::Radius+.01)*100.;Key(K::E);assert(!V.Active());
                M.Auto.At.X-=2.;M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bContractMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Public==Public && !M.bContractMissing);
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                Wait(6*Hz-Frame());assert(V.Now==P::Desk && M.ContractCues.empty());
                Key(K::E);assert(V.Now==P::Desk);
                if (!Public || Method==2)
                {
                    Key(K::Three);
                    if (Public) {assert(V.Now==P::Tape);Wait(4*Hz);assert(V.Heard());}
                    else assert(V.Now==P::Desk);
                }
                Key(Method%2 ? K::Two:K::One);Wait(4*Hz);
                assert(!V.Papers() && Order.Active());
                Key(Method%2 ? K::One:K::Two);Wait(4*Hz-1);Resume(K::M,P::Desk);
                assert(!V.Papers());Key(Method%2 ? K::One:K::Two);Wait(4*Hz);
                assert(V.Papers() && !V.Stamped);
                Key(K::E);assert(V.Now==P::Stamp);
                Wait(2*Hz);assert(V.Window() && std::string_view(V.Line())=="Подложи лист.");
                Key(K::E);assert(V.Marked && !Order.Stamped);Resume(K::BackSpace,P::Desk);
                Key(K::E);
                const int Start=(165*Hz+99)/100,End=220*Hz/100;
                const int At=Method==1 ? Start-1:Method==2 ? End:Method==3 ? Start:
                    Method==4 ? End-1:Method==5 ? 2*Hz:-1;
                if (At>=0) {Wait(At);Key(K::E);assert(V.Marked==(At>=Start && At<End));}
                Wait(4*Hz-Frame());
                if (Method<3 || Method==6)
                {
                    assert(V.Now==P::Miss && !Order.Stamped);
                    Key(K::One);Key(Method==1 ? K::Two:Method==2 ? K::E:K::One);
                    Wait(2*Hz-3);assert(!V.Retry() && V.Now==P::Miss);
                    Key(K::None);
                    if (Method==1)
                    {
                        assert(V.Now==P::Desk);Key(K::E);
                        Wait(2*Hz);Key(K::E);Wait(2*Hz-1);
                    }
                    else if (Method==2)
                    {
                        assert(V.Now==P::Stamp);Wait(2*Hz);Key(K::E);Wait(2*Hz-1);
                    }
                    else assert(V.Now==P::Choose);
                }
                const bool Stamp=Method>=1 && Method<=5;
                if (Stamp) {assert(V.Now==P::Seal && Order.Stamped);Wait(4*Hz);}
                assert(V.Now==P::Choose && V.Stamped==Stamp);
                if (!V.Heard()) {Key(K::Three);assert(!V.Pick && V.Now==P::Choose);}
                if (Pick==3 && !V.Heard())
                {
                    Key(K::E);Key(K::Three);Wait(4*Hz);assert(V.Heard());
                    Key(K::E);
                    if (!Stamp) {Wait(6*Hz);Key(K::One);}
                }
                Key(Choose);assert(V.Now==P::Answer && V.Pick==Pick && !V.Pair());
                Wait(2*Hz);assert(V.Pair()==(Pick!=2));
                Resume(K::F6,P::Answer);
                Wait(10*Hz);assert(V.Now==P::Review && !V.Ready());
                Key(K::One);assert(V.Now==P::Review && V.Pick==Pick && Order.Pick==Pick);
                Wait(2*Hz-1);assert(!V.Pick && V.Now==P::Desk && !Order.Pick && V.Stamped==Stamp);
                Key(K::E);if (!Stamp) {Wait(6*Hz);Key(K::One);}
                Key(Choose);
                Resume(K::BackSpace,P::Answer);
                Wait(12*Hz-1);assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==49);
                if (Method==0)
                {
                    Key(K::R);assert(!Order.Active() && Read()==Original && V.Now==P::Entry);
                    Wait(6*Hz);Key(K::One);Wait(4*Hz);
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
                assert(Book.Page==50 && !Order.Active() && !V.Active() && M.ContractCues.empty());
                assert(Book.Waiver==Stamp && Book.Choice[49]==Pick && Book.BothNamed==Public);
                assert(Read()==Book.Encode() && Read()==Original.substr(0,Original.size()-1)+char((Stamp ? 'M'-1:'0')+Pick)+'.');
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);
                if (!M.Chapters.Open) Key(K::I);
                Key(K::BackSpace);assert(Book.Page==49 && Book.Encode()==Original && !Book.Waiver);
                Csv<<Hz<<','<<Route<<','<<Public<<','<<Pick<<','<<Method<<','<<Stamp<<','<<At<<','
                    <<Restarts<<','<<Expected.size()<<'\n';
                ++Cases;Resumes+=Restarts;
            }
        }
    }
    assert(Cases==315 && Resumes==1260 && Bad==78 && Csv);
    std::printf("Contract: %d runs, %d restores, %d protected files\n",Cases,Resumes,Bad);
}
