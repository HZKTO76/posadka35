// Сочетания из двух разных нажатий должны целиком остаться у сцены.
// Считаем по фактическим TickLot, TickSpool и TickHalt, включая стоянку,
// сброс чужой контрольной точки, звонок с дороги и подтверждение.
bool SignalCommands(const fs::path& File)
{
    constexpr K Keys[]={K::E,K::Tab,K::R,K::BackSpace,K::Enter,K::One,K::Two,K::Three,
                       K::I,K::F,K::G,K::M,K::PageDown,K::F6};
    std::ofstream Csv(File);
    Csv<<"hz,chapter,phase,pairs,unhandled,changed,clock_lost\n";
    bool Ok=true;
    for (int Hz:{30,60,120})
    {
        const auto Probe=[&](const auto& Book,const auto& Place,auto Tick,auto Take,auto Order,
                             auto Cue,double At,auto InCue,auto AtChoice,auto AtReview)
        {
            using P=decltype(Cue);
            const auto Test=[&](const char* Name,P Phase,auto Start,bool Wrong=false)
            {
                int Pairs=0,Leaks=0,Mutations=0,Lost=0;
                const bool Active=Phase!=P::Idle;
                for (K Left:Keys) for (K Right:Keys) if (Left<Right)
                {
                    APosadkaMode M;
                    M.bChapterProbe=true; // Без записи поверх настоящей кампании.
                    M.Chapters.Book=Book;
                    M.Auto.At={100.*Place.X,100.*Place.Y,0.};
                    if (Book.Page==79 && !Active) M.Auto.At.X+=10000.;
                    const bool Partner=(Book.Page==78)!=Wrong;
                    M.Story.Lead=Partner ? Hero::Utyug:Hero::Tsarev;
                    M.Auto.DriverSeat.Partner=Partner;
                    auto& V=M.Motel.*Take;
                    auto& O=M.*Order;
                    O=Start;
                    assert(!O.Active() || O.Valid(Book));
                    if (Active)
                    {
                        M.Motel.Number=Book.Page;M.Motel.Now=PosadkaStarlet::Step::Bed;
                        V.Begin(Book,O);V.Now=Phase;V.T=Phase==Cue ? At:0.;
                        assert(V.Progress()==O && (Phase!=Cue || V.Window()));
                    }
                    M.User.Key=Left;M.User.Chord=Right;
                    ++Pairs;
                    Leaks+=!(M.*Tick)(1.f/Hz);
                    Mutations+=O!=Start || V.Now!=Phase || M.Chapters.Book.Page!=Book.Page ||
                        M.Auto.DriverSeat.Partner!=Partner || (Phase==Cue && V.Hit>=0.);
                    Lost+=Active && std::abs(V.Clock-1./Hz)>1.e-6;
                }
                Csv<<Hz<<','<<Book.Page<<','<<Name<<','<<Pairs<<','<<Leaks<<','<<Mutations<<','<<Lost<<'\n';
                Ok&=Pairs==91 && !Leaks && !Mutations && !Lost;
            };
            Test("park",P::Idle,decltype(InCue){});
            Test("saved",P::Idle,AtReview);
            if (Book.Page!=79) Test("other_driver",P::Idle,AtReview,true);
            Test("cue",Cue,InCue);
            Test("choice",P::Choice,AtChoice);
            Test("review",P::Review,AtReview);
        };
        const auto B=HaltReview::Book(true);
        auto Studio=B;assert(Studio.Undo());
        auto Lot=Studio;assert(Lot.Undo());
        using Model=APosadkaMode;
        using Night=PosadkaStarlet::Night;
        using L=PosadkaLot::Order;
        using S=PosadkaSpool::Order;
        using H=PosadkaHalt::Order;
        Probe(Lot,PosadkaLot::Venue,&Model::TickLot,&Night::Lot,&Model::LotOrder,
              PosadkaLot::Phase::Buzz,1.2,L{true},L{true,true,true},L{true,true,true,2});
        Probe(Studio,PosadkaSpool::Venue,&Model::TickSpool,&Night::Spool,&Model::SpoolOrder,
              PosadkaSpool::Phase::Listen,1.8,S{true,false,false,1},S{true},S{true,true,true,1});
        Probe(B,PosadkaHalt::Venue,&Model::TickHalt,&Night::Halt,&Model::HaltOrder,
              PosadkaHalt::Phase::Lift,1.2,H{},H{false,true,true},H{false,true,true,1});
    }
    Csv.close();
    return Csv.good() && Ok;
}

// №76–83. Гараж БПАН → «Север» → студия. Один и тот же файл проходит
// через TickChapters, возврат в читку и холодный запуск из промежуточных точек.
void LotRuns(const fs::path& Root)
{
    assert(SignalCommands(Root/"signal-keys.csv"));
    namespace X=PosadkaLot;
    using P=X::Phase;
    FPaths::Root=(Root/"lot77").string();
    assert(fs::create_directories(Root/"lot77"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){assert(N==1 || N==2);return N==1 ? K::One:K::Two;};
    std::ofstream Csv(Root/"lot-runs.csv");
    Csv<<"hz,pick76,public,family,last_call,marked,interrupted,trial,window_frames,hit_frame,muted,pick77,loads,slot_bytes,tape,options82,pick82\n";
    int Runs=0,Direct=0,Hits=0,Tapes=0,Loads=0,Failed=0,Bad=0;
    // Тот же кадр должен подсветить окно и принять E. На правой границе
    // нажатие опоздало, даже если шаг до неё составлял только 0,1 мс.
    for (float T:{.9999f,1.f,1.0001f,1.6999f,1.7f,1.7001f})
    {
        X::Take Probe;Probe.Now=P::Buzz;Probe.T=T;
        const bool On=T>=1.f && T<1.7f;
        assert(Probe.Window()==On);
        Probe.Advance(1.f/30,0,true);
        assert(Probe.Muted==On && Probe.Hit==(On ? double(T):-1.));
    }
    for (float Frame:{.1f,.125f,.35f})
    {
        X::Take Probe;Probe.Now=P::Buzz;
        for (int I=0;I<30 && Probe.Now==P::Buzz;++I) Probe.Advance(Frame,0,false);
        assert(!Probe.Repeated && Probe.Now==P::Reveal);
    }
    for (int Plan:{1,2,3,4}) for (bool Mark:{false,true})
    {
        // Третий ответ №76 ведёт к разным вступлениям, когда есть пробный
        // трек для семьи и когда можно передать отцу только последние слова.
        const bool Public=Plan==2,Family=Plan==3,Last=Plan==4;
        auto Garage=MidnightReview::Book(Last ? 4:1);
        assert(Garage.Record(Last ? 2:1,true));Garage.ShowNotice=Last ? 1:0;
        assert(Garage.Record(Family ? 2:1,true));
        assert(Garage.Record(1,true));Garage.TowStrap=2;
        assert(Garage.Record(Last ? 2:1,true));Garage.LastCall=Last;
        assert(Garage.Record(1,true) && Garage.Record(2,true));
        const PosadkaSilence::Order Earlier{true,true,std::min(Plan,3),Mark};
        const auto Prefix=Earlier.Save(Garage,"");
        assert(Prefix.starts_with(Mark ? "S76/2":"S76/1"));
        auto Hotel=Garage;
        assert(Hotel.Record(Earlier.Pick,true) && Hotel.Page==77);
        Hotel.KeyEcho=Mark;
        const auto Disk=Hotel.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.LotOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"T77/","T77/0000/","T77/1200/","T77/1120/","T77/1113/","T77/1001/",
                              "T77/1010/","T77/1012/","T77/110a/","T77/1000-","T77/100/","T77/2000/"})
            Reject(Part+Disk);
        Reject("T77/1000/"+Garage.Encode());Reject("T77/1112/"+Prefix);
        Reject("T77/1112/"+Disk+"x");Reject("T77/1000/"+Disk.substr(0,Disk.size()-1));
        for (int Hz:{30,60,120}) for (bool Interrupt:{false,true})
        for (int Trial:{0,1,2,3}) for (int Pick:{1,2})
        {
            const int Beat=14*Hz/5,Start=Hz,End=17*Hz/10,Before=Loads;
            const int Hit=Trial==1 ? Start:Trial==2 ? End-1:-1;
            const bool Muted=Hit>=0,Tape=Muted && Pick==2;
            auto Next=Hotel;
            assert(Next.Record(Pick,true));Next.LotTape=Tape;
            const auto Saved=Next.Encode();
            assert(Saved.size()==Disk.size()+1 && Saved[Saved.size()-2]==(Tape ? 'k':'0'+Pick));
            Store(Prefix);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Lot;
            auto& O=M.LotOrder;
            const auto Begin=[&]()
            {
                B={};O={};M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](int N,bool Held=false)
            {
                M.User.HoldingE=Held;
                for (int I=0;I<N;++I) Key(K::None);
                M.User.HoldingE=false;
            };
            const auto Resume=[&](P Expected)
            {
                assert(!V.Active() && M.LotCues.empty() && O.Valid(B));
                const auto Was=O;
                assert(Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Utyug;Begin();
                assert(O==Was && !M.SilenceOrder.Active() && !B.LotTape);
                assert(B.Encode()==Disk && B.LastCall==Last && B.KeyEcho==Mark);
                Key(K::E);
                assert(V.Now==Expected && !V.T && V.Muted==O.Muted && V.Pick==O.Pick);
                assert(V.Public==Public && V.Family==Family);
                ++Loads;
            };
            Begin();assert(M.SilenceOrder==Earlier);
            M.Auto.At={100.*X::Route.front().X,100.*X::Route.front().Y,0.};
            Key(K::E);assert(M.Motel.Silence.Now==PosadkaSilence::Phase::After);
            Wait(4*Beat);Key(K::E);
            assert(B.Page==77 && B.Encode()==Disk && Read()==Disk && M.ChapterRole());
            assert(!M.Motel.Silence.Active() && !M.SilenceOrder.Active() && M.SilenceCues.empty());
            const int Starts=M.MotelStarts;
            Key(K::E);assert(!V.Active());
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            if (Interrupt)
            {
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                Key(K::E);Key(K::E,K::Tab);assert(!V.Active() && M.Story.Lead==Hero::Utyug);
                M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(M.Auto.DriverSeat.Partner);
                M.Auto.DriverSeat.Ready=true;Key(K::Tab);assert(!M.Auto.DriverSeat.Partner);
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                Key(K::E,K::One);Key(K::E,K::R);
                assert(!V.Active() && M.MotelStarts==Starts && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bLotMissing && !V.Active() && M.LotCues.empty());
                Key(K::E);Wait(3*Beat-1);Key(K::M);
                assert(!V.Active() && !O.Active() && Read()==Disk);
                Key(K::E);M.VoiceTail.Arm(3*X::Seconds);Wait(3*Beat+1);
                auto Tail=M.VoiceTail;
                assert(V.Now==P::Entry && Tail.Held>0. && Tail.Step(V.T,1.f/Hz)==0.f);
                Key(K::R);
                assert(!V.T && V.Now==P::Entry && !M.VoiceTail.End && !O.Active());
            }
            else Key(K::E);
            assert(V.Now==P::Entry && !M.bLotMissing && V.Public==Public && V.Family==Family);
            assert(std::string_view(V.Say().Id)==(Public ? "m77_wire":Family ? "m77_number":"m77_hush"));
            Wait(3*Beat);assert(V.Now==P::Buzz && O.Entered && !O.Done && !O.Muted && Read()=="T77/1000/"+Disk);
            if (Interrupt)
            {
                // Короткая задержка до сигнала не смещает звук относительно экрана.
                const auto BeforeBuzz=M.LotCues.size();
                assert(M.TickChapters(.35f) && std::abs(V.T-.35)<1.e-6 && !V.Repeated);
                assert(M.TickChapters(1.5f) && V.T==0. && V.Repeated && !V.Muted);
                assert(M.LotCues.size()==BeforeBuzz+1 && M.LotCues.back()==P::Buzz);
                // Повторное зависание уже не зацикливает QTE. Нажатие на видимом
                // кадре засчитывается даже при длинном следующем шаге.
                auto Stall=V;
                Stall.Advance(3.,0,false);
                assert(Stall.Now==P::Reveal && !Stall.Muted);
                Stall=V;Stall.T=1.25;Stall.Repeated=false;
                Stall.Advance(.6,0,true);assert(Stall.Muted && !Stall.Repeated);
                // Между вибрацией и концом признания результат ещё не записан.
                Wait(Start);Key(K::E,K::One);Key(K::E,K::Tab);Key(K::E,K::R);
                assert(V.Window() && !V.Muted);Key(K::E);assert(V.Muted && !O.Muted);
                Wait(4*Beat-Start-5);assert(V.Now==P::Reveal && !O.Done && Read()=="T77/1000/"+Disk);
                M.Camera=false;Key(K::None);M.Camera=true;
                Resume(P::Buzz);assert(V.Hit<0. && !V.Muted);
                Wait(Start);M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                Resume(P::Buzz);
            }
            // 0 — без нажатия, 1 — первый кадр, 2 — последний, 3 — держать
            // с предыдущего кадра, отпустить и нажать снова уже за правым краем.
            int Lit=0;
            for (int I=0;I<Beat;++I)
            {
                assert(V.Now==P::Buzz && !V.Audible());
                const bool In=I>=Start && I<End;
                assert(V.Window()==(In && !V.Muted));
                if (V.Window()) ++Lit;
                M.User.HoldingE=Trial==3 && I>=Start-1 && I<End-1;
                const bool Press=I==Hit || (Trial==2 && I==Start-1) ||
                    (Trial==3 && (I==Start-1 || I==End)) || (Trial==1 && I==End-1);
                Key(Press ? K::E:K::None);
                if (I==Start-1 && Press) assert(V.Early>0. && !V.Muted);
                assert(V.Muted==(Muted && I>=Hit) && !O.Done && !O.Muted);
            }
            assert(Lit==(Trial==1 ? 1:End-Start) && V.Now==P::Reveal);
            assert(Muted ? std::abs(V.Hit-double(Hit)/Hz)<1.e-6 && !V.Early:V.Hit<0.);
            assert(std::string_view(V.Say().Id)==(Muted ? "m77_raise":"m77_door"));
            Wait(3*Beat-1);assert(!O.Done && Read()=="T77/1000/"+Disk);
            Key(K::Two);
            const auto Choice=std::string(Muted ? "T77/1110/":"T77/1100/")+Disk;
            assert(V.Now==P::Choice && O.Done && O.Muted==Muted && !O.Pick && Read()==Choice);
            if (Interrupt)
            {
                Key(K::I);
                Key(K::Tab);assert(!M.ChapterRole());
                Key(K::BackSpace);Key(K::E);
                assert(O.Done && O.Muted==Muted && !V.Active() && Read()==Choice);
                Resume(P::Choice);
                Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::Two);Key(K::R,K::Three);Key(K::Three);
                assert(V.Now==P::Choice && !O.Pick && Read()==Choice);
                Key(Digit(3-Pick));Wait(5*Beat);assert(V.Ready());
                Key(K::Tab);assert(V.Now==P::Choice && !O.Pick && O.Muted==Muted && Read()==Choice);
            }
            Key(Digit(Pick));
            assert(V.Now==P::After && O.Muted==Muted && O.Pick==Pick && !B.LotTape && B.Encode()==Disk);
            assert(Read()==O.Save(B,"") && Read()==Choice.substr(0,7)+char('0'+Pick)+"/"+Disk);
            if (Interrupt)
            {
                Wait(5*Beat-1);Key(K::BackSpace);Resume(P::After);
            }
            assert(std::string_view(V.Say().Id)==(Pick==1 ? "m77_run":Muted ? "m77_price":"m77_leave"));
            Wait(3*Beat);assert(!V.Audible());
            Wait(2*Beat);Key(K::E,K::Tab);Key(K::E,K::R);
            assert(V.Ready() && B.Encode()==Disk && Read()==O.Save(B,""));
            if (Interrupt && Hz==60)
            {
                const auto Current=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                M.SaveChapters();assert(Read()==Current);
                M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                Key(K::E);Wait(5*Beat);assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(B.Page==78 && B.Encode()==Saved && Read()==Saved && B.LotTape==Tape && B.KeyEcho==Mark);
            assert(!V.Active() && !O.Active() && M.LotCues.empty() && M.ChapterWarning.IsEmpty());
            // После холодной загрузки уйти из студии можно только за Утюга.
            B={};M.BeginChapters();
            assert(B.Page==78 && B.Encode()==Saved && B.LotTape==Tape && B.KeyEcho==Mark);
            Key(K::I);assert(M.Chapters.Open && !M.ChapterRole());
            Key(K::One);assert(B.Page==78);
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            Key(K::One);Key(K::One);assert(B.Page==80 && !M.ChapterRole());
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
            Key(K::One);assert(B.Page==81 && B.FatherRow()==(Mark && !Public));
            Key(B.FatherRow() ? K::Three:K::One);
            assert(B.Page==82 && !M.ChapterRole() && B.OptionsNow().Count()==2+Tape);
            const auto Cafe=Read();
            Key(K::E);assert(!M.LotListening && M.Chapters.Tape<0.);
            Key(K::Three);assert(B.Page==82 && Read()==Cafe);
            Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
            if (Tape)
            {
                for (K Other:{K::Enter,K::One,K::Two,K::Three,K::BackSpace,K::I})
                    Key(K::E,Other);
                Key(K::One,K::Three);
                assert(B.Page==82 && M.Chapters.Open && !M.LotListening && Read()==Cafe);
            }
            Key(K::E);
            assert(M.LotListening==Tape && (M.Chapters.Tape>=0.)==Tape && Read()==Cafe);
            if (Tape)
            {
                Key(K::E,K::Three);
                assert(B.Page==82 && M.LotListening && M.Chapters.Tape>0. && Read()==Cafe);
                Wait(4*Hz-2);assert(M.LotListening);
                Key(K::None);assert(!M.LotListening && M.Chapters.Tape<0.);
                Key(K::E);assert(M.LotListening);
                Key(K::Tab);assert(!M.LotListening && M.Chapters.Tape<0.);
                Key(K::Tab);Key(K::E);assert(M.LotListening);
                Key(K::I);assert(!M.LotListening && !M.Chapters.Open && M.Chapters.Tape<0.);
                Key(K::I);Key(K::E);assert(M.LotListening);
                M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
                assert(!M.LotListening && !M.Chapters.Open && Read()==Cafe);
                Key(K::I);Key(K::E);assert(M.LotListening);
            }
            Key(K::Three);
            assert(!M.LotListening && M.Chapters.Tape<0.);
            if (!Tape)
            {
                assert(B.Page==82 && Read()==Cafe);
                Key(K::One);
            }
            assert(B.Page==83 && B.Extra(82)==Tape);
            X::Reading Restored;
            assert(Restored.Decode(Read()) && Restored.Encode()==B.Encode());
            assert(Restored.KeyEcho==Mark && Restored.LotTape==Tape);
            assert((std::string_view(Restored.Recall()).find("две дорожки")!=std::string_view::npos)==Tape);
            Csv<<Hz<<','<<Earlier.Pick<<','<<Public<<','<<Family<<','<<Last<<','<<Mark<<','<<Interrupt
               <<','<<Trial<<','<<Lit<<','<<Hit<<','<<Muted<<','<<Pick<<','<<Loads-Before
               <<','<<Saved.size()<<','<<Tape<<','<<2+Tape<<','<<int(B.Choice[82])<<'\n';
            Key(K::BackSpace);assert(B.Page==82 && Read()==Cafe && B.LotTape==Tape);
            for (int I=0;I<4;++I) Key(K::BackSpace);
            assert(B.Page==78 && Read()==Saved && B.LotTape==Tape);
            Key(K::BackSpace);
            assert(B.Page==77 && !B.LotTape && B.KeyEcho==Mark && Read()==Disk && !O.Active());
            if (Interrupt)
            {
                Key(K::Tab);Key(K::I);Key(K::E);Wait(3*Beat);assert(O.Active());
                Key(K::R);assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
                Wait(3*Beat);Key(K::BackSpace);assert(!V.Active() && O.Active());
                Key(K::BackSpace);assert(!O.Active() && B.Page==77 && Read()==Disk);
            }
            else ++Direct;
            ++Runs;Hits+=Muted;Tapes+=Tape;
        }
    }
    // Старая метка k в №69 не даёт запись в №77. Цифры 1 и 2 остаются
    // прежними даже с копией Ромы из №65. Третий ответ без записи недопустим.
    for (bool Copy:{false,true}) for (int Call:{1,2}) for (int Answer:{1,2})
    {
        X::Reading R,Restored;
        while (R.Page<82)
        {
            const int N=R.Page;
            assert(R.Record(N==65 && Copy ? 3:N==69 ? 2:N==77 ? Call:1,true));
            if (N==64 && Copy) R.CinemaCopy=3;
            if (N==69) R.FlightStub=true;
        }
        assert(!R.LotTape && R.OptionsNow().Count()==2 && !R.Record(3,true));
        assert(R.Record(Answer,true));
        const auto Old=R.Encode();
        assert(Old.find('k')!=Old.npos);
        assert(Restored.Decode(Old) && Restored.Encode()==Old && Restored.FlightStub && !Restored.LotTape);
        assert(Restored.Choice[77]==Call && Restored.Choice[82]==Answer);
        assert((std::string_view(Restored.Recall()).find("сверил паузы")!=std::string_view::npos)==(Copy && Answer==1));
        auto Forged=Old;Forged[Forged.size()-2]='3';
        assert(!Restored.Decode(Forged) && Restored.Encode()==Old);
        if (Call==2)
        {
            // Открытый третий ответ не подменяет обычный разговор с Ромой.
            auto WithTape=Old;
            WithTape[WithTape.size()-7]='k';
            X::Reading New;
            assert(New.Decode(WithTape) && New.LotTape && New.Encode()==WithTape);
            assert(std::string_view(New.Recall())==Restored.Recall());
            assert(New.Undo() && New.OptionsNow().Count()==3 && New.Record(3,true));
            assert(Restored.Decode(New.Encode()) && Restored.Extra(82) && Restored.LotTape);
        }
    }
    assert(Runs==384 && Direct==192 && Hits==192 && Tapes==96);
    assert(Loads==768 && Bad==128 && Failed==64 && Csv.good());
    std::printf("Lot: %d runs (%d uninterrupted), %d hits, %d tapes to Roma, %d restores, %d malformed slots, %d save failures, 8 legacy routes\n",
        Runs,Direct,Hits,Tapes,Loads,Bad,Failed);
}
