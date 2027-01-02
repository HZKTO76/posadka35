// №37. Постановка, фактический диспетчер поездок, журнал и отложенные решения.
void WarmRuns(const fs::path& Root)
{
    namespace S=PosadkaWarm;
    using P=S::Phase;
    FPaths::Root=(Root/"warm37").string();
    assert(fs::create_directories(Root/"warm37"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"warm-runs.csv");
    Csv<<"hz,debt,poster,pick,method,hits,slot,thermos39,refund41,team54\n";
    int Trials=0,Bad=0,Calls=0,Refunds=0,Team=0,Films=0;
    for (int Hz:{30,60,120}) for (int Past:{1,2,3}) for (int Poster:{1,2,3})
    {
        const auto B=WarmReview::Book(Past,Poster);
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        for (const auto& Entry:std::vector<std::string>{"K37/","K37/1/","K37/4/"+Original,"K37/0/"+Original,
             "K37/1/"+Prev.Encode(),"K37/1/"+Next.Encode(),"K37/1/K37/1/"+Original,"K37/1/"+Original+".",
             "K37/1-"+Original,"K37/3/"+(Past==2 ? Original:Original.substr(0,6))})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.WarmOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=(Past==2 ? 2:3);++Pick) for (int Method:{0,1,2})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Warm;
            auto& Book=M.Chapters.Book;
            auto& Order=M.WarmOrder;
            const auto Slot=std::string("K37/")+char('0'+Pick)+"/"+Original;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
            const auto Until=[&](P Expected)
            {
                for (int I=0;I<Hz*6 && V.Now!=Expected;++I) Key(K::None);
                assert(V.Now==Expected && V.Active() && Book.Page==37);
            };
            const K Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            const auto Bay=S::Road::Bay;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            M.Story.Lead=Hero::Utyug;Key(K::E);assert(!V.Active());
            M.Steady=false;Key(K::Tab);M.Steady=true;
            assert(M.Story.Lead==Hero::Utyug);
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bWarmMissing);
            // Даже без комплекта Каспера читка остаётся доступна. Откат
            // возвращает тот же старый журнал и позволяет заново войти в сцену.
            Key(K::I);assert(M.Chapters.Open && Book.Page==37);
            Key(Select);assert(Book.Page==38 && Book.Choice[37]==Pick && Read()==Book.Encode());
            Key(K::BackSpace);assert(Book.Page==37 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Arrival && V.Poster==Poster && !M.bWarmMissing);
            assert(M.WarmCues.back()==S::Event::Train);
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
            Until(P::Debt);assert(V.KasperSpeaks() && V.Past==Past);
            Until(P::Choose);
            if (Past==2) {Key(K::Three);assert(V.Now==P::Choose && !Order.Active() && Read()==Original);}
            Key(Select);assert(Read()==Slot && Order.Pick==Pick);
            Key(K::E);assert(V.Now==P::Miss && M.WarmCues.back()==S::Event::Miss);
            Key(K::One);assert(V.Now==P::Choose && Read()==Original && M.WarmCues.empty());
            Key(Select);Key(K::M);assert(!V.Active() && M.WarmCues.empty() && Read()==Slot);
            APosadkaMode Copy;Copy.BeginChapters();
            assert(Copy.WarmOrder.Pick==Pick && Copy.Chapters.Book.Encode()==Original);
            Copy.Key(K::BackSpace,Hz);assert(Read()==Original);
            Store(Slot);M.BeginChapters();Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Wait && V.Pick==Pick && V.T==0.);
            Key(K::R);assert(V.Now==P::Arrival && Read()==Original);
            // Повтор заново проигрывает и встречу (3,2 с), и признание (3,4 с).
            // Проверяем каждый переход тем же пределом, что на первом показе.
            assert(!Order.Active() && !V.Pick && !V.Hits && V.T==0.);
            Until(P::Debt);assert(V.KasperSpeaks() && V.Past==Past);
            Until(P::Choose);
            if (Method==2)
            {
                // Прямой путь проверен выше. Теперь вводим тот же выбор
                // через монтаж и проверяем общий K37 и отложенные эффекты.
                const auto Shoot=[&]()
                {
                    Key(K::E);
                    assert(V.Now==P::Greeting && !V.Draft && M.WarmCues.back()==S::Event::Greeting);
                    Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
                    Until(P::Unbox);assert(M.WarmCues.back()==S::Event::Unbox);
                    Until(P::Ponder);
                    assert(M.WarmCues.back()==S::Event::Ponder);
                    Until(P::Vow);Until(P::Call);
                    assert(M.WarmCues.back()==S::Event::Call);
                    Until(P::Squint);Key(Select);
                    assert(V.Now==P::Squint && !V.Draft);
                    Until(P::Edit);
                    Key(K::E);
                    if (Past==2) Key(K::Three);
                    assert(V.Now==P::Edit && !V.Draft && !V.Pick && !Order.Active());
                    Key(Select);
                    assert(V.Now==P::TakeOne && V.Draft==Pick && !V.Pick && Read()==Original);
                    assert(M.WarmCues.back()==(Pick==1 ? S::Event::Erase:S::Event::TakeOne));
                    Until(P::Watch);Key(K::E);Wait(Hz);
                    assert(V.Now==P::Watch && V.Draft==Pick && !Order.Active() && M.WarmCues.back()==S::Event::Watch);
                    assert(!V.Pick && !V.Hits && Read()==Original);
                };
                Shoot();
                // На паузе в Читырке черновик ещё не должен попасть в журнал.
                if (Poster==1) Key(K::R);
                else
                {
                    if (Poster==2) Key(K::BackSpace);
                    else
                    {
                        M.Pursuit.Stars=2;Key(K::None);Key(K::E);
                        M.Pursuit.Stars=0;
                    }
                    assert(!V.Active() && M.WarmCues.empty() && Read()==Original);
                    Key(K::E);
                }
                assert(V.Now==P::Arrival && !V.Draft && !V.Pick && !Order.Active() && Read()==Original);
                Until(P::Debt);Until(P::Choose);Shoot();
                Until(P::Wait);
                assert(!V.T && !V.Hits && V.Pick==Pick && Order.Pick==Pick && Read()==Slot);
                Key(K::BackSpace);
                assert(!V.Active() && M.WarmCues.empty() && Read()==Slot);
                M.BeginChapters();Key(K::E);
                assert(V.Now==P::Wait && V.Pick==Pick && !V.Draft && !V.T && Read()==Slot);
                ++Films;
            }
            else Key(Select);
            Wait(Hz*4);assert(V.Now==P::Miss && !V.Hits);
            Key(Method==2 ? K::Two:K::E);assert(V.Now==P::Wait && V.Assist==(Method==2));
            while (V.Now==P::Wait)
            {
                if (V.Assist) Wait(Hz*8);
                else
                {
                    const double Edge=V.Centre()+(Method==0 ? -V.Radius():V.Radius());
                    const int Frame=int(std::ceil(Edge*Hz-1.e-6))-Method;
                    Wait(Frame-int(std::lround(V.T*Hz)));
                }
                assert(V.Window());Key(K::E);
            }
            assert(V.Now==P::Reply && V.Hits==V.Need() && Read()==Slot);
            Until(P::Sketch);assert(V.KasperSpeaks());
            Until(P::Read);assert(V.Speaker()==S::Voice::Utug);
            Until(P::Review);Key(K::E);assert(!V.Ready() && Book.Page==37);
            const int Hits=V.Hits;Wait(Hz);Key(K::E);
            assert(!V.Active() && M.WarmCues.empty() && Book.Page==38 && Book.Choice[37]==Pick);
            assert(!Order.Active() && Read()==Book.Encode());
            M.BeginChapters();
            auto Future=Book;
            while (Future.Page<55)
            {
                const int N=Future.Page;
                const bool Special=N==39 ? Pick==1:N==41 ? Pick==2:N==54 && Pick==3;
                if (N==39 || N==41 || N==54)
                {
                    assert(Future.OptionsNow().Count()==2+int(Special));
                    if (!Special) assert(!Future.Record(3,true));
                }
                assert(Future.Record(Special ? 3:N==53 ? 2:1,true));
                S::Reading Check;assert(Check.Decode(Future.Encode()) && Check.Choice==Future.Choice);
                if (Special)
                {
                    const std::string_view Recall=Check.Recall();
                    assert(Recall.find(N==39 ? "Билет":N==41 ? "возврат":"Автобус")!=Recall.npos);
                }
            }
            const bool Call=Future.Extra(39),Cash=Future.Extra(41),Bus=Future.Extra(54);
            Calls+=Call;Refunds+=Cash;Team+=Bus;
            Csv<<Hz<<','<<Past<<','<<Poster<<','<<Pick<<','<<Method<<','<<Hits<<','<<Slot.size()<<','
               <<Call<<','<<Cash<<','<<Bus<<'\n';
            assert(Slot.size()<=128 && Book.Undo() && Book.Encode()==Original);++Trials;
        }
    }
    assert(Trials==216 && Films==72 && Bad==270 && Calls==81 && Refunds==81 && Team==54 && Csv);
    std::printf("WarmMode: %d trials, %d rejected, %d calls, %d receipts, %d teams, %d films\n",Trials,Bad,Calls,Refunds,Team,Films);
}
