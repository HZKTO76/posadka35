// №21. Настоящие TickChapters и TickWard. Стенд задаёт парковку и хват у каталки.
void WardRuns(const fs::path& Root)
{
    using namespace PosadkaWard;
    FPaths::Root=(Root/"ward").string();
    assert(fs::create_directories(Root/"ward"/"SaveGames"));
    const auto Store=[](const std::string& State)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<State;
    };
    const auto Tab=[](APosadkaMode& M,int Hz)
    {
        M.User.Key=K::Tab;
        const bool Used=M.TickChapters(1.f/Hz);
        M.User.Key=K::None;
        return Used;
    };
    int Cases=0,Catches=0,Loads=0,Rehearsals=0;
    // В городе свободное нажатие после TickChapters уходит в TickDuo.
    // На остановке можно исправить неверную роль, но нельзя вернуть
    // раненого Царёва за руль вторым нажатием.
    for (int Hz:{30,60,120}) for (int Page=18;Page<=28;++Page)
    {
        const auto Disk="P35C1/"+std::string(Page,'1')+".";
        Store(Disk);
        APosadkaMode M;
        M.BeginChapters();
        const auto CheckDriver=[&]()
        {
            assert(M.ChapterWarning.IsEmpty() && M.ChapterDisk==Disk && M.Chapters.Book.Page==Page);
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        };
        const auto Transfer=[&]()
        {
            M.User.Key=K::Tab;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=K::None;
            CheckDriver();
        };
        CheckDriver();
        Transfer();
        assert(M.PassKey() && M.Story.Lead==Hero::Tsarev && M.Car->Pilot->HasRole(false));
        Transfer();
        Transfer();
    }
    // Старые журналы. Сначала проверяем роль после загрузки, затем
    // подставляем Царёва напрямую и проверяем отказ читки.
    for (const int Hz:{30,60,120}) for (const bool Hit:{false,true})
    {
        Store("P35C1/"+std::string(19,'1')+".");
        for (int Page=19;Page<=23;++Page)
        {
            APosadkaMode M;
            M.BeginChapters();
            auto& B=M.Chapters.Book;
            assert(M.ChapterWarning.IsEmpty() && B.Page==Page && !M.WardRun.Open());
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
            assert(M.PassKey() && M.Story.Lead==Hero::Tsarev && !M.ChapterRole() && !Tab(M,Hz));
            M.Key(K::I,Hz); M.Key(K::One,Hz); M.Key(K::Enter,Hz);
            assert(B.Page==Page && !M.Chapters.Running());
            assert(M.PassKey() && M.ChapterRole() && M.Story.Lead==Hero::Utyug);
            assert(Tab(M,Hz)==(Page<=21));
            if (Page==21)
            {
                M.Key(K::One,Hz); M.Key(K::Two,Hz);
                assert(B.Page==Page && !M.Chapters.Running());
                M.Key(K::Enter,Hz);
                assert(M.Chapters.Running());
                for (int I=0;I<2*Hz && B.Page==Page;++I)
                    M.Key(Hit && I==Hz ? K::E:K::None,Hz);
                assert(B.Choice[21]==(Hit ? 1:2));
            }
            else M.Key(K::One,Hz);
            assert(B.Page==Page+1 && M.ChapterWarning.IsEmpty() && M.WardStarts==0);
            if (Page>=21) assert(B.First(21)==Hit);
            ++Rehearsals;
        }
    }
    std::ofstream Csv(Root/"ward-runs.csv");
    Csv<<"hz,duet18,rescue20,attempt,frame,ms,echo_window,echo,grip_window,braced,caught,travel_cm,pitch_deg,choice21\n";
    for (const int Hz:{30,60,120}) for (const bool Duet:{false,true})
    for (const int Yard:{1,2,3}) for (const int Try:{0,1,2,3,4,5,6,7})
    {
        PosadkaChapters::Reading Past;
        Past.DemoDamaged=Duet;
        while (Past.Page<18) assert(Past.Record(1,true));
        assert(Past.Record(Duet ? 2:1,true) && Past.Record(1,true) && Past.Record(Yard,true));
        Store(Past.Encode());
        APosadkaMode M;
        M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& V=M.WardRun;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
        const auto Reload=[&](int N)
        {
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(M.ChapterWarning.IsEmpty() && Copy.ChapterWarning.IsEmpty());
            assert(B.Page==N && Copy.Chapters.Book.Encode()==B.Encode() && Copy.ChapterDisk==M.ChapterDisk);
            assert(!Copy.WardRun.Open() && !Copy.WardRun.Caught && !Copy.WardRun.Knock && !Copy.WardStarts);
            assert(Copy.Story.Lead==Hero::Utyug && Copy.ChapterRole() && Copy.Car->Pilot->HasRole(true));
            assert(Copy.PassKey() && Copy.Story.Lead==Hero::Tsarev && !Tab(Copy,Hz));
            assert(Copy.PassKey() && Copy.ChapterRole() && Copy.Story.Lead==Hero::Utyug);
            ++Loads;
        };
        const auto Park=[&](double Ahead=0.,double Right=0.,double Yaw=0.,double Z=-.253)
        {
            const auto& A=PullOver;
            M.Car->At={100.*(A.X+Ahead*std::cos(A.Yaw)-Right*std::sin(A.Yaw)),
                100.*(A.Y+Ahead*std::sin(A.Yaw)+Right*std::cos(A.Yaw)),Z*100.};
            M.Car->Forward={std::cos(A.Yaw+Yaw),std::sin(A.Yaw+Yaw)};
        };
        const auto Approach=[&](double Side=0.,double Back=1.65,double Turn=0.,bool Ground=true,bool Still=true)
        {
            const auto& P=PosadkaBeat::Cot;
            V.Foot(P.X+Side*std::cos(P.Yaw)+Back*std::sin(P.Yaw),
                P.Y+Side*std::sin(P.Yaw)-Back*std::cos(P.Yaw),PullOver.Yaw+Turn,Ground,Still);
        };
        assert(Past.Encode()==B.Encode() && B.Page==21);
        Reload(21);
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        assert(M.PassKey() && !Tab(M,Hz) && M.PassKey() && Tab(M,Hz));
        V.Ready=true;
        Park(); Approach(); Key(K::E);
        assert(V.Parked && V.AtGrip && !V.Open() && V.HandleM<1.e-6);
        M.Walker=true;
        Park(1.11); Key(K::E); assert(!V.Parked);
        Park(0.,-.46); Key(K::E); assert(!V.Parked);
        Park(0.,0.,.14); Key(K::E); assert(!V.Parked);
        Park(0.,0.,0.,1.1); Key(K::E); assert(!V.Parked);
        Park();
        Approach(.31); Key(K::E); assert(!V.AtGrip);
        Approach(0.,1.51); Key(K::E); assert(!V.AtGrip);
        Approach(0.,1.91); Key(K::E); assert(!V.AtGrip);
        Approach(0.,1.65,1.); Key(K::E); assert(!V.AtGrip);
        Approach(0.,1.65,0.,false); Key(K::E); assert(!V.AtGrip);
        Approach(0.,1.65,0.,true,false); Key(K::E); assert(!V.AtGrip);
        Approach();
        M.Pursuit.Stars=1; Key(K::E); M.Pursuit.Stars=0;
        M.Car->Overturned=true; Key(K::E); M.Car->Overturned=false;
        V.Ready=false; Key(K::E); V.Ready=true;
        M.Variant=0; Key(K::E); M.Variant=PosadkaLineup::Torp;
        M.User.Chord=K::One; Key(K::E); M.User.Chord=K::None;
        assert(!V.Open() && !M.WardStarts);
        Key(K::E); Wait(Hz*3/2); Key(K::E);
        assert(V.Knock && V.LastGrip()==4.55 && M.WardStarts==1);
        Key(K::BackSpace);
        assert(!V.Open() && !V.Knock && M.RowStops==1 && !M.WardTails);
        Key(K::E); Wait(4*Hz); Key(K::E); assert(V.Braced);
        Approach(.35); Key(K::None); assert(!V.Open() && !V.Braced && M.RowStops==2);
        Approach(); Key(K::E); Wait(5*Hz); assert(!V.Caught && M.WardTails==1 && !M.WardHit);
        Reload(21);
        Key(K::R); assert(!V.T && !V.Knock && !V.Braced && M.WardStarts==4 && M.RowStops==3);
        const bool Hit=Try==1 || Try==4;
        const bool Echo=Try==4 || Try==5 || Try==6;
        const int Grip=Try==1 || Try==2 ? 7*Hz/2:Try==5 ? 46*Hz/10:44*Hz/10;
        double Previous=0.;
        for (int I=0;I<7*Hz;++I)
        {
            const bool Knock=(Echo && I==3*Hz/2) || (Try==7 && I==24*Hz/10);
            const bool Grab=Try!=0 && Try!=6 && I==Grip;
            M.User.HoldingE=Try==0 || (Try==6 && I>=3*Hz/2) || (Try!=6 && I>=Grip && (Try!=2 || I<47*Hz/10));
            // Tab в кадре действия не ставит сцену на паузу и не меняет героя.
            if (Knock || Grab) Key(K::E);
            else if (I%7==0) assert(Tab(M,Hz) && M.Story.Lead==Hero::Utyug);
            else Key(K::None);
            const int J=I+1;
            assert(std::abs(V.T-double(J)/Hz)<1.e-6 && std::isfinite(V.Pitch()) && std::abs(V.Pitch())<1.2);
            assert(V.CanKnock()==(100*J>=143*Hz && 100*J<240*Hz));
            assert(V.CanGrab()==(100*J>=345*Hz && 100*J<(V.Knock ? 455:425)*Hz));
            assert(M.WardTails==1+int(J>=48*Hz/10) && V.Caught==(Hit && J>=48*Hz/10));
            const double X=V.Travel();
            assert(X>=0. && X<=225. && std::abs(X-Previous)<160./Hz);
            if (J<=2*Hz) assert(!X);
            if (J==4*Hz) assert(std::abs(X-67.)<.001);
            if (J==53*Hz/10) assert(Hit ? X>67.:std::abs(X-56.)<.001);
            Previous=X;
            if (J%(Hz/10)==0)
                Csv<<Hz<<','<<Duet<<','<<Yard<<','<<Try<<','<<J<<','<<J*1000/Hz<<','<<V.CanKnock()<<','
                   <<V.Knock<<','<<V.CanGrab()<<','<<V.Braced<<','<<V.Caught<<','<<X<<','<<V.Pitch()<<','<<(Hit ? 1:2)<<'\n';
        }
        M.User.HoldingE=false;
        assert(V.Review() && V.Knock==Echo && M.WardHit==Hit && Previous==225.);
        Wait(Hz); assert(M.WardTails==2 && !B.Choice[21]);
        Reload(21);
        Key(K::E);
        assert(B.Choice[21]==(Hit ? 1:2) && !V.Open() && M.RowStops==4);
        assert(B.Choice[20]==Yard && B.OptionsNow().Count()==(Duet ? 3:2));
        assert((std::string_view(B.Recall()).find("обеими")!=std::string_view::npos)==Hit);
        Reload(22);
        M.Walker=false;
        V.Ready=true;
        assert(Tab(M,Hz));
        V.Ready=false;
        assert(!Tab(M,Hz));
        Key(K::I); Key(K::Three);
        if (!Duet) {assert(B.Page==22);Key(K::One);}
        assert(B.Extra(22)==Duet && B.First(21)==Hit);
        assert((std::string_view(B.Recall()).find(Duet ? "бинтовал":"ноет")!=std::string_view::npos)==!Hit);
        Reload(23);
        Catches+=Hit;
        ++Cases;
    }
    std::printf("Ward: %d gurney runs, %d catches, %d loads, %d old journal steps OK\n",Cases,Catches,Loads,Rehearsals);
}
