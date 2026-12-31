// №58. Оба двора, живая передача руля, реальные файлы журнала.
// Здесь задаём результат наблюдений ДПС. Перемещение экипажей — EscapeChase.
void EscapeRuns(const fs::path& Root)
{
    namespace X=PosadkaEscape;
    namespace R=X::Road;
    using X::Event;
    FPaths::Root=(Root/"escape58").string();
    assert(fs::create_directories(Root/"escape58"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"escape-runs.csv");
    Csv<<"hz,help,anton,route,heat_at_swap,restores,yard,bytes,cash59\n";
    int Bad=0,Runs=0,Resumes=0;
    for (int Guard:{1,2}) for (int Anton:{1,2})
    {
        auto Start=AdvanceReview::Book(1);
        while (Start.Page<55) assert(Start.Record(1,true));
        assert(Start.Record(Guard,true) && Start.Record(1,true));
        Start.ExitedFirst=2;
        const auto Prior=Start.Encode();
        assert(Start.Record(Anton,true));
        const auto Original=Start.Encode();
        auto Old=Start;
        assert(Old.Record(1,true));
        X::Reading Copy;
        assert(Copy.Decode(Old.Encode()) && !Copy.ExchangeYard && Copy.Encode()==Old.Encode());
        const auto Protect=[&](const std::string& S)
        {
            Store(S);APosadkaMode Fail;Fail.BeginChapters();Fail.SaveChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.EscapeOrder.Active() && Read()==S);++Bad;
        };
        for (const auto* Prefix:{"D58/","D58/030/","D58/330/","D58/10/","D58/160/","D58/132/",
            "D58/13X/","D58/130-","D58/130/D58/130/","D58/1:0/"}) Protect(Prefix+Original);
        Protect("D58/131/"+Prior);Protect("D58/101/"+Old.Encode());
        Protect(Original.substr(0,Original.size()-1)+"V.");
        for (int Route:{1,2}) for (int Heat:{0,1,3,5})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);
                APosadkaMode M;M.BeginChapters();
                auto& O=M.EscapeOrder;
                auto& V=M.EscapeRun;
                auto& B=M.Chapters.Book;
                auto& C=M.Pursuit;
                int Restarts=0;
                const auto At=[&](X::Point P){M.Auto.At={P.X*100.,P.Y*100.};};
                const auto Key=[&](K Press){M.Key(Press,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Cold=[&]()
                {
                    const auto Saved=Read();
                    const auto Order=O;
                    assert(Saved==O.Save(B,"") && Saved.size()<=128);
                    C.Reset();V={};O={};B={};M.BeginChapters();
                    assert(B.Encode()==Original && O.Stars==Order.Stars && O.Route==Order.Route &&
                        O.Swapped==Order.Swapped && M.Story.Lead==(O.Swapped ? Hero::Utyug:Hero::Tsarev));
                    At(R::Finish);Key(K::E);assert(!C.Stars && B.Page==58);
                    if (O.Stars)
                    {
                        assert(V.Pending(O));
                        At(O.Anchor());
                        M.User.Chord=K::M;M.User.Key=K::Tab;
                        assert(M.TickChapters(1.f/Hz));
                        M.User.Chord=M.User.Key=K::None;
                        assert(M.Story.Lead==(O.Swapped ? Hero::Utyug:Hero::Tsarev));
                        M.Story.Lead=O.Swapped ? Hero::Tsarev:Hero::Utyug;
                        Key(K::Tab);assert(M.Story.Lead==(O.Swapped ? Hero::Utyug:Hero::Tsarev));
                        Key(K::E);
                        assert(C.Stars==Order.Stars && V.Live && C.AtBank(1)==(Guard==1));
                    }
                    else assert(!V.Pending(O));
                    ++Restarts;
                };
                assert(B.Page==58 && M.Story.Lead==Hero::Tsarev);
                At(R::Start);M.Auto.At.X+=401.;Key(K::E);assert(!O.Active());At(R::Start);
                M.Steady=false;Key(K::E);M.Steady=true;assert(!O.Active());
                M.Walker=true;Key(K::E);M.Walker=false;assert(!O.Active());
                C.SetStars(1);Key(K::E);assert(!O.Active() && C.Stars==1);C.SetStars(0);
                Key(K::E);assert(O.Active() && V.Live && C.Stars==3 && C.AtBank(1)==(Guard==1));
                assert(V.Playing==(Anton==1 ? Event::Start:Event::Keys));
                Wait(12*Hz/5);assert(V.Playing==(Guard==1 ? Event::Witness:Event::All));
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::BackSpace);assert(O.Active() && C.Stars==3);
                Key(K::R);C.Reset();assert(V.Pending(O)); // GoToStart
                Cold();
                Key(K::M);assert(!V.Speaking());
                Wait(5*Hz);
                Key(K::Two);assert(O.Route==2 && V.Playing==Event::Bypass);
                Wait(3*Hz);assert(!V.Speaking());Key(K::One);assert(O.Route==1 && V.Playing==Event::Yard);
                if (Route==2 && Heat!=5) Key(K::Two);
                Wait(3*Hz);C.InSight=true;Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && !O.Swapped);
                At(R::Yard(Route));Key(K::Tab);assert(!O.Swapped);
                Wait(3*Hz);Key(K::Tab);assert(V.Playing==Event::Seen && !O.Swapped);
                Wait(3*Hz);C.InSight=false;C.Lost=2.-1./Hz;Key(K::Tab);assert(!O.Swapped);
                C.Lost=2.;M.Steady=false;Key(K::Tab);assert(!O.Swapped);M.Steady=true;
                assert(!M.CanPassKey()); // Обычная передача при розыске по-прежнему запрещена.
                M.ActorReady=false;Key(K::Tab);assert(!O.Swapped && M.Story.Lead==Hero::Tsarev);
                M.ActorReady=true;C.SetStars(Heat);C.Lost=Heat ? 2.:0.;Key(K::Tab);
                assert(O.Swapped && O.Route==Route && C.Stars==Heat && V.Playing==Event::Switch);
                assert(M.Story.Lead==Hero::Utyug && O.Stars==Heat);
                Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
                Cold();Wait(3*Hz);
                if (Heat)
                {
                    C.InSight=true;Key(K::None);C.InSight=false;C.Lost=3.;Key(K::None);
                    assert(V.Playing==Event::Lost);Wait(3*Hz);C.InSight=true;Key(K::None);
                    assert(V.Playing==Event::Found);
                    At(R::Finish);Key(K::E);assert(!V.Arrived && B.Page==58);
                    C.SetStars(0);Key(K::E);assert(O.Stars==0 && V.Playing==Event::Clear);
                    Cold();
                }
                At(R::Finish);Wait(3*Hz);assert(V.Arrived && !V.Speaking());
                C.SetStars(1);Key(K::E);assert(!V.Arrived && B.Page==58);
                C.SetStars(0);Wait(3*Hz);assert(V.Playing==Event::Arrive);
                Key(K::E);assert(B.Page==58);
                Key(K::M);assert(!V.Arrived && !V.Speaking());
                Key(K::E);assert(V.Playing==Event::Arrive && B.Page==58);
                M.Steady=false;Key(K::None);M.Steady=true;assert(!V.Arrived);
                Wait(6*Hz);Key(K::E);
                assert(B.Page==59 && !V.Live && !O.Active() && M.Radio58.empty() && B.ExchangeYard==Route);
                assert(Read()==B.Encode() && Copy.Decode(Read()) && Copy.ExchangeYard==Route && *Copy.Recall());
                assert(Copy.ExitedFirst==2 && Copy.First(57)==(Anton==1) && Copy.Record(1,true));
                assert(Copy.History().GarageDollars==(Anton==1 ? 2050000:1950000));
                if (Expected.empty()) Expected=Read();
                assert(Expected==Read());
                Csv<<Hz<<','<<(Guard==1)<<','<<Anton<<','<<Route<<','<<Heat<<','<<Restarts<<','
                    <<int(B.ExchangeYard)<<','<<Read().size()<<','<<Copy.History().GarageDollars<<'\n';
                ++Runs;Resumes+=Restarts;
                assert(Copy.Undo() && Copy.Undo() && !Copy.ExchangeYard && Copy.Encode()==Original);
            }
        }
    }
    assert(Csv && Runs==96 && Bad==52);
    std::printf("Escape: %d runs, %d reloads, %d protected files\n",Runs,Resumes,Bad);
}
