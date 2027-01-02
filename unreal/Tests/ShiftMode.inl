// №26. Реальные TickChapters, TickShift, чтение, подтверждение и откат.
// Контрольные кадры считаются от входа в фазу, до обработки текущего ввода.
void ShiftRuns(const fs::path& Root)
{
    using PosadkaShift::Phase;
    using PosadkaShift::Foley::Event;
    FPaths::Root=(Root/"shift").string();
    assert(fs::create_directories(Root/"shift"/"SaveGames"));
    const auto Store=[](const std::string& Slot)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Slot;
    };
    const auto Read=[]()
    {
        std::string Slot;
        assert(ReadChapters(Slot));
        return Slot;
    };
    const auto Prior=[](int Format,int News,int Host,bool Hurt)
    {
        PosadkaChapters::Reading R;
        R.DemoDamaged=Format==2;
        while (R.Page<23)
        {
            int Pick=1;
            if (News==3 && (R.Page==4 || R.Page==5)) Pick=3;
            if (Hurt && R.Page==21) Pick=2;
            assert(R.Record(Pick,true));
        }
        if (Format==3) R.WestPass=15;
        assert(R.Record(Host ? 2:1,true));
        assert(R.Record(Host==1 ? 2:Format==3 ? 3:1,true));
        assert(R.Record(News,true));
        return R.Encode();
    };
    const auto Step27=[](PosadkaChapters::Reading Next,bool Clean,int Pick)
    {
        assert(Next.ShiftHelp==Clean && Next.Page==27 && Next.OptionsNow().Count()==1+int(Clean));
        for (int Door:{1,2})
        {
            auto R=Next;
            if (!Clean && Door==2) {assert(!R.Record(2,true));continue;}
            assert(R.Record(Door,true) && R.BackDoor()==(Door==2));
            PosadkaChapters::Reading Loaded;
            assert(Loaded.Decode(R.Encode()) && Loaded.BackDoor()==(Door==2));
            const bool Factory=Door==2 && Loaded.Choice[24]==1 && Loaded.Choice[25]==3 && Pick==3;
            const bool Ride=Loaded.Choice[24]==3 && Loaded.SoftRun() && Loaded.Choice[22]!=2;
            assert(Loaded.FoundryRide()==Factory && Loaded.PharmacyRide()==Ride);
            assert(Loaded.OptionsNow().Count()==2+int(Factory || Ride));
            auto Detour=Loaded;
            assert(Detour.Record(3,true)==(Factory || Ride));
            if (Factory || Ride)
            {
                assert(Detour.Decode(Detour.Encode()) && Detour.Extra(28));
                assert(Detour.Undo() && Detour.Encode()==Loaded.Encode());
            }
            assert(Loaded.Record(1,true) && Loaded.Record(1,true));
            for (int Pay:{1,2})
            {
                auto Fair=Loaded;
                assert(Fair.Record(Pay,true) && Fair.Page==31);
                const bool Rescue=Pick!=2 && (Pay==1 || Door==2);
                assert((Fair.OptionsNow().Count()==3)==Rescue && Fair.Record(3,true)==Rescue);
            }
        }
    };

    int Cases=0,Caught=0,Helps=0,FalseStarts=0,Loads=0;
    std::ofstream Csv(Root/"shift-runs.csv");
    Csv<<"hz,format,news25,host,hurt,target,wrong,attempt,frame,window_start,window_stop,caught,pick26,help27,sounds\n";
    for (int Hz:{30,60,120}) for (int Format:{1,2,3}) for (int News:{1,2,3})
    for (int Host:{0,1,2}) for (bool Hurt:{false,true})
    {
        // Повреждённая демка закрывает дополнительную линию свидетеля в №5.
        if (Format==2 && News==3) continue;
        const auto Slot=Prior(Format,News,Host,Hurt);
        const int First=(65*Hz+99)/100,Stop=((Hurt ? 110:125)*Hz+99)/100;
        const int Settle=(Hz+3)/4;
        const bool Trust=Host==2;
        for (bool Wrong:{false,true}) for (int At:{First-1,First,Stop-1,Stop,-1})
        for (int Pick=1;Pick<=(Trust ? 3:2);++Pick)
        {
            Store(Slot);
            APosadkaMode M;M.BeginChapters();
            auto& N=M.Duty;
            auto& B=M.Chapters.Book;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int Frames){for(int I=0;I<Frames;++I) Key(K::None);};
            const auto Last=[&](Event Cue){assert(!M.ShiftSounds.empty() && M.ShiftSounds.back()==Cue);};
            assert(B.Page==26 && !B.ShiftHelp && B.Encode()==Slot && M.ChapterWarning.IsEmpty());
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
            assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
            Key(K::E);
            assert(!N.Active() && !M.NewsStarts && M.Story.Lead==Hero::Tsarev && M.PassKey());
            M.Walker=Host==1;
            Key(K::E);Last(Event::Service);
            const int Target=News==1 ? 0:News==2 ? 2:1;
            assert(N.Now==Phase::Greeting && N.Target==Target && N.Selected!=N.Target);
            assert(N.Hurt==Hurt && N.Host==(Host!=0) && N.Trusted==Trust && N.News==News);
            Wait(3*Hz-1);assert(N.Now==Phase::Greeting);
            Key(K::E);assert(N.Now==Phase::Search && !N.Wrong);
            const int Initial=N.Selected;
            Wait(Settle-1);Key(K::D);
            assert(N.Selected==Initial && M.ShiftSounds.size()==1);
            if (Wrong)
            {
                Key(K::E);assert(N.Now==Phase::Inspect && N.Wrong);Last(Event::Paper);
                Wait(14*Hz/10-2);assert(N.Now==Phase::Inspect);
                Key(K::E);assert(N.Now==Phase::Search && N.Wrong);
                Wait(Settle);
            }
            Key(Target>Initial ? K::D:K::A);
            assert(N.Previous==Initial && N.Selected==Target && N.Wrong==Wrong);
            Last(Event::Paper);
            Wait(Settle-2);Key(K::E);
            assert(N.Now==Phase::Search);
            Key(K::E);assert(N.Now==Phase::Inspect && N.Wrong==Wrong);Last(Event::Stamp);
            Wait(14*Hz/10-2);assert(N.Now==Phase::Inspect);
            Key(K::None);assert(N.Now==Phase::Slide);Last(Event::Slide);
            const bool Hit=At>=First && At<Stop;
            M.User.HoldingE=true;
            for (int I=0;I<15*Hz/10;++I)
            {
                assert(N.Now==Phase::Slide && std::abs(N.T*Hz-I)<1.e-5);
                assert(N.Window()==(I>=First && I<Stop && !N.Pressed));
                // После фальстарта повторно жмём в открытом окне.
                Key(I==At || (At==First-1 && I==First+2) ? K::E:K::None);
                assert(N.Pressed==(At>=0 && I>=At) && N.Caught==(Hit && I>=At));
            }
            M.User.HoldingE=false;
            const Phase End=Hit ? Phase::Catch:Phase::Spill;
            Last(Hit ? Event::Catch:Event::Spill);
            assert(std::count(M.ShiftSounds.begin(),M.ShiftSounds.end(),Hit ? Event::Spill:Event::Catch)==0);
            Wait(23*Hz/10-1);assert(N.Now==End);
            Key(K::One);assert(N.Now==Phase::Dispute && !N.Choice);
            Wait((265*Hz+99)/100-1);assert(N.Now==Phase::Dispute);
            Key(K::Two);assert(N.Now==Phase::Decide && !N.Choice);
            if (!Trust) {Key(K::Three);assert(!N.Choice && N.Now==Phase::Decide);}
            Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
            const bool Help=Hit && !Wrong && Pick!=2;
            assert(N.Now==Phase::Reply && N.Choice==Pick && N.Clean()==Help);
            Last(Pick==2 ? Event::Scuffle:Pick==3 ? Event::Call:Event::Paper);
            Wait(3*Hz-2);assert(N.Now==Phase::Reply);
            Key(K::E);assert(N.Now==Phase::Address);Last(Pick==2 ? Event::Latch:Event::Tear);
            assert(M.ShiftSounds.size()==size_t(7+int(Wrong)) && M.NewsSounds.empty());
            assert(std::string_view(PosadkaShift::Who(N))==(Pick==2 ? "ВИКИ":"ДАНК"));
            Wait(34*Hz/10-1);assert(!N.Ready());
            Key(K::E);assert(N.Ready());
            Wait(Hz);
            assert(B.Page==26 && !B.ShiftHelp && Read()==Slot);
            APosadkaMode Retry;Retry.BeginChapters();
            assert(Retry.Story.Lead==Hero::Utyug && Retry.ChapterRole() && Retry.Car->Pilot->HasRole(true));
            assert(!Retry.Duty.Active() && Retry.Chapters.Book.Encode()==Slot);
            Key(K::E);
            assert(!N.Active() && !M.Chapters.Open && B.Page==27 && B.Choice[26]==Pick);
            assert(M.NewsStarts==1 && M.NewsStops==1 && M.ShiftSilences==1 && M.NewsUpdates>0);
            assert(B.ShiftHelp==Help && Read().starts_with("S26/")==Help && M.ChapterDisk==Read());
            APosadkaMode Next;Next.BeginChapters();
            assert(Next.Story.Lead==Hero::Utyug && Next.ChapterRole() && Next.Car->Pilot->HasRole(true));
            assert(Next.ChapterWarning.IsEmpty() && Next.Chapters.Book.Encode()==B.Encode());
            Step27(Next.Chapters.Book,Help,Pick);
            ++Cases;Caught+=Hit;Helps+=Help;FalseStarts+=At==First-1;Loads+=2;
            Csv<<Hz<<','<<Format<<','<<News<<','<<Host<<','<<Hurt<<','<<Target<<','<<Wrong<<','
                <<(At==-1 ? "skip":At==First-1 ? "early":At==First ? "open":At==Stop ? "late":"last")<<','
                <<At<<','<<First<<','<<Stop<<','<<Hit<<','<<Pick<<','<<Help<<','<<M.ShiftSounds.size()<<'\n';
        }
    }
    int Exits=0,Rewinds=0,Bad=0;
    for (int Hz:{30,60,120}) for (int Format:{1,2,3})
    {
        const auto Disk=Prior(Format,1,2,false);
        Store(Disk);
        APosadkaMode M;M.BeginChapters();
        auto& N=M.Duty;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int Frames){for(int I=0;I<Frames;++I) Key(K::None);};
        const auto Start=[&]()
        {
            Key(K::E);
            assert(N.Now==Phase::Greeting && N.Selected==1 && !N.Wrong && !N.Choice && !N.Caught);
        };
        const auto ToSlide=[&]()
        {
            Wait(4*Hz);
            assert(N.Now==Phase::Search);
            // Переход через границы списка в обе стороны и возврат к нужному чеку.
            for (K Move:{K::D,K::D,K::A,K::D}) {Key(Move);Wait(Hz/3);}
            assert(N.Selected==0 && N.Target==0);
            Key(K::E);Wait(14*Hz/10-1);
            assert(N.Now==Phase::Slide);
        };
        const auto Review=[&]()
        {
            ToSlide();Wait(Hz);Key(K::E);Wait(6*Hz);
            assert(N.Now==Phase::Decide && N.Caught);
            Key(K::Three);Wait(7*Hz);assert(N.Ready() && N.Clean());
        };
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Car->Overturned=true;Key(K::E);M.Car->Overturned=false;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        Key(K::R);assert(!N.Active() && M.NewsStarts==0);
        M.Stage=false;Key(K::E);M.Stage=true;
        assert(!N.Active() && M.NewsStops==1 && M.ShiftSounds.empty());
        for (K Exit:{K::BackSpace,K::I,K::Tab,K::F,K::F6,K::G,K::M,K::PageDown})
        {
            Start();ToSlide();
            const int Before=M.ShiftSilences;
            Key(Exit);
            assert(M.ShiftSilences==Before+1 && !N.Active() && !M.Chapters.Open && Read()==Disk);
            ++Exits;
        }
        Start();
        for (int When:{0,1,2})
        {
            if (!When) {Wait(4*Hz);Key(K::E);assert(N.Wrong);}
            else if (When==1) {ToSlide();Key(K::E);assert(N.Pressed && !N.Caught);}
            else Review();
            const int Before=M.ShiftSilences;
            Key(K::R);
            assert(M.ShiftSilences==Before+1 && N.Now==Phase::Greeting && !N.Clock && !N.Choice);
            assert(!N.Pressed && !N.Wrong && !N.Caught && M.ShiftSounds.back()==Event::Service);
            assert(!B.ShiftHelp && Read()==Disk);
        }
        Review();M.Camera=false;Key(K::E);M.Camera=true;
        assert(!N.Active() && Read()==Disk);
        // Имитируем потерю условия варианта 3 между показом и подтверждением.
        // Book.Record должен отклонить устаревший выбор без записи S26/.
        Start();Review();B.Choice[23]=1;
        Key(K::E);
        assert(!N.Active() && B.Page==26 && !B.ShiftHelp && !B.Choice[26] && Read()==Disk);
        assert(B.Decode(Disk));
        Start();
        assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
        Key(K::E);
        assert(!N.Active() && Read()==Disk && M.PassKey());
        Start();M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
        assert(!N.Active() && Read()==Disk);
        // Читка сохраняет все старые решения, но не присваивает помощь за QTE.
        Key(K::I);assert(M.Chapters.Open);
        for (K Pick:{K::One,K::Two,K::Three})
        {
            Key(Pick);
            assert(B.Page==27 && !B.ShiftHelp && B.OptionsNow().Count()==1 && Read()==B.Encode());
            APosadkaMode Loaded;Loaded.BeginChapters();
            assert(Loaded.ChapterWarning.IsEmpty() && Loaded.Chapters.Book.Encode()==B.Encode());
            assert(Loaded.Story.Lead==Hero::Utyug && Loaded.ChapterRole() && Loaded.Car->Pilot->HasRole(true));
            Key(K::BackSpace);assert(B.Page==26 && Read()==Disk);
            ++Rewinds;
        }
        Key(K::I);Start();Review();Key(K::E);
        const auto Done=Read();
        assert(B.Page==27 && B.ShiftHelp && Done=="S26/"+Disk.substr(0,Disk.size()-1)+"3.");
        Key(K::I);Key(K::Two);
        assert(B.Page==28 && B.BackDoor() && Read()==B.Encode());
        Key(K::BackSpace);assert(B.Page==27 && B.ShiftHelp && !B.BackDoor() && Read()==Done);
        Key(K::BackSpace);assert(B.Page==26 && !B.ShiftHelp && Read()==Disk);
        Key(K::I);Start();Review();
        // Если журнал успела обновить другая сессия, её версия остаётся на месте.
        const auto Other=Prior(Format,2,1,true);
        Store(Other);Key(K::E);
        assert(!M.ChapterWarning.IsEmpty() && Read()==Other && !N.Active());
        for (const auto& Broken:{"S26/"+Disk,"S26/"+Done,"S26/"+Disk.substr(0,Disk.size()-1)+"2."})
        {
            Store(Broken);
            APosadkaMode Loaded;Loaded.BeginChapters();
            assert(!Loaded.ChapterWarning.IsEmpty() && !Loaded.Chapters.Book.Page && !Loaded.Duty.Active());
            Loaded.SaveChapters();
            assert(Read()==Broken);
            ++Bad;
        }
    }
    std::printf("Shift: %d live cancellations, %d old replies, %d rejected checkpoints OK\n",Exits,Rewinds,Bad);
    std::printf("Shift: %d runs, %d catches, %d false starts, %d back door offers, %d reloads OK\n",
        Cases,Caught,FalseStarts,Helps,Loads);
}
