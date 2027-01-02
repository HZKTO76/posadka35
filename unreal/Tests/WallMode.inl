// №43. Реальный журнал и клавиши TickChapters с подменой объектов UE.
void WallRuns(const fs::path& Root)
{
    namespace S=PosadkaWall;
    using P=S::Phase;
    using Cue=S::Event;
    FPaths::Root=(Root/"wall43").string();
    assert(fs::create_directories(Root/"wall43"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"wall-runs.csv");
    Csv<<"hz,fire34,joint41,mother42,first_channel,copy,method,wall_frame,pipe_frame,difference_frame,"
          "wall_frames,pipe_frames,difference_frames,misses,voices_frames,ready_frames,slot,short_copy\n";
    int Trials=0,Bad=0,Restores=0,Edits=0,Helped=0;
    for (int Home:{1,3}) for (int Mother:{1,2,3})
    {
        S::Reading B;
        while (B.Page<42)
        {
            const int N=B.Page;
            assert(B.Record(N==34 ? Home:N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
                N==12 || N==18 || N==22 || N==41 ? 2:1,true));
        }
        B.MaskedVoices=Home==3;
        B.JointCall=Mother!=2;
        const auto Prev=B.Encode();
        assert(B.Record(Mother,true) && B.Page==43 && !B.ShortCut);
        const auto Original=B.Encode();
        auto Next=B;assert(Next.Record(1,true));
        for (const auto& Entry:std::vector<std::string>{"X43/","X43/10","X43/00/"+Original,
            "X43/11/"+Original,"X43/22/"+Original,"X43/31/"+Original,"X43/40/"+Original,
            "X43/50/"+Original,"X43/60/"+Original,"X43/73/"+Original,"X43/70-"+Original,
            "X43/70/"+Prev,"X43/70/"+Next.Encode(),"X43/70/X43/10/"+Original,
            "X43/71/"+Original+".","X43/70/Y42/21/"+Prev})
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.WallOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        }
        for (int First:{1,2}) for (int Pick:{1,2}) for (int Method:{0,1,2}) for (int Hz:{30,60,120})
        {
            Store(Original);
            APosadkaMode M;M.BeginChapters();
            auto& V=M.Motel.Dub;
            auto& Book=M.Chapters.Book;
            auto& Order=M.WallOrder;
            const auto Key=[&](K Input){M.Key(Input,Hz);};
            const auto Wait=[&](int N){assert(N>=0);for (int I=0;I<N;++I) Key(K::None);};
            const auto Frame=[&](){return int(std::lround(V.T*Hz));};
            const auto Last=[&](Cue Sound){assert(!M.WallCues.empty() && M.WallCues.back()==Sound);};
            const auto Slot=[&](int Mask,int Answer)
            {
                return std::string("X43/")+char('0'+Mask)+char('0'+Answer)+"/"+Original;
            };
            const auto Resume=[&](int Mask,int Answer,P Expected,K Exit)
            {
                const auto Disk=Slot(Mask,Answer);
                assert(Order.Mask==Mask && Order.Pick==Answer && Read()==Disk);
                Key(Exit);
                assert(!V.Active() && M.WallCues.empty() && Read()==Disk);
                Order={};M.BeginChapters();
                assert(Order.Active() && !M.LetterOrder.Active() && Book.Encode()==Original);
                Key(K::I);assert(!M.Chapters.Open);
                Key(K::E);assert(V.Now==Expected && !V.T && Read()==Disk);
                assert(V.Progress()==Order && !V.Assist && !V.Hit && !V.Channel);
                assert(V.Read==(Mother==3) && V.Fire==(Home==3) && V.Truth==(Mother!=2));
                assert(V.Mask==Mask && V.Pick==Answer && M.Story.Lead==Hero::Tsarev);
                ++Restores;
            };
            const auto Bay=S::Road::Yard;
            M.Auto.At={100.*Bay.X,100.*Bay.Y,0.};
            assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && !M.ChapterRole());
            Key(K::E);assert(!V.Active());
            M.Steady=false;Key(K::Tab);assert(!M.ChapterRole());M.Steady=true;
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
            M.Auto.At.X+=(S::Road::Radius+.01)*100.;Key(K::E);assert(!V.Active());
            M.Auto.At.X-=2.;M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
            M.Walker=true;Key(K::E);M.Walker=false;assert(!V.Active());
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;assert(!V.Active());
            M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bWallMissing);
            Key(K::I);assert(M.Chapters.Open);
            Key(K::Two);assert(Book.Page==43);
            Key(K::Enter);assert(Book.Page==44 && !Book.ShortCut && Read()==Next.Encode());
            Key(K::BackSpace);assert(Book.Page==43 && Read()==Original && !Order.Active());
            Key(K::I);assert(!M.Chapters.Open);
            Key(K::E);assert(V.Now==P::Arrival && !M.bWallMissing);Last(Cue::Arrival);
            Key(K::Tab);assert(M.Story.Lead==Hero::Tsarev);
            Wait(4*Hz-1);
            int Hits[3]{},Times[3]{},Misses=0,Mask=0;
            for (int Channel:{First,3-First,3})
            {
                const auto Sound=Channel==3 ? Cue::Difference:Channel==2 ? Cue::Pipe:Cue::Wall;
                const int Beat=(Channel==3 ? 31:21)*Hz/10;
                const int Start=Beat-Hz/5,After=Beat+3*Hz/10;
                assert(V.Now==P::Select && V.Mask==Mask && M.WallCues.empty());
                if (Channel!=3) {Key(K::Three);assert(V.Now==P::Select && V.Mask==Mask);}
                Key(Digit(Channel));
                assert(V.Now==P::Listen && !V.T && !V.Assist && V.Channel==Channel);Last(Sound);
                if (!Mask)
                {
                    // Досрочный выход из прослушивания не выдаёт никакой метки.
                    Key(K::E);Last(Cue::Miss);
                    Key(K::One);Wait(2*Hz-2);assert(V.Now==P::Miss);Last(Cue::Miss);
                    Wait(1);assert(V.Now==P::Select && M.WallCues.empty() && Read()==Original);
                    Key(Digit(Channel));Last(Sound);
                }
                if (Method)
                {
                    if (Method==1) {Wait(After-1);assert(V.Window());Wait(1);}
                    else {Wait(Start-1);assert(!V.Window());Key(K::E);}
                    assert(V.Now==P::Miss && V.Mask==Mask && !V.Hit);Last(Cue::Miss);
                    assert(Read()==(Mask ? Slot(Mask,0):Original));
                    ++Misses;
                    Key(Method==1 ? K::E:K::Two);
                    Wait(2*Hz-2);assert(V.Now==P::Miss);Last(Cue::Miss);
                    Wait(1);
                    assert(V.Now==P::Listen && !V.T && V.Assist==(Method==2));Last(Sound);
                }
                const int Tap=Method==0 ? Start:Method==1 ? After-1:15*Hz;
                Wait(Tap);Hits[Channel-1]=Frame();
                assert(V.Window() && Frame()==Tap && Order.Mask==Mask);
                Key(K::E);assert(V.Hit && !V.Window() && V.Mask==Mask);
                const int Total=Method==2 ? Tap+(3*Hz+3)/4:5*Hz;
                Times[Channel-1]=Total;
                Wait(Total-Frame()-1);
                assert(V.Listening() && Order.Mask==Mask && !V.Marked(Channel));
                Mask|=1<<(Channel-1);
                Key(K::E);assert(V.Marked(Channel) && V.Mask==Mask && !V.T && !V.Hit && Read()==Slot(Mask,0));
                if (Channel!=3) Resume(Mask,0,P::Select,Mask==3 ? K::M:K::BackSpace);
            }
            assert(Misses==(Method ? 3:0));Helped+=Method==2;
            assert(V.Now==P::Voices && V.Mask==7);Last(Cue::Voices);
            M.Camera=false;Key(K::None);M.Camera=true;
            assert(!V.Active() && Order.Mask==7 && M.WallCues.empty());
            Key(K::E);assert(V.Now==P::Voices);
            Wait(Hz);Resume(7,0,P::Voices,K::I);
            for (auto Actor:{S::Voice::Viper,S::Voice::Dyusha,S::Voice::Tsarev,S::Voice::Utug})
            {
                assert(V.Speaker()==Actor);
                Wait(2*Hz-1);Key(Digit(Pick));
            }
            assert(V.Now==P::Choose && !V.Pick && M.WallCues.empty());
            Key(K::Three);assert(V.Now==P::Voices && !V.T && !Order.Pick);Last(Cue::Voices);
            Wait(8*Hz);assert(V.Now==P::Choose);
            Key(Digit(3-Pick));assert(V.Now==P::Copy && Order.Pick==3-Pick && Book.Page==43);
            Last(Pick==2 ? Cue::Full:Cue::Edit);
            Wait(4*Hz);assert(V.Now==P::Walk);Last(Cue::Walk);
            Wait(32*Hz/10);assert(V.Now==P::Review && M.WallCues.empty());
            const auto Pending=Read();
            Key(K::Two);assert(V.Now==P::Preview && V.Speaker()==S::Voice::Viper);
            Last(Pick==2 ? Cue::Full:Cue::Edit);
            Wait(2*Hz);assert(V.Speaker()==(Pick==2 ? S::Voice::Dyusha:S::Voice::None));
            Key(K::E);Wait(2*Hz-1);assert(V.Now==P::Review && !V.Ready() && M.WallCues.empty());
            assert(Read()==Pending && Book.Page==43 && !Book.ShortCut);
            Key(K::One);assert(V.Now==P::Choose && !Order.Pick && Read()==Slot(7,0));
            Key(Digit(Pick));Last(Pick==1 ? Cue::Full:Cue::Edit);
            Wait(Hz);Resume(7,Pick,P::Copy,K::BackSpace);
            Key(K::BackSpace);
            const auto Saved=Read();assert(Saved==Slot(7,Pick));
            APosadkaMode Copy;Copy.BeginChapters();Copy.Auto.At=M.Auto.At;
            assert(Copy.WallOrder.Pick==Pick && Copy.ChapterRole());
            if (First==1)
            {
                Copy.Key(K::E,Hz);assert(Copy.Motel.Dub.Now==P::Copy);
                Copy.Key(K::R,Hz);assert(Copy.Motel.Dub.Now==P::Arrival && !Copy.WallOrder.Active());
            }
            else Copy.Key(K::BackSpace,Hz);
            assert(Read()==Original);Store(Saved);
            Key(K::E);Wait(72*Hz/10);
            assert(V.Now==P::Review && !V.T && !Book.ShortCut);
            Key(K::E);assert(!V.Ready() && Book.Page==43 && Read()==Saved);
            Wait(8*Hz/10-1);const int Ready=Frame();
            assert(V.Ready() && Ready==8*Hz/10);
            Key(K::E);assert(!V.Active() && M.WallCues.empty() && !Order.Active());
            assert(Book.Page==44 && Book.First(43) && Book.ShortCut==(Pick==2));
            assert(Book.JointCall==B.JointCall && Book.MaskedVoices==B.MaskedVoices && Read()==Book.Encode());
            const auto Answered=Read();
            assert(Answered[Answered.size()-2]==(Pick==2 ? 'G':'1'));
            Key(K::I);assert(M.Chapters.Open && !M.ChapterRole());
            Key(K::One);assert(Book.Page==44);
            Key(K::I);assert(M.PassKey() && M.ChapterRole() && M.Story.Lead==Hero::Utyug);
            Key(K::I);
            const auto Preview=[&](int Page)
            {
                const auto Before=Read();
                M.User.Chord=K::One;Key(K::E);M.User.Chord=K::None;
                assert(M.Chapters.Tape<0. && M.WallCues.empty() && Read()==Before);
                Key(K::E);Last(Pick==2 ? Cue::Edit:Cue::Full);
                assert(!M.Chapters.Tape);
                Wait(2*Hz);
                M.User.Chord=K::One;Key(K::E);M.User.Chord=K::None;
                assert(M.Chapters.Tape>=2. && M.Chapters.Tape<2.1 && Read()==Before);
                Wait(2*Hz-1);assert(M.Chapters.Tape<0. && M.WallCues.empty());
                Key(K::E);Key(K::I);
                assert(M.WallCues.empty() && !M.Chapters.Open && Read()==Before);
                Key(K::I);Key(K::E);assert(Book.Page==Page && M.Chapters.Tape==0.);
            };
            Preview(44);
            Key(K::One);assert(Book.Page==45 && Book.ShortCut==(Pick==2) && M.WallCues.empty());
            Key(K::One);assert(Book.Page==46 && !M.ChapterRole());
            Key(K::E);assert(M.WallCues.empty());
            Key(K::I);assert(M.PassKey() && M.ChapterRole());Key(K::I);
            Preview(46);
            Key(K::Three);
            if (Pick==1) {assert(Book.Page==46);Key(K::Two);}
            assert(Book.Page==47 && M.WallCues.empty() && Book.Extra(46)==(Pick==2));
            Key(K::BackSpace);Key(K::BackSpace);
            assert(Book.Page==45 && Book.ShortCut==(Pick==2));
            Key(K::BackSpace);assert(Book.Page==44 && Read()==Answered);
            Key(K::BackSpace);assert(Book.Page==43 && !Book.ShortCut && Read()==Original);
            Key(K::BackSpace);assert(Book.Page==42 && Book.JointCall==B.JointCall && Read()==Prev);
            Csv<<Hz<<','<<(Home==3)<<','<<B.JointCall<<','<<Mother<<','<<First<<','<<Pick<<','<<Method
               <<','<<Hits[0]<<','<<Hits[1]<<','<<Hits[2]<<','<<Times[0]<<','<<Times[1]<<','<<Times[2]
               <<','<<Misses<<','<<8*Hz<<','<<Ready<<','<<Saved.size()<<','<<(Pick==2)<<'\n';
            ++Trials;Edits+=Pick==2;
        }
    }
    assert(Trials==216 && Bad==96 && Restores==4*Trials && Edits==108 && Helped==72 && Csv);
    std::printf("WallMode: %d trials, %d rejected, %d resumes, %d assisted, %d edits\n",
                Trials,Bad,Restores,Helped,Edits);
}
