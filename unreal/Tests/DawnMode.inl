// №28. Реальные TickChapters / TickDawn, файл журнала и управляемые
// остановки машины. Движение по геометрии вынесено в DawnRoad.py.
void DawnRuns(const fs::path& Root)
{
    namespace Road=PosadkaDawn::Road;
    using PosadkaDawn::Phase;
    using PosadkaDawn::Foley::Event;
    FPaths::Root=(Root/"dawn").string();
    assert(fs::create_directories(Root/"dawn"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Park=[](APosadkaMode& M,int Route,double Offset=0.)
    {
        const auto P=Road::Target(Route);
        M.Auto.At={100.*(P.X+Offset),100.*P.Y,0.};
    };
    std::ofstream Csv(Root/"dawn-runs.csv");
    Csv<<"hz,route,attempt,first_frame,second_frame,notes,echo,choice29,bond_delta,signals,finishes\n";
    int Runs=0,Duets=0;
    for (int Hz:{30,60,120}) for (int Route:{1,2,3,4})
    for (int Style=0;Style<9;++Style)
    {
        const auto Base=DawnReview::History(Route);
        const auto Old=Base.Encode();
        Store(Old);
        APosadkaMode N;
        N.BeginChapters();
        const auto Go=[&](K Key){N.Key(Key,Hz);};
        const auto& Trip=N.Motel.Trip;
        assert(N.Chapters.Book.Page==28);
        assert(N.Story.Lead==Hero::Utyug && N.ChapterRole() && N.Car->Pilot->HasRole(true));
        assert(N.PassKey() && !N.ChapterRole() && N.Car->Pilot->HasRole(false));
        Go(K::E);assert(!Trip.Active());
        assert(N.PassKey());
        N.Pursuit.Stars=1;Go(K::E);N.Pursuit.Stars=0;assert(!Trip.Active());
        N.Walker=true;Go(K::E);assert(Trip.Now==Phase::Offer);
        if (Route<=2){Go(K::Three);assert(!Trip.Route && Read()==Old);}
        Go(Route==1 ? K::One:Route==2 ? K::Two:K::Three);
        const auto First=Read();
        assert(Trip.Route==Route && First.starts_with("N28/") && !N.Motel.Active());
        Go(K::F);N.Walker=false;
        assert(Trip.Route==Route);
        Park(N,Route,Road::Radius+.01);Go(K::E);
        assert(!N.Motel.Active() && Trip.Now!=Phase::Collect);
        Park(N,Route,Road::Radius-.01);
        N.Steady=false;Go(K::E);N.Steady=true;
        assert(Read()==First && !N.Motel.Active() && Trip.Now!=Phase::Collect);
        Go(K::M);assert(Trip.Route==Route);
        if (Route!=2)
        {
            Go(K::E);assert(Trip.Now==Phase::Collect);
            Go(Route==3 ? K::Two:K::One);assert(Trip.Wait>0. && Read()==First);
            N.Steady=false;Go(K::None);N.Steady=true;assert(Trip.Now==Phase::Outbound);
            Go(K::E);Go(Route==1 ? K::Two:Route==3 ? K::One:K::Three);
            assert(Trip.Now==Phase::Home && Read()!=First);
        }
        const auto Home=Read();
        assert(Home.starts_with("N28/") && N.Chapters.Book.Encode()==Old);
        APosadkaMode M;
        M.BeginChapters();
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        const auto& V=M.Motel.Trip;
        const auto& B=M.Chapters.Book;
        const auto Key=[&](K P){M.Key(P,Hz);};
        const auto Wait=[&](Phase P)
        {
            for (int I=0;I<18*Hz && V.Now!=P;++I) Key(K::None);
            assert(V.Now==P && Read()==Home && B.Page==28);
        };
        assert(V.Now==Phase::Home && V.Route==Route && M.ChapterWarning.IsEmpty());
        Park(M,2);M.Stage=false;Key(K::E);M.Stage=true;
        assert(!M.Motel.Active() && V.Now==Phase::Home);
        Key(K::E);assert(M.Motel.Active() && V.Now==Phase::Knock);
        M.Camera=false;Key(K::None);M.Camera=true;assert(V.Now==Phase::Home && Read()==Home);
        Key(K::E);Wait(Phase::ParcelShot);Key(K::BackSpace);
        assert(!M.Motel.Active() && Read()==Home);
        Key(K::E);Wait(Phase::Ask);Key(K::One);
        for (int J=1;J<Hz*2/3;++J) Key(K::None);
        Key(K::E);assert(V.Notes==1);
        M.LeaveDawn();
        assert(!M.Motel.Active() && V.Now==Phase::Home && V.Notes==0 && !V.Missed && Read()==Home);
        M.DawnSounds.clear();
        Key(K::E);Wait(Phase::Ask);
        Key(Style==8 ? K::Two:K::One);
        const auto Open=[&](int I){return int(std::ceil(V.Start(I)*Hz-1.e-5));};
        const auto Close=[&](int I){return int(std::ceil(V.End(I)*Hz-1.e-5));};
        const int Left=Style==1 ? Close(0)-1:Style==2 ? Open(0)-1:Style==3 ? Close(0):
            Style==7 || Style==8 ? -1:Open(0);
        const int Right=Style==1 ? Close(1)-1:Style==4 ? Open(1)-1:Style==5 ? Close(1):
            Style>=6 ? -1:Open(1);
        for (int F=1;F<2*Hz && V.Now==Phase::Count;++F)
        {
            M.User.HoldingE=Style==6;
            Key(F==Left || F==Right ? K::E:K::None);
        }
        M.User.HoldingE=false;
        Wait(Phase::Review);
        const bool Echo=Style<=1;
        assert(V.Duet()==Echo && V.Silent==(Style==8));
        const auto Sound=Route==1 ? Event::Paper:Route==2 ? Event::Fare:Route==3 ? Event::Foundry:Event::Speaker;
        std::vector<Event> Wanted{Event::Knock,Sound,Event::Bird};
        if (Style!=8) Wanted.push_back(Event::Record);
        if (Echo) Wanted.push_back(Event::Answer);
        assert(M.DawnSounds==Wanted);
        const int Notes=V.Notes;
        Key(K::E);
        assert(B.Page==29 && B.Choice[28]==std::min(Route,3) && B.DawnEcho==Echo);
        assert(!V.Active() && !M.Motel.Active() && Read()==B.Encode() && !M.ChapterRole());
        assert(M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        // Тот же контроллер и та же Читырка после передачи руля. Проверяем,
        // что дорога из №28 не перехватит клавиши балкона и не воскреснет при откате.
        const auto Balcony=Read();
        assert(M.PassKey() && M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
        Key(K::E);
        const auto& Steps=M.Motel.Steps;
        assert(Steps.Active() && Steps.Echo==Echo);
        for (int I=0;I<StepsReview::Ticks;I+=120/Hz)
        {
            const auto K29=StepsReview::Keys(I,Echo ? 3:1);
            Key(K29.Left ? K::A:K29.Right ? K::D:K29.Act ? K::E:K29.Pick==1 ? K::One:
                K29.Pick==3 ? K::Three:K::None);
        }
        assert(Steps.Saved() && Steps.Together() && Steps.Hits==6 && Balcony==Read());
        Key(K::E);
        assert(B.Page==30 && !M.Motel.Active() && B.StepsTogether && !M.ChapterRole());
        assert(M.PassKey() && M.Story.Lead==Hero::Utyug && M.ChapterRole());
        Key(K::I);Key(K::Three);
        assert(B.Page==31 && B.Extra(30) && B.Encode()==Read());
        Key(K::BackSpace);Key(K::BackSpace);
        assert(B.Page==29 && !B.StepsTogether && Read()==Balcony && B.Encode()==Balcony);
        APosadkaMode Resume;
        Resume.BeginChapters();
        assert(Resume.Story.Lead==Hero::Tsarev && Resume.ChapterRole() && Resume.Car->Pilot->HasRole(false));
        assert(Resume.PassKey() && Resume.Story.Lead==Hero::Utyug);
        assert(!Resume.ChapterRole() && Resume.PassKey() && Resume.ChapterRole());
        auto& Book=Resume.Chapters.Book;
        assert(Book.Encode()==B.Encode() && Book.OptionsNow().Count()==2+int(Echo));
        const int Prior=Book.Friendship();
        Resume.Key(K::I,Hz);
        Resume.Key(K::Three,Hz);
        if (!Echo) {assert(Book.Page==29);Resume.Key(K::One,Hz);}
        assert(Book.Page==30 && Book.Friendship()==Prior+int(Echo));
        Csv<<Hz<<','<<Route<<','<<Style<<','<<Left<<','<<Right<<','<<Notes<<','<<Echo<<','
           <<int(Book.Choice[29])<<','<<Book.Friendship()-Prior<<','<<Wanted.size()<<','<<M.MotelStops<<'\n';
        Resume.Key(K::BackSpace,Hz);assert(Book.Page==29 && Book.Encode()==B.Encode());
        Resume.Key(K::BackSpace,Hz);assert(Book.Page==28 && Read()==Old);
        Store(Home);
        APosadkaMode Again;
        Again.BeginChapters();
        assert(Again.Story.Lead==Hero::Utyug && Again.ChapterRole() && Again.Car->Pilot->HasRole(true));
        Park(Again,2);
        Again.Key(K::E,Hz);Again.Key(K::None,Hz);Again.Key(K::R,Hz);
        assert(Again.Motel.Trip.Clock==0 && Read()==Home);
        Again.Key(K::I,Hz);Again.Key(K::BackSpace,Hz);
        assert(Read()==Old && !Again.Motel.Trip.Active());
        Store(First);
        APosadkaMode Miss;
        Miss.BeginChapters();
        assert(Miss.Story.Lead==Hero::Utyug && Miss.ChapterRole() && Miss.Car->Pilot->HasRole(true));
        assert(Miss.Motel.Trip.Now==(Route==2 ? Phase::Home:Phase::Outbound));
        Store(Old);Miss.Key(K::BackSpace,Hz);
        assert(!Miss.ChapterWarning.IsEmpty() && Read()==Old);
        ++Runs;Duets+=Echo;
    }
    std::printf("Dawn: %d trips, %d duets, map, reload, role, conflict, cancel and retry OK\n",Runs,Duets);
}
