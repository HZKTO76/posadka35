// №39. Реальный TickChapters с журналом на диске. Полный дубль с управлением,
// выходом с площадки, восстановлением решения и последствием в №40–41.
void AppraisalRuns(const fs::path& Root)
{
    namespace S=PosadkaAppraisal;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"appraisal39").string();
    assert(fs::create_directories(Root/"appraisal39"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    std::ofstream Csv(Root/"appraisal-runs.csv");
    Csv<<"hz,clue,offer,pick,proof,method,pressed_frame,misses,step,slot,ready_frames,options40,extra41\n";
    int Trials=0,Bad=0,Calls=0,Proofs=0,Extra=0;
    for (int Clue:{1,2,3}) for (int Offer=1;Offer<=(Clue==3 ? 3:2);++Offer)
    {
        const auto B=AppraisalReview::Book(Clue,Offer);
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        // В слоте нельзя миновать выбор об оттиске, переносить решение
        // в другую главу или включать звонок Касперу без сцены с чаем.
        for (const auto& Entry:std::vector<std::string>{"W39/","W39/1/","W39/10/","W39/00/"+Original,
             "W39/40/"+Original,"W39/11/"+Original,"W39/34/"+Original,"W39/20-"+Original,
             "W39/20/"+Prev.Encode(),"W39/21/"+Next.Encode(),"W39/10/W39/10/"+Original,
             "W39/10/"+Original+".","W39/23/"+(Clue==1 ? Prev.Encode():Original)})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.AppraisalOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=(Clue==1 ? 3:2);++Pick) for (bool Proof:{false,true})
            for (int Method:{0,1,2}) for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Appraisal;
            auto& Book=M.Chapters.Book;
            auto& Order=M.AppraisalOrder;
            const int Step=Proof ? 2:3;
            const auto Checkpoint="W39/10/"+Original;
            const auto Choice=std::string("W39/")+char('0'+Step);
            const auto AlarmSlot=Choice+"0/"+Original;
            const auto Slot=Choice+char('0'+Pick)+"/"+Original;
            const auto Select=Pick==1 ? K::One:Pick==2 ? K::Two:K::Three;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
            const auto Last=[&](Cue Sound){assert(!M.AppraisalCues.empty() && M.AppraisalCues.back()==Sound);};
            const auto Until=[&](P Expected)
            {
                for (int I=0;I<Hz*5 && V.Now!=Expected;++I) Key(K::None);
                assert(V.Now==Expected && V.Active() && Book.Page==39 && M.Story.Lead==Hero::Tsarev);
            };
            const auto Resume=[&](const std::string& Disk,P Expected,K Exit)
            {
                Key(Exit);
                assert(!V.Active() && M.AppraisalCues.empty() && Read()==Disk);
                Order={};M.BeginChapters();
                assert(Order.Active() && !M.MarketOrder.Active() && Book.Encode()==Original);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==Expected && !V.T && Read()==Disk);
                assert(V.Step==Order.Step && V.Pick==Order.Pick && V.Offer==Offer && V.Tea==(Clue==1));
            };
            const auto Bay=S::Road::Bay;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            M.Story.Lead=Hero::Utyug;
            Key(K::E);assert(!V.Active() && !M.ChapterRole());
            M.Steady=false;Key(K::Tab);M.Steady=true;assert(M.Story.Lead==Hero::Utyug);
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bAppraisalMissing);
            // Пропуск постановки в журнале не может дать оттиск.
            Key(K::I);assert(M.Chapters.Open);
            Key(Select);assert(Book.Page==40 && Book.Choice[39]==Pick && !Book.ScaleMark);
            Key(K::BackSpace);assert(Book.Page==39 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Shop && !M.bAppraisalMissing && V.Tea==(Clue==1) && V.Offer==Offer);
            Last(Cue::Shop);Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
            Until(P::Lower);Last(Cue::Lower);
            Until(P::Weigh);Last(Cue::Weigh);
            const int First=2*Hz,End=32*Hz/10;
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
                assert(V.Now==P::Miss && V.Speaker()==S::Voice::Utug && Read()==Original);
                Last(Cue::Miss);
                Key(Method==1 ? K::E:K::Two);
                assert(V.Now==P::Weigh && !V.T && V.Assist==(Method==2));Last(Cue::Weigh);
            }
            const int Frame=Method==0 ? First:Method==1 ? End-1:8*Hz;
            Wait(Frame);assert(V.Window());
            const int Pressed=int(std::lround(V.T*Hz));
            const int Misses=int(std::count(M.AppraisalCues.begin(),M.AppraisalCues.end(),Cue::Miss));
            assert(Pressed==Frame && Misses==int(Method!=0));
            Key(K::E);assert(V.Now==P::Check && Order.Step==1 && Read()==Checkpoint);
            Resume(Checkpoint,P::Check,K::BackSpace);
            assert(M.AppraisalCues.empty());
            Key(K::Three);assert(V.Now==P::Check && Read()==Checkpoint);
            if (Proof)
            {
                Key(K::One);assert(V.Now==P::Stamp);Last(Cue::Stamp);
                Wait(24*Hz/10-1);assert(Order.Step==1 && Read()==Checkpoint);
                Resume(Checkpoint,P::Check,K::M);
                Key(K::One);Until(P::Alarm);
            }
            else Key(K::Two);
            assert(V.Now==P::Alarm && V.Speaker()==S::Voice::Owner && Order.Step==Step);
            Last(Cue::Alarm);assert(!Book.ScaleMark && Read()==AlarmSlot);
            Resume(AlarmSlot,P::Alarm,K::BackSpace);
            Last(Cue::Alarm);Until(P::Lift);Last(Cue::Lift);
            assert(V.Speaker()==S::Voice::Utug);
            Until(P::Choose);
            if (Clue!=1) {Key(K::Three);assert(V.Now==P::Choose && !Order.Pick && Read()==AlarmSlot);}
            Key(Select);
            const Cue Sound=Pick==1 ? Cue::Listen:Pick==2 ? Cue::Door:Cue::Phone;
            assert(V.Now==P::Answer && Read()==Slot && Slot.size()<=128);Last(Sound);
            Resume(Slot,P::Answer,K::M);Last(Sound);
            // R внутри сцены стирает временное решение и оттиск.
            // Вне сцены отдельный сброс с Backspace возвращает чистый журнал.
            APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
            if (Method==0)
            {
                Copy.Key(K::E,Hz);assert(Copy.Motel.Appraisal.Now==P::Answer);
                Copy.Key(K::R,Hz);assert(Copy.Motel.Appraisal.Now==P::Shop && !Copy.AppraisalOrder.Active());
                assert(Copy.AppraisalCues.size()==1 && Copy.AppraisalCues.front()==Cue::Shop);
            }
            else Copy.Key(K::BackSpace,Hz);
            assert(Read()==Original);
            Store(Slot);
            const auto Finish=[&]()
            {
                const std::string_view Question=V.Line();
                if (Pick==1 && Clue==2) assert(Question.find("чеке")!=Question.npos);
                if (Pick==1 && Offer==3) assert(Question.find("открывали")!=Question.npos);
                if (Pick==3) assert(Question.find("Термос")!=Question.npos);
                const auto Phones=[&](){return std::count(M.AppraisalCues.begin(),M.AppraisalCues.end(),Cue::Reply);};
                const auto Before=Phones();
                Until(P::Reply);
                assert(V.Audible()==(Pick==3) && Phones()==Before+int(Pick==3));
                if (Pick==3) Last(Cue::Reply);
                assert(V.Speaker()==(Pick==1 ? S::Voice::Owner:Pick==2 ? S::Voice::Utug:S::Voice::Kasper));
                Until(P::Close);Last(Cue::Close);assert(V.Speaker()==S::Voice::Utug);
                const std::string_view Follow=V.Line();
                assert((Follow.find("3714")!=Follow.npos)==(Proof && Pick==3));
                if (Pick==1 && Clue==2) assert(Follow.find("эфира")!=Follow.npos);
                if (Pick==1 && Offer==3) assert(Follow.find("Скрип")!=Follow.npos);
                Until(P::Review);
            };
            Finish();
            Key(K::One);assert(V.Now==P::Choose && V.Step==Step && !Order.Pick && Read()==AlarmSlot);
            Key(Select);Last(Sound);Finish();
            Key(K::E);assert(!V.Ready() && Book.Page==39 && Read()==Slot);
            for (int I=0;I<Hz && !V.Ready();++I) Key(K::None);
            const int Ready=int(std::lround(V.T*Hz));
            assert(V.Ready() && Ready==(85*Hz+99)/100);
            Key(K::E);assert(!V.Active() && M.AppraisalCues.empty() && Book.Page==40 && Book.Choice[39]==Pick);
            assert(!Order.Active() && Book.ScaleMark==Proof && Read()==Book.Encode());
            assert(M.Story.Lead==Hero::Tsarev && !M.ChapterRole());
            M.BeginChapters();
            assert(Book.ScaleMark==Proof && !M.ChapterRole());
            auto Future=Book;
            const int Choices=Future.OptionsNow().Count();
            assert(Choices==1+int(Offer!=1)+int(Proof));
            if (Proof) assert(std::string_view(Future.OptionsNow().Label(Choices)).find("оттиск")!=std::string_view::npos);
            assert(Future.Record(Choices,true));
            const bool Third=Future.OptionsNow().Count()==3;
            assert(Third==(Clue==2 || Offer!=1 || Proof));
            assert(Future.Record(Third ? 3:1,true));
            S::Reading Check;assert(Check.Decode(Future.Encode()) && Check.Choice==Future.Choice && Check.ScaleMark==Proof);
            assert(Check.Undo() && Check.Undo() && Check.Encode()==Book.Encode());
            assert(Check.Undo() && !Check.ScaleMark && Check.Encode()==Original);
            Csv<<Hz<<','<<Clue<<','<<Offer<<','<<Pick<<','<<Proof<<','<<Method<<','<<Pressed<<','
               <<Misses<<','<<Step<<','<<Slot.size()<<','<<Ready<<','<<Choices<<','<<Third<<'\n';
            ++Trials;Calls+=Pick==3;Proofs+=Proof;Extra+=Third;
        }
    }
    assert(Trials==288 && Bad==91 && Calls==36 && Proofs==144 && Extra==243 && Csv);
    std::printf("AppraisalMode: %d trials, %d rejected, %d calls, %d tracings, %d extra choices at #41\n",
                Trials,Bad,Calls,Proofs,Extra);
}
