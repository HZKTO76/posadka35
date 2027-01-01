// №75–77. Фейдер, выбор записи и повтор через TickChapters.
// Курсор в наушниках остаётся в попытке, завершённое сведение — в файле.
void SilenceRuns(const fs::path& Root)
{
    namespace X=PosadkaSilence;
    using P=X::Phase;
    FPaths::Root=(Root/"silence76").string();
    assert(fs::create_directories(Root/"silence76"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){assert(N>=1 && N<=3);return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"silence-runs.csv");
    Csv<<"hz,hurt,towed,motor,sample,mechanic,last_call,options76,pick76,interrupted,rejects,hold_frames,loads,slot_bytes\n";
    int Runs=0,Direct=0,Remix=0,Father=0,Loads=0,Failed=0,Bad=0;
    for (bool Sample:{false,true}) for (bool Help:{false,true}) for (bool Last:{false,true})
    for (bool Hurt:{false,true}) for (bool Tow:{false,true})
    {
        auto Shore=MidnightReview::Book(Last ? 4:1);
        assert(Shore.Record(Last ? 2:1,true));
        Shore.ShowNotice=Last ? 1:0;
        assert(Shore.Record(Sample ? 2:1,true));
        assert(Shore.Record(Help ? 1:2,true));
        Shore.TowStrap=Tow ? 2:1;
        assert(Shore.Record(Last ? 2:1,true));
        Shore.LastCall=Last;
        assert(Shore.Record(Hurt ? 2:1,true));
        const PosadkaPier::Order Earlier{true,Hurt,Tow ? 2:1};
        const auto Prefix=Earlier.Save(Shore,"");
        assert(Prefix.starts_with("P75/"));
        auto Garage=Shore;
        assert(Garage.Record(Earlier.Pick,true) && Garage.Page==76);
        const auto Disk=Garage.Encode();
        const bool Family=Sample && Help;
        const int Choices=2+(Family || Last);
        assert(Garage.OptionsNow().Count()==Choices);
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.SilenceOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"S76/","S76/000/","S76/120/","S76/114/","S76/1a0/","S76/10a/","S76/100-","S76/101/"})
            Reject(Part+Disk);
        Reject("S76/100/"+Shore.Encode());
        Reject("S76/100/"+Prefix);
        if (Choices==2) Reject("S76/113/"+Disk);
        for (int Pick=1;Pick<=Choices;++Pick) for (int Hz:{30,60,120}) for (bool Interrupt:{false,true})
        {
            const int Beat=14*Hz/5,Before=Loads,Hold=9*Hz/10;
            auto Next=Garage;
            assert(Next.Record(Pick,true));
            const auto Saved=Next.Encode();
            assert(Saved.size()==Disk.size()+1 && Saved[Saved.size()-2]=='0'+Pick);
            Store(Prefix);
            APosadkaMode M;
            auto& V=M.Motel.Silence;
            auto& O=M.SilenceOrder;
            auto& B=M.Chapters.Book;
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
                assert(!V.Active() && M.SilenceCues.empty() && O.Valid(B));
                const auto Was=O;
                assert(Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Utyug;Begin();
                assert(O==Was && !M.PierOrder.Active());
                assert(B.Encode()==Disk && B.LastCall==Last && B.FamilyTake()==Family);
                Key(K::E);assert(V.Now==Expected && !V.T && V.Fade==double(O.Muted));
                ++Loads;
            };
            Begin();assert(M.PierOrder==Earlier);
            M.Auto.At={100.*X::Route.front().X,100.*X::Route.front().Y,0.};
            Key(K::E);assert(M.Motel.Pier.Now==PosadkaPier::Phase::Pull);
            Wait(6*13*Hz/5);Key(K::E);
            assert(B.Page==76 && B.Encode()==Disk && Read()==Disk && M.ChapterRole());
            assert(!M.Motel.Pier.Active() && !M.PierOrder.Active() && M.PierCues.empty());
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
                assert(M.bSilenceMissing && !V.Active() && M.SilenceCues.empty());
                Key(K::E);Wait(3*Beat-1);Key(K::M);
                assert(!V.Active() && !O.Active() && Read()==Disk);
                Key(K::E);Wait(3*Beat);assert(O.Entered);
                Key(K::R);assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
            }
            else Key(K::E);
            assert(V.Now==P::Entry && !M.bSilenceMissing && V.Hurt==Hurt && V.Mechanic==Help);
            assert(V.Towed==Tow && V.Motor==1+Tow && V.LastCall==Last && V.Family==Family);
            Wait(3*Beat);assert(V.Now==P::Listen && O.Entered && !O.Pick && !O.Muted && Read()=="S76/100/"+Disk);
            const int Track=V.Motor;
            const auto Motor=Digit(V.Motor),Keys=Digit(3-V.Motor);
            if (Interrupt)
            {
                Key(K::One,K::Two);Key(K::Tab,Motor);Key(Motor,K::E);Key(K::Three);
                assert(!V.Monitor && !V.Fade && !V.Warning && !M.Rejects);
                Key(Keys);assert(V.Monitor!=V.Motor && !V.T);
                Key(K::E);Wait(Hold,true);
                assert(V.Warning>0. && !V.Fade && V.Now==P::Listen && !O.Muted && M.Rejects==1);
                Wait(Hz/2);assert(!V.Warning);
                const auto Sounds=M.SilenceCues.size();
                Wait(6*Hz);assert(V.WashCycle()==1 && M.SilenceCues.size()==Sounds+1);
                Key(Motor);Wait(Hz/2,true);
                const double Mid=V.Fade;
                assert(Mid>.5 && Mid<.6 && !V.Warning);
                Wait(Hz/10);assert(V.Fade>0. && V.Fade<Mid);
                Key(Keys);assert(!V.Fade && !V.T && !O.Muted);
                Key(Motor);Wait(Hold-1,true);assert(!O.Muted && V.Now==P::Listen && V.Fade>.96);
                M.Camera=false;Key(K::E);M.Camera=true;
                Resume(P::Listen);assert(!V.Monitor && !V.Fade);
                Key(Motor);Wait(Hz/3,true);
                M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;Resume(P::Listen);
            }
            Key(Motor);Key(K::E);
            Wait(Hold-2,true);
            assert(V.Now==P::Listen && !O.Muted && V.Fade>.96 && V.Fade<1. && Read()=="S76/100/"+Disk);
            Wait(1,true);
            assert(V.Now==P::Quiet && O.Muted && !O.Pick && Read()=="S76/110/"+Disk);
            Wait(3*Beat);assert(V.Now==P::Choice && V.Fade==1.);
            if (Interrupt)
            {
                Key(K::I);Resume(P::Choice);
                Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::Two);Key(K::R,K::Three);
                if (Choices==2) Key(K::Three);
                assert(V.Now==P::Choice && !O.Pick && Read()=="S76/110/"+Disk);
                Key(Digit(Pick==1 ? 2:1));Wait(4*Beat);assert(V.Ready());
                Key(K::Tab);assert(V.Now==P::Choice && !O.Pick && O.Muted && M.ChapterRole());
            }
            Key(Digit(Pick));assert(V.Now==P::After && O.Pick==Pick && Read()==O.Save(B,"") && B.Encode()==Disk);
            if (Interrupt)
            {
                Wait(4*Beat-1);Key(K::BackSpace);Resume(P::After);
            }
            Wait(4*Beat);Key(K::E,K::Tab);Key(K::E,K::R);
            assert(V.Ready() && B.Encode()==Disk && Read()==O.Save(B,""));
            if (Interrupt && Hz==60)
            {
                const auto Current=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                M.SaveChapters();assert(Read()==Current);
                M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                Key(K::E);Wait(4*Beat);assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(B.Page==77 && B.Encode()==Saved && Read()==Saved && B.LastCall==Last && B.FamilyTake()==Family);
            assert(!V.Active() && !O.Active() && M.SilenceCues.empty() && M.ChapterWarning.IsEmpty());
            const std::string_view Recall=B.Recall();
            assert(Recall.find(Pick==1 ? "оставить голос":Pick==2 ? "попросила убрать":Family ? "номер первой":"Я знаю")!=Recall.npos);
            Csv<<Hz<<','<<Hurt<<','<<Tow<<','<<Track<<','<<Sample<<','<<Help<<','<<Last<<','<<Choices<<','<<Pick
               <<','<<Interrupt<<','<<M.Rejects<<','<<Hold<<','<<Loads-Before<<','<<Saved.size()<<'\n';
            Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
            assert(B.Page==76 && B.Encode()==Disk && Read()==Disk && !O.Active());
            if (Interrupt)
            {
                Key(K::I);Key(K::E);Wait(3*Beat);Key(K::BackSpace);
                assert(!V.Active() && O.Active());Key(K::BackSpace);
                assert(!O.Active() && B.Page==76 && Read()==Disk);
            }
            else ++Direct;
            if (Pick==3) {if (Family) ++Remix;else ++Father;}
            ++Runs;
        }
    }
    assert(Runs==504 && Direct==252 && Remix==48 && Father==72);
    assert(Loads==1008 && Bad==332 && Failed==84 && Csv.good());
    std::printf("Silence: %d runs (%d uninterrupted), %d restores, %d malformed slots, %d save failures, %d family mixes, %d private\n",
        Runs,Direct,Loads,Bad,Failed,Remix,Father);
}
