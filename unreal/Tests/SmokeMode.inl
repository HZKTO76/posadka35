// №19–20. Реальный TickChapters и журнал на диске. Точки героя задаёт стенд.
void SmokeRuns(const fs::path& Root)
{
    using namespace PosadkaSmoke;
    FPaths::Root=(Root/"smoke").string();
    assert(fs::create_directories(Root/"smoke"/"SaveGames"));
    const auto Store=[](const std::string& S)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;
    };
    const auto Tab=[](APosadkaMode& M)
    {
        M.User.Key=K::Tab;
        const bool Blocked=M.TickChapters(1.f/60);
        M.User.Key=K::None;
        return Blocked;
    };
    int Cases=0,Loads=0,Records=0,Missed=0,Bad=0;
    std::ofstream Csv(Root/"smoke-runs.csv");
    Csv<<"hz,show11,duet18,call19,bag_first,attempt,held_frames,deadline_ms,outcome20,escort_frames,option34\n";
    for (int Hz:{30,60,120}) for (bool Show:{false,true}) for (bool Duet:{false,true})
    for (int Call:{1,2,3}) for (bool FirstBag:{false,true}) for (int Method:{0,1,2,3})
    {
        const bool Number=Show && Duet;
        if (Call==3 && !Number) continue;
        PosadkaChapters::Reading Past;
        Past.DemoDamaged=FirstBag;
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,Show ? 3:1,1,1,1,1,1,1,Duet ? 2:1})
            assert(Past.Record(N,true));
        Store(Past.Encode());
        APosadkaMode M;
        M.BeginChapters();
        auto& B=M.Chapters.Book;
        auto& V=M.AshYard;
        auto& Cues=M.YardAudio;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
        const auto Reload=[&](int N)
        {
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(M.ChapterWarning.IsEmpty() && Copy.ChapterWarning.IsEmpty() && B.Page==N);
            assert(Copy.ChapterDisk==M.ChapterDisk && Copy.Chapters.Book.Encode()==B.Encode());
            const auto& W=Copy.AshYard;
            assert(W.Bag==V.Bag && W.Safe==V.Safe && W.Outcome==V.Outcome);
            assert(W.Now==Step::Street && !W.Along && !W.T && !W.Pick);
            assert(Copy.Story.Lead==Hero::Utyug && Copy.Car->Pilot->HasRole(true) && Tab(Copy));
            assert(Copy.PassKey() && Copy.Story.Lead==Hero::Tsarev && !Tab(Copy) && Copy.PassKey() && Tab(Copy));
            assert(Copy.Story.Lead==Hero::Utyug && Copy.ChapterRole());
            ++Loads;
        };
        const auto Park=[&](double Along,double Side,double Heading,double Z)
        {
            const double X=PullIn.X+Along*std::cos(PullIn.Yaw)-Side*std::sin(PullIn.Yaw);
            const double Y=PullIn.Y+Along*std::sin(PullIn.Yaw)+Side*std::cos(PullIn.Yaw);
            M.Car->At={100.*X,100.*Y,100.*Z};
            M.Car->Forward={std::cos(PullIn.Yaw+Heading),std::sin(PullIn.Yaw+Heading)};
        };
        assert(B.Encode()==Past.Encode() && B.OptionsNow().Count()==(Number ? 3:2));
        Park(0.,0.,0.,.11);
        V.Ready=true;
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        // Подменяем водителя напрямую, чтобы проверить отказ и возврат роли.
        assert(M.PassKey() && !M.ChapterRole() && M.Car->Pilot->HasRole(false));
        Key(K::E); assert(V.Now==Step::Street && !Tab(M));
        assert(M.PassKey() && Tab(M));
        Park(1.36,0.,0.,.11); Key(K::E); assert(!V.Parked);
        Park(0.,.66,0.,.11); Key(K::E); assert(!V.Parked);
        Park(0.,0.,.18,.11); Key(K::E); assert(!V.Parked);
        Park(0.,0.,0.,1.47); Key(K::E); assert(!V.Parked);
        Park(0.,0.,0.,.11);
        M.Pursuit.Stars=1; Key(K::E); M.Pursuit.Stars=0;
        M.Steady=false; Key(K::E); M.Steady=true;
        V.Ready=false; Key(K::E); V.Ready=true;
        assert(V.Parked && V.Now==Step::Street && Cues.empty());
        Key(K::E); assert(V.Now==Step::Call && Cues.back()==Cue::Ring);
        Key(K::One); Key(K::M); assert(V.Now==Step::Street && !V.Pick);
        Key(K::E);
        if (!Number) {Key(K::Three); assert(V.Now==Step::Call && !V.Pick);}
        Key(Call==1 ? K::One:Call==2 ? K::Two:K::Three);
        assert(V.Now==Step::Reply && V.Pick==Call && Cues.back()==(Call==1 ? Cue::Roma:Cue::Neighbours));
        const std::string Opening=V.Line();
        Wait(48*Hz/10); assert(V.Now==Step::Review && Opening!=V.Line());
        Reload(19);
        Key(K::R); assert(!V.T && V.Now==Step::Reply);
        Wait(48*Hz/10); Key(K::E);
        assert(B.Choice[19]==Call && V.Now==Step::Street);
        Reload(20);
        V.Ready=true;
        Key(K::E); assert(V.Now==Step::Street);
        M.Walker=true;
        constexpr double Pi=3.141592653589793;
        const auto Walk=[&](Site At,double Along,double Side,double Facing,bool Still=true)
        {
            const double X=At.X+Along*std::cos(At.Yaw)-Side*std::sin(At.Yaw);
            const double Y=At.Y+Along*std::sin(At.Yaw)+Side*std::cos(At.Yaw);
            V.Walk(PullIn,X,Y,At.Yaw+Facing,true,Still);
        };
        const auto TakeBag=[&]()
        {
            Walk(PullIn,-.65,1.42,Pi/2); Key(K::E); assert(V.Now==Step::Street);
            Walk(PullIn,-.65,1.42,-Pi/2);
            Key(K::E); assert(V.Now==Step::Bag && Cues.back()==Cue::Bag);
            Wait(Hz); Reload(20);
            Walk(PullIn,-.65,2.2,-Pi/2); Key(K::None);
            assert(!V.Bag && V.Now==Step::Street);
            Walk(PullIn,-.65,1.42,-Pi/2); Key(K::E); Wait(14*Hz/10);
            assert(V.Bag && V.Now==Step::Street); Reload(20);
        };
        if (FirstBag) TakeBag();
        Walk(Wicket,1.72,.45,Pi,false); Key(K::E); assert(!V.AtGate);
        Walk(Wicket,1.72,.45,0.); Key(K::E); assert(!V.AtGate);
        Walk(Wicket,1.72,.45,Pi); Key(K::E);
        assert(V.AtGate && V.Now==Step::Listen && Cues.back()==Cue::Signal);
        Key(K::E); assert(V.Now==Step::Listen);
        Walk(Wicket,2.12,.45,Pi); Key(K::None); assert(V.Now==Step::Street);
        Walk(Wicket,1.72,.45,Pi); Key(K::E);
        const int Last=(Call==2 ? 19:15)*Hz/10;
        const int First=9*Hz/10;
        const auto Pull=[&](int Frames)
        {
            assert(V.Now==Step::Listen);
            Wait(Hz/2); Key(K::E);
            assert(V.Now==Step::Hold && !V.T);
            M.User.HoldingE=true;
            Wait(Frames);
            M.User.HoldingE=false;
            Key(K::None);
        };
        if (Method==2)
        {
            Pull(Hz/5);
            assert(V.Now==Step::Miss && V.Roll()>-3.30 && V.Roll()<-3.27);
            Key(K::R);
            assert(V.Now==Step::Listen && V.Roll()>-3.30 && V.Roll()<-3.);
            Pull(First-1); assert(!V.Outcome && V.Now==Step::Miss);
            Reload(20);
            Key(K::R);
        }
        const int Held=Method==0 ? First:Method==1 ? Last-1:Method==2 ? Hz:Last;
        Pull(Held);
        if (Method==3)
        {
            assert(!V.Outcome && V.Now==Step::Miss);
            Wait(Hz*3/10);
            M.User.Chord=K::Two; Key(K::One); M.User.Chord=K::None;
            assert(!V.Outcome && V.Now==Step::Miss && !V.Roll());
            Key(K::One);
            assert(!V.Roll());
            ++Missed;
        }
        const int Outcome=Method==3 ? 1:FirstBag ? 2:3;
        assert(V.Outcome==Outcome && V.Now==Step::Swing && !V.Angle());
        Reload(20);
        Wait(4*Hz/5);
        assert(V.Now==Step::Lead && V.Angle()==-98. && Cues.back()==Cue::Cough);
        Walk(Outside,0.,0.,0.); Wait(2*Hz); assert(!V.Along && !V.Safe);
        Walk(Outside,-9.,2.,0.); Key(K::None); assert(!V.Along);
        Walk(Outside,-9.,0.,0.); Wait(Hz/2); assert(V.Along>.7);
        const double Led=V.Along;
        Key(K::M);
        assert(V.Now==Step::Lead && V.Along==Led);
        Key(K::BackSpace);
        assert(!V.Along && V.Now==Step::Street && V.Outcome==Outcome);
        Reload(20);
        Walk(Wicket,1.72,.45,Pi); Key(K::E); assert(V.Now==Step::Lead);
        int Frames=0;
        while (!V.Safe && Frames<7*Hz)
        {
            Walk(Outside,std::min(0.,V.Along-9.),0.,0.,false);
            assert(V.Walking); Key(K::None);
            ++Frames;
        }
        assert(V.Safe && V.Now==Step::Clear && V.AtExit && Cues.back()==Cue::Safe);
        assert(V.Neighbour().Range(Outside.X,Outside.Y)<.01);
        Reload(20); Wait(25*Hz/10);
        if (!FirstBag) TakeBag();
        Key(K::None); assert(V.Now==Step::Ward && Cues.back()==Cue::Ward);
        Wait(Hz); Key(K::F6); assert(V.Now==Step::Street && V.Safe && V.Bag);
        Key(K::None); Wait(3*Hz); assert(V.Now==Step::Finish);
        Reload(20);
        Key(K::E); assert(B.Choice[20]==Outcome && !V.Outcome && !V.Bag && !V.Safe);
        Reload(21);
        const bool Clue=Call==3 && Outcome==3;
        auto Future=B;
        while (Future.Page<24) assert(Future.Record(1,true));
        const auto Memory=std::string_view(Future.Recall());
        assert((Memory.find("бронза")!=Memory.npos)==(Outcome==3));
        while (Future.Page<34) assert(Future.Record(1,true));
        assert((Future.OptionsNow().Count()==3)==Clue);
        assert(Future.Record(3,true)==Clue);
        if (Clue) assert(std::string_view(Future.Recall()).find("Вайпер")!=Memory.npos);
        if (!Clue) assert(Future.Record(2,true));
        const auto Copy=Future.Encode();
        assert(Future.Decode(Copy));
        while (Future.Page<44) assert(Future.Record(1,true));
        const bool Witness=Outcome==3 && !Clue;
        assert(Future.NeighbourWitness()==Witness);
        assert((Future.OptionsNow().Count()==3)==(Clue || Witness));
        assert(Future.Record(3,true)==(Clue || Witness));
        if (Clue || Witness)
        {
            assert(Future.Record(1,true));
            assert(std::string_view(Future.Recall()).find(Clue ? "копию":"вмятину")!=Memory.npos);
            assert(Future.Undo() && Future.Undo() && Future.Record(2,true) && Future.Record(1,true));
            assert(std::string_view(Future.Recall()).find("драки")!=Memory.npos);
        }
        Csv<<Hz<<','<<Show<<','<<Duet<<','<<Call<<','<<FirstBag<<','<<Method<<','<<Held<<','
           <<(Call==2 ? 1900:1500)<<','<<Outcome<<','<<Frames<<','<<Clue<<'\n';
        Records+=Clue;
        ++Cases;
    }
    const std::string Old="P35C1/11111111111111111111.";
    // Отдельно доигрываем со всех реально достижимых контрольных точек.
    // Роль задаёт глава. Координаты с предыдущего запуска не переносим.
    int Resumes=0;
    for (int Hz:{30,60,120}) for (std::string State:{"","100","010","011","110","111","120","121","030","031","131"})
    {
        Store(State.empty() ? Old:"S1/"+State+"/"+Old);
        APosadkaMode M;
        M.BeginChapters();
        auto& V=M.AshYard;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
        assert(M.ChapterWarning.IsEmpty() && M.Chapters.Book.Page==20 && Tab(M));
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        assert(M.PassKey() && !Tab(M) && M.PassKey() && Tab(M));
        // В пределах допуска парковки. Дверь должна сдвинуться вместе с Читыркой.
        const Site Car={PullIn.X+.32,PullIn.Y-.89,PullIn.Yaw+.075};
        const auto Walk=[&](Site P,double A,double D,double Yaw)
        {
            V.Walk(Car,P.X+A*std::cos(P.Yaw)-D*std::sin(P.Yaw),
                P.Y+A*std::sin(P.Yaw)+D*std::cos(P.Yaw),P.Yaw+Yaw,true,true);
        };
        M.Car->At={Car.X*100.,Car.Y*100.,11.};
        M.Car->Forward={std::cos(Car.Yaw),std::sin(Car.Yaw)};
        M.Walker=V.Ready=true;
        const int Expected=V.Outcome ? V.Outcome:V.Bag ? 2:3;
        if (!V.Safe)
        {
            Walk(Wicket,1.8,.45,3.14159);
            Key(K::E);
            if (!V.Outcome)
            {
                Wait(Hz/2); Key(K::E);
                M.User.HoldingE=true; Wait(Hz);
                M.User.HoldingE=false; Key(K::None); Wait(4*Hz/5);
            }
            assert(V.Now==Step::Lead);
            for (int I=0;I<7*Hz && !V.Safe;++I)
            {
                Walk(Outside,std::min(0.,V.Along-9.),0.,0.);
                Key(K::None);
            }
            assert(V.Safe);
            Wait(25*Hz/10);
        }
        Walk(Car,-.65,1.4,-1.5708);
        assert(V.AtDoor && std::abs(V.DoorM-.54)<1.e-6);
        if (!V.Bag) {Key(K::E); Wait(14*Hz/10);}
        assert(V.Bag && V.Safe && V.Outcome==Expected);
        Key(K::None); Wait(3*Hz); Key(K::E);
        assert(M.Chapters.Book.Page==21 && M.Chapters.Book.Choice[20]==Expected);
        APosadkaMode Next;
        Next.BeginChapters();
        assert(Next.ChapterWarning.IsEmpty() && Next.Chapters.Book.Encode()==M.Chapters.Book.Encode());
        assert(!Next.AshYard.Outcome && Next.Story.Lead==Hero::Utyug && Next.Car->Pilot->HasRole(true));
        assert(Tab(Next) && Next.PassKey() && !Tab(Next) && Next.PassKey() && Tab(Next));
        ++Resumes;
    }
    for (const std::string& State:std::vector<std::string>{"S1/","S1/010","S1/000/"+Old,
         "S1/001/"+Old,"S1/101/"+Old,"S1/020/"+Old,"S1/021/"+Old,"S1/130/"+Old,
         "S1/141/"+Old,"S1/132/"+Old,"S1/210/"+Old,"S1/030/P35C1/1111111111111111111.",
         "S1/111/S1/111/"+Old,"S1/011/"+Old+"x"})
    {
        Store(State);
        APosadkaMode M; M.BeginChapters();
        assert(!M.ChapterWarning.IsEmpty() && !M.Chapters.Book.Page && !M.AshYard.Bag && !M.AshYard.Outcome);
        M.SaveChapters();
        std::string File;
        assert(ReadChapters(File) && File==State);
        ++Bad;
    }
    std::printf("Smoke: %d calls and rescues, %d assists, %d clues, %d loads, %d resumed runs, %d invalid files OK\n",
        Cases,Missed,Records,Loads,Resumes,Bad);
}
