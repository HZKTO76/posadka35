// №27. Играем через TickChapters/TickBill с настоящим файлом журнала.
// Форматы 1–3 и S26, старые развязки у стойки и два пути к лекарствам.
void BillRuns(const fs::path& Root)
{
    using PosadkaBill::Phase;
    using PosadkaBill::Foley::Event;
    FPaths::Root=(Root/"bill").string();
    assert(fs::create_directories(Root/"bill"/"SaveGames"));
    const auto Store=[](const std::string& Disk)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
    };
    const auto Read=[]()
    {
        std::string S;
        assert(ReadChapters(S));
        return S;
    };
    struct Past
    {
        int Version,Reply22,Bag24,News25,Shift26;
        bool Help;
    };
    constexpr Past History[]={
        {1,1,1,1,1,false},{2,1,2,2,2,false},{1,1,1,3,3,false},
        {1,1,1,1,1,true},{2,1,1,2,3,true},{1,1,1,3,3,true},
        {3,1,3,3,3,true},{3,2,3,3,3,true},{1,1,1,3,1,true},{2,1,2,2,1,true}
    };
    const auto Prior=[](Past P,bool Hurt)
    {
        PosadkaChapters::Reading B;
        B.DemoDamaged=P.Version==2;
        while (B.Page<22)
        {
            const int I=B.Page;
            assert(B.Record(P.News25==3 && (I==4 || I==5) ? 3:I==21 && Hurt ? 2:1,true));
        }
        assert(B.Record(P.Reply22,true));
        if (P.Version==3) B.WestPass=15;
        for (int Pick:{2,P.Bag24,P.News25,P.Shift26}) assert(B.Record(Pick,true));
        B.ShiftHelp=P.Help;
        return B.Encode();
    };

    std::ofstream Csv(Root/"bill-runs.csv");
    Csv<<"hz,format,hurt,help26,reply26,bag24,attempt,frame,braked,stop_cm,door27,stuck,x_cm,path_cm,foundry28,lift28,rescue31\n";
    int Runs=0,Brakes=0,Obstacles=0,Back=0,Foundry=0,Lifts=0;
    for (int Hz:{30,60,120}) for (const auto& P:History) for (bool Hurt:{false,true})
    for (int Door=1;Door<=1+int(P.Help);++Door)
    {
        const auto Disk=Prior(P,Hurt);
        const int First=Hz/2,Limit=Hz*(Hurt ? 11:13)/10;
        for (int At:{First-1,First,Limit-1,Limit,-1})
        {
            Store(Disk);
            APosadkaMode M;M.BeginChapters();
            auto& B=M.Chapters.Book;
            auto& N=M.BillRun;
            const auto Key=[&](K Button){M.Key(Button,Hz);};
            const auto Hold=[&](int Count,K Button=K::None)
            {
                for (int I=0;I<Count;++I) Key(Button);
            };
            const auto Until=[&](Phase Next,K Button=K::None)
            {
                for (int I=0;I<7*Hz && N.Now!=Next;++I) Key(Button);
                assert(N.Now==Next);
            };
            assert(M.ChapterWarning.IsEmpty() && B.Page==27 && B.Encode()==Disk);
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
            assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
            Key(K::E);
            assert(M.Story.Lead==Hero::Tsarev && !N.Active() && !M.NewsStarts && M.PassKey());
            M.Walker=Door==2;
            Key(K::E);
            assert(N.Now==Phase::Entry && N.Hurt==Hurt && N.Trusted==P.Help);
            assert(N.Foundry==(P.Shift26==3) && N.Violent==(P.Shift26==2));
            Hold(24*Hz/10,K::W);assert(N.Now==Phase::Push && !N.Y);
            // 300 мс толкаем, 500 мс тормозим. Такой разбег даёт фронт
            // первого выстрела на общей сетке 30/60/120 Гц.
            Hold(3*Hz/10,K::W);assert(N.VY>0.);
            Hold(Hz/2,K::S);assert(!N.VY && N.Y>0. && N.Y<132.);
            Until(Phase::Shots,K::W);
            assert(!N.T && N.Y==132.);
            const bool Hit=At>=First && At<Limit;
            for (int I=0;I<18*Hz/10;++I)
            {
                assert(N.Now==Phase::Shots && N.Window()==(I>=First && I<Limit && N.PressedAt<0.));
                Key(I==At || (At==First-1 && I==First+2) ? K::E:K::None);
            }
            assert(N.Caught==Hit && (At<0 ? N.PressedAt<0.:std::abs(N.PressedAt*Hz-At)<1.e-5));
            assert(N.Now==(Hit ? Phase::Brake:Phase::Jam));
            if (!Hit)
            {
                Hold(Hz/2);assert(!N.Pressure);
                M.User.HoldingE=true;Hold(Hz/2);M.User.HoldingE=false;
                assert(N.Pressure>0. && N.Pressure<1.);
                Hold(Hz);assert(!N.Pressure && N.Now==Phase::Jam);
                M.User.HoldingE=true;Hold(2*Hz+1);M.User.HoldingE=false;
                assert(N.Pressure==1.);
            }
            else Until(Phase::Fork);
            Key(K::Three);assert(N.Now==Phase::Fork && !N.Choice);
            if (!P.Help) {Key(K::Two);assert(N.Now==Phase::Fork && !N.Choice);}
            Key(Door==2 ? K::Two:K::One);
            assert(N.Now==Phase::Gate && N.Choice==Door);
            Until(Phase::Run);
            assert(N.Raise()==double(Door==2) && Read()==Disk);
            // На части заездов сначала упираемся в стену рядом с проёмом.
            const bool Obstacle=At<0 || At==First;
            if (Obstacle)
            {
                Hold(3*Hz,K::W);
                assert(N.Stuck && N.Y<=451. && !N.Aligned() && !N.VY);
            }
            // Взгляд вдоль +Y. Влево (A) к шторе +X, вправо (D) к двери −X.
            Hold(3*Hz/2,Door==2 ? K::A:K::D);
            assert((N.X>0.)==(Door==2));
            Hold(Hz/2,K::S);assert(N.Aligned() && !N.VX && !N.VY);
            Until(Phase::Shelter,K::W);
            assert(N.Aligned() && N.Y==883. && N.Path>883. && N.Holding());
            assert(std::string_view(PosadkaBill::Who(N))==(Door==2 ? "МЕДСЕСТРА":"ДАНК"));
            Hold(2*Hz-1);Key(K::E);assert(N.Now==Phase::Shelter);
            Key(K::E);assert(N.Now==Phase::Return && !N.Holding());
            Until(Phase::Bag);Until(Phase::Echo);Until(Phase::Review);
            assert(N.Ready() && M.BillSounds==std::vector<Event>({Event::Entry,Event::Shots,
                Hit ? Event::Brake:Event::Bump,Door==2 ? Event::Gate:Event::Door,Event::Bag,Event::Return}));
            assert(Read()==Disk && B.Page==27);
            const bool Metal=P.Bag24==1 && P.News25==3 && P.Shift26==3 && Door==2;
            const bool Lift=P.Bag24==3 && P.Reply22!=2;
            Csv<<Hz<<','<<P.Version<<','<<Hurt<<','<<P.Help<<','<<P.Shift26<<','<<P.Bag24<<','
                <<(At<0 ? "skip":At==First-1 ? "early":At==First ? "open":At==Limit ? "late":"last")
                <<','<<At<<','<<Hit<<','<<N.StopY<<','<<Door<<','<<Obstacle<<','<<N.X<<','<<N.Path
                <<','<<Metal<<','<<Lift<<','<<(Door==2)<<'\n';
            Key(K::E);
            assert(!N.Active() && M.NewsStops==1 && M.BillSilences==1 && !M.Chapters.Open);
            assert(B.Page==28 && B.Choice[27]==Door && Read()==B.Encode() && M.ChapterDisk==Read());
            APosadkaMode Next;Next.BeginChapters();
            assert(Next.Story.Lead==Hero::Utyug && Next.ChapterRole() && Next.Car->Pilot->HasRole(true));
            auto& After=Next.Chapters.Book;
            assert(Next.ChapterWarning.IsEmpty() && After.Encode()==B.Encode());
            assert(After.BackDoor()==(Door==2) && After.FoundryRide()==Metal && After.PharmacyRide()==Lift);
            const std::string_view Call=After.Recall();
            assert((Call.find("Ты давно знал?")!=Call.npos)==(P.Bag24==2));
            if (Door==2) assert(Call.find("номер")!=Call.npos && Call.find("Вики")!=Call.npos);
            assert(After.OptionsNow().Count()==2+int(Metal || Lift));
            assert(After.Record(Metal || Lift ? 3:1,true));
            assert(After.Record(1,true) && After.Record(2,true) && After.Page==31);
            assert(After.Record(3,true)==(Door==2));
            ++Runs;Brakes+=Hit;Obstacles+=Obstacle;Back+=Door==2;Foundry+=Metal;Lifts+=Lift;
        }
    }
    int Exits=0,Retries=0;
    for (int Hz:{30,60,120})
    {
        const auto Disk=Prior(History[5],true);
        Store(Disk);
        APosadkaMode M;M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& N=M.BillRun;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Hold=[&](int Frames,K Button=K::None)
        {
            for(int I=0;I<Frames;++I) Key(Button);
        };
        const auto Begin=[&]()
        {
            Key(K::E);
            assert(N.Now==Phase::Entry && !N.Clock && N.Trusted && N.Hurt);
        };
        const auto Jam=[&]()
        {
            Hold(6*Hz,K::W);assert(N.Now==Phase::Jam);
            M.User.HoldingE=true;Hold(Hz);M.User.HoldingE=false;
            assert(N.Pressure>0. && N.Pressure<1.);
        };
        const auto Gate=[&]()
        {
            Jam();M.User.HoldingE=true;Hold(2*Hz);M.User.HoldingE=false;
            assert(N.Now==Phase::Fork);
            Key(K::Two);Hold(Hz);
            assert(N.Now==Phase::Gate && N.Raise()>0. && N.Raise()<1.);
        };
        const auto Finish=[&]()
        {
            Gate();Hold(Hz);
            Hold(3*Hz/2,K::A);
            Hold(7*Hz,K::W);Hold(2*Hz);
            assert(N.Now==Phase::Shelter && N.T>=2.);
            Key(K::E);Hold(9*Hz);
            assert(N.Ready() && Read()==Disk);
        };
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Car->Overturned=true;Key(K::E);M.Car->Overturned=false;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        Key(K::R);assert(!N.Active() && !M.NewsStarts);
        M.Stage=false;Key(K::E);M.Stage=true;
        assert(!N.Active() && M.NewsStops==1 && M.BillSounds.empty());
        for (K Exit:{K::BackSpace,K::I,K::Tab,K::F,K::F6,K::G,K::M,K::PageDown})
        {
            Begin();Gate();
            const int Prev=M.BillSilences;
            Key(Exit);
            assert(!N.Active() && M.BillSilences==Prev+1 && !M.Chapters.Open && Read()==Disk);
            ++Exits;
        }
        Begin();
        for (int When=0;When<3;++When)
        {
            if (!When) Jam();
            else if (When==1) Gate();
            else Finish();
            const int Prev=M.BillSilences;
            Key(K::R);
            assert(N.Now==Phase::Entry && N.PressedAt<0. && !N.Choice && !N.Caught && !N.Path);
            assert(!N.Pressure && !N.Raise() && !N.X && !N.Y && !N.VX && !N.VY);
            assert(M.BillSilences==Prev+1 && M.BillSounds.back()==Event::Entry && Read()==Disk);
            ++Retries;
        }
        Finish();
        APosadkaMode Reopen;Reopen.BeginChapters();
        assert(Reopen.Story.Lead==Hero::Utyug && Reopen.ChapterRole() && Reopen.Car->Pilot->HasRole(true));
        assert(!Reopen.BillRun.Active() && Reopen.Chapters.Book.Encode()==Disk);
        M.Camera=false;Key(K::E);M.Camera=true;
        assert(!N.Active() && B.Page==27 && Read()==Disk);
        Begin();M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
        assert(!N.Active() && Read()==Disk);
        Begin();
        assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
        Key(K::None);
        assert(!N.Active() && Read()==Disk && M.PassKey());
        // После подтверждения заднего выхода читалка откатывает только
        // маршрут. При повторе через приёмную спецрейса с литейки уже нет.
        Begin();Finish();Key(K::E);
        assert(B.Page==28 && B.BackDoor() && B.FoundryRide());
        Key(K::I);Key(K::BackSpace);
        assert(B.Page==27 && B.ShiftHelp && !B.BackDoor() && Read()==Disk);
        Key(K::One);
        assert(B.Page==28 && !B.FoundryRide() && B.OptionsNow().Count()==2 && Read()==B.Encode());
        Key(K::BackSpace);Key(K::I);Begin();Finish();
        const auto Other=Prior(History[0],false);
        Store(Other);Key(K::E);
        assert(!M.ChapterWarning.IsEmpty() && !N.Active() && Read()==Other);
    }
    std::printf("Bill: %d cancellations, %d retries, role loss, rewind and conflicting saves OK\n",Exits,Retries);
    std::printf("Bill: %d runs, %d brakes, %d recoveries, %d rear exits, %d foundry and %d crew rides OK\n",
        Runs,Brakes,Obstacles,Back,Foundry,Lifts);
}
