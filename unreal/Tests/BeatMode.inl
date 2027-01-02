// Сценарии с реальным TickChapters, живым журналом на диске и подменой только UE.
void BeatDriveRuns(const fs::path& Root)
{
    const auto Origin=PosadkaRiver::Parking,End=PosadkaBeat::Bay;
    FPaths::Root=(Root/"beat").string();
    assert(fs::create_directories(Root/"beat"/"SaveGames"));
    int Cases=0,Loads=0,Duets=0;
    std::ofstream Csv(Root/"beat-runs.csv");
    Csv<<"hz,mix,caught_ramp,buttons,answers,duet,option22\n";
    for (int Hz:{30,60,120}) for (int Mix:{0,1,2,3}) for (int Catch:{1,2}) for (int Buttons=0;Buttons<8;++Buttons)
    {
        PosadkaChapters::Reading Start;
        Start.DemoDamaged=Catch==2;
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3,Mix==0 ? 2:1,Mix==2 ? 3:Mix==3 ? 2:1,1,1,1,Catch})
            assert(Start.Record(N,true));
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Start.Encode();
        APosadkaMode M;
        M.BeginChapters();
        auto& V=M.BeatRide;
        auto& B=M.Chapters.Book;
        assert(M.ChapterWarning.IsEmpty() && V.Track(B)==Mix);
        const auto Key=[&](K Input){M.Key(Input,Hz);};
        const auto Checkpoint=[&](int Lines,int Hits)
        {
            APosadkaMode Again;
            Again.BeginChapters();
            assert(Again.ChapterWarning.IsEmpty() && Again.ChapterDisk==M.ChapterDisk);
            assert(Again.Chapters.Book.Encode()==B.Encode() && Again.BeatRide.Taken==(B.Page==18));
            assert(Again.BeatRide.Line==Lines && Again.BeatRide.Answers==Hits && !Again.BeatRide.Playing());
            assert(Again.Story.Lead==Hero::Utyug && Again.Car->Pilot->HasRole(true));
            ++Loads;
        };
        assert(M.Story.Lead==Hero::Utyug && M.Car->Pilot->HasRole(true));
        assert(M.PassKey() && !M.ChapterRole());
        M.Car->At={100.*Origin.X,100.*Origin.Y,170.};
        Key(K::E);
        assert(!V.Taken && M.PassKey() && M.ChapterRole());
        M.Steady=false;Key(K::E);
        assert(!V.Taken);
        M.Steady=true;M.Car->At.X+=3201.;Key(K::E);
        assert(!V.Taken);
        M.Car->At.X-=3201.;Key(K::E);
        assert(V.Taken && !V.Playing());
        Checkpoint(0,0);
        Key(K::BackSpace);
        assert(!V.Taken && M.ChapterDisk==Start.Encode());
        Key(K::E);
        M.Steady=false;
        int Scored=0;
        for (int Line=0;Line<3;++Line)
        {
            const double Mark=Line==0 ? 730.:Line==1 ? 485.:235.;
            M.Car->At={(End.X-Mark-.01)*100.,End.Y*100.};
            Key(K::None);assert(!V.Playing());
            M.Car->At.X+=2.;
            Key(K::E);
            assert(V.Playing() && !V.Hit && V.T==0.);
            Key(K::R);assert(V.T==0.);
            Key(K::M);
            assert(!V.Playing());
            M.Pursuit.Stars=1; Key(K::E); M.Pursuit.Stars=0;
            M.Car->Overturned=true; Key(K::E); M.Car->Overturned=false;
            M.Walker=true; Key(K::E); M.Walker=false;
            M.Variant=5; Key(K::E); M.Variant=PosadkaLineup::Torp;
            assert(!V.Playing());
            Key(K::None); Key(K::Tab);
            assert(V.Playing() && V.Line==Line && V.T>0.);
            const auto Before=V.T;
            M.User.Key=K::R;
            M.User.Chord=K::Tab;
            assert(M.TickChapters(1.f/Hz) && V.T==Before);
            M.User.Key=M.User.Chord=K::None;
            Key(K::R);
            M.TickChapters(std::numeric_limits<float>::quiet_NaN());
            assert(V.Playing() && V.T==0.);
            const bool Sing=(Buttons&(1<<Line))!=0;
            for (int I=1;I<=52*Hz/10;++I)
            {
                // Альтернативные ответы в начале, посередине и на последнем показанном кадре.
                const int Target=Line==0 ? 24*Hz/10:Line==1 ? 3*Hz:42*Hz/10;
                const bool Tap=I==24*Hz/10-1 || I==42*Hz/10+1 || (Sing && I==Target);
                Key(Tap ? K::E:K::None);
                if (I==43*Hz/10)
                {
                    assert(V.Hit==Sing);
                    Checkpoint(Line,Scored);
                }
            }
            Scored+=Sing;
            assert(V.Line==Line+1 && !V.Playing() && V.Answers==Scored);
            Checkpoint(Line+1,Scored);
        }
        assert(M.Hits==Scored && M.Misses==3-Scored);
        M.Car->At={End.X*100.,End.Y*100.,-27.};
        Key(K::E);
        assert(V.Parked && B.Page==18);
        M.Steady=true;
        M.Car->At.Z+=230.;Key(K::E);assert(!V.Parked && B.Page==18);
        M.Car->At.Z-=230.;M.Car->Forward={-1.,0.};Key(K::E);assert(!V.Parked && B.Page==18);
        M.Car->Forward={1.,0.};M.Car->At.Y+=135.; Key(K::E);assert(!V.Parked && B.Page==18);
        M.Car->At.Y-=135.;Key(K::E);
        assert(B.Page==19 && B.Choice[18]==(Scored>=2 ? 2:1) && !V.Taken);
        Checkpoint(0,0);
        auto Future=B;
        for (int I=19;I<=21;++I) assert(Future.Record(1,true));
        const bool Extra=Future.OptionsNow().Count()==3;
        assert(Extra==(Scored>=2));
        assert(Future.Record(3,true)==Extra);
        if (Extra) assert(Future.Extra(22) && std::string_view(Future.Recall()).find("ключ")!=std::string_view::npos);
        Csv<<Hz<<','<<Mix<<','<<(Catch==1)<<','<<Buttons<<','<<Scored<<','<<(B.Choice[18]==2)<<','<<Extra<<'\n';
        Duets+=Extra;
        ++Cases;
        Key(K::I);Key(K::BackSpace);
        assert(B.Encode()==Start.Encode() && !V.Taken);
    }
    for (auto Bad:{"B1/","B1/00/","B1/12/P35C1/111111111111111111.","B1/40/P35C1/111111111111111111.",
                  "B1/00/P35C1/11111111111111111.","B1/0A/P35C1/111111111111111111.","B1/00/B1/00/P35C1/."})
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Bad;
        APosadkaMode M;M.BeginChapters();
        assert(!M.ChapterWarning.IsEmpty() && !M.BeatRide.Taken && M.Chapters.Book.Page==0);
        M.SaveChapters();
        std::string File;
        assert(ReadChapters(File) && File==Bad);
    }
    std::printf("BeatDrive: %d runs, %d duets, %d loads, 7 invalid files OK\n",Cases,Duets,Loads);
}

// Сэмплируем измеренную траекторию в 30/60/120 Гц. Это проверка триггеров,
// машина получает координаты от стенда, не от физики двигателя и колёс.
void BeatRoad(const fs::path& Root)
{
    const char* Source=std::getenv("P35_BEAT_PATH");
    if (!Source) return;
    struct Pose {double X,Y,Yaw,Arc;};
    std::vector<Pose> Path;
    std::ifstream Input(Source);
    std::string Row;
    std::getline(Input,Row);
    while (std::getline(Input,Row))
    {
        std::replace(Row.begin(),Row.end(),',',' ');
        Pose P{};
        std::istringstream Cells(Row);
        assert(Cells>>P.X>>P.Y>>P.Yaw>>P.Arc);
        Path.push_back(P);
    }
    assert(Path.size()>5000);
    std::ofstream Out(Root/"beat-trip.csv");
    Out<<"hz,event,line,time_s,arc_m,x_m,y_m,to_m\n";
    for (int Hz:{30,60,120})
    {
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<"P35C1/111111111111111111.";
        APosadkaMode M;
        M.BeginChapters();
        assert(M.ChapterRole() && M.Car->Pilot->HasRole(true));
        auto& V=M.BeatRide;
        size_t I=1;
        for (int Frame=0;;++Frame)
        {
            const double T=double(Frame)/Hz;
            // 2 м/с на развороте, 12 м/с далее, у больницы замедляемся.
            const double S=std::min(Path.back().Arc,T<=15. ? 2.*T:T<=119. ? 30.+12.*(T-15.):1278.+2.*(T-119.));
            while (I+1<Path.size() && S>Path[I].Arc) ++I;
            const auto& P=Path[I-1]; const auto& Q=Path[I];
            const double Kt=(S-P.Arc)/(Q.Arc-P.Arc);
            const double X=std::lerp(P.X,Q.X,Kt),Y=std::lerp(P.Y,Q.Y,Kt);
            M.Car->At={X*100.,Y*100.,Frame ? -27.:167.};
            const double Angle=P.Yaw+Kt*std::remainder(Q.Yaw-P.Yaw,6.283185307179586);
            M.Car->Forward={std::cos(Angle),std::sin(Angle)};
            M.Steady=!Frame || S==Path.back().Arc;
            const bool Playing=V.Playing();
            const bool Answer=Playing && V.T+1.e-6>=3. && !V.Hit;
            M.User.Key=!Frame || M.Steady || Answer ? K::E:K::None;
            const bool Used=M.TickChapters(1.f/Hz);
            assert(!Used || M.Steady);
            if ((!Playing && V.Playing()) || Answer || M.Chapters.Book.Page==19)
                Out<<Hz<<','<<(Answer ? "reply":Used ? "arrive":"play")<<','<<(Used ? 3:V.Line+1)<<','
                   <<T<<','<<S<<','<<X<<','<<Y<<','<<PosadkaBeat::Bay.Range(X,Y)<<'\n';
            if (M.Steady && Frame>0) break;
        }
        assert(M.Chapters.Book.Page==19 && M.Chapters.Book.Choice[18]==2 && M.Phrases==3 && M.Hits==3);
    }
}
