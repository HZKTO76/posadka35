// №46. Переезд в TickChapters. Проверяем границу ответа Дюши на последнем
// кадре до голоса и первом после него, затем перезагружаем журнал до №78.
void SidingRuns(const fs::path& Root)
{
    namespace S=PosadkaSiding;
    using P=S::Phase;
    using Event=S::Event;
    using Name=std::string_view;
    FPaths::Root=(Root/"siding46").string();
    assert(fs::create_directories(Root/"siding46"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"siding-runs.csv");
    Csv<<"hz,edit43,route44,key45,coin45,tape46,stop_frame,choice46,call_frames,hold_frames,"
          "play_frames,answer_frames,ready_frames,slot,resumes,engineer78\n";
    int Trials=0,Series=0,Bad=0,Restores=0,Stops=0,Late=0,Numbers=0,Cards=0;
    for (bool Edit:{false,true}) for (int Gate:{1,2,3}) for (int Spare=1;Spare<=2+(Gate!=2);++Spare)
        for (bool Coin:{false,true})
    {
        PosadkaChapters::Reading B;
        while (B.Page<45)
        {
            const int N=B.Page;
            assert(B.Record(N==44 ? Gate:N==7 || N==8 || N==11 || N==19 || N==20 || N==34 ? 3:
                N==12 || N==18 || N==22 ? 2:1,true));
            if (N==41) B.JointCall=true;
            if (N==43) B.ShortCut=Edit;
        }
        const auto Previous=B.Encode();
        assert(B.Record(Spare,true));B.CoinTake=Coin;
        const auto Original=B.Encode();
        auto Next=B;assert(Next.Record(1,true));
        const auto Pending="J46/0/"+Original;
        std::vector<std::string> Broken{"J46/","J46/0","J46/2/","J46/-/"+Original,"J46/4/"+Original,
            "J46/10/"+Original,"J46/1-"+Original,"J46/1/"+Previous,"J46/2/"+Next.Encode(),
            "J46/0/"+Pending,"J46/1/S45/021/"+Previous,Pending+"."};
        if (!Edit) Broken.push_back("J46/3/"+Original);
        for (const auto& Entry:Broken)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.SidingOrder.Here && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=2+Edit;++Pick) for (int Method=0;Method<(Pick==2 ? 1:3);++Method)
        {
            const int Final=Method==1 ? 2:Pick;
            const auto Play=std::string("J46/")+char('0'+Pick)+"/"+Original;
            const auto Done=std::string("J46/")+char('0'+Final)+"/"+Original;
            const auto Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            const auto Sound=Final==1 ? Event::Card:Final==2 ? Event::Keep:Event::Number;
            std::string Accepted,Follow;
            ++Series;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& V=M.Siding;
                auto& Book=M.Chapters.Book;
                auto& Order=M.SidingOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){assert(Frames>=0);for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                const auto Quiet=[&](){assert(M.SidingCues.empty() && M.WallCues.empty());};
                const auto Cue=[&](Event Id)
                {
                    assert(!M.SidingCues.empty() && M.SidingCues.back()==Id && M.WallCues.empty());
                };
                const auto CheckTape=[&](bool Short)
                {
                    assert(V.Muted()==Short);
                    Cue(!V.Part() ? Event::Lead:Short ? Event::Gap:Event::Reply);
                };
                const auto Park=[&]()
                {
                    const auto Point=S::Road::Stop;
                    M.Auto.At={100.*Point.X,100.*Point.Y,0.};
                };
                const auto Outside=[&](){M.Auto.At.X+=(S::Road::Radius+.01)*100.;};
                int Resumes=0;
                const auto Resume=[&](K Stop,const std::string& Disk,P Phase)
                {
                    const int Saved=Order.Pick;
                    assert(Order.Here && Read()==Disk);
                    Key(Stop);Quiet();
                    assert(!V.Active() && Read()==Disk && Book.Page==46);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && Order.Here && Order.Pick==Saved && !M.SpareOrder.Active());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && !V.T && Read()==Disk);
                    ++Resumes;
                };

                Park();
                assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Key(K::Tab);assert(!M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                Key(K::E);assert(!V.Active());
                M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
                Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                Outside();Key(K::E);assert(!V.Active());Park();
                M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
                M.Steady=false;Key(K::E);M.Steady=true;assert(!V.Active());
                Key(K::E);assert(V.Now==P::Call);
                Wait(Hz);M.Steady=false;Key(K::None);M.Steady=true;
                assert(!V.Active() && !Order.Here && Read()==Original);Quiet();
                Key(K::E);Wait(6*Hz);assert(V.Now==P::Hold);
                Outside();Key(K::None);Park();
                assert(!V.Active() && !Order.Here && Read()==Original);Quiet();
                Key(K::E);assert(V.Now==P::Call && !V.T);
                Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && !V.Active());Quiet();
                Key(K::E);assert(V.Now==P::Call);Key(K::I);
                assert(!V.Active() && !M.Chapters.Open && Read()==Original);
                Key(K::E);assert(V.Now==P::Call && !V.T);Cue(Event::Call);
                assert(V.Trusted==(Spare==1) && V.Shared==(Spare==3) && V.Edited==Edit && V.Fight==(Gate==2));
                for (const auto* Who:{"УТЮГ","ДЮША","ЦАРЁВ"})
                {
                    assert(Name(V.Who())==Who);Wait(2*Hz-1);assert(V.Now==P::Call);Key(K::None);
                }
                assert(V.Now==P::Hold && !V.T);Cue(Event::Hold);
                assert(Name(V.Who())=="ДЮША");Wait(2*Hz);assert(Name(V.Who())=="УТЮГ");
                Wait(2*Hz-1);assert(!Order.Here && Read()==Original);Key(K::None);
                assert(V.Now==P::Choose && Order.Here && !Order.Pick && Read()==Pending);Quiet();
                if (!Edit) {Key(K::Three);assert(V.Now==P::Choose && !Order.Pick);}
                Key(K::E);assert(V.Now==P::Preview);CheckTape(Edit);
                assert(!V.CanStop() && Name(V.Who())=="ВАЙПЕР");
                Wait(2*Hz);CheckTape(Edit);assert(Name(V.Who())==(Edit ? "ПАУЗА":"ДЮША"));
                Wait(2*Hz-1);assert(V.Now==P::Preview && Read()==Pending);Key(K::None);
                assert(V.Now==P::Choose);Quiet();
                if (Edit)
                {
                    Key(K::E);Key(K::One);assert(V.Compare);Key(K::One);assert(!V.Compare);
                    Key(K::One);Wait(4*Hz-3);assert(V.Original && !V.Compare && !V.T);CheckTape(false);
                    Wait(2*Hz);CheckTape(false);assert(Name(V.Who())=="ДЮША" && Read()==Pending);
                    Key(K::One);Wait(2*Hz-1);assert(!V.Original);CheckTape(true);
                    Wait(4*Hz);assert(V.Now==P::Choose && Read()==Pending);
                }
                Key(K::One);Key(K::Two);
                assert(V.Withhold && !V.CanStop() && V.Now==P::Play && !V.Part());
                Cue(Event::Lead);assert(Read()=="J46/2/"+Original);
                Key(K::BackSpace);Order={};Book={};M.BeginChapters();Key(K::E);
                assert(V.Now==P::Answer && V.Pick==2);Cue(Event::Keep);
                Wait(6*Hz);Key(K::One);assert(V.Now==P::Choose && Read()==Pending);
                Key(K::E);Wait(Hz);Resume(K::I,Pending,P::Choose);
                Key(Select);
                const int Tap=!Method ? -1:2*Hz-(Method==1);
                if (Pick!=2)
                {
                    assert(V.Now==P::Play && !V.T && Read()==Play);CheckTape(Pick==3);
                    Wait(Hz);Resume(K::M,Play,P::Play);CheckTape(Pick==3);
                    if (Method)
                    {
                        Wait(Tap);CheckTape(Pick==3);assert(Frame()==Tap && V.CanStop()==(Method==1));
                        assert(Name(V.Who())==(Method==1 ? "ВАЙПЕР":Pick==3 ? "ПАУЗА":"ДЮША"));
                        Key(K::Two);
                        if (Method==1) {assert(V.Now==P::Answer && !V.T);++Stops;}
                        else {assert(V.Now==P::Play && Read()==Play);++Late;}
                    }
                    if (Final!=2)
                    {
                        Wait(4*Hz-1-Frame());CheckTape(Pick==3);assert(V.Now==P::Play && Read()==Play);
                        Key(K::None);
                    }
                }
                assert(V.Now==P::Answer && !V.T && Order.Pick==Final && Read()==Done);Cue(Sound);
                Wait(Hz);Resume(K::BackSpace,Done,Final==2 ? P::Answer:P::Play);
                if (Final!=2) {CheckTape(Final==3);Wait(4*Hz);}
                assert(V.Now==P::Answer && !V.T);Cue(Sound);
                for (const auto* Who:{"ДЮША",Final==3 ? "УТЮГ":"ЦАРЁВ","ДЮША"})
                {
                    assert(Name(V.Who())==Who);Wait(2*Hz-1);assert(V.Now==P::Answer);Key(K::None);
                }
                assert(V.Now==P::Review && !V.Ready());Quiet();
                Key(K::One);assert(V.Now==P::Choose && !Order.Pick && Read()==Pending);
                Key(K::Two);assert(V.Now==P::Answer);
                if (Edit) {Key(K::R);assert(V.Now==P::Call);Key(K::BackSpace);}
                else {Key(K::BackSpace);Key(K::BackSpace);}
                assert(!V.Active() && !Order.Here && Read()==Original);
                Store(Done);M.BeginChapters();Key(K::E);++Resumes;
                Wait((Final==2 ? 6:10)*Hz);assert(V.Now==P::Review && !V.T);
                const int Hold=8*Hz/10;
                Wait(Hold-1);assert(!V.Ready());Key(K::E);
                assert(V.Ready() && Frame()==Hold && Book.Page==46 && Read()==Done);
                Key(K::E);assert(!V.Active() && !Order.Here);Quiet();
                assert(Book.Page==47 && Book.Choice[46]==Final && Book.ShortCut==Edit && Book.CoinTake==Coin);
                assert(Book.Choice[45]==Spare && Book.Encode()==Read() && M.ChapterWarning.IsEmpty());
                if (Hz==30) Accepted=Read();
                else assert(Accepted==Read());

                PosadkaChapters::Reading Later;
                assert(Later.Decode(Accepted));
                while (Later.Page<78) assert(Later.Record(Later.Page==48 && Coin ? 2:1,true));
                assert(Later.CoinMix()==Coin && Later.OptionsNow().Count()==2+(Final==3));
                assert(Later.Record(3,true)==(Final==3));
                if (Hz==30) Follow=Later.Encode();
                else assert(Follow==Later.Encode());
                Key(K::I);assert(M.Chapters.Open);
                Key(K::BackSpace);assert(Book.Page==46 && Read()==Original && Book.CoinTake==Coin);
                Key(K::E);
                // В читке нет остановки ленты на словах Дюши. Там прежний дубль №43.
                assert(M.SidingCues.empty() && !M.WallCues.empty() &&
                    M.WallCues.back()==(Edit ? PosadkaWall::Event::Edit:PosadkaWall::Event::Full));
                Key(K::BackSpace);Quiet();
                assert(Book.Page==45 && Read()==Previous && !Book.CoinTake);
                assert(Resumes==3+(Pick!=2));
                Csv<<Hz<<','<<Edit<<','<<Gate<<','<<Spare<<','<<Coin<<','<<Pick<<','<<Tap<<','<<Final<<','
                   <<6*Hz<<','<<4*Hz<<','<<(Pick==2 ? 0:Method==1 ? Tap:4*Hz)<<','<<6*Hz<<','
                   <<Hold<<','<<Done.size()<<','<<Resumes<<','<<(Final==3)<<'\n';
                ++Trials;Restores+=Resumes;Cards+=Final==1;Numbers+=Final==3;
            }
        }
    }
    assert(Trials==528 && Series==176 && Bad==400 && Restores==2016 && Stops==144 && Late==144);
    assert(Cards==192 && Numbers==96 && Csv);
    std::printf("SidingMode: %d trials, %d matched, %d rejected, %d resumes, %d stops, %d late, %d cards, %d numbers\n",
        Trials,Series,Bad,Restores,Stops,Late,Cards,Numbers);
}
