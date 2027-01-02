// №53. Исполняем методы режима с сохранениями на диске и подменой машины.
void BankYardRuns(const fs::path& Root)
{
    namespace Y=PosadkaBankYard;
    namespace Road=Y::Road;
    using Y::Leg,Y::Event;
    FPaths::Root=(Root/"yard53").string();
    assert(fs::create_directories(Root/"yard53"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"bankyard-runs.csv");
    Csv<<"hz,pick52,crew37,seal49,route53,interrupted,call,third54,resumes,bytes\n";
    int Runs=0,Bad=0,Restored=0,Calls=0,Conflicts=0;
    for (int Pick:{1,2,3}) for (bool Team:{false,true}) for (bool Seal:{false,true})
    {
        auto Start=AdvanceReview::Book(1);
        Start.Choice[37]=Team ? 3:1;Start.Waiver=Seal;
        const auto Prev=Start.Encode();assert(Start.Record(Pick,true));
        const auto Original=Start.Encode();
        auto Next=Start;assert(Next.Record(1,true));
        const auto Reject=[&](const std::string& Text)
        {
            Store(Text);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.YardOrder.Active() && Read()==Text);++Bad;
        };
        for (const auto* Prefix:{"Y53/","Y53/0/","Y53/7/","Y53/3-","Y53/1//","Y53/:/","Y53/2/A52/31020/"})
            Reject(Prefix+Original);
        Reject("Y53/4/"+Prev);Reject("Y53/5/"+Next.Encode());
        for (int Way:{1,2})
        {
            std::string Expected;
            for (bool Interrupt:{false,true}) for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& Car=M.Auto;
                auto& V=M.BankYard;
                auto& O=M.YardOrder;
                auto& B=M.Chapters.Book;
                assert(B.Page==53 && B.Waiver==Seal && B.Extra(37)==Team);
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Place=[&](Y::Point At){Car.At={100.*At.X,100.*At.Y};};
                const auto Chord=[&](K First,K Second)
                {
                    const auto Lead=M.Story.Lead;
                    const auto Saved=M.ChapterDisk;
                    const auto Before=O.Step;
                    M.User.Key=First;M.User.Chord=Second;
                    assert(M.TickChapters(1.f/Hz));
                    M.User.Key=M.User.Chord=K::None;
                    assert(M.Story.Lead==Lead && B.Page==53 && O.Step==Before);
                    assert(!M.Chapters.Open && M.ChapterDisk==Saved && Read()==Saved);
                    ++Conflicts;
                };
                int Count=0;
                const auto Reload=[&]()
                {
                    const auto Phase=O.Step;
                    const auto Text=Read();
                    assert(O.Active() && Text==O.Save(B,"") && Text.size()<=128);
                    O={};V={};B={};M.Story.Lead=Hero::Tsarev;M.BeginChapters();
                    assert(B.Encode()==Original && O.Step==Phase && !M.AdvanceOrder.Active());
                    Key(K::E);assert(!M.ChapterRole() && B.Page==53);
                    Chord(K::Tab,K::E);Chord(K::Tab,K::M);
                    Key(K::Tab);assert(M.ChapterRole() && Read()==Text);
                    Key(K::I);assert(!M.Chapters.Open);
                    ++Count;
                };
                Place(Road::Start);
                Chord(K::E,K::Tab);Chord(K::I,K::Tab);
                Key(K::E);assert(!O.Active() && !M.ChapterRole());Key(K::Tab);
                for (K Other:{K::One,K::Two,K::Three,K::Tab,K::R,K::BackSpace,K::Enter,K::I})
                    Chord(K::E,Other);
                M.Steady=false;Key(K::E);assert(!O.Active());M.Steady=true;
                M.Pursuit.Stars=1;Key(K::E);assert(!O.Active());M.Pursuit.Stars=0;
                Car.Overturned=true;Key(K::E);assert(!O.Active());Car.Overturned=false;
                Car.At.X+=401.;Key(K::E);assert(!O.Active());Place(Road::Start);
                Key(K::E);assert(O.Step==Leg::Approach && V.Playing==Event::Start);
                Wait(12*Hz/5);assert(V.Playing==(Pick==1 ? Event::MissingSub:Pick==2 ? Event::MissingKit:Event::Live));
                Key(K::M);assert(!V.Speaking() && M.YardRadio.empty());Reload();
                Place(Road::Finish);Key(K::Two);Key(K::E);assert(O.Step==Leg::Approach);
                Place(Road::Fork);M.Steady=false;Key(K::One);assert(O.Step==Leg::Approach);
                M.Steady=true;Key(K::None);assert(O.Step==Leg::Choose && V.Playing==Event::Fork);
                Chord(K::One,K::Two);Chord(K::Two,K::Enter);Chord(K::Two,K::Tab);Chord(K::One,K::Three);
                assert(V.Playing==Event::Fork && std::abs(V.Time-4./Hz)<1.e-6);
                for (K Other:{K::One,K::Two,K::Three,K::Tab,K::R,K::E,K::Enter,K::I,K::M})
                    Chord(K::BackSpace,Other);
                Reload();Key(K::Three);assert(O.Step==Leg::Choose);
                Key(Way==1 ? K::Two:K::One);
                const K Choose=Way==1 ? K::One:K::Two;
                Key(Choose);assert(O.Lift()==(Way==1) && V.Speaking());
                assert(V.Playing==(Way==1 ? Event::Bypass:Event::Raise));
                assert(V.Reply==(Way==1 ? Event::Raise:Event::Bypass));
                Key(Way==1 ? K::Two:K::One);
                assert(V.Reply==Event::None && V.Time>0.);
                Key(Choose);
                Chord(Choose==K::One ? K::Two:K::One,K::E);
                Key(Choose);assert(V.Time>0.);Reload();
                const auto Gate=Way==1 ? Road::Repair:Road::Detour;
                const double Angle=Way==1 ? Road::RepairYaw:Road::DetourYaw;
                Car.Forward={std::cos(Angle),std::sin(Angle)};
                Car.Speed={300.*Car.Forward.X,300.*Car.Forward.Y};
                M.Steady=false;
                const auto Move=[&](int From,int To)
                {
                    for (int I=From*Hz;I<To*Hz;++I)
                    {
                        Place(Y::Offset(Gate,Angle,3.*I/Hz));
                        const bool Tab=From<0 && To>0 && I==0;
                        if (From<0 && To>0 && I==-1)
                        {
                            Chord(K::E,K::R);
                            assert(V.Gate.Entered && std::abs(V.Gate.Last+3./Hz)<1.e-6);
                            continue;
                        }
                        Key(Tab ? K::Tab:K::None);
                        if (Tab) assert(M.ChapterRole() && V.Gate.Entered && std::abs(V.Gate.Last)<1.e-6);
                    }
                };
                if (Interrupt)
                {
                    Move(-2,0);assert(V.Gate.Entered);
                    Key(K::M);Move(0,2);assert(O.Travelling() && V.Gate.Retry==Y::Miss::Line);
                    Move(-2,0);M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
                    Move(0,2);assert(O.Travelling());
                    Move(-2,0);Car.ContactPatch[3]=false;Key(K::None);Car.ContactPatch[3]=true;
                    Move(0,2);assert(O.Travelling());
                    Move(-2,0);M.Steady=true;Reload();M.Steady=false;
                    Move(0,2);assert(O.Travelling());
                }
                Move(-2,2);assert(O.Result()==Way && !O.Lift());
                assert(V.Playing==(Way==1 ? Event::Pass:Team ? Event::Call:Event::NoCall));
                M.Steady=true;Reload();Key(K::E);assert(B.Page==53);
                Place(Road::Finish);Key(K::E);assert(V.Arrived && V.Playing==Event::Arrive);
                Wait(12*Hz/5);assert(!V.Speaking());
                for (K Other:{K::One,K::Two,K::Three,K::Tab,K::R,K::BackSpace,K::Enter,K::I})
                    Chord(K::E,Other);
                assert(V.Arrived && !V.Speaking());
                Key(K::E);
                assert(B.Page==54 && B.Choice[53]==Way && !O.Active() && !V.Speaking() && M.YardRadio.empty());
                assert(M.Story.Lead==Hero::Utyug && !M.ChapterRole() && Read()==B.Encode());
                assert(B.BusCall()==(Way==2 && Team) && B.OptionsNow().Count()==2+(B.BusCall() || Seal));
                if (B.BusCall()) assert(std::string_view(B.Recall()).find("Каспер")!=std::string_view::npos);
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<Pick<<','<<Team<<','<<Seal<<','<<Way<<','<<Interrupt<<','<<B.BusCall()<<','
                   <<(B.OptionsNow().Count()==3)<<','<<Count<<','<<Expected.size()<<'\n';
                ++Runs;Restored+=Count;Calls+=B.BusCall();
                Key(K::Tab);Key(K::I);Key(K::BackSpace);
                assert(B.Page==53 && B.Encode()==Original && Read()==Original);
                if (M.Chapters.Open) Key(K::I);
                Place(Road::Start);
                if (!M.ChapterRole()) Key(K::Tab);
                assert(M.ChapterRole() && !M.Chapters.Open);
                Key(K::E);
                assert(O.Active());Key(K::BackSpace);
                assert(!O.Active() && M.YardRadio.empty() && Read()==Original);
            }
        }
    }
    assert(Runs==144 && Restored==648 && Calls==36 && Bad==108 && Csv);
    assert(Conflicts==33*Runs+2*Restored);
    std::printf("BankYard: %d runs, %d restores, %d calls, %d protected files, %d chords\n",Runs,Restored,Calls,Bad,Conflicts);
}
