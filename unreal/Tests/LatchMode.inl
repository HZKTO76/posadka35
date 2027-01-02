// №44. Ввод по кадрам через TickChapters и файл ChapterReading.p35story.
// Подменены только объекты движка. Сравниваем журнал после каждого выбора.
void LatchRuns(const fs::path& Root)
{
    namespace S=PosadkaLatch;
    using P=S::Phase;
    using Voice=S::Voice;
    using Event=S::Event;
    FPaths::Root=(Root/"latch44").string();
    assert(fs::create_directories(Root/"latch44"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"latch-runs.csv");
    Csv<<"hz,home34,joint41,mother42,edit43,route44,method,tap_frame,misses,assisted,"
          "answer_frames,tray_frames,ready_frames,slot,shared45,violent,resumes\n";
    int Trials=0,Series=0,Bad=0,Restores=0,Assisted=0,Shared=0,Fights=0,Missed=0;
    for (int Home:{1,2,3}) for (int Joint:{0,1}) for (int Mom=1;Mom<=2+Joint;++Mom) for (bool Edit:{false,true})
    {
        S::Reading B;
        while (B.Page<43)
        {
            const int N=B.Page;
            assert(B.Record(N==34 ? Home:N==42 ? Mom:N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
                N==12 || N==18 || N==22 || N==41 ? 2:1,true));
            if (N==41) B.JointCall=Joint;
        }
        const auto Previous=B.Encode();
        assert(B.Record(1,true));B.ShortCut=Edit;
        const auto Original=B.Encode();
        auto Next=B;assert(Next.Record(1,true));
        const auto Pending="K44/1N/"+Original;
        std::vector<std::string> Broken{"K44/","K44/1","K44/1N/","K44/0N/"+Original,
            "K44/4Y/"+Original,"K44/1Z/"+Original,"K44/2Y/"+Original,"K44/3Y/"+Original,
            "K44/1Y-"+Original,"K44/1Y/"+Previous,"K44/1Y/"+Next.Encode(),"K44/1N/"+Pending,
            "K44/1N/X43/72/"+Previous,Pending+"."};
        if (Home==1) Broken.push_back("K44/3N/"+Original);
        for (const auto& Entry:Broken)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.LatchOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        assert(B.NeighbourWitness()==(Home==2) && B.Extra(34)==(Home==3));
        for (int Route=1;Route<=2+(Home!=1);++Route) for (int Method=0;Method<(Route==1 ? 4:1);++Method)
        {
            std::string Accepted,Follow;
            ++Series;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Knock;
                auto& Book=M.Chapters.Book;
                auto& Order=M.LatchOrder;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int N){assert(N>=0);for (int I=0;I<N;++I) Key(K::None);};
                const auto Frame=[&](){return int(std::lround(V.T*Hz));};
                const auto Cue=[&](Event Id)
                {
                    assert(!M.LatchCues.empty() && M.LatchCues.back()==Id && M.WallCues.empty());
                    assert(M.Witness==(Home==2));
                };
                const auto Quiet=[&](){assert(M.LatchCues.empty() && M.WallCues.empty());};
                const auto CheckTape=[&]()
                {
                    assert(!M.WallCues.empty() && M.LatchCues.empty());
                    assert(M.WallCues.back()==(Edit ? PosadkaWall::Event::Edit:PosadkaWall::Event::Full));
                };
                const auto Done=std::string("K44/")+char('0'+Route)+(Route==1 ? "Y/":"N/")+Original;
                int Resumes=0,Tap=0,Misses=0;
                const auto Resume=[&](K Stop,bool Called)
                {
                    const auto Disk=Called ? Done:Pending;
                    assert(Order.Active() && V.Progress()==Order && Read()==Disk);
                    Key(Stop);Quiet();
                    assert(!V.Active() && Read()==Disk && Book.Page==44);
                    Order={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && !M.WallOrder.Active() && Order.Active());
                    assert(Order.Pick==Route && Order.Called==(Called && Route==1));
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);
                    assert(V.Now==(Called ? P::Answer:P::Wait) && !V.T && V.Progress()==Order);
                    assert(!V.Assist && !V.Early && V.Fire==(Home==3) && V.Neighbour==(Home==2));
                    assert(V.Edited==Edit && V.Honest==(Mom!=2) && Read()==Disk);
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
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bLatchMissing);
                Key(K::I);assert(M.Chapters.Open);Key(K::E);CheckTape();
                Key(K::Tab);Quiet();assert(M.Chapters.Tape<0.);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==P::Arrival && !M.bLatchMissing);Cue(Event::Arrival);
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                Wait(6*Hz-1);assert(V.Now==P::Choose && V.Evidence()==(Home!=1));Quiet();
                if (Home==1) {Key(K::Three);assert(V.Now==P::Choose);}
                Key(K::E);CheckTape();
                assert(V.Now==P::Replay && V.Speaker()==Voice::Viper);
                Wait(2*Hz);assert(V.Speaker()==(Edit ? Voice::None:Voice::Dyusha));
                Wait(2*Hz);Quiet();assert(V.Now==P::Choose && Read()==Original);
                Key(K::E);CheckTape();Key(K::R);Cue(Event::Arrival);
                Wait(6*Hz);Quiet();

                // Предупреждение не записывает драку. Оба возврата к выбору безопасны.
                const int Hold=8*Hz/10;
                Key(K::Two);assert(V.Now==P::Warn && !Order.Active());
                Wait(Hold-1);Key(K::E);assert(V.Now==P::Warn && Read()==Original);
                Key(K::One);assert(V.Now==P::Choose);
                Key(K::One);assert(V.Now==P::Wait && Read()==Pending);
                Key(K::One);assert(V.Now==P::Choose && !Order.Active() && Read()==Original);
                if (Route==1)
                {
                    const int Open=3*Hz/10,Close=7*Hz/10;
                    Key(K::One);Key(K::E);Cue(Event::Knock);
                    Wait(Open);assert(V.Window());
                    // Сбой камеры на втором ударе не засчитывает сигнал.
                    M.Camera=false;Key(K::E);M.Camera=true;
                    assert(!V.Active() && !Order.Called && Read()==Pending);Quiet();
                    Key(K::E);assert(V.Now==P::Wait);Key(K::E);
                    Wait(Open-1);assert(!V.Window());
                    Resume(K::BackSpace,false);
                    if (Method)
                    {
                        Key(K::E);Cue(Event::Knock);
                        if (Method==1)
                        {
                            Wait(Close-1);assert(V.Window());Wait(1);
                        }
                        else
                        {
                            if (Method==3) Wait(Open-1);
                            Key(K::E);
                            if (Method==2)
                            {
                                assert(V.Early && !V.Window());Cue(Event::Knock);
                                Wait(Open-1);
                            }
                        }
                        assert(V.Now==P::Miss && !V.Called && !Order.Called && Read()==Pending);
                        Cue(Event::Miss);++Misses;
                        Key(Method==2 ? K::Two:K::E);
                        Wait(2*Hz-2);assert(V.Now==P::Miss && Read()==Pending);Cue(Event::Miss);
                        Wait(1);
                        assert(V.Now==P::Wait && V.Assist==(Method==2));Quiet();
                    }
                    if (Method==2) Wait(15*Hz);
                    Key(K::E);assert(V.Now==P::First && !V.T);Cue(Event::Knock);
                    Tap=Method==0 ? Open:Method==1 ? Close-1:Hz/2;
                    Wait(Tap-1);assert(V.Now==P::First && !Order.Called && Frame()==Tap-1);
                    Wait(1);
                    if (Method!=2)
                    {
                        assert(V.Window() && Frame()==Tap && !Order.Called);
                        Key(K::E);
                    }
                    assert(V.Now==P::Second && V.Called && Order.Called && Read()==Done);
                    Cue(Event::Knock);
                    assert(M.LatchCues.size()==2);
                    Wait(Close-1);assert(V.Now==P::Second);Key(K::E);
                }
                else if (Route==2)
                {
                    Key(K::Two);Wait(Hold);assert(V.Now==P::Warn && !Order.Active());
                    Key(K::E);
                }
                else Key(K::Three);
                assert(V.Now==P::Answer && V.Pick==Route && !V.T && Read()==Done);
                const auto Sound=Route==1 ? Event::Neighbours:Route==2 ? Event::Fight:Event::Proof;
                Cue(Sound);
                Wait(Hz);Resume(K::I,true);Cue(Sound);
                const Voice Lines[3][3]={{Voice::Tsarev,Voice::Neighbour,Voice::Viper},
                    {Voice::Viper,Voice::Mother,Voice::Tsarev},
                    {Home==2 ? Voice::Neighbour:Voice::Utug,Voice::Viper,Voice::Mother}};
                for (auto Speaker:Lines[Route-1])
                {
                    assert(V.Speaker()==Speaker);
                    Wait(2*Hz-1);Key(K::E);
                }
                assert(V.Now==P::Tray && V.Speaker()==Voice::Viper && !V.T);
                Cue(Event::Tray);
                Wait(2*Hz);assert(V.Speaker()==Voice::Utug && Book.Page==44);
                Resume(K::M,true);
                Wait(6*Hz);assert(V.Now==P::Tray);
                Wait(4*Hz);assert(V.Now==P::Exit && !V.T);Cue(Event::Exit);
                Wait(4*Hz);assert(V.Now==P::Review && !V.Ready());Quiet();
                Resume(K::BackSpace,true);
                Wait(14*Hz);
                Key(K::One);assert(V.Now==P::Choose && !Order.Active() && Read()==Original);
                // Восстанавливаем сохранённый вариант, проверяем оба способа сброса.
                Key(K::BackSpace);assert(!V.Active());Store(Done);
                APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
                assert(Copy.LatchOrder.Pick==Route && !Copy.ChapterRole());
                Copy.Key(K::E,Hz);assert(!Copy.Motel.Knock.Active());
                Copy.Key(K::Tab,Hz);assert(Copy.ChapterRole());
                Copy.Key(K::E,Hz);assert(Copy.Motel.Knock.Now==P::Answer);
                if (Edit) {Copy.Key(K::R,Hz);assert(Copy.Motel.Knock.Now==P::Arrival);}
                else {Copy.Key(K::BackSpace,Hz);Copy.Key(K::BackSpace,Hz);}
                assert(!Copy.LatchOrder.Active() && Read()==Original);
                Store(Done);M.BeginChapters();Key(K::E);assert(V.Now==P::Answer);
                ++Resumes;Wait(14*Hz);assert(V.Now==P::Review && !V.T);
                Wait(Hold-1);assert(!V.Ready());Key(K::E);
                assert(V.Ready() && Frame()==Hold && Book.Page==44 && Read()==Done);
                Key(K::E);assert(!V.Active() && !Order.Active());Quiet();
                assert(Book.Page==45 && Book.Choice[44]==Route && Book.ShortCut==Edit && Book.JointCall==Joint);
                const bool Violent=Book.History().Record==PosadkaChapters::Profile::Violent;
                const bool Share=Joint && Mom!=2 && Route!=2;
                assert(Violent==(Route==2) && Book.MayShareKey()==Share && Book.OptionsNow().Count()==2+int(Share));
                assert(Book.Encode()==Read() && M.ChapterWarning.IsEmpty());
                if (Hz==30) Accepted=Read();
                else assert(Accepted==Read());
                Key(K::I);assert(M.Chapters.Open && M.ChapterRole());
                Key(K::Three);
                if (!Share) {assert(Book.Page==45);Key(K::One);}
                assert(Book.Page==46 && Book.Extra(45)==Share && !M.ChapterRole());
                if (Hz==30) Follow=Read();
                else assert(Follow==Read());
                Key(K::E);Quiet();
                Key(K::I);assert(M.PassKey() && M.ChapterRole());Key(K::I);
                Key(K::E);CheckTape();Key(K::BackSpace);Quiet();
                assert(Book.Page==45 && Read()==Accepted);
                Key(K::BackSpace);assert(Book.Page==44 && Read()==Original);
                Key(K::BackSpace);assert(Book.Page==43 && !Book.ShortCut && Read()==Previous);
                assert(Resumes==4+(Route==1));
                Csv<<Hz<<','<<Home<<','<<Joint<<','<<Mom<<','<<Edit<<','<<Route<<','<<Method<<','<<Tap
                   <<','<<Misses<<','<<(Method==2)<<','<<6*Hz<<','<<4*Hz<<','<<Hold<<','<<Done.size()
                   <<','<<Share<<','<<Violent<<','<<Resumes<<'\n';
                ++Trials;Restores+=Resumes;Assisted+=Method==2;Shared+=Share;Fights+=Violent;Missed+=Misses;
            }
        }
    }
    assert(Trials==510 && Series==170 && Bad==430 && Restores==2400 && Assisted==90 && Missed==270);
    assert(Fights==90 && Shared==168 && Csv);
    std::printf("LatchMode: %d trials, %d matched, %d rejected, %d resumes, %d assisted, %d misses, %d fights, %d shared\n",
        Trials,Series,Bad,Restores,Assisted,Missed,Fights,Shared);
}
