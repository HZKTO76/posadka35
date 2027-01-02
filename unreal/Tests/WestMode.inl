// №22. Подмена только положения пешего игрока и доступности скорой.
// Ввод проходит через TickChapters. Ответ у съезда и итог читаем обратно с диска.
void WestRuns(const fs::path& Root)
{
    using PosadkaWest::Stage;
    FPaths::Root=(Root/"west").string();
    assert(fs::create_directories(Root/"west"/"SaveGames"));
    const auto Store=[](const std::string& S)
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;
    };
    const auto Read=[]()
    {
        std::string Disk;
        assert(ReadChapters(Disk));
        return Disk;
    };
    const auto Near=[](APosadkaMode& S)
    {
        S.Walker=S.WestRun.Ready=S.WestRun.InPlace=S.WestRun.Near=true;
    };
    std::ofstream Csv(Root/"west-runs.csv");
    Csv<<"hz,duet18,hit21,pick22,style,first_frames,last_frames,horn,secured,jolts,avoided,pass,option24,option28\n";
    int Cases=0,Stops=0,Third24=0,Third28=0;
    for (int Hz:{30,60,120}) for (bool Song:{false,true}) for (int Pick:{1,2,3}) for (int Style:{0,1,2,3})
    {
        if (!Song && Pick==3) continue;
        PosadkaChapters::Reading Past;
        Past.DemoDamaged=Style==2;
        while (Past.Page<18) assert(Past.Record(1,true));
        assert(Past.Record(Song ? 2:1,true) && Past.Record(1,true) && Past.Record(1,true));
        Store(Past.Encode());
        APosadkaMode M;
        M.BeginChapters();
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
        assert(M.ChapterWarning.IsEmpty() && M.Chapters.Book.Page==21 && M.ChapterRole());
        assert(M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        const auto& Spot=PosadkaWard::PullOver;
        M.Car->At={100.*Spot.X,100.*Spot.Y,-25.3};
        M.Car->Forward={std::cos(Spot.Yaw),std::sin(Spot.Yaw)};
        M.Walker=M.WardRun.Ready=M.WardRun.AtGrip=true;
        const bool Hit=Pick!=2;
        Key(K::E);Wait(4*Hz);
        if (Hit) {Key(K::E);M.User.HoldingE=true;}
        Wait(3*Hz);M.User.HoldingE=false;
        assert(M.WardRun.Review() && M.WardRun.Caught==Hit);
        Key(K::E);
        auto& B=M.Chapters.Book;
        auto& V=M.WestRun;
        assert(B.Page==22 && B.First(21)==Hit && !V.Active());
        const auto Before=Read();
        assert(Before==B.Encode() && Before==M.ChapterDisk);
        Near(M);
        M.Walker=false;Key(K::E);M.Walker=true;
        M.WardRun.Ready=true;
        M.User.Key=K::Tab;
        assert(M.TickChapters(1.f/Hz) && M.Story.Lead==Hero::Utyug);
        M.User.Key=K::None;
        V.Ready=false;Key(K::E);V.Ready=true;
        V.InPlace=false;Key(K::E);V.InPlace=true;
        M.Car->Overturned=true;Key(K::E);M.Car->Overturned=false;
        M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
        M.Variant=0;Key(K::E);M.Variant=PosadkaLineup::Torp;
        Key(K::R);
        assert(!M.WestStarts && !V.Active());
        Key(K::E);
        assert(V.Now==Stage::Loading && V.Hurt==!Hit && V.Duet==Song);
        Wait(2*Hz);
        M.User.Chord=K::R;Key(K::E);M.User.Chord=K::None;
        assert(!V.Strapped && V.Time>2. && M.WestStarts==1);
        Key(K::E);assert(V.Strapped);
        Key(K::R);assert(!V.Strapped && !V.Time && M.WestStarts==2 && M.WestEnds==1);
        Key(K::BackSpace);
        assert(!V.Active() && M.WestEnds==2 && Read()==Before);
        Near(M);Key(K::E);Wait(7*Hz);
        assert(V.Running() && !V.Strapped);
        Key(K::W);assert(V.Speed>0.);
        Key(K::S);assert(!V.Speed);
        Key(K::H);assert(V.Siren && V.Loud);
        Key(K::F6);
        assert(!V.Active() && M.WestEnds==3 && Read()==Before);
        Near(M);Key(K::E);Wait(Hz/2);Key(K::E);
        assert(!V.Strapped && !V.Loud && !V.Jolts);
        Wait(Hz);
        if (Style!=1) Key(K::E);
        for (int I=0;I<7*Hz && V.Now==Stage::Loading;++I) Key(K::None);
        assert(V.Running() && V.Strapped==(Style!=1));
        // 0 — стыки в обход и сброс скорости, 1 — сумка забыта,
        // 2 — затор с сиреной, 3 — тот же разгон без манёвров.
        const auto Drive=[&](APosadkaMode& Car)
        {
            auto& X=Car.WestRun;
            assert(X.Running());
            int Frames=0;
            const int Ends=Car.WestEnds;
            while (X.Running() && Frames<1200*Hz)
            {
                K Button=K::None;
                if ((Style==0 || Style==2) && X.Next>=0. && X.Next<85.)
                {
                    if (X.Signal) Button=X.Signal<0 ? K::A:K::D;
                    else if (Style==2 && !X.Siren) Button=K::H;
                    else if (!Style && X.Speed>6.55) Button=K::S;
                }
                else if (X.Siren) Button=K::H;
                Car.User.WestGas=Button!=K::S;
                Car.Key(Button,Hz);
                ++Frames;
                assert(X.Speed>=0. && X.Speed<=21.51 && X.At<=X.Stop+.001);
            }
            Car.User.WestGas=false;
            assert(Frames>Hz && Frames<1200*Hz && Car.WestMotors>=Frames-1 && Car.WestEnds==Ends+1);
            assert(!X.Speed && !X.Siren && !X.Remaining());
            ++Stops;
            return Frames;
        };
        const int First=Drive(M);
        assert(V.Now==Stage::Question && !V.NeedHelp() && !V.Pick);
        Key(K::One);assert(!V.Pick && Read()==Before);
        Wait(24*Hz/10);
        assert(V.NeedHelp());
        if (!Song) {Key(K::Three);assert(!V.Pick && Read()==Before);}
        Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
        assert(V.Now==Stage::Reply && V.Pick==Pick && M.WestWords==1 && B.Page==22);
        const auto Saved=Read();
        assert(Saved.starts_with("W22/") && Saved.substr(8)==Before && M.WestNote.Pick==Pick);
        assert(M.ChapterWarning.IsEmpty() && M.ChapterDisk==Saved);
        Key(K::BackSpace);
        assert(!V.Active() && Read()==Saved);
        Near(M);Key(K::E);
        assert(V.Now==Stage::Reply && M.WestWords==2 && V.At==V.Stop);
        if (Style%2) {Key(K::BackSpace);Near(M);}
        Key(K::R);
        assert(V.Now==Stage::Loading && !M.WestNote.Pick && !V.Loud && !V.Strapped && !V.At && Read()==Before);
        // Отдельная загрузка снимка, сделанного до R. Не переносим ни один объект из M.
        Store(Saved);
        APosadkaMode N;
        N.BeginChapters();
        auto& Road=N.WestRun;
        auto& Chapter=N.Chapters.Book;
        assert(N.Story.Lead==Hero::Utyug && N.ChapterWarning.IsEmpty() && N.WestNote.Pick==Pick);
        assert(N.ChapterRole() && N.Car->Pilot->HasRole(true));
        assert(N.PassKey() && N.Story.Lead==Hero::Tsarev && !N.ChapterRole());
        Near(N);N.Key(K::E,Hz);assert(!Road.Active());
        N.Walker=false;assert(N.PassKey());
        Near(N);N.Key(K::E,Hz);
        assert(N.WestWords==1 && !N.WestStarts && Road.Now==Stage::Reply && Road.Pick==Pick);
        assert(Road.Strapped==(Style!=1) && Road.Loud==(Style==2) && Road.Jolts==N.WestNote.Jolts);
        for (int I=0;I<4*Hz;++I) N.Key(K::None,Hz);
        assert(Road.Running() && Road.Stop==Road.End && Road.At>0. && Road.At<Road.End);
        const int Last=Drive(N);
        assert(Road.Now==Stage::Finish && Read()==Saved && Chapter.Page==22 && Road.Pick==Pick);
        assert(Road.Jolts+Road.Avoided==int(std::size(PosadkaWest::Bays)));
        assert((Road.Jolts==0)==(Style==0 || Style==2));
        const auto Finish=Road;
        N.Key(K::E,Hz);
        const auto Done=Read();
        assert(!Road.Active() && !N.WestNote.Pick && N.ChapterWarning.IsEmpty());
        assert(Done.starts_with("P35C3/") && Chapter.Page==23 && Chapter.Choice[22]==Pick);
        // Сразу из скорой, без перезагрузки карты или подмены Утюга.
        {
            using PosadkaStarlet::Step;
            assert(N.Walker && N.Story.Lead==Hero::Utyug);
            const auto Go=[&](K Value){N.Key(Value,Hz);};
            const auto Until=[&](Step Target)
            {
                for (int I=0;I<6*Hz && N.Motel.Now!=Target;++I) Go(K::None);
                assert(N.Motel.Now==Target);
            };
            Go(K::E);assert(N.Motel.Now==Step::Desk && !Road.Active());
            Go(K::One);Until(Step::Key);
            for (int I=0;I<Hz;++I) Go(K::None);
            Go(K::E);Until(Step::Review);Go(K::E);
            assert(Chapter.Page==24 && Read()==Chapter.Encode() && !N.Motel.Active());
            Go(K::E);Go(K::E);Until(Step::Search);
            for (K Item:{K::Two,K::One})
            {
                Go(Item);
                for (int I=0;I<Hz*6/5;++I) Go(K::None);
                Go(K::E);
            }
            assert(N.Motel.Now==Step::Decide && N.Motel.Voice==(Style==0 || Style==3));
            Go(N.Motel.Voice ? K::Three:K::One);
            Until(Step::Review);Go(K::E);
            assert(N.Walker && Chapter.Page==25 && N.Story.Lead==Hero::Utyug);
            assert(!N.Motel.Active() && Read()==Chapter.Encode() && Chapter.WestPass==Finish.Pass());
            // Непрерывный переход из №22 через обе сцены мотеля к новостям.
            // Первый вход отменяем. Второй даёт сверить две копии, даже когда
            // пассажир промолчал и Утюг не может публиковать монтаж.
            using Phase=PosadkaBulletin::Phase;
            const auto Front=Read();
            const auto& Air=N.Broadcast;
            const auto See=[&](Phase Target)
            {
                for (int I=0;I<10*Hz && Air.Now!=Target;++I) Go(K::None);
                assert(Air.Now==Target && !N.Chapters.Open && Chapter.Page==25 && Read()==Front);
            };
            Go(K::E);See(Phase::Faces);Go(K::BackSpace);
            assert(!Air.Active() && Read()==Front && N.Walker && !N.Motel.Active());
            Go(K::E);See(Phase::Desk);
            assert(Air.Bus && !Air.Witness && Air.Offset==(Hit ? 3:5));
            Go(K::E);
            for (int I=0;I<Hz;++I) Go(K::None);
            Go(K::E);See(Phase::Align);
            for (int I=0;I<(Hit ? 3:5);++I) Go(K::A);
            Go(K::E);See(Phase::Proof);See(Phase::Desk);
            Go(K::Three);assert(Air.Matched && !Air.CanMix() && Air.Now==Phase::Desk);
            Go(Style%2 ? K::Two:K::One);
            See(Phase::Review);Go(K::E);
            assert(!Air.Active() && Chapter.Page==26 && N.Story.Lead==Hero::Utyug && N.Walker);
            assert(Read()==Chapter.Encode() && Chapter.WestPass==Finish.Pass());
            assert(std::string_view(Chapter.Recall()).find(Style%2 ? "радио":"Илья")!=std::string_view::npos);
            // Без перезапуска главы. Та же пешка после эфира берёт чек на 180 или 320.
            using Turn=PosadkaShift::Phase;
            const auto OnDisk=Read();
            const auto& Duty=N.Duty;
            const auto Next=[&](Turn Goal)
            {
                for (int I=0;I<8*Hz && Duty.Now!=Goal;++I) Go(K::None);
                assert(Duty.Now==Goal && !Air.Active() && !N.Chapters.Open && Read()==OnDisk);
            };
            Go(K::E);
            Next(Turn::Search);
            assert(Duty.Selected==1 && Duty.Target==(Style%2 ? 2:0) && Duty.Hurt==!Hit);
            for (int I=0;I<Hz/2;++I) Go(K::None);
            Go(Style%2 ? K::D:K::A);
            for (int I=0;I<Hz/2;++I) Go(K::None);
            Go(K::E);Next(Turn::Slide);
            for (int I=0;I<Hz*4/5;++I) Go(K::None);
            if (Style!=2) Go(K::E);
            Next(Style==2 ? Turn::Spill:Turn::Catch);
            Next(Turn::Decide);Go(K::One);Next(Turn::Review);Go(K::E);
            assert(!Duty.Active() && Chapter.Page==27 && N.Story.Lead==Hero::Utyug && N.Walker);
            assert(Read()==Chapter.Encode() && Chapter.ShiftHelp==(Style!=2));
            assert(Chapter.WestPass==Finish.Pass() && Chapter.OptionsNow().Count()==1+int(Style!=2));
            // Смена, эвакуация и обратный путь за врачом без переинициализации героя.
            const auto AtClinic=Read();
            using Bay=PosadkaBill::Phase;
            const auto& Clinic=N.BillRun;
            const auto Reach=[&](Bay Goal,K Held=K::None)
            {
                for (int I=0;I<10*Hz && Clinic.Now!=Goal;++I) Go(Held);
                assert(Clinic.Now==Goal && !Duty.Active() && !N.Chapters.Open && Read()==AtClinic);
            };
            Go(K::E);Reach(Bay::Push);
            assert(Clinic.Trusted==(Style!=2) && Clinic.Hurt==!Hit);
            Reach(Bay::Shots,K::W);
            if (Hit)
            {
                for (int I=0;I<Hz*4/5;++I) Go(K::None);
                Go(K::E);
            }
            Reach(Hit ? Bay::Brake:Bay::Jam);
            Reach(Bay::Fork,Hit ? K::None:K::E);
            Go(Style==2 ? K::One:K::Two);
            Reach(Bay::Run);
            for (int I=0;I<Hz*3/2;++I) Go(Style==2 ? K::D:K::A);
            Reach(Bay::Shelter,K::W);
            for (int I=0;I<2*Hz;++I) Go(K::None);
            Go(K::E);Reach(Bay::Review);Go(K::E);
            assert(!Clinic.Active() && Chapter.Page==28 && N.Story.Lead==Hero::Utyug && N.Walker);
            assert(Chapter.BackDoor()==(Style!=2) && Read()==Chapter.Encode());
            // Выехали за лекарством. Внутри одного объекта у ЦРБ, через
            // «Старлет», ФАП и назад в номер. Маршрут задаём остановками.
            const auto AfterClinic=Read();
            Go(K::E);Go(K::Two);N.Walker=false;
            const auto P=PosadkaDawn::Road::Motel;
            N.Auto.At={100.*P.X,100.*P.Y,0.};
            Go(K::E);
            using Morning=PosadkaDawn::Phase;
            const auto ReachDawn=[&](Morning Mark)
            {
                for (int J=0;J<18*Hz && N.Motel.Trip.Now!=Mark;++J) Go(K::None);
                assert(N.Motel.Trip.Now==Mark && Chapter.Page==28 && !Clinic.Active());
            };
            ReachDawn(Morning::Ask);Go(K::Two);ReachDawn(Morning::Review);Go(K::E);
            assert(Chapter.Page==29 && !Chapter.DawnEcho && !N.ChapterRole());
            assert(N.Story.Lead==Hero::Utyug && N.Car->Pilot->HasRole(true));
            assert(N.PassKey() && N.Story.Lead==Hero::Tsarev);
            Go(K::I);Go(K::BackSpace);assert(Read()==AfterClinic && Chapter.Page==28);
            assert(N.PassKey() && N.Story.Lead==Hero::Utyug);
            Go(K::BackSpace);
            assert(Chapter.Page==27 && Read()==AtClinic);
            Go(K::BackSpace);
            assert(Chapter.Page==26 && !Chapter.ShiftHelp && Read()==OnDisk);
            Go(K::BackSpace);
            assert(N.Chapters.Open && Chapter.Page==25 && Read()==Front);
            Go(K::One);
            assert(Chapter.Page==26 && N.Chapters.Open && Read()==Chapter.Encode());
            for (int J=0;J<3;++J) Go(K::BackSpace);
            assert(Read()==Done && Chapter.Page==23);
        }
        APosadkaMode Check;
        Check.BeginChapters();
        assert(Check.Story.Lead==Hero::Utyug && Check.ChapterRole() && Check.Car->Pilot->HasRole(true));
        auto Future=Check.Chapters.Book;
        assert(Check.ChapterWarning.IsEmpty() && Future.Encode()==Done && Future.WestPass==Finish.Pass());
        assert(Future.DemoDamaged==Past.DemoDamaged && !Check.WestNote.Pick);
        assert(Future.Record(1,true));
        const bool Extra24=Style==0 || Style==3;
        const bool Extra28=Style==0 && Pick!=2;
        assert((Future.OptionsNow().Count()==3)==Extra24 && Future.Record(3,true)==Extra24);
        if (!Extra24) assert(Future.Record(1,true));
        while (Future.Page<28) assert(Future.Record(1,true));
        assert((Future.OptionsNow().Count()==3)==Extra28 && Future.Record(3,true)==Extra28);
        if (!Extra28) assert(Future.Record(2,true));
        assert(Future.Decode(Future.Encode()));
        while (Future.Page>22) assert(Future.Undo());
        assert(!Future.WestPass && Future.Encode()==Before);
        // Назад из новой главы в читке. Результаты дороги стираются
        // только когда отменяем сам выезд, затем доступна старая №21.
        Check.Key(K::I,Hz);Check.Key(K::BackSpace,Hz);
        assert(Check.Chapters.Open && Check.Chapters.Book.Page==22 && !Check.Chapters.Book.WestPass);
        assert(Read()==Before && !Check.WestNote.Pick && !Check.WestRun.Active());
        Check.Key(K::BackSpace,Hz);
        assert(Read()==Past.Encode() && Check.Chapters.Book.Page==21 && !Check.WestNote.Pick);
        Csv<<Hz<<','<<Song<<','<<Hit<<','<<Pick<<','<<Style<<','<<First<<','<<Last<<','<<Finish.Loud
           <<','<<Finish.Strapped<<','<<Finish.Jolts<<','<<Finish.Avoided<<','<<Finish.Pass()
           <<','<<Extra24<<','<<Extra28<<'\n';
        Third24+=Extra24;
        Third28+=Extra28;
        ++Cases;
    }
    const std::string Old="P35C1/"+std::string(22,'1')+".";
    const auto Slot=[](int Page){return "P35C1/"+std::string(Page,'1')+".";};
    const std::string Paused="W22/101/"+Old;
    // Вернуться в читалку можно из салона Читырки. Отмена на ногах
    // сохраняет ответ. Только отмена решения в читалке снимает W22/.
    int Rewinds=0;
    for (int Hz:{30,60,120}) for (bool Remembered:{false,true}) for (K Cancel:{K::I,K::BackSpace})
    {
        const auto& Saved=Remembered ? Paused:Old;
        Store(Saved);
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        M.BeginChapters();
        assert(M.ChapterWarning.IsEmpty() && B.Page==22 && M.ChapterRole());
        assert(M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        Near(M);Key(K::E);
        assert(M.WestRun.Now==(Remembered ? Stage::Reply:Stage::Loading));
        Key(Cancel);
        assert(!M.Chapters.Open && !M.WestRun.Active() && M.WestNote.Pick==int(Remembered));
        assert(Read()==Saved);
        M.Walker=false;Key(K::I);
        assert(M.Chapters.Open && B.Page==22);
        Key(K::I);assert(!M.Chapters.Open && Read()==Saved);
        Key(K::I);Key(K::BackSpace);
        assert(M.Chapters.Open && B.Page==21 && !B.WestPass && !M.WestNote.Pick && !M.WestRun.Active());
        assert(Read()==Slot(21));
        APosadkaMode Copy;Copy.BeginChapters();
        assert(Copy.ChapterWarning.IsEmpty() && Copy.Chapters.Book.Page==21 && !Copy.WestNote.Pick);
        assert(Copy.Story.Lead==Hero::Utyug && Copy.Car->Pilot->HasRole(true));
        Key(K::Enter);
        for (int I=0;I<2*Hz && B.Page==21;++I) Key(I==Hz ? K::E:K::None);
        assert(B.Page==22 && B.First(21) && Read()==Old);
        Key(K::I);Near(M);Key(K::E);
        assert(M.WestRun.Now==Stage::Loading && !M.WestNote.Pick);
        Key(K::BackSpace);M.Walker=false;Key(K::I);Key(K::Two);
        assert(B.Page==23 && B.Choice[22]==2 && !B.WestPass && Read()==Old.substr(0,Old.size()-1)+"2.");
        Key(K::BackSpace);assert(Read()==Old);
        ++Rewinds;
    }
    // По очереди загружаем разные типы остановок в один объект. Старые
    // этапы не должны снова попасть на диск при откате с №22.
    const std::vector<std::string> Checkpoints={"F1/110/"+Slot(3),"D1/2/"+Slot(5),"G1/1/"+Slot(7),
        "K1/2/"+Slot(9),"B1/11/"+Slot(18),"S1/110/"+Slot(20)};
    for (const auto& Other:Checkpoints)
    {
        APosadkaMode M;
        const auto Load=[&](const std::string& S)
        {
            Store(S);M.BeginChapters();
            assert(M.ChapterWarning.IsEmpty() && M.ChapterDisk==S);
            M.SaveChapters();assert(Read()==S);
        };
        Load(Paused);
        Load(Other);
        assert(!M.WestNote.Pick);
        Load(Paused);
        assert(M.WestNote.Pick==1 && M.WestNote.Strapped && !M.WestNote.Loud);
        assert(!M.AshYard.Bag && !M.BeatRide.Taken && !M.Gate.Missed && !M.Ditch.Freed);
        assert(!M.CafeRoad.Active() && M.Freight.Next==PosadkaFreight::Trip::Leg::Idle);
        assert(M.Story.Lead==Hero::Utyug && M.ChapterRole() && M.Car->Pilot->HasRole(true));
        M.Key(K::I);M.Key(K::BackSpace);
        assert(Read()==Slot(21));
    }
    std::printf("West: %d live cancellations and reader rewinds, %zu alternating checkpoints OK\n",
        Rewinds,Checkpoints.size());
    int Corrupt=0;
    for (const auto& S:std::vector<std::string>{"W22/","W22/100","W22/000/"+Old,"W22/300/"+Old,
        "W22/190/"+Old,"W22/114/"+Old,"W22/100/W22/100/"+Old,"W22/100/"+Old+"x",
        "W22/101/P35C1/"+std::string(21,'1')+".","P35C3/0I/"+std::string(23,'1')+".",
        "P35C3/0A/"+std::string(22,'1')+".","P35C3/3A/"+std::string(23,'1')+"."})
    {
        Store(S);
        APosadkaMode M;M.BeginChapters();
        assert(!M.ChapterWarning.IsEmpty() && !M.Chapters.Book.Page && !M.WestNote.Pick);
        M.SaveChapters();
        assert(Read()==S);
        ++Corrupt;
    }
    for (const auto& Other:Checkpoints)
    {
        for (const auto& S:{Other.substr(0,Other.find("P35C"))+Paused,"W22/101/"+Other})
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.WestNote.Pick && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);
            ++Corrupt;
        }
    }
    std::printf("West: %d runs, %d stops, %d voice notes, %d rides for medicine, %d bad files OK\n",
        Cases,Stops,Third24,Third28,Corrupt);
}
