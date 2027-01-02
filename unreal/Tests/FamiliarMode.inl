// №32. Настоящий TickChapters, отдельный файл временного профиля,
// кнопки на границах окна и отказ смены модели в PassKey.
// Дубль для демонстрации. Отдаём голый ввод и состояние каждый такт
// игрового контроллера. Камеру и голоса этот стенд не имитирует.
void FamiliarTimeline(const fs::path& Root)
{
    using namespace PosadkaFamiliar;
    FPaths::Root=(Root/"soundcheck32").string();
    assert(fs::create_directories(Root/"soundcheck32"/"SaveGames"));
    auto Before=DelightsReview::History(3);
    assert(Before.Record(3,true));Before.DelightsPass=true;
    assert(Before.Record(3,true));Before.FairKey=true;
    std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Before.Encode();
    APosadkaMode M;
    M.BeginChapters();
    auto& B=M.Chapters.Book;
    auto& V=M.Familiar;
    std::ofstream Out(Root/"familiar-call.csv");
    Out<<"frame,key,driver,event,state,t,first,pick,relay,late,retry,book\n";
    for (int I=0;I<16*60;++I)
    {
        // На четвёртой доле Царёв замыкает паузу. Через два коротких
        // Утюг берёт руль. Вики получает запись гудков из выпуска.
        const K Key=I==0 || I==312 || I==504 || I==900 ? K::E:
                    I==444 ? K::Tab:I==744 ? K::Two:K::None;
        const auto Old=M.FamiliarCues.size();
        M.Key(Key,60);
        const char* Press=Key==K::Tab ? "Tab":Key==K::E ? "E":Key==K::Two ? "2":"-";
        Out<<I<<','<<Press<<','<<(M.Story.Lead==Hero::Tsarev ? 1:2)<<','<<(M.FamiliarCues.size()!=Old)
           <<','<<int(V.Now)<<','<<V.T<<','<<V.First<<','<<V.Pick<<','<<V.Relay<<','<<V.Late<<','
           <<V.Retry<<','<<B.Encode()<<'\n';
    }
    assert(B.Relay32 && B.Page==33 && B.HornExit() && M.Story.Lead==Hero::Utyug);
}

void FamiliarRuns(const fs::path& Root)
{
    using namespace PosadkaFamiliar;
    FamiliarTimeline(Root);
    FPaths::Root=(Root/"telephone").string();
    assert(fs::create_directories(Root/"telephone"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"familiar-runs.csv");
    Csv<<"hz,driver,late,style,choice,relay,end_driver,way,options33,bytes\n";
    int Runs=0,Pairs=0;
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (unsigned Late:{0u,8u})
    for (int Style=0;Style<5;++Style) for (int Choice:{1,2,3})
    {
        auto Before=DelightsReview::History(3);
        Before.StepsLate=Late;
        assert(Before.Record(3,true));Before.DelightsPass=true;
        assert(Before.Record(1,true));Before.FairKey=true;
        Store(Before.Encode());
        APosadkaMode M;
        M.BeginChapters();
        M.Story.Lead=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        auto& V=M.Familiar;
        auto& B=M.Chapters.Book;
        const auto Lead=[&](){return M.Story.Lead==Hero::Tsarev ? 1:2;};
        const auto Key=[&](K P){M.Key(P,Hz);};
        const auto Until=[&](Phase P)
        {
            for (int I=0;I<Hz*6 && V.Now!=P;++I) Key(K::None);
            assert(V.Now==P && B.Page==32 && Read()==Before.Encode());
        };
        const auto Hit=[&]()
        {
            const int Start=int(std::ceil((V.Cue()-Call::Radius)*Hz-1.e-6));
            const int Stop=int(std::ceil((V.Cue()+Call::Radius)*Hz-1.e-6));
            for (int I=0;I<(Style%2 ? Start:Stop-1);++I) Key(K::None);
            assert(V.Lit());Key(K::E);
        };
        M.Walker=true;Key(K::E);M.Walker=false;
        M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
        M.Steady=false;Key(K::E);M.Steady=true;
        M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
        assert(!V.Active() && M.FamiliarCues.empty() && B.OptionsNow().Count()==3);
        Key(K::E);assert(V.Now==Phase::Ring && V.First==Pilot);
        Key(K::M);assert(!V.Active() && M.FamiliarCues.empty());
        Key(K::E);Key(K::BackSpace);assert(!V.Active() && Read()==Before.Encode());
        Key(K::E);Until(Phase::Listen);
        Key(K::E);assert(V.Now==Phase::Miss && !V.Retry);
        if (!Style) Key(K::One);
        else
        {
            Key(K::E);Until(Phase::Miss);Key(K::E);Hit();
            assert(V.Now==Phase::Pass && Lead()==Pilot);
            M.ActorReady=false;Key(K::Tab);M.ActorReady=true;
            assert(V.Now==Phase::Pass && Lead()==Pilot);
            if (Style==1) Key(K::One);
            else
            {
                Key(K::Tab);assert(V.Now==Phase::Answer && Lead()!=Pilot);
                Key(K::E);assert(V.Now==Phase::Miss && V.Retry);
                if (Style==2) Key(K::One);
                else
                {
                    Key(K::E);Until(Phase::Miss);Key(K::E);Hit();
                    ++Pairs;
                }
            }
        }
        assert(V.Now==Phase::Decide && V.Relay==(Style>=3));
        Key(K::Two);assert(V.Now==Phase::Reply);
        Key(K::E);assert(V.Active());
        Key(K::One);assert(V.Now==Phase::Decide && M.FamiliarCues.empty());
        Key(Choice==1 ? K::One:Choice==2 ? K::Two:K::Three);
        assert(V.Now==Phase::Reply && V.Pick==Choice);
        const auto Expected=V.Preview(B,Choice);
        for (int I=0;I<2*Hz && !V.Ready();++I) Key(K::None);
        assert(V.Ready() && Read()==Before.Encode());
        APosadkaMode Resume;Resume.BeginChapters();
        assert(!Resume.Familiar.Active() && Resume.Chapters.Book.Page==32);
        Key(K::E);
        assert(!V.Active() && B.Page==33 && B.Encode()==Expected.Encode() && B.Relay32==(Style>=3));
        assert(Read()==B.Encode() && M.FamiliarCues.back()==Phase::Idle && Lead()==(Style>=2 ? 3-Pilot:Pilot));
        Resume.BeginChapters();
        assert(Resume.Chapters.Book.Encode()==B.Encode() && Resume.Chapters.Book.Relay32==B.Relay32);
        Csv<<Hz<<','<<Pilot<<','<<Late<<','<<Style<<','<<Choice<<','<<B.Relay32<<','<<Lead()<<','
           <<int(Way(B))<<','<<B.OptionsNow().Count()<<','<<Read().size()<<'\n';
        assert(B.Undo() && !B.Relay32 && B.Encode()==Before.Encode());
        ++Runs;
    }
    std::printf("FamiliarMode: %d calls, %d duets, both leads, retries and reloads\n",Runs,Pairs);
    assert(Runs==180 && Pairs==72);
}
