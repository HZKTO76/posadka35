// №74–76. В журнале остаются факт захвата и выбор лодки, но не летящий круг.
// Клавиши проходят через TickChapters, запись и чтение — через файлы игры.
void PierRuns(const fs::path& Root)
{
    namespace X=PosadkaPier;
    using P=X::Phase;
    using Motion=PosadkaLifebuoy::Phase;
    static_assert(X::Venue.X==PosadkaBackwater::Venue.X && X::Venue.Y==PosadkaBackwater::Venue.Y);
    FPaths::Root=(Root/"pier75").string();
    assert(fs::create_directories(Root/"pier75"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"pier-runs.csv");
    Csv<<"hz,hurt,mechanic,strap,last_call,rope,interrupted,pick75,throws,splashes,catch_frames,loads,options76,slot_bytes\n";
    int Runs=0,Direct=0,Rings=0,Tows=0,Loads=0,Failed=0,Bad=0;
    for (bool Help:{false,true}) for (int Strap:{0,1,2})
    for (bool Last:{false,true}) for (bool Hurt:{false,true})
    {
        auto Plane=MidnightReview::Book(Last ? 4:1);
        assert(Plane.Record(Last ? 2:1,true));
        Plane.ShowNotice=Last ? 1:0;
        assert(Plane.Record(Strap==2 ? 2:1,true));
        assert(Plane.Record(Help ? 1:2,true));
        Plane.TowStrap=Strap;
        assert(Plane.Record(Last ? 2:1,true));
        Plane.LastCall=Last;
        const PosadkaBackwater::Order Flight{true,true,true,Hurt ? 2:1};
        const auto Prefix=Flight.Save(Plane,"");
        assert(Prefix.starts_with("B74/"));
        const bool Rope=Strap==2 || (Strap==1 && Help);
        auto Shore=Plane;
        assert(Shore.Record(Flight.Pick,true) && Shore.Page==75 && Shore.RopeAtPier()==Rope);
        const auto Disk=Shore.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.PierOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Part:{"P75/","P75/000/","P75/120/","P75/103/","P75/1a0/","P75/10a/","P75/100-"}) Reject(Part+Disk);
        Reject("P75/100/"+Plane.Encode());
        Reject("P75/100/"+Prefix);
        Reject((Hurt ? "P75/101/":"P75/110/")+Disk);
        if (!Rope) Reject((Hurt ? "P75/112/":"P75/102/")+Disk);

        for (int Pick=1;Pick<=(Rope ? 2:1);++Pick) for (int Hz:{30,60,120}) for (bool Interrupt:{false,true})
        {
            const int Beat=13*Hz/5,Before=Loads;
            int Frames=0;
            const K Boat=Rope ? (Pick==1 ? K::One:K::Two):K::E;
            auto Family=Shore;
            assert(Family.Record(Pick,true));
            const auto Saved=Family.Encode();
            assert(Saved.size()==Disk.size()+1 && Saved[Saved.size()-2]=='0'+Pick);
            Store(Prefix);
            APosadkaMode M;
            auto& V=M.Motel.Pier;
            auto& O=M.PierOrder;
            auto& B=M.Chapters.Book;
            const auto Begin=[&]()
            {
                B={};O={};M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.ChapterRole());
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
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Resume=[&](P Expected)
            {
                assert(!V.Active() && M.PierCues.empty() && O.Valid(B));
                const auto Was=O;
                assert(Read()==O.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Hero::Utyug;Begin();
                assert(O==Was && !M.BackwaterOrder.Active() && !M.Auto.DriverSeat.Partner);
                assert(B.Encode()==Disk && B.TowStrap==Strap && B.LastCall==Last && B.RopeAtPier()==Rope);
                Key(K::E);assert(V.Now==Expected && !V.T && V.Ring.Caught()==O.Secured);
                ++Loads;
            };
            Begin();assert(M.Auto.DriverSeat.Partner && M.BackwaterOrder==Flight);
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            Key(K::E);assert(M.Motel.Backwater.Now==PosadkaBackwater::Phase::Splash);
            Wait(6*12*Hz/5);Key(K::E);
            assert(B.Page==75 && B.Encode()==Disk && Read()==Disk && !M.ChapterRole());
            assert(!M.Motel.Backwater.Active() && !M.BackwaterOrder.Active() && M.BackwaterCues.empty());
            const int Starts=M.MotelStarts;
            Key(K::E);Key(K::Tab,K::E);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!M.ChapterRole());
            M.Auto.DriverSeat.Ready=true;Key(K::Tab);
            assert(M.ChapterRole() && !M.Auto.DriverSeat.Partner);
            if (Interrupt)
            {
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                Key(K::E,K::One);Key(K::E,K::R);
                assert(!V.Active() && M.MotelStarts==Starts && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(M.bPierMissing && !V.Active() && M.PierCues.empty());
                Key(K::E);Wait(3*Beat-1);Key(K::M);
                assert(!V.Active() && !O.Active() && Read()==Disk);
                Key(K::E);Wait(3*Beat);assert(O.Entered);
                Key(K::R);assert(V.Now==P::Entry && !O.Active() && Read()==Disk);
            }
            else Key(K::E);
            assert(V.Now==P::Entry && !M.bPierMissing && V.Hurt==Hurt && V.Mechanic==Help);
            assert(V.Rope==Rope && V.LastCall==Last && V.UnderDeck==(Strap==2));
            Wait(3*Beat);assert(O.Entered && !O.Pick && !O.Secured && Read()=="P75/100/"+Disk);
            if (Hurt)
            {
                assert(V.Now==P::Cast && V.Ring.Now==Motion::Aim);
                if (Interrupt)
                {
                    Key(K::E,K::One);Key(K::E,K::Tab);Key(K::E,K::R);
                    assert(V.Now==P::Cast && V.Ring.Now==Motion::Aim && !M.Throws);
                    Key(K::E);Wait(Hz/2);assert(V.Ring.Now==Motion::Air && M.Throws==1 && !M.Splashes);
                    Key(K::I);Resume(P::Cast);
                    Key(K::E);Wait(Hz);assert(V.Ring.Now==Motion::Haul && !O.Secured);
                    M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
                    Resume(P::Cast);assert(M.Throws==2 && M.Splashes==1);
                    // Дальний промах. Повторный бросок и выбор лодки до возврата запрещены.
                    Wait(3*Hz);Key(K::E);Wait(2*Hz);
                    assert(V.Ring.Now==Motion::Haul && V.Ring.RangeM>8.99);
                    Key(K::E);Key(Boat);
                    assert(V.Now==P::Cast && M.Throws==3 && M.Splashes==2 && Read()=="P75/100/"+Disk);
                    for (int I=0;V.Ring.Now!=Motion::Aim;++I) {assert(I<4*Hz);Key(K::None);}
                }
                for (int I=0;!V.Ring.InReach(Help);++I) {assert(I<3*Hz);Key(K::None);}
                Key(K::E);Frames=1;
                while (V.Now==P::Cast)
                {
                    assert(!O.Secured && V.Ring.Now==Motion::Air && Frames<Hz);
                    Key(Boat);++Frames;
                }
                assert(V.Now==P::Grip && V.Ring.Caught() && O.Secured && !O.Pick && Read()=="P75/110/"+Disk);
                assert(M.Throws==(Interrupt ? 4:1) && M.Splashes==(Interrupt ? 3:1));
                if (Interrupt) {Wait(Beat-1);Key(K::BackSpace);Resume(P::Grip);}
                Wait(Beat);++Rings;
            }
            else assert(!M.Throws && !M.Splashes);
            assert(V.Now==P::Boat && !O.Pick && O.Secured==Hurt);
            Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::Two);Key(K::Three);
            Key(Rope ? K::E:K::Two);
            assert(V.Now==P::Boat && !O.Pick);
            if (Interrupt)
            {
                // Ожидание игрока не оставляет тишину и не выбирает за него.
                const auto Beds=M.PierCues.size();
                Wait(2*X::Take::WashSeconds*Hz);
                assert(V.Now==P::Boat && !O.Pick && M.PierCues.size()==Beds+2);
                assert(M.PierCues.back()==P::Boat && Read()==O.Save(B,""));
                M.Camera=false;Key(Boat);M.Camera=true;
                Resume(Hurt ? P::Grip:P::Boat);
                if (Hurt) Wait(Beat);
                Key(Rope ? (Pick==1 ? K::Two:K::One):K::E);
                Wait(6*Beat);assert(V.Ready());
                Key(K::Tab);assert(V.Now==P::Boat && !O.Pick && O.Secured==Hurt && M.ChapterRole());
            }
            Key(Boat);assert(V.Now==P::Pull && O.Pick==Pick && Read()==O.Save(B,"") && B.Encode()==Disk);
            if (Interrupt)
            {
                Wait(3*Beat-1);Key(K::BackSpace);Resume(P::Pull);
                Wait(6*Beat-1);Key(K::BackSpace);Resume(P::Pull);
            }
            Wait(3*Beat);assert(V.Now==P::After && !M.PierCues.empty() && M.PierCues.back()==P::After);
            Wait(3*Beat);Key(K::E,K::Tab);Key(K::E,K::R);
            assert(V.Ready() && B.Encode()==Disk && Read()==O.Save(B,""));
            if (Interrupt && Hz==60)
            {
                const auto Current=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(B.Encode()==Saved && !M.ChapterWarning.IsEmpty());
                M.SaveChapters();assert(Read()==Current);
                M.ChapterWarning.clear();Begin();assert(O.Pick==Pick && B.Encode()==Disk);
                Key(K::E);Wait(6*Beat);assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(B.Page==76 && B.Encode()==Saved && Read()==Saved && B.LastCall==Last);
            assert(!V.Active() && !O.Active() && M.PierCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.OptionsNow().Count()==2+(Last || (Help && Strap==2)));
            Csv<<Hz<<','<<Hurt<<','<<Help<<','<<Strap<<','<<Last<<','<<Rope<<','<<Interrupt<<','<<Pick
               <<','<<M.Throws<<','<<M.Splashes<<','<<Frames<<','<<Loads-Before<<','<<B.OptionsNow().Count()<<','<<Saved.size()<<'\n';
            Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
            assert(B.Page==75 && B.Encode()==Disk && Read()==Disk && !O.Active());
            if (Interrupt)
            {
                Key(K::I);Key(K::E);Wait(3*Beat);Key(K::BackSpace);
                assert(!V.Active() && O.Active());Key(K::BackSpace);
                assert(!O.Active() && B.Page==75 && Read()==Disk);
            }
            else ++Direct;
            if (Pick==2) ++Tows;
            ++Runs;
        }
    }
    assert(Runs==216 && Direct==108 && Rings==108 && Tows==72);
    assert(Loads==486 && Bad==252 && Failed==36 && Csv.good());
    std::printf("Pier: %d runs (%d uninterrupted), %d restores, %d malformed slots, %d save failures, %d rings, %d tows\n",
        Runs,Direct,Loads,Bad,Failed,Rings,Tows);
}
