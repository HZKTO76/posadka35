// №85. Проверяем обе границы окна, возврат с каждого стыка и старый журнал.
void GraceRuns(const fs::path& Root)
{
    namespace X=PosadkaGrace;
    using P=X::Phase;
    FPaths::Root=(Root/"grace85").string();
    assert(fs::create_directories(Root/"grace85"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"grace-runs.csv");
    Csv<<"hz,signal,pick,interrupt,trial,press_frame,tape,loads,bytes,clicks\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Matched=0;
    for (int Choice:{1,2})
    {
        X::Take R;R.Pick=Choice;
        for (double T:{R.First()-.00001,R.First(),R.First()+.00001,R.Last()-.00001,R.Last(),R.Last()+.00001})
        {
            X::Take V;V.Pick=Choice;V.Cut(P::Listen);V.T=T;
            const bool On=T>=V.First() && T<V.Last();
            assert(V.Window()==On);V.Advance(.09,0,true);
            assert(V.Matched==On && V.Hit==T);
        }
        R.Cut(P::Listen);R.Advance(6.,0,false);
        assert(R.Now==P::Listen && R.Repeated && !R.T);
        R.Advance(6.,0,false);
        assert(R.Now==P::After && !R.Matched);
    }
    for (int Signal:{0,1,2,3})
    {
        const auto Book=GraceReview::Book(Signal);
        const auto Disk=Book.Encode();
        const int Base=Book.Friendship();
        auto Hut=Book;
        assert(Hut.Undo() && Hut.Page==84);
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.GraceOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        for (const char* Part:{"GR85/","GR85/100:","GR85/113/","GR85/201/","GR85/020/","GR85/411/","GR85/101/","GR85/010/","GR85/1x0/","GR85/x00/"})
            Reject(Part+Disk);
        Reject("GR85/110/"+Hut.Encode());Reject("GR85/000/"+Disk+"x");
        Reject("GR85/210/"+Disk.substr(0,Disk.size()-1));
        Reject("GR85/311/"+Disk);
        for (char C:std::string("3cz")) Reject(Disk.substr(0,Disk.size()-1)+C+'.');
        for (int Pick=1;Pick<=2;++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Trial:{0,1,2,3,4,5,6,7,8,9})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.GraceOrder;auto& V=M.Motel.Grace;
            const int Before=Loads,Span=54*Hz/10;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
            };
            const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
            const auto Park=[&](double D){M.Auto.At={100.*(PosadkaGrace::Venue.X+D),100.*PosadkaGrace::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);
                assert(!V.Active() && M.GraceCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                const auto Driver=M.Story.Lead;
                O={};B={};M.BeginChapters();
                assert(O==Was && B.Encode()==Disk && !M.LineOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterRole() && Driver==M.Story.Lead);
                Key(K::E);
                assert(V.Now==Expected && V.Progress()==O && V.Signal==Signal && !V.T);
                ++Loads;
            };
            M.BeginChapters();
            assert(B.Page==85 && !O.Active());
            M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            Park(0.);
            if (M.ChapterRole()) Key(K::Tab);
            Key(K::E);assert(!M.ChapterRole() && !V.Active() && B.Page==85);
            const auto Driver=M.Story.Lead;
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Driver && !V.Active());
            }
            Key(K::Tab);assert(M.Story.Lead!=Driver && M.ChapterRole());
            const auto Seat=M.Story.Lead;
            Park(PosadkaGrace::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            if (!Pause && Trial==0)
            {
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bGraceMissing && !O.Active() && Read()==Disk);
                Key(K::E);assert(V.Active() && !M.bGraceMissing);
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.GraceCues.empty() && !O.Active() && Read()==Disk);
            }
            Key(K::E);
            assert(V.Now==P::Entry && V.Signal==Signal && Read()==Disk);
            assert(B.PortWitness==(Signal>=2) && B.First(84)==bool(Signal%2));
            if (Pause)
            {
                Wait(10*Hz);Key(K::R);assert(V.Now==P::Entry && !V.T);
                Wait(9*Hz+3);Resume(P::Entry);
            }
            Wait(18*Hz);assert(V.Now==P::Choice && O.Valid(B) && !O.Pick);
            if (Pause) Resume(P::Choice);
            if (Trial==5)
            {
                Key(K::BackSpace);Key(K::BackSpace);
                assert(!V.Active() && !O.Active() && !M.Chapters.Open && B.Page==85 && Read()==Disk);
                Key(K::E);Wait(18*Hz);
                assert(V.Now==P::Choice);
            }
            Key(K::Three);assert(V.Now==P::Choice);
            Key(K::One,K::Two);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(O.Pick==Pick && V.Now==P::Source);
            if (Pause)
            {
                Wait(12*Hz+(Pick==1 ? 38*Hz/10:10*Hz/3));Key(K::E);assert(V.Matched && !O.Matched);
                Resume(P::Source);assert(!V.Matched);
                Wait(30*Hz+Span);assert(V.Ready());Key(K::Tab);
                assert(V.Now==P::Choice && !O.Pick && !O.Heard);
                Key(Digit(Pick));
            }
            const int Clicks=M.GraceClicks;
            Wait(12*Hz);
            const int Start=((Pick==1 ? 355:310)*Hz+99)/100,End=((Pick==1 ? 405:360)*Hz+99)/100;
            if (Trial>=6)
            {
                Wait(Start-1);Key(K::E);assert(!V.Matched && V.CanRetry() && V.Hit>=0.);
                Wait(3);Key(K::Tab);assert(V.Retried && !V.CanRetry() && !V.T && V.Hit<0.);
                if (Trial==9)
                {
                    // Нажатие до разрешения стопа не тратит попытку.
                    Wait(Hz);Key(K::E);assert(V.Early>0. && V.Hit<0.);
                }
            }
            const int Press=Trial==0 || Trial==7 ? Start-1:Trial==2 ? End-1:Trial==3 ? End:Start;
            const bool Stopped=Trial!=4 && Trial!=5 && Trial!=8;
            for (int I=Trial==9 ? Hz+1:0;I<Span;++I)
            {
                assert(V.Now==P::Listen && V.Window()==(I>=Start && I<End && !(I>Press && Stopped)));
                if (I==Press) Key(Trial==4 || Trial==8 ? K::None:K::E,Trial==5 ? K::Tab:K::None);
                else if (I==Start+1) Key(K::E,K::Tab);
                else if (I==Start+2) Key(K::E,K::One);
                else if (I==End+1 && Trial>=6) {assert(!V.CanRetry());Key(K::Tab);}
                else Key(K::None);
            }
            const bool Hit=Trial==1 || Trial==2 || Trial==6 || Trial==9;
            assert(M.Story.Lead==Seat);
            assert(V.Now==P::After && V.Matched==Hit && M.GraceClicks==Clicks+Stopped+(Trial>=6));
            if (Trial==0)
            {
                const auto Checkpoint=Read();
                M.Pursuit.Stars=1;Key(K::E);
                assert(!V.Active() && M.GraceCues.empty() && !B.GraceTape && M.Story.Lead==Seat);
                Key(K::E);assert(!V.Active() && Checkpoint==Read());
                M.Pursuit.Stars=0;Key(K::E);
                assert(V.Now==P::After && !V.T && !V.Matched);
            }
            if (Pause) Resume(P::After);
            Wait(18*Hz);
            assert(V.Ready() && V.Heard && V.Matched==Hit && V.Pick==Pick);
            if (Pause) {Resume(P::After);Wait(18*Hz);}
            const auto Old=Read();
            const bool Fail=Pause && Hz==60 && Trial==1;
            IFileManager::Get().FailMove=Fail;
            Key(K::E);IFileManager::Get().FailMove=false;
            if (Fail)
            {
                assert(Read()==Old && !M.ChapterWarning.IsEmpty());++Failed;
                M.SaveChapters();assert(Read()==Old);M.ChapterWarning.clear();
                O={};B={};M.BeginChapters();Key(K::E);assert(V.Now==P::After);
                Wait(18*Hz);Key(K::E);
            }
            assert(!V.Active() && !O.Active() && B.Page==86 && B.GraceTape==Hit);
            assert(M.GraceCues.empty() && B.Friendship()==Base && B.OptionsNow().Count()==2+Hit);
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            assert(Saved[Saved.size()-2]==(Hit ? 'a':'1')+Pick-1);
            B={};M.BeginChapters();
            assert(B.Encode()==Saved && B.GraceTape==Hit && B.Choice[85]==Pick && B.PortWitness==Book.PortWitness);
            Csv<<Hz<<','<<Signal<<','<<Pick<<','<<Pause<<','<<Trial<<','<<Press
               <<','<<Hit<<','<<Loads-Before<<','<<Saved.size()<<','<<M.GraceClicks-Clicks<<'\n';
            Key(K::I);Key(K::BackSpace);
            assert(B.Page==85 && !B.GraceTape && B.PortWitness==Book.PortWitness && Read()==Disk);
            Key(K::BackSpace);assert(B.Page==84 && !B.PortWitness);
            ++Runs;Matched+=Hit;
        }
    }
    // Проверка самого длинного старого журнала со всеми префиксами.
    int FullRuns=0;
    for (int Signal:{0,1,2,3}) for (char Family:std::string("CA")) for (int Pick:{1,2})
    for (bool Heard:{false,true}) for (bool Tape:{false,true})
    {
        if (Tape && !Heard) continue;
        const auto Base=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+
            char((Signal>=2 ? 'a':'1')+1-Signal%2)+'.';
        PosadkaChapters::Reading B;
        assert(Base.size()==119 && B.Decode(Base) && B.Page==85 && B.Encode()==Base);
        Store(Base);
        APosadkaMode M;M.BeginChapters();
        M.GraceOrder={true,Heard,Tape,Pick};M.SaveChapters();
        assert(Read().size()==128);
        APosadkaMode Restored;Restored.BeginChapters();
        assert(Restored.ChapterWarning.IsEmpty() && Restored.GraceOrder==M.GraceOrder);
        assert(Restored.Chapters.Book.Encode()==Base);
        X::Take Resume;Resume.Begin(Restored.Chapters.Book,Restored.GraceOrder);
        assert(Resume.Signal==Signal && Resume.Now==(Heard ? P::After:P::Source) && Resume.Matched==Tape);
        if (!Heard) continue;
        const auto Full=Read();
        // Финальное E в №85 снимает префикс. Дальше читаем каждый файл с диска,
        // включая случай, когда в №86 предупреждаем Рому, а в №89 зовём катер.
        for (int Hz:{30,60,120}) for (int Key=1;Key<=2+int(Tape);++Key)
        {
            Store(Full);
            APosadkaMode Start;Start.BeginChapters();
            Start.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            Start.Story.Lead=Hero::Tsarev;
            const auto Press=[&](K Button)
            {
                Start.User.Key=Button;
                assert(Start.TickChapters(1.f/Hz));
                Start.User.Key=K::None;
            };
            Press(K::E);assert(Start.Motel.Grace.Now==P::After);
            for (int I=0;I<18*Hz;++I) Press(K::None);
            assert(Start.Motel.Grace.Ready());
            Press(K::E);
            assert(Start.ChapterWarning.IsEmpty() && !Start.GraceOrder.Active());
            assert(Read().size()==120 && Start.Chapters.Book.Page==86);
            for (int Page=86;Page<=94;++Page)
            {
                APosadkaMode Next;Next.BeginChapters();
                auto& R=Next.Chapters.Book;
                assert(Next.ChapterWarning.IsEmpty() && R.Page==Page && R.GraceTape==Tape);
                assert(R.PortWitness==(Signal>=2) && R.Choice[85]==Pick);
                assert(R.Encode()==Read() && Read().size()==std::size_t(34+Page));
                if (Page==94)
                {
                    assert(R.Result() && R.Extra(86)==(Key==3) && R.Extra(89)==R.PortWitness);
                    while (R.Page>85) assert(R.Undo());
                    Next.SaveChapters();
                    assert(Next.ChapterWarning.IsEmpty() && !R.GraceTape && Read()==Base);
                    break;
                }
                const int Act=Page==86 ? Key:Page==87 || Page==88 ? 2:Page==89 && R.PortWitness ? 3:1;
                assert(R.Record(Act,true));
                Next.SaveChapters();
                assert(Next.ChapterWarning.IsEmpty() && R.Encode()==Read());
            }
            ++FullRuns;
        }
    }
    assert(FullRuns==240);
    std::puts("Grace legacy: 240 routes from 128-byte checkpoint to 128-byte ending and back");
    // Переход в читку на крыше. Пока ждём постановку, проверяем роли до №88.
    int Bridges=0;
    for (int Hz:{30,60,120}) for (int Signal:{0,1,2,3}) for (int Pick:{1,2})
    for (bool Legacy:{false,true}) for (bool Tape:{false,true})
    for (bool Partner:{false,true}) for (int Route:{1,2,3})
    {
        if (Legacy && (Tape || Pick==2)) continue;
        if (!Tape && Route==3) continue;
        const auto Book=GraceReview::Book(Signal);
        const auto Disk=Book.Encode();
        if (Legacy) Store(Disk.substr(0,Disk.size()-1)+"1.");
        else Store(std::string("GR85/")+char('0'+Pick)+'1'+char('0'+Tape)+'/'+Disk);
        APosadkaMode M;M.BeginChapters();
        auto& B=M.Chapters.Book; auto& O=M.GraceOrder;auto& V=M.Motel.Grace;
        const auto Key=[&](K Press,K Chord=K::None)
        {
            M.User.Key=Press;M.User.Chord=Chord;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=M.User.Chord=K::None;
        };
        M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
        M.Auto.At={100.*PosadkaGrace::Venue.X,100.*PosadkaGrace::Venue.Y,0.};
        assert(M.ChapterWarning.IsEmpty());
        if (!Legacy){
            assert(B.Page==85 && O.Active());
            if (!M.ChapterRole()) Key(K::Tab);
            Key(K::E);assert(V.Active());
            for (int i=0;i<18*Hz;++i) Key(K::None);
            assert(V.Ready());Key(K::E);
            assert(M.Story.Lead==Hero::Tsarev);
        }
        assert(B.Page==86 && !V.Active() && !O.Active() && !M.Chapters.Open && !M.Motel.Active());
        assert(B.GraceTape==Tape && B.PortWitness==Book.PortWitness && B.Choice[85]==Pick);
        assert(B.OptionsNow().Count()==2+Tape && M.ChapterRole() && Read()==B.Encode());
        const auto Saved=Read();
        Key(K::I); assert(M.Chapters.Open);
        if ((M.Story.Lead==Hero::Utyug)!=Partner) Key(K::Tab);
        assert(M.Chapters.Open && M.ChapterRole() && B.Page==86 && (M.Story.Lead==Hero::Utyug)==Partner && Read()==Saved);
        Key(K::One,K::Two);Key(K::Three,K::BackSpace);Key(K::One,K::E);
        assert(B.Page==86 && Read()==Saved && M.Chapters.Open);
        if (!Tape) {Key(K::Three);assert(B.Page==86);}
        Key(Route==1?K::One:Route==2?K::Two:K::Three);
        assert(B.Page==87 && M.Chapters.Open && M.ChapterRole()==Partner && B.Choice[86]==Route && Read()==B.Encode());
        auto s=Read();
        if (!Partner){
            Key(K::One);assert(B.Page==87 && Read()==s);
            Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
        }
        Key(K::One);assert(B.Page==88);
        Key(K::BackSpace);assert(B.Page==87 && Read()==s);
        Key(K::BackSpace);assert(B.Page==86 && B.GraceTape==Tape && Read()==Saved);
        Key(K::BackSpace);assert(B.Page==85 && !B.GraceTape && Read()==Disk && !M.ChapterRole());
        Key(K::Tab);assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
        Key(K::One,K::Two);Key(K::Two,K::BackSpace);
        assert(B.Page==85 && Read()==Disk && M.Chapters.Open);
        ++Bridges;
    }
    assert(Bridges==288);
    std::puts("Grace bridge: 288 routes to 88 and back, 48 old journals");
    Csv.close();assert(Csv.good());
    assert(Runs==480 && Loads==1200 && Matched==192 && Failed==8 && Bad==68);
    std::printf("Grace: %d runs, %d restores, %d matches, %d rejected, %d failed moves, 48 max-size slots\n",
                Runs,Loads,Matched,Bad,Failed);
}
