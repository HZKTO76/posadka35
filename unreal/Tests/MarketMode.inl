// №38. Диспетчер, обе роли, контрольные точки поиска и звонка, переход к лавке.
void MarketRuns(const fs::path& Root)
{
    namespace S=PosadkaMarket;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"market38").string();
    assert(fs::create_directories(Root/"market38"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"market-runs.csv");
    Csv<<"hz,clue,partner,pick,method,seen,wrong,slot,pressed_frame,misses,ready_frames,thermos39,compare40,extra41\n";
    int Trials=0,Bad=0,Calls=0,Pairs=0,Proofs=0,Echoes=0;
    for (int Hz:{30,60,120}) for (int Clue:{1,2,3})
    {
        const auto B=MarketReview::Book(Clue);
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        // Нуль допустим лишь для ещё не заданного вопроса. Успешный звонок
        // требует птицы, джингл требует все три вывески и Каспера в команде.
        for (const auto& Entry:std::vector<std::string>{"M38/","M38/2","M38/20/","M38/00/"+Original,
             "M38/80/"+Original,"M38/14/"+Original,"M38/41/"+Original,"M38/23/"+Original,
             "M38/72/"+Prev.Encode(),"M38/72/"+Next.Encode(),"M38/70/M38/20/"+Original,
             "M38/20/"+Original+".","M38/70-"+Original,"M38/73/"+(Clue==3 ? Prev.Encode():Original)})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.MarketOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (bool Partner:{false,true}) for (int Pick=1;Pick<=(Clue==3 ? 3:2);++Pick)
            for (int Method:{0,1,2})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Market;
            auto& Book=M.Chapters.Book;
            auto& Order=M.MarketOrder;
            const auto Slot=std::string("M38/7")+char('0'+Pick)+"/"+Original;
            const auto SearchSlot="M38/20/"+Original;
            const auto Lead=Partner ? Hero::Utyug:Hero::Tsarev;
            const K Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
            const auto Until=[&](P Expected)
            {
                for (int I=0;I<Hz*6 && V.Now!=Expected;++I) Key(K::None);
                assert(V.Now==Expected && V.Active() && Book.Page==38 && M.Story.Lead==Lead);
            };
            const auto Inspect=[&](K Sign,Cue Sound,int Mask)
            {
                Key(Sign);assert(V.Now==P::Inspect && M.MarketCues.back()==Sound);
                const int Seen=V.Seen;
                Wait(3*Hz/5-1);assert(!V.Inspected() && Order.Seen==Seen);
                Key(K::E);assert(V.Inspected() && V.Seen==Mask && Order.Seen==Mask && !Order.Pick);
                // Звон можно прослушать снова сразу после его окончания.
                // Камера, выбор и маска сохраняются, E доступна на следующем кадре.
                const auto Saved=Read();
                const auto Sounds=M.MarketCues.size();
                Wait(6*Hz/5-1);
                assert(!V.CanReplaySign());
                Key(Sign);assert(V.CanReplaySign() && !V.ReplaySign && M.MarketCues.size()==Sounds);
                const double Elapsed=V.T;
                Key(Sign);assert(!V.CanReplaySign() && V.ReplaySign && V.T>Elapsed);
                assert(V.Inspected() && V.Seen==Mask && Read()==Saved);
                assert(M.MarketCues.size()==Sounds+1 && M.MarketCues.back()==Sound);
                Key(K::E);assert(!V.ReplaySign && V.Now!=P::Inspect);
                ++Echoes;
            };
            const auto Bay=S::Road::Bay;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            M.Story.Lead=Partner ? Hero::Tsarev:Hero::Utyug;
            M.Steady=false;Key(K::E);Key(K::Tab);M.Steady=true;
            assert(!V.Active() && M.Story.Lead!=Lead);
            Key(K::Tab);assert(M.Story.Lead==Lead && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bMarketMissing);
            Key(K::I);assert(M.Chapters.Open && Book.Page==38);
            Key(Select);assert(Book.Page==39 && Book.Choice[38]==Pick && Read()==Book.Encode());
            Key(K::BackSpace);assert(Book.Page==38 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Arrival && V.Partner==Partner && V.Clue==Clue && !M.bMarketMissing);
            assert(M.MarketCues.back()==Cue::Market);
            Key(K::Tab);assert(M.Story.Lead==Lead && V.Speaker()==V.Lead());
            Until(P::Clue);assert(V.Speaker()==V.Friend());
            const auto Hint=Clue==1 ? Cue::Thermos:Clue==2 ? Cue::Till:Cue::Bus;
            assert(M.MarketCues.back()==Hint);
            Until(P::Search);Key(K::E);assert(V.Now==P::Clue && M.MarketCues.back()==Hint);
            Until(P::Search);Key(K::One);Wait(Hz/3);assert(!Order.Active());
            Inspect(K::Two,Cue::Bird,2);
            assert(V.Now==P::Choose && !V.Trio() && Read()==SearchSlot);
            Key(K::Three);assert(V.Now==P::Choose && !V.Pick);
            Key(K::E);assert(V.Now==P::Search);
            Key(K::BackSpace);assert(!V.Active() && M.MarketCues.empty() && Read()==SearchSlot);
            APosadkaMode Copy;Copy.BeginChapters();
            assert(Copy.MarketOrder.Seen==2 && !Copy.MarketOrder.Pick && Copy.Chapters.Book.Encode()==Original);
            Copy.Key(K::BackSpace,Hz);assert(Read()==Original);
            Store(SearchSlot);M.BeginChapters();Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Search && V.Seen==2 && V.Partner==Partner);
            Key(K::R);assert(V.Now==P::Arrival && !V.Seen && !Order.Active() && Read()==Original);
            Until(P::Search);
            Inspect(K::One,Cue::Fish,1);assert(V.Now==P::Wrong && M.MarketCues.back()==Cue::Wrong);
            Until(P::Search);Inspect(K::Three,Cue::Anchor,5);assert(V.Now==P::Wrong);
            Until(P::Search);Inspect(K::Two,Cue::Bird,7);
            assert(V.Now==P::Choose && V.Trio()==(Clue==3));
            const int Wrong=int(std::count(M.MarketCues.begin(),M.MarketCues.end(),Cue::Wrong));
            assert(Wrong==2);
            Key(Select);assert(V.Now==P::Buzzer && Read()==Slot && Order.Pick==Pick);
            Key(K::M);assert(!V.Active() && M.MarketCues.empty() && Read()==Slot);
            M.MarketOrder={};M.BeginChapters();Key(K::E);
            assert(V.Now==P::Buzzer && !V.T && V.Pick==Pick && V.Seen==7 && !V.Assist && V.Partner==Partner);
            // [2,1 с, 3,5 с). С первой попытки, после полного пропуска
            // на последнем допустимом кадре или после раннего нажатия без таймера.
            const int First=21*Hz/10,End=35*Hz/10;
            if (Method==1)
            {
                Wait(End-1);assert(V.Window());Wait(1);
            }
            if (Method==2)
            {
                Wait(First-1);assert(!V.Window());Key(K::E);
            }
            if (Method)
            {
                assert(V.Now==P::Miss && M.MarketCues.back()==Cue::Wrong && Read()==Slot);
                Key(Method==1 ? K::E:K::Two);
                assert(V.Now==P::Buzzer && !V.T && V.Assist==(Method==2));
            }
            const int Frame=Method==0 ? First:Method==1 ? End-1:Hz*8;
            Wait(Frame);assert(V.Window());
            const int Pressed=int(std::lround(V.T*Hz));
            const int Misses=int(std::count(M.MarketCues.begin(),M.MarketCues.end(),Cue::Wrong));
            assert(Pressed==Frame && Misses==int(Method!=0));
            Key(K::E);assert(V.Now==P::Knock && M.MarketCues.back()==Cue::Knock);
            Until(P::Request);assert(V.Speaker()==S::Voice::Utug);
            Until(P::Line);assert(V.Speaker()==S::Voice::Owner && M.MarketCues.back()==Cue::Line);
            Until(P::Deal);assert(V.Speaker()==S::Voice::Tsarev);
            assert(M.MarketCues.back()==(Pick==3 ? Cue::Ident:Pick==2 ? Cue::Stamp:Cue::Promise));
            Until(P::Review);Key(K::E);assert(!V.Ready() && Book.Page==38 && Read()==Slot);
            const std::string_view Reply=V.Line();
            assert(V.Speaker()==S::Voice::Utug && V.GuestPoster==Book.First(36));
            assert((Reply.find("Каспер")!=Reply.npos)==(Pick==3));
            assert((Reply.find("Халифакса")!=Reply.npos)==(Pick==2 && Clue==2));
            for (int I=0;I<Hz && !V.Ready();++I) Key(K::None);
            const int Ready=int(std::lround(V.T*Hz)),Seen=V.Seen;
            assert(V.Ready() && Ready==(85*Hz+99)/100);
            Key(K::E);assert(!V.Active() && M.MarketCues.empty() && Book.Page==39 && Book.Choice[38]==Pick);
            assert(!Order.Active() && Read()==Book.Encode() && M.Story.Lead==Lead);
            M.BeginChapters();
            auto Future=Book;
            const std::string_view Recall=Future.Recall();
            assert(Recall.find(Pick==1 ? "шести":Pick==2 ? "печать":"джингл")!=Recall.npos);
            const bool Call=Clue==1,Pair=Pick!=1,Proof=Clue==2 || Pair;
            assert(Future.OptionsNow().Count()==2+int(Call) && Future.Record(Call ? 3:1,true));
            assert(Future.OptionsNow().Count()==1+int(Pair) && Future.Record(Pair ? 2:1,true));
            assert(Future.OptionsNow().Count()==2+int(Proof) && Future.Record(Proof ? 3:1,true));
            S::Reading Check;assert(Check.Decode(Future.Encode()) && Check.Choice==Future.Choice);
            Calls+=Call;Pairs+=Pair;Proofs+=Proof;
            Csv<<Hz<<','<<Clue<<','<<Partner<<','<<Pick<<','<<Method<<','<<Seen<<','<<Wrong<<','
               <<Slot.size()<<','<<Pressed<<','<<Misses<<','<<Ready<<','<<Check.Extra(39)<<','
               <<(Check.Choice[40]==2)<<','<<Check.Extra(41)<<'\n';
            assert(Slot.size()<=128 && Book.Undo() && Book.Encode()==Original);++Trials;
        }
    }
    assert(Echoes==4*Trials);
    std::printf("MarketMode: %d sign replays without loss of inspection, zoom or save\n",Echoes);
    assert(Trials==126 && Bad==126 && Calls==36 && Pairs==72 && Proofs==90 && Csv);
    std::printf("MarketMode: %d trials, %d rejected, %d calls, %d comparisons, %d corroborations\n",
                Trials,Bad,Calls,Pairs,Proofs);
}
