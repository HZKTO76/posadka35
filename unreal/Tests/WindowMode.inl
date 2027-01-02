// №50. Сверка суммы, разговор с Викой и решение Царёва через настоящий TickChapters.
void WindowRuns(const fs::path& Root)
{
    namespace X=PosadkaWindow;
    using P=X::Phase;
    FPaths::Root=(Root/"seat50").string();
    assert(fs::create_directories(Root/"seat50"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"window-runs.csv");
    Csv<<"hz,signature49,waiver,receipt,answer,method,wrong,moves,restores,trust,bytes\n";
    int Runs=0,Bad=0,Resumes=0;
    for (int Deal:{1,2,3}) for (bool Stamp:{false,true})
    {
        auto B=WindowReview::Book(Deal);B.Waiver=Stamp;
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        for (const auto& Entry:std::vector<std::string>{"W50/","W50/00/","W50/10/"+Prev.Encode(),
            "W50/02/"+Next.Encode(),"W50/2/"+Original,"W50/20/"+Original,"W50/14/"+Original,
            "W50/0:/"+Original,"W50/0//"+Original,"W50/03." + Original,"W50/00/D49/111/"+Original})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.WindowOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick:{1,2,3}) for (int Method=0;Method<5;++Method)
        {
            const K Choose=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Window;
                auto& Book=M.Chapters.Book;
                auto& Order=M.WindowOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                int Restarts=0,Errors=0,Moves=0;
                const auto Resume=[&](K Stop,P Phase)
                {
                    const auto Saved=Order;
                    const auto Disk=Read();
                    assert(Order.Active() && V.Progress()==Order && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    Key(Stop);assert(!V.Active() && Read()==Disk && Book.Page==50 && M.WindowCues.empty());
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.ContractOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order && V.Row==V.Target());
                    assert(Read()==Disk && Book.Waiver==Stamp);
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
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bWindowMissing);
                Key(K::E);assert(V.Now==P::Entry && V.Stamped==Stamp && !M.bWindowMissing);
                const int Receipt=Deal==1 ? 14:Deal==2 ? 35:71;
                assert(V.TicketNo()==Receipt && V.Deal==Deal);
                Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
                Wait(8*Hz-Frame());assert(V.Now==P::Ticket);
                Wait(4*Hz);assert(V.Now==P::Scan && M.WindowCues.empty() && V.Row==2);
                const auto Move=[&](K Input)
                {
                    int From=V.Row;
                    const auto Cues=M.WindowCues.size();
                    Key(Input);
                    const int To=std::clamp(From+(Input==K::One ? -1:1),0,3);
                    assert(V.Row==To && V.Moving()==(From!=To));
                    if (From!=To)
                    {
                        ++Moves;assert(M.WindowCues.size()==Cues+1);
                        const int Count=(16*Hz+99)/100;
                        assert(std::abs(V.Ruler()-From)<1. && std::abs(V.Ruler()-To)<1.);
                        Key(K::E);Key(Input);assert(V.Now==P::Scan && V.Row==To);
                        Wait(Count-3);assert(!V.Moving() && V.Ruler()==To);
                    }
                    else assert(M.WindowCues.size()==Cues);
                };
                const auto Seek=[&](int Index)
                {
                    while (Index!=V.Row) Move(Index>V.Row ? K::Two:K::One);
                };
                if (Method==1 || Method==2)
                {
                    for (int Wrong:{2,3,1,0}) if (Wrong!=V.Target())
                    {
                        Seek(Wrong);Key(K::E);assert(V.Now==P::Wrong && !Order.Active());
                        ++Errors;Wait(4*Hz);assert(V.Now==P::Scan && V.Row==Wrong && Read()==Original);
                    }
                }
                if (Method==2 || Method==3)
                {
                    Seek(0);Move(K::One);Seek(3);Move(K::Two);
                    Key(K::Three);assert(V.Now==P::Ticket && V.Assisted);
                    Wait(4*Hz);assert(V.Row==3 && V.Now==P::Scan);
                }
                if (Method==4)
                {
                    Seek(V.Target());Key(K::E);Wait(8*Hz-1);assert(!Order.Active());
                    Key(K::M);assert(!V.Active() && Read()==Original);
                    Key(K::E);Wait(12*Hz);assert(V.Now==P::Scan && V.Row==2);
                }
                Seek(V.Target());Key(K::E);assert(V.Now==P::Proof);Wait(8*Hz);
                assert(V.Now==P::Choose && V.Checked && !Order.Pick && Order.Assisted==(Method==2 || Method==3));
                Key(K::E);assert(V.Now==P::Proof);Resume(K::M,P::Choose);
                Key(Choose);assert(V.Now==P::Answer && V.Pick==Pick);
                Wait(3*Hz);Resume(K::F6,P::Answer);Wait(8*Hz);
                assert(V.Now==P::Review && !V.Ready());
                Key(K::One);assert(V.Now==P::Review && V.Pick==Pick && Order.Pick==Pick);
                Wait(4*Hz-1);assert(!Order.Pick && V.Now==P::Choose);
                Key(Choose);Resume(K::BackSpace,P::Answer);
                Wait(12*Hz-1);assert(!V.Ready());Key(K::E);assert(V.Ready() && Book.Page==50);
                if (!Method)
                {
                    Key(K::R);assert(V.Now==P::Entry && Read()==Original && !Order.Active());
                    Wait(12*Hz);Seek(V.Target());Key(K::E);Wait(8*Hz);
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
                assert(Book.Page==51 && Book.Choice[50]==Pick && !V.Active() && !Order.Active());
                assert(M.WindowCues.empty() && Book.Waiver==Stamp && Book.Friendship()==B.Friendship()-(Pick==2));
                assert(Read()==Book.Encode() && Read()==Original.substr(0,Original.size()-1)+char('0'+Pick)+'.');
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Deal<<','<<Stamp<<','<<Receipt<<','<<Pick<<','<<Method<<','<<Errors<<','
                    <<Moves<<','<<Restarts<<','<<Book.Friendship()<<','<<Expected.size()<<'\n';
                if (!M.Chapters.Open) Key(K::I);
                Key(K::BackSpace);assert(Book.Page==50 && Book.Encode()==Original && Read()==Original);
                ++Runs;Resumes+=Restarts;
            }
        }
    }
    assert(Runs==270 && Resumes==810 && Bad==66 && Csv);
    std::printf("Window: %d runs, %d restores, %d protected files\n",Runs,Resumes,Bad);
}
