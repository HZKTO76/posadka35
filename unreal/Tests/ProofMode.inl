// №40. Два друга у пульта. Реальные обработчики ввода и файл ChapterReading.p35story.
void ProofRuns(const fs::path& Root)
{
    namespace S=PosadkaProof;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"proof40").string();
    assert(fs::create_directories(Root/"proof40"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"proof-runs.csv");
    Csv<<"hz,clue,offer,shop,mark,pick,edit,method,sequence,pressed_frame,misses,slot,ready_frames,extra41\n";
    int Trials=0,Bad=0,Extra=0,Restores=0;
    for (int Clue:{1,2,3}) for (int Offer=1;Offer<=(Clue==3 ? 3:2);++Offer)
        for (int Shop=1;Shop<=(Clue==1 ? 3:2);++Shop) for (bool Mark:{false,true})
    {
        const auto B=ProofReview::Book(Clue,Offer,Shop,Mark);
        const auto Original=B.Encode();
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        const int Count=B.OptionsNow().Count();
        assert(Count==1+int(Offer!=1)+int(Mark));
        for (const auto& Entry:std::vector<std::string>{"D40/","D40/1000","D40/0000/"+Original,
             "D40/8000/"+Original,"D40/6100/"+Original,"D40/7300/"+Original,"D40/7202/"+Original,
             "D40/7110/"+Original,"D40/7213/"+Original,"D40/7211-"+Original,
             "D40/7200/"+Prev.Encode(),"D40/7211/"+Next.Encode(),"D40/1000/D40/1000/"+Original,
             "D40/1000/"+Original+".",std::string("D40/72")+char('1'+Count)+"1/"+Original})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.ProofOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=Count;++Pick) for (int Edit:{1,2})
            for (int Method:{0,1,2}) for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Proof;
            auto& Book=M.Chapters.Book;
            auto& Order=M.ProofOrder;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int N){for (int I=0;I<N;++I) Key(K::None);};
            const auto Last=[&](Cue Sound){assert(!M.ProofCues.empty() && M.ProofCues.back()==Sound);};
            const auto Until=[&](P Expected)
            {
                for (int I=0;I<Hz*5 && V.Now!=Expected;++I) Key(K::None);
                assert(V.Now==Expected && V.Active() && Book.Page==40 && M.Story.Lead==Hero::Utyug);
            };
            const auto Resume=[&](const std::string& Prefix,P Expected,K Exit)
            {
                const auto Disk="D40/"+Prefix+"/"+Original;
                Key(Exit);
                assert(!V.Active() && M.ProofCues.empty() && Read()==Disk);
                Order={};M.BeginChapters();
                assert(Order.Active() && !M.AppraisalOrder.Active() && Book.Encode()==Original);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==Expected && !V.T && Read()==Disk);
                assert(V.Progress()==Order && V.Source==Offer && V.Shop==Shop && V.Mark==Mark);
                ++Restores;
            };
            const auto Bay=S::Road::Bay;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            M.Story.Lead=Hero::Tsarev;
            Key(K::E);assert(!V.Active() && !M.ChapterRole());
            M.Steady=false;Key(K::Tab);M.Steady=true;assert(M.Story.Lead==Hero::Tsarev);
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bProofMissing);
            Key(K::I);assert(M.Chapters.Open);
            Key(Count==1 ? K::Enter:Digit(Pick));assert(Book.Page==41 && Book.Choice[40]==Pick && !Book.MaskedVoices);
            Key(K::BackSpace);assert(Book.Page==40 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Hall && !M.bProofMissing);Last(Cue::Hall);
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
            Until(P::Deck);
            int Mask=0,Seq=0;
            for (int J=0;J<3;++J)
            {
                Key(K::E);assert(V.Now==P::Deck);
                const int Clip=1+(Method+(Edit==1 ? J:3-J))%3;
                Seq=Seq*10+Clip;
                Key(Digit(Clip));Last(Clip==1 ? Cue::First:Clip==2 ? Cue::Second:Cue::Third);
                Wait(32*Hz/10-1);
                assert(V.Now==P::Play && V.Clip==Clip && V.Heard==Mask && Order.Heard==Mask);
                if (J==1)
                {
                    Resume(std::to_string(Mask)+"000",P::Deck,K::M);
                    Key(Digit(Clip));Wait(32*Hz/10-1);
                }
                Mask|=1<<(Clip-1);
                Wait(1);assert(V.Now==P::Deck && V.Heard==Mask && V.Has(Clip) && Order.Heard==Mask);
            }
            Resume("7000",P::Deck,K::BackSpace);
            Key(K::E);assert(V.Now==P::Quiz);Key(K::E);assert(V.Now==P::Deck);
            Key(K::E);Key(Digit(Shop%3+1));assert(V.Now==P::Wrong);Last(Cue::Retry);
            Until(P::Deck);Key(K::Two);Until(P::Deck);assert(V.Heard==7);
            Key(K::E);Key(Digit(Shop));assert(V.Now==P::Sync);Last(Cue::Ask);
            Resume("7100",P::Sync,K::M);Last(Cue::Ask);
            const int First=14*Hz/10,End=22*Hz/10;
            if (Method==1) {Wait(End-1);assert(V.Window());Wait(1);}
            if (Method==2) {Wait(First-1);assert(!V.Window());Key(K::E);}
            if (Method)
            {
                assert(V.Now==P::Retry && V.Step==1);Last(Cue::Retry);
                Key(Method==1 ? K::E:K::Two);
                assert(V.Now==P::Sync && !V.T && V.Assist==(Method==2));Last(Cue::Ask);
            }
            const int Frame=Method==0 ? First:Method==1 ? End-1:8*Hz;
            Wait(Frame);assert(V.Window() && int(std::lround(V.T*Hz))==Frame);
            const int Misses=int(std::count(M.ProofCues.begin(),M.ProofCues.end(),Cue::Retry));
            assert(Misses==int(Method!=0));
            Key(K::E);assert(V.Now==P::Lock && Order.Step==2);Last(Cue::Lock);
            Until(P::Choose);Resume("7200",P::Choose,K::BackSpace);
            if (Count<3) {Key(K::Three);assert(V.Now==P::Choose && !Order.Pick);}
            const auto Partial=std::string("72")+char('0'+Pick);
            Key(Digit(Pick));assert(V.Now==P::Show && V.Pick==Pick);Last(V.Sound());
            Resume(Partial+"0",P::Show,K::M);
            Until(P::Consent);Key(K::E);assert(V.Now==P::Choose && !Order.Pick);
            const auto Decide=[&]()
            {
                Key(Digit(Pick));Until(P::Consent);Key(Digit(Edit));
                assert(V.Now==P::Close && V.Edit==Edit && !Book.MaskedVoices);Last(Cue::Close);
            };
            // Перед эфиром можно перемонтировать голоса, сохранив сведение и улику.
            const auto Preview=[&](int Voices)
            {
                assert(V.Now==P::Review && Order.Pick==Pick && Order.Edit==Voices);
                auto Projected=Book;
                assert(Projected.Record(Pick,true));
                Projected.MaskedVoices=Voices==2;
                const auto* ExtraAct=V.ExtraAtClub(Book);
                assert(bool(ExtraAct)==(Clue==2 || Pick>1 || Voices==2));
                if (ExtraAct) assert(std::string_view(ExtraAct)==Projected.OptionsNow().C);
                assert(Book.Encode()==Original && !Book.MaskedVoices);
                assert(Read()=="D40/"+Partial+char('0'+Voices)+"/"+Original);
            };
            Decide();Until(P::Review);Preview(Edit);
            Key(K::Two);
            assert(V.Now==P::Consent && !V.ExtraAtClub(Book) && Order.Pick==Pick && !Order.Edit);
            assert(Order.Heard==7 && Order.Step==2 && Read()=="D40/"+Partial+"0/"+Original);
            Key(Digit(3-Edit));assert(V.Now==P::Close);Last(Cue::Close);
            Until(P::Review);Preview(3-Edit);Key(K::One);
            assert(V.Now==P::Choose && Order.Step==2 && !Order.Pick && !Order.Edit);
            Decide();Resume(Partial+char('0'+Edit),P::Close,K::BackSpace);
            const auto Slot=Read();
            APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
            if (Method==0)
            {
                assert(Copy.Story.Lead==Hero::Tsarev && Copy.ProofOrder.Edit==Edit);
                Copy.Key(K::Tab,Hz);assert(Copy.Story.Lead==Hero::Utyug);
                Copy.Key(K::E,Hz);assert(Copy.Motel.Proof.Now==P::Close);
                Copy.Key(K::R,Hz);assert(Copy.Motel.Proof.Now==P::Hall && !Copy.ProofOrder.Active());
                assert(Copy.ProofCues.size()==1 && Copy.ProofCues.front()==Cue::Hall);
            }
            else Copy.Key(K::BackSpace,Hz);
            assert(Read()==Original);Store(Slot);
            Until(P::Review);Preview(Edit);
            Key(K::E);assert(!V.Ready() && Book.Page==40 && Read()==Slot);
            Wait(8*Hz/10-1);
            const int Ready=int(std::lround(V.T*Hz));
            assert(V.Ready() && Ready==8*Hz/10);
            Key(K::E);assert(!V.Active() && M.ProofCues.empty() && Book.Page==41 && Book.Choice[40]==Pick);
            assert(!Order.Active() && Book.ScaleMark==Mark && Read()==Book.Encode() && Book.MaskedVoices==(Edit==2));
            assert(M.Story.Lead==Hero::Utyug);
            M.BeginChapters();
            const bool Third=Book.OptionsNow().Count()==3;
            assert(Third==(Clue==2 || Pick>1 || Edit==2));
            assert(Book.ScaleMark==Mark && Book.MaskedVoices==(Edit==2));
            auto Future=Book;assert(Future.Record(Third ? 3:1,true));
            S::Reading Check;assert(Check.Decode(Future.Encode()) && Check.MaskedVoices==(Edit==2));
            assert(Check.Undo() && Check.Encode()==Book.Encode());
            assert(Check.Undo() && !Check.MaskedVoices && Check.Encode()==Original);
            Csv<<Hz<<','<<Clue<<','<<Offer<<','<<Shop<<','<<Mark<<','<<Pick<<','<<Edit<<','<<Method<<','
               <<Seq<<','<<Frame<<','<<Misses<<','<<Slot.size()<<','<<Ready<<','<<Third<<'\n';
            ++Trials;Extra+=Third;
        }
    }
    assert(Trials==1188 && Bad==480 && Restores==6*Trials && Csv);
    std::printf("ProofMode: %d trials, %d rejected, %d resumes, %d extra choices at #41\n",
                Trials,Bad,Restores,Extra);
}
