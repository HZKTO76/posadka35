// №81. Запись LinePatrol даёт фактические срезы сухого заезда на 60 Гц,
// включая моменты начала погони и прохода. Между срезами держим последний.
// После остановки и конца записи ждём в той же точке звонка и окончания речи.
void LineReplay(const fs::path& Root,const fs::path& Data)
{
    namespace X=PosadkaLine;
    using X::Pass,X::Beat;
    struct RouteTest {const char* Name;int Pick,Heat;Pass Result;};
    constexpr RouteTest Cases[]={
        {"1-2",1,2,Pass::Early},{"1-3",1,3,Pass::Swap},{"2-3",2,3,Pass::Clean},
        {"3-3",3,3,Pass::Box},{"pace-trace",1,3,Pass::Swap}
    };
    FPaths::Root=(Root/"line-replay").string();
    assert(fs::create_directories(Root/"line-replay"/"SaveGames"));
    std::ofstream Csv(Root/"line-replay.csv");
    Csv<<"trace,route,initial_stars,samples,turn_s,gate_s,through_s,through_stars,through_lost_s,"
          "end_s,call_s,finish_s,swap,signals,Road81,page\n";
    Csv<<std::fixed<<std::setprecision(3);
    for (const auto& T:Cases)
    {
        X::Reading Prior;
        for (int I=0;I<81;++I) assert(Prior.Record(I==52 && T.Pick==3 ? 3:I==53 ? 2:1,true));
        Prior.ExitOrder=T.Heat==2;
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Prior.Encode();
        APosadkaMode M;
        M.BeginChapters();
        auto& O=M.LineOrder;auto& V=M.LineRun;auto& B=M.Chapters.Book;auto& C=M.Pursuit;
        assert(M.ChapterWarning.IsEmpty() && B.Page==81 && M.Story.Lead==Hero::Tsarev);
        const auto Tick=[&](K Key)
        {
            M.User.Key=Key;
            if (!M.TickChapters(1.f/60)) M.TickDuo();
            M.User.Key=K::None;
            assert(M.ChapterWarning.IsEmpty());
        };
        std::ifstream In(Data/("line-patrol-"+std::string(T.Name)+".csv"));
        std::string Row;
        assert(std::getline(In,Row) && Row.starts_with("time_s,x_m,y_m,stars,in_sight,lost_s,"));
        int Count=0,Frame=-1,Heat=-1;
        double Turn=-1.,Gate=-1.,PassTime=-1.,Lost=-1.;
        while (std::getline(In,Row))
        {
            std::istringstream Stream(Row);
            std::string Col[22];
            for (auto& Field:Col) assert(std::getline(Stream,Field,','));
            const double Time=std::stod(Col[0]),Speed=std::stod(Col[21]);
            const int Next=int(std::lround(Time*60.)),Stars=std::stoi(Col[3]);
            const bool Started=std::stoi(Col[19]),Through=std::stoi(Col[20]);
            assert(Next>Frame && Next-Frame<=15 && (Count || !Next));
            while (++Frame<Next) Tick(K::None);
            const X::Node P{std::stod(Col[1]),std::stod(Col[2])};
            M.Auto.At={100.*P.X,100.*P.Y,0.};M.Auto.Speed={Speed/.036,0.,0.};
            M.Steady=std::abs(Speed)<1.;
            // Сам игровой обработчик обязан вызвать StartBank на развилке.
            if (O.Started)
            {
                C.Stars=Stars;C.InSight=std::stoi(Col[4]);C.Lost=std::stod(Col[5]);
            }
            else if (Started) {assert(Stars==T.Heat && !C.Stars);Turn=Time;}
            K Key=K::None;
            if (!Count) Key=T.Pick==1 ? K::One:T.Pick==2 ? K::Two:K::Three;
            else if (Through && !O.Through() && (T.Result==Pass::Swap || T.Result==Pass::Box))
            {
                assert(Speed==0. && X::Clear(C.Stars,C.InSight,C.Lost));
                Key=T.Pick==3 ? K::E:K::Tab;
            }
            Tick(Key);
            assert(O.Pick==T.Pick && O.Started==Started && C.Stars==Stars && O.Stars==Stars);
            assert(O.Through()==Through && B.Page==81);
            if (Gate<0. && Started && X::Gap(P,X::Gate(T.Pick))<=(T.Pick==3 ? X::Radius:X::StopRange))
                Gate=Time;
            if (Through && PassTime<0.)
            {
                PassTime=Time;Heat=C.Stars;Lost=C.Lost;
                assert(O.Result==T.Result);
            }
            const bool Swapped=Through && T.Result==Pass::Swap;
            assert(O.Partner==Swapped && M.Auto.DriverSeat.Partner==Swapped && (M.Story.Lead==Hero::Utyug)==Swapped);
            ++Count;
        }
        assert(In.eof() && Turn>0. && Gate>Turn && PassTime>=Gate && M.Steady && !C.Stars);
        assert(O.Through() && M.LineTaps.size()==size_t(T.Pick==3));
        const double End=Frame/60.;
        const auto Wait=[&]()
        {
            const int Limit=Frame+15*60;
            while (V.Speaking()) {assert(Frame<Limit);Tick(K::None);++Frame;}
        };
        Wait();assert(!V.Answered);
        Tick(K::E);++Frame;
        const double Call=Frame/60.;
        assert(V.Playing==Beat::Call && !V.Answered);
        Wait();assert(V.Answered && B.Page==81);
        Tick(K::E);++Frame;
        assert(!O.Active() && B.Page==82 && B.Road81==int(T.Result));
        std::string Saved;X::Reading Cold;
        assert(ReadChapters(Saved) && Saved==B.Encode() && Cold.Decode(Saved));
        assert(Cold.Page==82 && Cold.Road81==B.Road81 && Cold.Choice[81]==T.Pick);
        Csv<<T.Name<<','<<T.Pick<<','<<T.Heat<<','<<Count<<','<<Turn<<','<<Gate<<','<<PassTime<<','
           <<Heat<<','<<Lost<<','<<End<<','<<Call<<','<<Frame/60.<<','<<M.Auto.DriverSeat.Partner
           <<','<<M.LineTaps.size()<<','<<Cold.Road81<<','<<Cold.Page<<std::endl;
    }
    Csv.close();assert(Csv.good());
    std::puts("LineReplay: 5 patrol traces through TickChapters and disk save OK");
}
