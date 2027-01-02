// №45. Нажатия через TickChapters, восстановление из ChapterReading.p35story.
// Методы 0–5 — пропуск, оба края окна, повтор, помощь Царёва, отказ после промаха.
void SpareRuns(const fs::path& Root)
{
    namespace S=PosadkaSpare;
    using P=S::Phase;
    using Voice=S::Voice;
    using Event=S::Event;
    FPaths::Root=(Root/"spare45").string();
    assert(fs::create_directories(Root/"spare45"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"spare-runs.csv");
    Csv<<"hz,joint41,mother42,edit43,route44,key45,method,tap_frame,misses,assisted,"
          "coin45,mix48,hand_frames,exit_frames,ready_frames,slot,resumes\n";
    int Trials=0,Series=0,Bad=0,Restores=0,Assisted=0,Shared=0,Recorded=0,Missed=0;
    for (int Joint:{0,1}) for (int Mom=1;Mom<=2+Joint;++Mom) for (bool Edit:{false,true}) for (int Gate:{1,2,3})
    {
        S::Reading B;
        while (B.Page<44)
        {
            const int N=B.Page;
            assert(B.Record(N==42 ? Mom:N==7 || N==8 || N==11 || N==19 || N==20 || N==34 ? 3:
                N==12 || N==18 || N==22 ? 2:1,true));
            if (N==41) B.JointCall=Joint;
            if (N==43) B.ShortCut=Edit;
        }
        const auto Previous=B.Encode();
        assert(B.Record(Gate,true));
        const auto Original=B.Encode();
        const bool Share=Joint && Mom!=2 && Gate!=2;
        assert(B.MayShareKey()==Share);
        auto Next=B;assert(Next.Record(1,true));
        const auto Pending="S45/010/"+Original;
        std::vector<std::string> Broken{"S45/","S45/110/","S45/020/","S45/000/"+Original,"S45/410/"+Original,
            "S45/201/"+Original,"S45/120/"+Original,"S45/011/"+Original,"S45/040/"+Original,"S45/034/"+Original,
            "S45/020-"+Original,"S45/020/"+Previous,"S45/020/"+Next.Encode(),"S45/100/"+Pending,
            "S45/020/K44/1N/"+Previous,Pending+"."};
        if (!Share) Broken.push_back("S45/023/"+Original);
        for (const auto& Entry:Broken)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.SpareOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=2+Share;++Pick) for (int Method=0;Method<6;++Method)
        {
            const bool Take=Method!=0 && Method!=5;
            const auto Chosen=std::string(Take ? "S45/020/":"S45/030/")+Original;
            const auto Done=std::string(Take ? "S45/02":"S45/03")+char('0'+Pick)+"/"+Original;
            const auto Give=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            const auto Sound=Pick==1 ? Event::Friend:Pick==2 ? Event::Glove:Event::Crew;
            std::string Accepted,Follow;
            ++Series;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Change;
                auto& Book=M.Chapters.Book;
                auto& Order=M.SpareOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                const auto Cue=[&](Event Id)
                {
                    assert(!M.SpareCues.empty() && M.SpareCues.back()==Id && M.WallCues.empty() && M.LatchCues.empty());
                    assert(M.Jammed==(Gate==2));
                };
                const auto Quiet=[&](){assert(M.SpareCues.empty() && M.WallCues.empty() && M.LatchCues.empty());};
                int Resumes=0,Tap=0,Misses=0;
                const auto Resume=[&](K Stop,const std::string& Disk,P Phase)
                {
                    const auto Saved=Order;
                    assert(Order.Active() && V.Progress()==Order && Read()==Disk);
                    Key(Stop);Quiet();
                    assert(!V.Active() && Read()==Disk && Book.Page==45);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order==Saved && !M.LatchOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==Order);
                    assert(!V.Assist && !V.Marked && V.Jammed==(Gate==2) && V.Share==Share);
                    assert(Read()==Disk && !Book.CoinTake);
                    ++Resumes;
                };

                const auto Yard=S::Road::Yard;
                M.Auto.At={100.*Yard.X,100.*Yard.Y,0.};
                assert(!M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Key(K::E);assert(!V.Active());
                M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
                Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
                M.Auto.At.X-=2.;M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bSpareMissing);
                Key(K::E);assert(V.Now==P::Arrival && !M.bSpareMissing);Cue(Event::Arrival);
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                for (auto Who:{Voice::Mother,Voice::Utug,Voice::Tsarev})
                {
                    assert(V.Speaker()==Who);Wait(2*Hz-Frame()%(2*Hz));
                }
                assert(V.Now==P::Table && !Order.Active());Quiet();
                Key(K::E);assert(V.Wrong && !V.Item && Read()==Original);
                for (int Item:{1,3,2})
                {
                    Key(Item==1 ? K::One:Item==2 ? K::Two:K::Three);
                    assert(V.Now==P::Inspect && V.Item==Item && !V.Wrong);
                    Cue(Item==1 ? Event::Spare:Item==2 ? Event::Ring:Event::Coin);
                    assert(V.Speaker()==(Item==3 ? Voice::Tsarev:Voice::Utug));
                    const auto Seen=std::string("S45/")+char('0'+Item)+"00/"+Original;
                    Wait(2*Hz-1);assert(V.Now==P::Inspect && Read()==Seen);
                    if (Item==2) Resume(K::M,Seen,P::Table);
                    else Key(K::None);
                    assert(V.Now==P::Table);Quiet();
                    Key(K::E);
                    if (Item!=2) assert(V.Wrong && V.Now==P::Table && Read()==Seen);
                }
                assert(V.Now==P::Return && V.Speaker()==Voice::Mother && Read()==Pending);
                Cue(Event::Return);Wait(2*Hz);assert(V.Speaker()==Voice::Tsarev);
                Wait(2*Hz);assert(V.Now==P::Offer);Quiet();
                Key(K::One);Cue(Event::Roll);
                Wait(Hz);assert(V.Window());Key(K::E);assert(V.Marked && !Order.Recorded());
                // В незавершённом дубле даже удачная метка не даёт записи.
                Resume(K::I,Pending,P::Offer);
                const int Open=8*Hz/10,Close=12*Hz/10;
                if (!Method) Key(K::Two);
                else
                {
                    Key(K::One);Cue(Event::Roll);
                    if (Method>=3)
                    {
                        if (Method==3) {Wait(Open-1);assert(!V.Window());Key(K::E);}
                        else {Wait(Close-1);assert(V.Window());Key(K::None);}
                        assert(V.Now==P::Miss && !Order.Recorded() && Read()==Pending);
                        Cue(Event::Miss);++Misses;
                        Key(Method==3 ? K::E:Method==4 ? K::Two:K::One);
                        Wait(2*Hz-2);assert(V.Now==P::Miss && Read()==Pending);Cue(Event::Miss);
                        Wait(1);
                    }
                    if (Take)
                    {
                        assert(V.Now==P::Roll && !V.T && V.Assist==(Method==4));Cue(Event::Roll);
                        Tap=Method==1 ? Open:Method==2 ? Close-1:Hz;
                        Wait(Tap-1);assert(!V.Marked);Key(K::None);
                        if (Method!=4) {assert(V.Window() && Frame()==Tap);Key(K::E);}
                        assert(V.Marked && !Order.Recorded() && Read()==Pending);
                        Wait(4*Hz-1-Frame());assert(V.Now==P::Roll);Key(K::None);
                        assert(V.Now==P::Listen && V.Speaker()==Voice::Tsarev && Read()==Chosen);
                        Cue(Event::Listen);Wait(2*Hz);assert(V.Speaker()==Voice::Utug);
                        Resume(K::BackSpace,Chosen,P::Choose);
                    }
                }
                assert(V.Now==P::Choose && Order.Recorded()==Take && Read()==Chosen);Quiet();
                Key(K::E);
                if (Take) {assert(V.Now==P::Listen);Cue(Event::Listen);Wait(4*Hz);}
                assert(V.Now==P::Choose && Read()==Chosen);Quiet();
                if (!Share) {Key(K::Three);assert(V.Now==P::Choose && !V.Pick);}
                Key(Give);assert(V.Now==P::Hand && Read()==Done && !V.T);Cue(Sound);
                Wait(Hz);Resume(K::M,Done,P::Hand);Cue(Sound);
                for (auto Who:{Voice::Utug,Pick==3 ? Voice::Mother:Voice::Tsarev,Voice::Utug})
                {
                    assert(V.Speaker()==Who);Wait(2*Hz-1);Key(K::E);
                }
                assert(V.Now==P::Exit && !V.T && V.Speaker()==Voice::Utug);Cue(Event::Exit);
                Wait(2*Hz);assert(V.Speaker()==Voice::Tsarev);
                Wait(2*Hz);assert(V.Now==P::Review && !V.Ready());Quiet();
                Key(K::One);assert(V.Now==P::Choose && !Order.Pick && Read()==Chosen);
                Key(Give);Wait(10*Hz);Resume(K::BackSpace,Done,P::Hand);
                if (Edit) {Key(K::R);assert(V.Now==P::Arrival);Key(K::BackSpace);}
                else {Key(K::BackSpace);Key(K::BackSpace);}
                assert(!V.Active() && !Order.Active() && Read()==Original);
                Store(Done);M.BeginChapters();Key(K::E);assert(V.Now==P::Hand);
                ++Resumes;Wait(10*Hz);assert(V.Now==P::Review && !V.T);
                Wait(Open-1);assert(!V.Ready());Key(K::E);
                assert(V.Ready() && Frame()==Open && Book.Page==45 && Read()==Done);
                M.Camera=false;Key(K::E);M.Camera=true;
                assert(!V.Active() && Book.Page==45 && Read()==Done);Quiet();
                Key(K::E);assert(V.Now==P::Hand);++Resumes;
                Wait(10*Hz+Open);Key(K::E);assert(!V.Active() && !Order.Active());Quiet();
                assert(Book.Page==46 && Book.Choice[45]==Pick && Book.CoinTake==Take);
                assert(Book.ShortCut==Edit && Book.JointCall==Joint && Book.Encode()==Read() && M.ChapterWarning.IsEmpty());
                if (Hz==30) Accepted=Read();
                else assert(Accepted==Read());
                assert(!M.ChapterRole());Key(K::I);assert(M.Chapters.Open);
                Key(K::One);assert(Book.Page==46);Key(K::I);
                assert(M.PassKey() && M.ChapterRole());Key(K::I);
                Key(K::E);assert(!M.WallCues.empty() && M.SpareCues.empty());
                Key(Edit ? K::Three:K::One);assert(Book.Page==47);Quiet();
                Key(K::Two);assert(Book.Page==48 && Book.OptionsNow().Count()==1+Take);
                const auto Listen=[&]()
                {
                    Key(K::E);assert(M.Chapters.Tape==0. && !M.Jammed && M.WallCues.empty());
                    assert(!M.SpareCues.empty() && M.SpareCues.back()==Event::Listen);
                };
                const auto Silence=[&](){Quiet();assert(M.Chapters.Tape<0.);};
                if (Take)
                {
                    Listen();Key(K::I);Silence();assert(!M.Chapters.Open);
                    Key(K::I);Listen();Key(K::Tab);Silence();
                    assert(M.PassKey() && !M.ChapterRole());Key(K::E);Silence();
                    assert(M.PassKey() && M.ChapterRole());
                    Listen();Wait(4*Hz-1);assert(M.Chapters.Tape>=0.);
                    Key(K::None);Silence();
                    Listen();Key(K::BackSpace);Silence();assert(Book.Page==47);
                    Key(K::Two);Listen();
                }
                else {Key(K::E);Silence();}
                Key(K::Two);Silence();
                if (!Take) {assert(Book.Page==48);Key(K::Enter);}
                assert(Book.Page==49 && Book.CoinMix()==Take && !M.ChapterRole());
                if (Hz==30) Follow=Read();
                else assert(Follow==Read());
                Key(K::BackSpace);assert(Book.Page==48 && !Book.CoinMix() && Book.CoinTake==Take);
                Key(K::BackSpace);Key(K::BackSpace);assert(Book.Page==46 && Read()==Accepted);
                Key(K::BackSpace);assert(Book.Page==45 && Read()==Original && !Book.CoinTake);
                Key(K::BackSpace);assert(Book.Page==44 && Read()==Previous);
                assert(Resumes==6+Take);
                Csv<<Hz<<','<<Joint<<','<<Mom<<','<<Edit<<','<<Gate<<','<<Pick<<','<<Method<<','<<Tap
                   <<','<<Misses<<','<<(Method==4)<<','<<Take<<','<<Take<<','<<6*Hz<<','<<4*Hz<<','
                   <<Open<<','<<Done.size()<<','<<Resumes<<'\n';
                ++Trials;Restores+=Resumes;Assisted+=Method==4;Shared+=Pick==3;Recorded+=Take;Missed+=Misses;
            }
        }
    }
    assert(Trials==1224 && Series==408 && Bad==502 && Restores==8160 && Assisted==204 && Missed==612);
    assert(Shared==144 && Recorded==816 && Csv);
    std::printf("SpareMode: %d trials, %d matched, %d rejected, %d resumes, %d assisted, %d misses, %d takes, %d shared\n",
        Trials,Series,Bad,Restores,Assisted,Missed,Recorded,Shared);
}
