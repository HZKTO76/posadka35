// №42. Игровой ввод через TickChapters, настоящий файл журнала, подменены объекты UE.
void LetterRuns(const fs::path& Root)
{
    namespace S=PosadkaMothersYard;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"yard42").string();
    assert(fs::create_directories(Root/"yard42"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"letter-runs.csv");
    Csv<<"hz,plan,show41,joint41,pick,method,lift_frame,pin_frame,lift_frames,pin_frames,"
          "misses,talk_frames,ready_frames,slot,honest,letter\n";
    int Trials=0,Bad=0,Restores=0,Letters=0,Helped=0;
    for (int Plan:{2,3}) for (int Show:{1,2}) for (bool Joint:{false,true})
    {
        auto B=DuetReview::Book(Plan);
        const auto Prev=B.Encode();
        assert(B.Record(Show,true));
        B.JointCall=Joint;
        const auto Original=B.Encode();
        auto Next=B;assert(Next.Record(1,true));
        const int Count=B.OptionsNow().Count();
        assert(B.Page==42 && Count==2+int(Joint));
        for (const auto& Entry:std::vector<std::string>{"Y42/","Y42/20","Y42/00/"+Original,
            "Y42/30/"+Original,"Y42/11/"+Original,"Y42/21-"+Original,"Y42/20/"+Prev,
            "Y42/20/"+Next.Encode(),"Y42/20/Y42/10/"+Original,"Y42/20/"+Original+".",
            std::string("Y42/2")+char('1'+Count)+"/"+Original})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.LetterOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int Pick=1;Pick<=Count;++Pick) for (int Method:{0,1,2}) for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Visit;
            auto& Book=M.Chapters.Book;
            auto& Order=M.LetterOrder;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int N){assert(N>=0);for (int I=0;I<N;++I) Key(K::None);};
            const auto Frame=[&](){return int(std::lround(V.T*Hz));};
            const auto Last=[&](Cue Sound){assert(!M.LetterCues.empty() && M.LetterCues.back()==Sound);};
            const auto Slot=[&](int Done,int Answer)
            {
                return std::string("Y42/")+char('0'+Done)+char('0'+Answer)+"/"+Original;
            };
            const auto Resume=[&](int Done,int Answer,P Expected,K Exit)
            {
                const auto Disk=Slot(Done,Answer);
                assert(Order.Done==Done && Order.Pick==Answer);
                Key(Exit);
                assert(!V.Active() && M.LetterCues.empty() && Read()==Disk);
                Order={};M.BeginChapters();
                assert(Order.Active() && !M.DuetOrder.Active() && Book.Encode()==Original);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==Expected && !V.T && Read()==Disk);
                assert(V.Progress()==Order && !V.Assist && !V.Hit && V.Joint==Joint && V.Foyer==(Show==1));
                assert(V.Done==Done && V.Pick==Answer && V.Methods==Count && M.Story.Lead==Hero::Utyug);
                ++Restores;
            };
            const auto Bay=S::Road::Yard;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            assert(!M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
            Key(K::E);assert(!V.Active());
            M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bLetterMissing);
            Key(K::I);assert(M.Chapters.Open);
            if (!Joint) {Key(K::Three);assert(Book.Page==42);}
            Key(Digit(Pick));assert(Book.Page==43 && Book.Choice[42]==Pick);
            Key(K::BackSpace);assert(Book.Page==42 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Arrival && !M.bLetterMissing);Last(Cue::Arrival);
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug);
            Wait(4*Hz-1);
            int Hits[2]{},Times[2]{},Misses=0;
            for (int I=0;I<2;++I)
            {
                const P Fix=I ? P::Pin:P::Lift;
                const Cue Sound=I ? Cue::Pin:Cue::Lift;
                const int Beat=(I ? 21:15)*Hz/10;
                const int First=Beat-Hz/4,After=Beat+(35*Hz+99)/100;
                assert(V.Now==Fix && !V.T && !V.Assist && V.Done==I);Last(Sound);
                if (Method)
                {
                    if (Method==1) {Wait(After-1);assert(V.Window());Wait(1);}
                    else {Wait(First-1);assert(!V.Window());Key(K::E);}
                    assert(V.Now==P::Miss && V.Done==I && !V.Hit);Last(Cue::Miss);
                    assert(Read()==(I ? Slot(1,0):Original));
                    ++Misses;
                    Key(Method==1 ? K::E:K::Two);
                    Wait(24*Hz/10-2);
                    assert(V.Now==P::Miss && V.Progress()==Order);Last(Cue::Miss);
                    Wait(1);
                    assert(V.Now==Fix && !V.T && V.Assist==(Method==2));Last(Sound);
                }
                const int Tap=Method==0 ? First:Method==1 ? After-1:15*Hz;
                Wait(Tap);Hits[I]=Frame();
                assert(V.Window() && Hits[I]==Tap && Order.Done==I);
                Key(K::E);assert(V.Hit && !V.Window() && V.Done==I);
                Times[I]=Method==2 ? Tap+(3*Hz+3)/4:Beat+11*Hz/10;
                Wait(Times[I]-Frame()-1);
                assert(V.Now==Fix && Order.Done==I);
                Key(K::E);assert(V.Done==I+1 && !V.T && !V.Hit && Read()==Slot(I+1,0));
                if (!I) Resume(1,0,P::Pin,K::BackSpace);
            }
            assert(Misses==(Method ? 2:0));Helped+=Method==2;
            assert(V.Now==P::Open);Last(Cue::Open);
            M.Camera=false;Key(K::None);M.Camera=true;
            assert(!V.Active() && Order.Done==2 && M.LetterCues.empty());
            Key(K::E);assert(V.Now==P::Open);
            Wait(Hz);Resume(2,0,P::Open,K::M);
            Wait(32*Hz/10);assert(V.Now==P::Ask);Last(Cue::Ask);
            Wait(36*Hz/10-1);Key(Digit(Pick));
            assert(V.Now==P::Choose && !V.Pick && M.LetterCues.empty());
            if (!Joint) {Key(K::Three);assert(!V.Pick && V.Now==P::Choose);}
            Key(Digit(Pick));assert(V.Now==P::Talk && Order.Pick==Pick && Book.Page==42);
            Last(Pick==3 ? Cue::Read:Pick==2 ? Cue::Shift:Cue::Truth);
            Wait(Hz);Resume(2,Pick,P::Talk,K::I);
            const int Talk=(Pick==3 ? 8:6)*Hz;
            Wait(Talk-1);assert(V.Now==P::Talk && V.Part()==(Pick==3 ? 3:2));
            Wait(1);assert(V.Now==P::Key);Last(Cue::Key);
            Wait(4*Hz);assert(V.Now==P::Leave);Last(Cue::Leave);
            Wait(32*Hz/10);assert(V.Now==P::Review && M.LetterCues.empty());
            Key(K::One);assert(V.Now==P::Choose && !Order.Pick && Read()==Slot(2,0));
            Key(Digit(Pick));Key(K::BackSpace);
            const auto Saved=Read();assert(Saved==Slot(2,Pick));
            APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
            assert(Copy.LetterOrder.Pick==Pick && !Copy.ChapterRole());
            if (Show==1)
            {
                Copy.Key(K::E,Hz);assert(!Copy.Motel.Visit.Active());
                Copy.Key(K::Tab,Hz);Copy.Key(K::E,Hz);assert(Copy.Motel.Visit.Now==P::Talk);
                Copy.Key(K::R,Hz);assert(Copy.Motel.Visit.Now==P::Arrival && !Copy.LetterOrder.Active());
            }
            else Copy.Key(K::BackSpace,Hz);
            assert(Read()==Original);Store(Saved);
            Key(K::E);Wait(Talk+72*Hz/10);
            assert(V.Now==P::Review && !V.T);
            Key(K::E);assert(!V.Ready() && Book.Page==42 && Read()==Saved);
            Wait(8*Hz/10-1);const int Ready=Frame();
            assert(V.Ready() && Ready==8*Hz/10);
            Key(K::E);assert(!V.Active() && M.LetterCues.empty() && !Order.Active());
            assert(Book.Page==43 && Book.Choice[42]==Pick && Book.HonestWithMom()==(Pick!=2));
            assert(Book.JointCall==Joint && Book.MaskedVoices==B.MaskedVoices && Read()==Book.Encode());
            const auto Answered=Read();
            Key(K::I);assert(M.Chapters.Open && !M.ChapterRole());
            Key(K::Enter);assert(Book.Page==43);
            Key(K::I);assert(M.PassKey() && M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
            Key(K::I);Key(K::Enter);assert(Book.Page==44);
            Key(K::BackSpace);assert(Book.Page==43 && Read()==Answered);
            Key(K::BackSpace);assert(Book.Page==42 && Book.JointCall==Joint && Read()==Original);
            Key(K::BackSpace);assert(Book.Page==41 && !Book.JointCall && Read()==Prev);
            Csv<<Hz<<','<<Plan<<','<<Show<<','<<Joint<<','<<Pick<<','<<Method<<','<<Hits[0]<<','<<Hits[1]
               <<','<<Times[0]<<','<<Times[1]<<','<<Misses<<','<<Talk<<','<<Ready<<','<<Saved.size()
               <<','<<(Pick!=2)<<','<<(Pick==3)<<'\n';
            ++Trials;Letters+=Pick==3;
        }
    }
    assert(Trials==180 && Bad==88 && Restores==3*Trials && Letters==36 && Helped==60 && Csv);
    std::printf("LetterMode: %d trials, %d rejected, %d resumes, %d assisted, %d letters\n",
                Trials,Bad,Restores,Helped,Letters);
}
