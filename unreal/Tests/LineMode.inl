// №81. Границы проезда, запрет смены на виду, повтор звонка,
// холодная загрузка с уровнями розыска и уже пройденной развилкой.
void LineRuns(const fs::path& Root)
{
    namespace X=PosadkaLine;
    using X::Beat,X::Pass;
    FPaths::Root=(Root/"line81").string();
    assert(fs::create_directories(Root/"line81"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"line-runs.csv");
    Csv<<"hz,trial,route,photo,letter,utug,interrupted,heat,result,swapped,signals,loads,bytes\n";
    int Runs=0,Rejected=0,Loads=0,Moves=0,Mask=0;
    for (int Trial=0;Trial<10;++Trial)
    {
        const int Pick=Trial<3 ? 1:Trial<7 ? 2:3;
        X::Reading Start;
        for (int I=0;I<81;++I)
        {
            assert(Start.Record(I==45 && Trial==8 ? 3:I==52 && (Trial==7 || Trial==8) ? 3:
                                I==53 && Trial!=5 ? 2:1,true));
            if (I==41 && Trial==8) Start.JointCall=true;
            if (I==76 && Trial==9) Start.KeyEcho=true;
        }
        Start.ExitOrder=Trial==0 || Trial==1;
        Start.LetterIntact=Trial==4 || Trial==6;
        const auto Disk=Start.Encode();
        X::Reading Valid;
        assert(Valid.Decode(Disk) && Valid.OptionsNow().Count()==(Pick==3 ? 3:2));
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.LineOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Rejected;
        };
        for (const char* Prefix:{"LN81/","LN81/11000/","LN81/01010/","LN81/16210/","LN81/16010/",
             "LN81/20012/","LN81/11013/","LN81/12015/","LN81/10017/","LN81/10010:","LN81/10020/"})
            Reject(Prefix+Disk);
        Reject("LN81/1000C/"+Disk);
        Reject("LN81/2201C/"+Disk);
        if (!Start.ExitOrder) Reject("LN81/1201C/"+Disk);
        if (Pick!=3) Reject("LN81/30015/"+Disk);
        if (!Start.ExitOrder) Reject(Disk.substr(0,Disk.size()-1)+"p.");
        Reject("LN81/21010/"+Disk+"!");
        for (int Hz:{30,60,120}) for (bool Friend:{false,true}) for (bool Pause:{false,true})
        {
            Store(Disk);APosadkaMode M;
            auto& O=M.LineOrder;auto& V=M.LineRun;auto& B=M.Chapters.Book;auto& C=M.Pursuit;
            M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
            M.BeginChapters();M.Auto.DriverSeat.Partner=Friend;
            assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk);
            const int Before=Loads;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=M.User.Chord=K::None;
            };
            const auto At=[&](X::Node P){M.Auto.At={100.*P.X,100.*P.Y,0.};};
            const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
            const auto Reload=[&]()
            {
                const auto Saved=O;
                assert(Read()==O.Save(B,""));
                B={};V={};O={};C.Reset();M.StopLineSound();
                M.Story.Lead=Saved.Partner ? Hero::Tsarev:Hero::Utyug;
                M.BeginChapters();M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && O==Saved);
                assert(M.Auto.DriverSeat.Partner==O.Partner);
                if (V.Pending(O))
                {
                    At(X::Venue);Key(K::E);assert(V.Pending(O));
                    At(O.Anchor());Key(K::E);assert(!V.Pending(O));
                }
                ++Loads;
            };
            const auto Digit=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            At(X::Start);
            constexpr K Keys[]={K::E,K::Tab,K::R,K::BackSpace,K::Enter,K::One,K::Two,K::Three,
                                K::M,K::I,K::F,K::G,K::F6,K::PageDown};
            for (K A:Keys) for (K Other:Keys) if (A<Other)
            {
                M.User.Key=A;M.User.Chord=Other;
                assert(M.TickChapters(1.f/Hz));
                M.User.Key=M.User.Chord=K::None;
                assert(!O.Active() && !M.Chapters.Open && M.Auto.DriverSeat.Partner==Friend);
            }
            if (Pick!=3) {Key(K::Three);assert(!O.Active());}
            M.Steady=false;Key(Digit);assert(!O.Active());M.Steady=true;
            C.SetStars(1);Key(Digit);assert(!O.Active());C.Reset();
            Key(Digit);assert(O.Pick==Pick && !C.Stars && V.Playing==Beat::Start);
            Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
            Key(Pick==1 ? K::Two:K::One);Key(Digit);assert(O.Pick==Pick);
            if (Pause) Reload();
            At(X::Gate(Pick));Key(K::None);assert(!O.Started && !O.Past());
            At(X::Turn(Pick));M.Steady=false;Key(K::None);
            const int Heat=Pick==1 && Start.ExitOrder ? 2:3;
            assert(O.Started && V.Turned && C.Stars==Heat && O.Stars==Heat);
            C.CycleStars({});assert(C.Stars==Heat);
            Key(Pick==1 ? K::Two:K::One);assert(O.Pick==Pick);
            if (Pause)
            {
                Key(K::R);V={};C.Reset();assert(V.Pending(O));M.Steady=true;
                Reload();assert(!C.Stars && !V.Turned);
                At(X::Turn(Pick));Key(K::None);assert(C.Stars==Heat);
            }
            M.Steady=false;
            Wait(7*Hz);
            assert(!V.Speaking());
            if (Pause && Start.ExitOrder)
            {
                // После закрытия поста повтор развилки не должен снова давать минуту.
                // За один кадр до отсечки сохраняется прежний открытый маршрут.
                Wait((int(X::Deadline)-7)*Hz-1);
                assert(V.Shortcut(B));
                if (Trial==1) Key(K::None);
                assert(V.Shortcut(B)==(Trial==0) && O.Closed==(Trial==1));
                assert(Read()[9]==(Trial==1 ? 'C':'0'));
                M.Steady=true;Reload();
                At(X::Turn(Pick));Key(K::None);
                assert(V.Turned && O.Stars==Heat && V.Shortcut(B)==(Trial==0));
                assert(V.Next==(Trial==0 ? Beat::Highway:Beat::Detour));
                const auto Word=X::Cue(V.Next,0,B,1);
                assert(std::string_view(Word.Id)==(Trial==0 ? "m81_order":"m81_swap"));
                M.Steady=false;Wait(7*Hz);
            }
            At(X::Gate(Pick));
            if (Pick==1)
            {
                if (!Pause || !Start.ExitOrder) V.Elapsed=X::Deadline-(Trial==0 ? 2.:1.)/Hz;
                Key(K::None);
                assert(O.Result==(Trial==0 ? Pass::Early:Pass::Layby) && !O.Closed);
                if (Trial==1 && !Pause)
                {
                    assert(V.Playing==Beat::Detour);
                    Wait(4*Hz);
                    assert(!V.Speaking() && O.Result==Pass::Layby);
                }
                if (Trial)
                {
                    At(X::Venue);C.InSight=true;M.Steady=true;C.Lost=3.;Key(K::Tab);
                    assert(O.Partner==Friend);
                    C.InSight=false;C.Lost=2.-1./Hz;Key(K::Tab);assert(O.Partner==Friend);
                    C.Lost=2.;M.Steady=false;Key(K::Tab);assert(O.Partner==Friend);
                    M.Steady=true;M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(O.Partner==Friend);
                    M.Auto.DriverSeat.Ready=true;Key(K::Tab,K::E);assert(O.Partner==Friend);
                    Key(K::Tab);assert(O.Partner!=Friend && O.Result==Pass::Swap && C.Stars==Heat);
                }
            }
            if (Pick==2)
            {
                M.Auto.Ride.Height=Trial>=5 ? 75.:170.;
                const int Limit=X::Pace(B,M.Auto.Ride.Clearance());
                M.Auto.Speed.X=(Limit+(Trial==6 || Trial==3 ? .01:0.))/.036;
                M.Auto.ContactPatch[1]=false;Key(K::None);assert(!O.Past());
                M.Auto.ContactPatch[1]=true;Key(K::None);
                assert(O.Result==((Trial==6 || Trial==3) ? Pass::Scrape:Pass::Clean));
                M.Auto.Speed={};
            }
            if (Pick==3)
            {
                M.Steady=true;C.InSight=true;Key(K::E);assert(!O.Past() && V.Tap<0.);
                C.InSight=false;C.Lost=2.;
                Key(K::E);
                if (Trial!=7)
                {
                    assert(!O.Past() && V.Tap==0.);
                    Key(K::E);assert(V.Tap<0. && V.Retry>0.);
                    Key(K::E);Wait(2*Hz);assert(V.Tap<0. && !O.Past());
                    Key(K::E);Key(K::M);assert(V.Tap<0.);
                    Key(K::E);C.InSight=true;Key(K::None);assert(V.Tap<0.);
                    C.InSight=false;Key(K::E);
                    Wait(int(std::ceil(V.First(B)*Hz))-1);
                    assert(!V.Window(B));Key(K::E);assert(!O.Past() && V.Tap<0.);
                    Key(K::E);assert(V.Tap==0.);
                    Key(K::E,K::M);assert(!O.Past() && V.Tap>0.);
                    Wait(int(std::ceil((Pause ? V.Last(B):V.First(B))*Hz))-1-int(Pause));
                    assert(V.Window(B));Key(K::E);
                }
                assert(O.Result==Pass::Box && M.LineTaps.back()==(Trial==7 ? 1:Trial==8 ? 2:4));
            }
            assert(O.Through() && O.Valid(B));
            if (Pause) {M.Steady=true;Reload();assert(C.Stars==Heat);}
            At(X::Venue);M.Steady=true;Key(K::E);assert(!V.Answered && !V.Speaking());
            C.SetStars(0);Key(K::None);assert(V.Playing==Beat::Lost && !O.Stars);
            const double T0=V.Elapsed;
            Wait(3*Hz);assert(V.Playing==Beat::Lost && std::abs(V.Elapsed-T0-3.)<1.e-5);
            Wait(Hz/8);Key(K::E);assert(V.Playing==Beat::Call);
            if (Pause)
            {
                Wait(2*Hz);Key(K::M);assert(!V.Answered && !V.Speaking());
                Key(K::E);Wait(4*Hz);M.Steady=false;Key(K::None);
                assert(!V.Answered && !V.Speaking());M.Steady=true;
                Reload();At(X::Venue);Wait(4*Hz);Key(K::E);assert(V.Playing==Beat::Call);
            }
            M.VoiceTail.Arm(12.);
            for (int I=0;I<12*Hz;++I)
            {
                assert(V.Playing==Beat::Call && V.Slot()==I/(3*Hz));
                Key(I==Hz ? K::E:K::None);
            }
            assert(V.Playing==Beat::Call && !V.Answered);
            Wait(Hz/8);assert(V.Answered && !V.Speaking() && B.Page==81);
            const auto Result=O.Result;const auto Prior=Read();
            const bool Fail=Pause && Hz==60;
            IFileManager::Get().FailMove=Fail;Key(K::E);IFileManager::Get().FailMove=false;
            if (Fail)
            {
                assert(!M.ChapterWarning.IsEmpty() && Read()==Prior);
                M.SaveChapters();assert(Read()==Prior);
                M.ChapterWarning.clear();M.BeginChapters();At(X::Venue);Wait(4*Hz);
                Key(K::E);Wait(13*Hz);Key(K::E);++Moves;
            }
            assert(!O.Active() && !V.Speaking() && B.Page==82 && B.Road81==int(Result));
            const auto Saved=B.Encode();assert(Saved==Read() && Saved.size()<=128);
            X::Reading Cold;assert(Cold.Decode(Saved) && Cold.Road81==int(Result));
            assert(Cold.Encode()==Saved && Cold.Choice[81]==Pick && *Cold.Recall());
            assert(Cold.Undo() && !Cold.Road81 && Cold.Encode()==Disk);
            Csv<<Hz<<','<<Trial<<','<<Pick<<','<<Start.ExitOrder<<','<<Start.LetterIntact<<','<<Friend<<','
               <<Pause<<','<<Heat<<','<<int(Result)<<','<<(Result==Pass::Swap)<<','<<M.LineTaps.size()
               <<','<<Loads-Before<<','<<Saved.size()<<'\n';
            Mask|=1<<int(Result);++Runs;

            // Не подменять конец поездки отдельной фикстурой. Та же машина,
            // водитель и журнал проходят через кафе вплоть до №85.
            const auto AtCafe=M.Auto.At;
            const auto Bond=B.Friendship();
            if (M.Story.Lead==Hero::Tsarev) Key(K::Tab);
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            Key(K::E);
            using Phase=PosadkaGift::Phase;
            const auto& Take=M.Motel.Gift;
            assert(Take.Now==Phase::Entry && Take.Road==int(Result));
            const auto Speak=[&](Phase Next)
            {
                const auto Now=Take.Now;
                const int Seconds=3*Take.Parts();
                M.VoiceTail.Arm(Seconds);
                Wait(Hz*Seconds);
                assert(Take.Now==Now && M.VoiceTail.Held>0.);
                for (int I=0;I<Hz/5 && Take.Now==Now;++I) Key(K::None);
                assert(Take.Now==Next && !M.VoiceTail.End);
            };
            Speak(Phase::Choice);
            Key(Friend ? K::One:K::Two);assert(Take.Now==Phase::Source);
            Speak(Phase::Listen);
            for (int I=0;I<54*Hz/10;++I) Key(Pause && I==38*Hz/10 ? K::E:K::None);
            assert(Take.Now==Phase::After && Take.Matched==Pause);
            Speak(Phase::Review);
            Key(K::E);assert(B.Page==83 && !Take.Active() && B.GiftBeat==Pause);
            assert(M.Auto.At.X==AtCafe.X && M.Auto.At.Y==AtCafe.Y && M.Auto.At.Z==AtCafe.Z);
            assert(B.Friendship()==Bond+Pause && Cold.Decode(Read()) && Cold.Encode()==B.Encode());
            assert(Cold.Undo() && Cold.Encode()==Saved);

            // В №83 проверяем всю цепочку на том же профиле. Координаты
            // машины задаёт стенд по узлам навигации. Покрытие — WharfRoad.py.
            using W=PosadkaWharf::Phase;
            const auto& Visit=M.Motel.Wharf;
            if (!Friend) Key(K::Tab);
            const auto Driver=M.Story.Lead;
            assert(M.Auto.DriverSeat.Partner==Friend);
            M.Steady=false;
            for (auto Node:PosadkaWharf::Route)
            {
                At(Node);Key(K::None);
                assert(B.Page==83 && !Visit.Active());
            }
            Key(K::E);assert(!Visit.Active());
            const auto Parking=M.Auto.At;
            M.Steady=true;Key(K::E);
            assert(Visit.Now==W::Entry && Visit.Sample==Pause && Visit.Road==(Friend ? 1:2));
            const auto FinishWords=[&](W Next)
            {
                const auto Now=Visit.Now;
                const int Seconds=3*Visit.Parts();
                M.VoiceTail.Arm(Seconds);Wait(Hz*Seconds);
                assert(Visit.Now==Now && M.VoiceTail.Held>0.);
                for (int I=0;I<Hz/5 && Visit.Now==Now;++I) Key(K::None);
                assert(Visit.Now==Next && !M.VoiceTail.End);
            };
            FinishWords(W::Choice);
            Key(Pause ? K::Two:K::One);
            assert(Visit.Now==W::Source);
            FinishWords(W::Listen);
            const int Signal=Trial%3;
            for (int I=0;I<54*Hz/10;++I)
                Key(Signal && I==Hz ? K::Tab:Signal==2 && I==3*Hz ? K::E:K::None);
            assert(Visit.Now==W::After && Visit.Passed==bool(Signal) && Visit.Matched==(Signal==2));
            FinishWords(W::Review);
            Key(K::E);
            assert(!Visit.Active() && B.Page==84 && B.WharfSignal==Signal && B.GiftBeat==Pause);
            assert(Driver==M.Story.Lead && M.Auto.DriverSeat.Partner==Friend);
            assert(M.Auto.At.X==Parking.X && M.Auto.At.Y==Parking.Y && M.Auto.At.Z==Parking.Z);
            assert(Cold.Decode(Read()) && Cold.Encode()==B.Encode() && Cold.Friendship()==Bond+Pause);
            assert(Cold.Undo() && !Cold.WharfSignal && Cold.GiftBeat==Pause);
            assert(Cold.Undo() && Cold.Encode()==Saved);

            // В №84 решение принимает Царёв, независимо от того, кто припарковался.
            using End=PosadkaPrice::Phase;
            const auto& Room=M.Motel.Price;
            if (Friend)
            {
                Key(K::E);assert(!Room.Active() && !M.ChapterRole());
                Key(K::Tab);assert(M.ChapterRole());
            }
            const auto Outside=B.Encode();
            assert(M.Story.Lead==Hero::Tsarev && !M.Auto.DriverSeat.Partner);
            Key(K::E);
            assert(Room.Now==End::Entry && Room.Signal==Signal && !Visit.Active());
            const auto HeardAll=[&](End Next)
            {
                const auto Now=Room.Now;
                const int Seconds=3*Room.Parts();
                M.VoiceTail.Arm(Seconds);Wait(Seconds*Hz);
                assert(Room.Now==Now && M.VoiceTail.Held>0.);
                for (int I=0;I<Hz/5 && Room.Now==Now;++I) Key(K::None);
                assert(Room.Now==Next && !M.VoiceTail.End);
            };
            HeardAll(End::Choice);
            Key(Friend ? K::One:K::Two);
            assert(Room.Now==End::Source);
            HeardAll(End::Listen);
            for (int I=0;I<54*Hz/10;++I) Key(Pause && I==36*Hz/10 ? K::E:K::None);
            assert(Room.Now==End::After && Room.Matched==Pause);
            HeardAll(End::Review);
            Key(K::E);
            assert(!Room.Active() && B.Page==85 && B.WharfSignal==Signal && B.PortWitness==Pause);
            assert(B.Friendship()==Bond+Pause+(Friend && Signal==2));
            assert(M.Auto.At.X==Parking.X && M.Auto.At.Y==Parking.Y && M.Auto.At.Z==Parking.Z);
            assert(Cold.Decode(Read()) && Cold.Encode()==B.Encode() && Cold.PortWitness==Pause);
            assert(Cold.Undo() && Cold.Encode()==Outside && !Cold.PortWitness);

            // Пятая глава. Положение на дорожных узлах задаёт стенд, покрытие проверяет GraceRoad.
            using Tower=PosadkaGrace::Phase;
            const auto& Talk=M.Motel.Grace;
            const auto AtPort=B.Encode();
            Key(K::E);assert(!Talk.Active());
            M.Steady=false;
            for (auto Node:PosadkaGrace::Route)
            {
                At(Node);Key(K::None);
                assert(B.Page==85 && !Talk.Active() && Read()==AtPort);
            }
            Key(K::E);assert(!Talk.Active());
            const auto AtTower=M.Auto.At;
            M.Steady=true;Key(K::E);
            assert(Talk.Now==Tower::Entry && Talk.Signal==int(Friend)+2*int(Pause));
            const auto BeforeNext=[&](Tower Next)
            {
                const auto Now=Talk.Now;
                const int Seconds=3*Talk.Parts();
                M.VoiceTail.Arm(Seconds);Wait(Seconds*Hz);
                assert(Talk.Now==Now && M.VoiceTail.Held>0.);
                for (int I=0;I<Hz/5 && Talk.Now==Now;++I) Key(K::None);
                assert(Talk.Now==Next && !M.VoiceTail.End);
            };
            BeforeNext(Tower::Choice);
            Key(Friend ? K::Two:K::One);assert(Talk.Now==Tower::Source);
            BeforeNext(Tower::Listen);
            const bool Cue=(int(Result)%2==0)!=Pause;
            for (int I=0;I<54*Hz/10;++I) Key(Cue && I==(Friend ? 10*Hz/3:38*Hz/10) ? K::E:K::None);
            assert(Talk.Now==Tower::After && Talk.Matched==Cue);
            BeforeNext(Tower::Review);Key(K::E);
            assert(!Talk.Active() && B.Page==86 && B.GraceTape==Cue && B.PortWitness==Pause);
            assert(B.OptionsNow().Count()==2+Cue && M.Story.Lead==Hero::Tsarev && !M.Auto.DriverSeat.Partner);
            assert(M.Auto.At.X==AtTower.X && M.Auto.At.Y==AtTower.Y && M.Auto.At.Z==AtTower.Z);
            assert(Cold.Decode(Read()) && Cold.GraceTape==Cue && Cold.WharfSignal==Signal);
            assert(Cold.Record(Cue ? 3:1,true));
            assert(Cold.Friendship()==B.Friendship()+Cue);
            assert(Cold.Undo() && Cold.Undo() && Cold.Encode()==AtPort && !Cold.GraceTape);
            // №86. Передача руля на стоянке меняет исполнителя звонка, не позиции актёров.
            using Top=PosadkaRoof::Phase;
            const auto& Roof=M.Motel.Roof;
            const auto Trust=B.Friendship();
            if (Friend) Key(K::Tab);
            Key(K::E);assert(Roof.Now==Top::Entry && Roof.Partner==Friend);
            const auto RoofSpeech=[&](Top Next)
            {
                const auto Now=Roof.Now;
                const int Duration=3*Roof.Parts();
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Roof.Now==Now && M.VoiceTail.Held>0.);
                for (int I=0;I<Hz/5 && Roof.Now==Now;++I) Key(K::None);
                assert(Roof.Now==Next && !M.VoiceTail.End);
            };
            RoofSpeech(Top::Listen);
            const bool Silent=Friend!=Pause;
            for (int I=0;I<54*Hz/10;++I) Key(Silent && I==37*Hz/10 ? K::E:K::None);
            assert(Roof.Now==Top::After && Roof.Matched==Silent);
            RoofSpeech(Top::Choice);
            Key(Cue ? K::Three:Friend ? K::Two:K::One);
            assert(Roof.Now==Top::Source && M.Auto.DriverSeat.Partner==Friend);
            RoofSpeech(Top::Review);Key(K::E);
            assert(B.Page==87 && B.Friendship()==Trust+Cue && B.RoofSignal==Silent);
            assert(M.ChapterRole()==Friend && (M.Story.Lead==Hero::Utyug)==Friend);
            assert(M.Auto.At.X==AtTower.X && M.Auto.At.Y==AtTower.Y && M.Auto.At.Z==AtTower.Z);
            assert(Cold.Decode(Read()) && Cold.OptionsNow().Count()==2+Silent);
            assert(Cold.Undo() && Cold.Undo() && Cold.Encode()==AtPort);

            // №87. Рома вернул машину. Физику подъезда проверяет RoccoRoad.
            using Field=PosadkaRocco::Phase;
            const auto& Dog=M.Motel.Rocco;
            const auto AtHotel=B.Encode();
            if (!Friend) Key(K::Tab);
            assert(M.Story.Lead==Hero::Utyug && M.Auto.DriverSeat.Partner && M.ChapterRole());
            M.Steady=false;
            for (auto Node:PosadkaRocco::Route)
            {
                At({Node.X,Node.Y});Key(K::E);
                assert(B.Page==87 && !Dog.Active() && Read()==AtHotel);
            }
            M.Steady=true;Key(K::E);
            assert(Dog.Now==Field::Entry && Dog.Signal==B.Choice[86]+4*Silent);
            const auto Hear=[&](Field Next)
            {
                const auto Was=Dog.Now;
                const int Duration=Dog.Parts()*3;
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Dog.Now==Was && M.VoiceTail.Held>0.);
                for (int J=0;J<Hz/5 && Dog.Now==Was;++J) Key(K::None);
                assert(Dog.Now==Next && !M.VoiceTail.End);
            };
            Hear(Field::Choice);
            Key(Silent ? K::Three:Friend ? K::Two:K::One);
            Hear(Field::Listen);
            for (int J=0;J<6*Hz;++J) Key(J==26*Hz/10 || (Silent && J==37*Hz/10) ? K::E:K::None);
            assert(Dog.Matched && Dog.Now==Field::After);
            Hear(Field::Review);Key(K::E);
            assert(B.Page==88 && !M.ChapterRole() && M.Auto.DriverSeat.Partner);
            assert(B.Choice[87]==(Silent ? 3:Friend ? 2:1));
            assert(Cold.Decode(Read()) && Cold.Encode()==B.Encode() && Cold.Undo() && Cold.Encode()==AtHotel);
            assert(Cold.Undo() && Cold.Undo() && Cold.Encode()==AtPort);
            Key(K::Tab);assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);

            // №88. На поле пилотирует Царёв. Ждём окончания фраз, в том числе на стыке с зависанием.
            using Air=PosadkaRotor::Phase;
            const auto& Flight=M.Motel.Rotor;
            const auto GateDisk=Read();
            Key(K::E);assert(Flight.Now==Air::Entry && Flight.Signal==B.Choice[87]);
            const auto Channel=[&](Air Next)
            {
                const auto Was=Flight.Now;
                const int Duration=Flight.Parts()*3;
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Flight.Now==Was && M.VoiceTail.Held>0.);
                for (int J=0;J<Hz/5 && Flight.Now==Was;++J) Key(K::None);
                assert(Flight.Now==Next && !M.VoiceTail.End);
            };
            Channel(Air::Board);Channel(Air::Cruise);Channel(Air::Hover);
            if (Friend) Wait(6*Hz);
            for (int I=0;I<3*Hz/2;++I) Key(K::One);
            Wait(3*Hz/2);assert(Flight.Locked());
            Key(K::E);assert(Flight.Now==Air::Call && Flight.Smooth!=Friend);
            Channel(Air::Choice);Key(Trial%2 ? K::One:K::Two);
            Channel(Air::Review);Key(K::E);
            assert(B.Page==89 && B.Choice[88]==(Trial%2 ? 1:2) && !M.Auto.DriverSeat.Partner);
            assert(Cold.Decode(Read()) && Cold.OptionsNow().Count()==2+int(B.Choice[87]!=2 || Trial%2 || Pause));
            assert(Cold.Undo() && Cold.Encode()==GateDisk && Cold.Undo() && Cold.Encode()==AtHotel);
            assert(Cold.Undo() && Cold.Undo() && Cold.Encode()==AtPort);
            // №89. Продолжаем от стоянки без пересоздания режима и проверяем
            // тот же запас на хвосте реплик перед передачей управления и выбором.
            using BankPhase=PosadkaLanding::Phase;
            const auto& Bank=M.Motel.Landing;
            const auto BeforeBank=Read();
            Key(K::E);assert(!Bank.Active());
            Key(K::Tab);assert(M.Auto.DriverSeat.Partner);
            Key(K::E);assert(Bank.Now==BankPhase::Entry && Bank.WantsFriend());
            const auto OnBank=[&](BankPhase Next)
            {
                const auto Was=Bank.Now;
                const int Duration=Bank.Parts()*3;
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Bank.Now==Was && M.VoiceTail.Held>0.);
                for (int J=0;J<Hz/5 && Bank.Now==Was;++J) Key(K::None);
                assert(Bank.Now==Next && !M.VoiceTail.End);
            };
            OnBank(BankPhase::Trail);
            for (int J=0;J<Hz*9/2;++J) Key(K::One);
            Wait(Hz);assert(Bank.AtCargo());Key(K::E);OnBank(BankPhase::Signal);
            Key(K::Tab);
            assert(!M.Auto.DriverSeat.Partner && M.Story.Lead==Hero::Tsarev && Bank.Now==BankPhase::Distress);
            OnBank(BankPhase::Choice);
            const int Way=Bank.Both() ? 3:Friend ? 2:1;
            Key(Way==3 ? K::Three:Way==2 ? K::Two:K::One);
            Wait(Hz*3/2);assert(Bank.Window());Key(K::E);OnBank(BankPhase::Review);Key(K::E);
            assert(B.Page==90 && B.Choice[89]==Way && Cold.Decode(Read()));
            assert(Cold.Undo() && Cold.Encode()==BeforeBank && Cold.Undo() && Cold.Encode()==GateDisk);
            // №90. Дорога проверяется отдельно по P35M. Здесь проходит
            // весь стык от прежнего водителя до допроса без подмены сохранения.
            using SquarePhase=PosadkaPardon::Phase;
            const auto& Square=M.Motel.Pardon;
            const auto BeforeWindow=Read();
            Key(K::E);assert(!Square.Active()); // стадион
            M.Auto.At={100.*PosadkaPardon::Venue.X,100.*PosadkaPardon::Venue.Y,0.};
            Key(K::E);
            assert(Square.Now==SquarePhase::Call && Square.Rescue==PosadkaPardon::Shore(B));
            const auto AtSquare=[&](SquarePhase Next)
            {
                const auto Was=Square.Now;
                const int Duration=Square.Parts()*3;
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Square.Now==Was && M.VoiceTail.Held>0.);
                for (int J=0;J<Hz/5 && Square.Now==Was;++J) Key(K::None);
                assert(Square.Now==Next && !M.VoiceTail.End);
            };
            AtSquare(SquarePhase::Scan);
            if (Friend)
            {
                Key(K::Two);Wait(2*Hz);Key(K::E);
                assert(Square.Now==SquarePhase::Clue);
                AtSquare(SquarePhase::Choice);
            }
            else Key(K::Three);
            Key(Pause ? K::One:K::Two);
            AtSquare(SquarePhase::Pass);
            M.User.HoldingE=true;Wait(Hz);M.User.HoldingE=false;
            assert(Square.Now==SquarePhase::Trap && !Square.WantsFriend());
            AtSquare(SquarePhase::Switch);
            Key(K::Tab);assert(M.Auto.DriverSeat.Partner && M.Story.Lead==Hero::Utyug);
            AtSquare(SquarePhase::Review);Key(K::E);
            assert(B.Page==91 && M.ChapterRole() && B.First(90)==Pause && B.PardonClock==Friend);
            assert(Cold.Decode(Read()) && Cold.PardonClock==Friend && Cold.Choice==B.Choice);
            assert(Cold.Undo() && Cold.Encode()==BeforeWindow && !Cold.PardonClock);
            // Без перемещения машины или повторного выбора водителя. В камере
            // может появиться Царёв, но отвечать прокурору должен Утюг.
            const auto BeforeDesk=Read();
            using DeskPhase=PosadkaDesk::Phase;
            const auto& Interview=M.Motel.Desk;
            Key(K::E);assert(Interview.Now==DeskPhase::Entry);
            const auto Listen=[&](DeskPhase Next)
            {
                const auto Was=Interview.Now;
                const int Duration=Interview.Parts()*3;
                M.VoiceTail.Arm(Duration);Wait(Duration*Hz);
                assert(Interview.Now==Was && M.VoiceTail.Held>0.);
                for (int J=0;J<Hz/5 && Interview.Now==Was;++J) Key(K::None);
                assert(Interview.Now==Next && !M.VoiceTail.End);
                assert(M.Auto.DriverSeat.Partner && M.Story.Lead==Hero::Utyug);
            };
            Listen(DeskPhase::Choice);
            Key(K::Enter);
            if (Friend && Pause)
            {
                assert(Interview.Now==DeskPhase::Copy);Listen(DeskPhase::Choice);
            }
            const int Position=Friend && Pause ? 3:Friend ? 1:2;
            Key(Position==3 ? K::Three:Position==1 ? K::One:K::Two);
            assert(Interview.Pick==Position && Interview.Now==DeskPhase::Answer);
            Listen(DeskPhase::Paper);
            M.User.HoldingE=true;Wait(Hz);M.User.HoldingE=false;
            assert(Interview.Now==DeskPhase::Exit);
            Listen(DeskPhase::Review);Key(K::E);
            assert(B.Page==92 && B.Choice[91]==Position && !B.Answered && Cold.Decode(Read()));
            assert(Cold.Undo() && Cold.Encode()==BeforeDesk && Cold.Undo() && Cold.Encode()==BeforeWindow);
        }
    }
    Csv.close();assert(Csv.good() && Runs==120 && Loads==252 && Moves==20 && Mask==62);
    std::printf("Line: %d drives, %d restored, %d malformed, %d failed saves, all five exits\n",Runs,Loads,Rejected,Moves);
}
