// №72. Прямой переход с последней реплики №71 до выбора семьи в №76.
// Журнал и TickChapters настоящие, управление камерой и креслом на стенде.
// Для всех трёх сцен у аэродрома проверяем ввод на одном кадре:
// две команды не открывают журнал, не меняют героя, не стирают префикс.
static void HangarPairs(APosadkaMode& M,const auto& V,const auto& O,const auto& Key,const auto& Read)
{
    const auto Before=O;
    const auto Phase=V.Now;
    const auto Lead=M.Story.Lead;
    const auto Page=M.Chapters.Book.Page;
    const auto Saved=Read();
    constexpr K Buttons[]={K::E,K::One,K::Two,K::Three,K::Tab,K::R,K::Enter,K::BackSpace,
                           K::I,K::F,K::G,K::M,K::PageDown,K::F6};
    for (auto A:Buttons) for (auto B:Buttons) if (A<B)
    {
        Key(A,B);
        assert(V.Now==Phase && O==Before && M.Chapters.Book.Page==Page);
        assert(!M.Chapters.Open && M.Story.Lead==Lead);
    }
    assert(Read()==Saved);
}

void CargoRuns(const fs::path& Root)
{
    namespace X=PosadkaCargo;
    using P=X::Phase;
    static_assert(X::Venue.X==PosadkaRelay::Venue.X && X::Venue.Y==PosadkaRelay::Venue.Y);
    static_assert(X::Radius==PosadkaRelay::Radius);
    FPaths::Root=(Root/"cargo72").string();
    assert(fs::create_directories(Root/"cargo72"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Button=[](int N){assert(N==1 || N==2);return N==1 ? K::One:K::Two;};
    std::ofstream Csv(Root/"cargo-runs.csv");
    Csv<<"hz,stub,radio_mark,pick71,strap,latch_first,start_ms,press_ms,hit72,call73,strap75,track76,loads,slot_bytes\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Hits=0;
    for (int Source=0;Source<4;++Source) for (int Pick:{1,2})
    {
        const bool Stub=Source>=2,Radio=Source%2;
        const int Cue=Stub ? 350:Radio ? 500:650;
        auto Prev=MidnightReview::Book(Stub ? 1:4);
        assert(Prev.Record(Pick==1 ? 2:1,true));
        Prev.ShowNotice=Source%3;
        const PosadkaRelay::Order Relay{true,!Radio,true,!Radio,Pick};
        const auto Prefix=Relay.Save(Prev,"");
        assert(Prefix.starts_with("R71/"));
        auto Book=Prev;
        assert(Book.Record(Pick,true));
        Book.RadioMark=Radio;
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.CargoOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"C72/","C72/00000/","C72/13000/","C72/10100/","C72/11010/","C72/11110/",
            "C72/12301/","C72/12313/","C72/12320/","C72/1a000/","C72/10000-"})
            Reject(Part+Disk);
        Reject("C72/10000/"+Prev.Encode());
        for (int Strap:{1,2}) for (int PressMs:{400,500,700,0}) for (int Hz:{30,60,120})
        {
            const bool Hit=PressMs>=Cue;
            auto After=Book;
            assert(After.Record(Hit ? 1:2,true));
            After.TowStrap=Strap;
            const int Beat=12*Hz/5,Start=Loads;
            const int Side=Pick==1 ? Strap:3-Strap;
            Store(Prefix);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Cargo;
            auto& O=M.CargoOrder;
            const auto Begin=[&]()
            {
                B={};O={};M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.ChapterRole());
            };
            const auto Restore=[&]()
            {
                const auto Was=O;
                assert(!V.Active() && M.CargoCues.empty());
                assert(O.Valid(B) && Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Tsarev;Begin();
                assert(M.Auto.DriverSeat.Partner && O==Was && !M.RelayOrder.Active());
                assert(B.Encode()==Disk && !B.TowStrap && B.FlightStub==Stub && B.RadioMark==Radio);
                ++Loads;
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const bool Active=V.Active();
                const auto At=M.Auto.At;
                if (!M.TickChapters(1.f/Hz))
                {
                    assert(!Active && !V.Active());M.TickDuo();
                }
                M.User.Key=M.User.Chord=K::None;
                assert(At.X==M.Auto.At.X && At.Y==M.Auto.At.Y && At.Z==M.Auto.At.Z);
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Watch=[&]()
            {
                assert(V.Parts() && !V.T && !M.CargoCues.empty() && M.CargoCues.back()==V.Now);
                const auto Pending=M.CargoCues;
                Wait(V.Parts()*Beat);
                // На границе последней реплики Tick не отменяет очередь устройства.
                assert(!V.HasSound() && M.CargoCues==Pending);
            };
            Begin();assert(!M.Auto.DriverSeat.Partner && M.RelayOrder==Relay);
            M.Auto.At={100.*PosadkaRelay::Venue.X,100.*PosadkaRelay::Venue.Y,0.};
            Key(K::E);assert(M.Motel.Relay.Now==PosadkaRelay::Phase::Answer);
            Wait(6*Beat);Key(K::E);
            assert(!M.Motel.Relay.Active() && !M.RelayOrder.Active() && !M.ChapterRole());
            assert(Read()==Disk && B.Encode()==Disk && B.Page==72);
            assert(B.FlightStub==Stub && B.RadioMark==Radio);
            const auto Starts=M.MotelStarts;
            HangarPairs(M,V,O,Key,Read);
            Key(K::E);Key(K::Tab,K::E);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=true;Key(K::Tab);assert(M.ChapterRole() && M.Auto.DriverSeat.Partner);
            M.Auto.At.Y+=100.*X::Radius+1.;Key(K::E);M.Auto.At.Y-=100.*X::Radius+1.;
            M.Steady=false;Key(K::E);M.Steady=true;
            M.Walker=true;Key(K::E);M.Walker=false;
            M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
            M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
            Key(K::E,K::One);Key(K::E,K::R);
            assert(M.MotelStarts==Starts && !V.Active() && Read()==Disk);
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bCargoMissing && M.CargoCues.empty());
            Key(K::E);assert(V.Now==P::Entry && !M.bCargoMissing);
            assert(V.Tape==(Pick==2) && V.City==B.First(70) && V.Warned==B.First(69));
            Wait(4*Beat-1);Key(K::M);assert(!V.Active() && !O.Active() && Read()==Disk);
            Key(K::E);Watch();assert(V.Now==P::Choose && O.Entered);
            Key(K::One,K::Two);Key(K::Three);assert(V.Now==P::Choose);
            HangarPairs(M,V,O,Key,Read);
            Key(Button(3-Strap));Key(K::R);assert(V.Now==P::Entry && Read()==Disk && M.CargoCues.size()==1);
            Watch();Key(K::BackSpace);Restore();
            M.Auto.At.X-=600.;Key(K::E);assert(!V.Active());M.Auto.At.X+=600.;
            Key(K::E);assert(V.Now==P::Choose);
            Key(Button(Strap));assert(V.Now==P::Close && O.Strap==Strap);
            Wait(Beat);Key(K::I);Restore();Key(K::E);assert(V.Now==P::Close);Watch();
            assert(V.Now==P::Locks && !V.Mask);
            Key(K::One,K::Two);Key(K::E,K::One);assert(V.Now==P::Locks);
            Key(Button(Side));assert(V.Now==P::Latch && V.Side==Side);
            Wait(Beat/2-1);M.Camera=false;Key(K::None);M.Camera=true;
            assert(!O.Mask);Restore();Key(K::E);Watch();
            Key(Button(Side));Wait(Beat/2);assert(V.Now==P::Locks && O.Mask==Side);
            Key(Button(Side));assert(V.Now==P::Locks && O.Mask==Side);
            Key(Button(3-Side));Wait(Beat/2-1);Key(K::BackSpace);
            assert(O.Mask==Side);Restore();Key(K::E);assert(V.Now==P::Locks);
            Key(Button(3-Side));Wait(Beat/2);
            assert(V.Now==P::Alarm && O.Mask==3 && !O.Armed);
            Wait(3*Beat-1);Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Alarm);
            Watch();assert(V.Now==P::Standby && O.Armed);
            Key(K::E,K::Tab);assert(V.Now==P::Standby && M.ChapterRole());
            Key(K::E);Wait(Hz/2);Key(K::M);Restore();
            Key(K::E);assert(V.Now==P::Standby && !V.Pick);
            Key(K::E);assert(V.Now==P::Call);
            const int Limit=(145*Hz+99)/100; // Первый кадр на 1,45 с или позже.
            Wait(Limit);assert(V.Now==P::After && O.Pick==2);Watch();
            assert(V.Ready() && B.Encode()==Disk);
            Key(K::Tab);assert(V.Now==P::Standby && !O.Pick && O.Armed && M.ChapterRole());
            Key(K::E);assert(V.Now==P::Call && !V.T);
            assert(std::abs(V.Start()*1000.-Cue)<1.e-6 && std::abs(M.Chapters.CueStart()-V.Start())<1.e-6);
            // При каждом нажатии результат должен совпадать с читкой,
            // включая последний показанный кадр, которым закрывается окно.
            auto Scene=V;
            auto Desk=M.Chapters;Desk.Open=true;
            assert(!Desk.Step(1.f/Hz,true,false,false,true,false,0,true,true) && Desk.Running());
            const int FirstFrame=(Cue*Hz+999)/1000;
            for (int I=1;I<=Limit;++I)
            {
                assert(Desk.Window()==Scene.Window());
                auto Answer=Scene;
                auto Reader=Desk;
                const bool InTime=I>FirstFrame;
                Answer.Advance(1.f/Hz,0,true);
                assert(Reader.Step(1.f/Hz,true,false,false,false,true,0,true,true)==InTime);
                assert(Answer.Pick==(InTime ? 1:0) && Reader.Book.First(72)==InTime);
                Scene.Advance(1.f/Hz,0,false);
                assert(Desk.Step(1.f/Hz,true,false,false,false,false,0,true,true)==(I==Limit));
            }
            assert(Scene.Pick==2 && Desk.Book.Choice[72]==2);
            if (PressMs)
            {
                Wait(PressMs*Hz/1000);Key(K::E);
                assert((V.Now==P::After)==Hit);
            }
            if (!Hit)
            {
                Wait(Limit-PressMs*Hz/1000-int(PressMs!=0)-1);
                assert(V.Now==P::Call && !O.Pick);Key(K::None);
            }
            assert(V.Now==P::After && O.Pick==(Hit ? 1:2));
            Wait(6*Beat-1);Key(K::BackSpace);Restore();Key(K::E);
            assert(V.Now==P::After && V.Pick==(Hit ? 1:2));Watch();
            Key(K::E,K::Tab);assert(V.Ready() && B.Page==72 && !M.CargoCues.empty() && M.CargoCues.back()==P::After);
            HangarPairs(M,V,O,Key,Read);
            M.Camera=false;Key(K::E);M.Camera=true;
            Restore();Key(K::E);Watch();assert(V.Ready());
            if (Hz==60)
            {
                const auto PrevSlot=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(!M.ChapterWarning.IsEmpty() && B.Encode()==After.Encode());
                M.SaveChapters();assert(Read()==PrevSlot);
                M.ChapterWarning.clear();Begin();assert(O.Pick==(Hit ? 1:2) && B.Encode()==Disk);
                Key(K::E);Watch();assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(!V.Active() && !O.Active() && M.CargoCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.Page==73 && !M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
            const bool Help=!B.First(70) && B.ShowNotice,Access=Strap==2 || Hit,Track=Pick==2 && Hit;
            Csv<<Hz<<','<<Stub<<','<<Radio<<','<<Pick<<','<<Strap<<','<<Side<<','<<Cue<<','<<PressMs<<','
               <<Hit<<','<<Help<<','<<Access<<','<<Track<<','<<Loads-Start<<','<<Read().size()<<'\n';
            Key(K::Tab);assert(M.ChapterRole());Key(K::I);assert(M.Chapters.Open);
            assert(B.OptionsNow().Count()==(Help ? 2:1));Key(Help ? K::Two:K::Enter);
            assert(B.Page==74 && !M.ChapterRole());Key(K::Tab);Key(K::Enter);
            assert(M.Chapters.Running());Wait(Hz/2-1);Key(K::E);
            if (!Help) {assert(B.Page==74);Wait(Hz/5);Key(K::E);}
            assert(B.Page==75 && B.First(74) && !M.ChapterRole());
            Key(K::Tab);assert(B.OptionsNow().Count()==(Access ? 2:1));Key(Access ? K::Two:K::Enter);
            assert(B.Page==76 && B.OptionsNow().Count()==(Track ? 3:2));
            Key(Track ? K::Three:K::One);assert(B.Page==77 && B.Extra(76)==Track);
            PosadkaChapters::Reading Loaded;
            assert(Loaded.Decode(Read()) && Loaded.Encode()==B.Encode() && Loaded.TowStrap==Strap);
            for (int N=77;N>73;--N) Key(K::BackSpace);
            assert(B.Page==73 && B.TowStrap==Strap && Read()==After.Encode());
            Key(K::BackSpace);assert(B.Page==72 && !B.TowStrap && Read()==Disk);
            Key(K::I);Key(K::Tab);assert(M.ChapterRole());Key(K::E);Watch();
            Key(K::BackSpace);assert(O.Active() && !V.Active());Key(K::BackSpace);
            assert(!O.Active() && Read()==Disk && B.Page==72);
            ++Runs;if (Hit) ++Hits;
        }
    }
    assert(Runs==192 && Hits==108 && Loads==1536 && Bad==96 && Failed==64 && Csv.good());
    std::printf("Cargo: %d runs, %d hits, %d restores, %d malformed journals, %d save failures\n",Runs,Hits,Loads,Bad,Failed);
}
