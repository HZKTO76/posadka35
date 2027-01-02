// №84. Проверяем обе границы окна, возврат с каждого стыка и старый журнал.
void PriceRuns(const fs::path& Root)
{
    namespace X=PosadkaPrice;
    using P=X::Phase;
    FPaths::Root=(Root/"price84").string();
    assert(fs::create_directories(Root/"price84"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"price-runs.csv");
    Csv<<"hz,choice83,signal,pick,interrupt,trial,press_frame,witness,loads,bytes,trust_delta\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Matched=0;
    for (double T:{3.24999,3.25,3.25001,4.09999,4.10,4.10001})
    {
        X::Take V;V.Cut(P::Listen);V.T=T;
        const bool On=T>=3.25 && T<4.10;
        assert(V.Window()==On);V.Advance(.09,0,true);
        assert(V.Matched==On);
    }
    {
        X::Take V;V.Cut(P::Listen);V.Advance(6.,0,false);
        assert(V.Now==P::Listen && V.Repeated && !V.T);
        V.Advance(6.,0,false);
        assert(V.Now==P::After && !V.Matched);
    }
    for (int Prior:{1,2,3}) for (int Signal:{0,1,2})
    {
        const auto Book=PriceReview::Book(Signal,Prior);
        const auto Disk=Book.Encode();
        const int Base=Book.Friendship();
        auto Hut=Book;
        assert(Hut.Undo() && Hut.Page==83);
        const auto Reject=[&](std::string S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.PriceOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        for (const char* Part:{"PR84/","PR84/100:","PR84/113/","PR84/201/","PR84/020/","PR84/411/","PR84/101/","PR84/010/","PR84/1x0/","PR84/x00/"})
            Reject(Part+Disk);
        Reject("PR84/110/"+Hut.Encode());Reject("PR84/000/"+Disk+"x");
        Reject("PR84/210/"+Disk.substr(0,Disk.size()-1));
        Reject("PR84/311/"+Disk);
        for (char C:std::string("3cz")) Reject(Disk.substr(0,Disk.size()-1)+C+'.');
        for (int Pick=1;Pick<=2;++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Trial:{0,1,2,3,4,5})
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.PriceOrder;auto& V=M.Motel.Price;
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
            const auto Park=[&](double D){M.Auto.At={100.*(PosadkaWharf::Venue.X+D),100.*PosadkaWharf::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);
                assert(!V.Active() && M.PriceCues.empty() && Read()==O.Save(B,Disk));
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
            assert(B.Page==84 && !O.Active());
            M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            Park(0.);
            if (M.ChapterRole()) Key(K::Tab);
            Key(K::E);assert(!M.ChapterRole() && !V.Active() && B.Page==84);
            const auto Driver=M.Story.Lead;
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Driver && !V.Active());
            }
            Key(K::Tab);assert(M.Story.Lead!=Driver && M.ChapterRole());
            const auto Seat=M.Story.Lead;
            Park(PosadkaWharf::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::M);
            if (!Pause && Trial==0)
            {
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bPriceMissing && !O.Active() && Read()==Disk);
                Key(K::E);assert(V.Active() && !M.bPriceMissing);
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.PriceCues.empty() && !O.Active() && Read()==Disk);
            }
            Key(K::E);
            assert(V.Now==P::Entry && V.Signal==Signal && Read()==Disk);
            assert(B.WharfSignal==Signal);
            if (Pause)
            {
                Wait(10*Hz);Key(K::R);assert(V.Now==P::Entry && !V.T);
                Wait(9*Hz+3);Resume(P::Entry);
            }
            Wait(18*Hz);assert(V.Now==P::Choice && O.Valid(B) && !O.Pick);
            if (Pause) Resume(P::Choice);
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::E,K::I);
            if (Trial==5)
            {
                Key(K::BackSpace);Key(K::BackSpace);
                assert(!V.Active() && !O.Active() && !M.Chapters.Open && B.Page==84 && Read()==Disk);
                Key(K::E);Wait(18*Hz);
                assert(V.Now==P::Choice);
            }
            Key(K::Three);assert(V.Now==P::Choice);
            Key(K::One,K::Two);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(O.Pick==Pick && V.Now==P::Source);
            if (Pause)
            {
                Wait(15*Hz+Hz/2);Key(K::E);assert(V.Matched && !O.Matched);
                Resume(P::Source);assert(!V.Matched);
                Wait(30*Hz+Span);assert(V.Ready());Key(K::Tab);
                assert(V.Now==P::Choice && !O.Pick && !O.Heard);
                Key(Digit(Pick));
            }
            const int Clicks=M.PriceClicks;
            Wait(12*Hz);
            const int Start=(325*Hz+99)/100,End=(410*Hz+99)/100;
            const int Press=Trial==0 ? Start-1:Trial==1 ? Start:Trial==2 ? End-1:Trial==3 ? End:Start;
            for (int I=0;I<Span;++I)
            {
                assert(V.Now==P::Listen && V.Window()==(I>=Start && I<End && !(I>Press && Press>=Start && Trial<4)));
                if (I==Press) Key(Trial==4 ? K::None:K::E,Trial==5 ? K::Tab:K::None);
                else if (I==Start+1) Key(K::E,K::Tab);
                else if (I==Start+2) Key(K::E,K::One);
                else Key(K::None);
            }
            const bool Hit=Trial==1 || Trial==2;

            assert(M.Story.Lead==Seat);
            assert(V.Now==P::After && V.Matched==Hit && M.PriceClicks==Clicks+Hit);
            if (Trial==0)
            {
                const auto Checkpoint=Read();
                M.Pursuit.Stars=1;Key(K::E);
                assert(!V.Active() && M.PriceCues.empty() && !B.PortWitness && M.Story.Lead==Seat);
                Key(K::E);assert(!V.Active() && Checkpoint==Read());
                M.Pursuit.Stars=0;Key(K::E);
                assert(V.Now==P::After && !V.T && !V.Matched);
            }
            if (Pause) Resume(P::After);
            Wait(18*Hz);
            assert(V.Ready() && V.Heard && V.Matched==Hit && V.Pick==Pick);
            if (Pause) {Resume(P::After);Wait(18*Hz);}
            BankChords(M,Hz,V,O);BankChord(M,Hz,V,O,K::Tab,K::G);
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
            assert(!V.Active() && !O.Active() && B.Page==85 && B.PortWitness==Hit);
            assert(M.PriceCues.empty() && B.Friendship()==Base+(Signal==2 && Pick==1));
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            assert(Saved[Saved.size()-2]==(Hit ? 'a':'1')+Pick-1);
            B={};M.BeginChapters();
            assert(B.Encode()==Saved && B.PortWitness==Hit && B.Choice[84]==Pick && B.WharfSignal==Signal);
            Csv<<Hz<<','<<Prior<<','<<Signal<<','<<Pick<<','<<Pause<<','<<Trial<<','<<Press
               <<','<<Hit<<','<<Loads-Before<<','<<Saved.size()<<','<<B.Friendship()-Base<<'\n';
            Key(K::I);Key(K::BackSpace);
            assert(B.Page==84 && !B.PortWitness && B.WharfSignal==Signal && Read()==Disk);
            Key(K::BackSpace);assert(B.Page==83 && !B.WharfSignal);
            ++Runs;Matched+=Hit;
        }
    }
    // Самый длинный старый журнал из ContractPaths. Отдельный запуск на каждом стыке.
    int Legacy=0;
    for (int Hz:{30,60,120}) for (char Family:std::string("CA"))
    for (int Signal:{0,1,2}) for (int Pick:{1,2}) for (bool Witness:{false,true})
    {
        const std::string Base=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(50,'1')+"1.";
        assert(Base.size()==118);
        PosadkaChapters::Reading B;
        assert(B.Decode(Base) && B.Page==84 && B.Encode()==Base);
        B.WharfSignal=Signal;
        const auto Entry=B.Encode();
        // Вызов завершён, впереди последнее слово Гоши. После запуска нужна та же сцена.
        const X::Order Done{true,true,Witness,Pick};
        const auto Paused=Done.Save(B,"");
        assert(Paused.size()==127);
        Store(Paused);
        APosadkaMode M;
        M.BeginChapters();
        assert(M.ChapterWarning.IsEmpty() && M.PriceOrder==Done && M.Chapters.Book.Encode()==Entry);
        M.Auto.At={100.*PosadkaWharf::Venue.X,100.*PosadkaWharf::Venue.Y,0.};
        M.Story.Lead=PosadkaStory::Hero::Tsarev;
        const auto Press=[&](K Key)
        {
            M.User.Key=Key;assert(M.TickChapters(1.f/Hz));M.User.Key=K::None;
        };
        Press(K::E);
        assert(M.Motel.Price.Now==P::After);
        for (int T=0;T<18*Hz;++T) Press(K::None);
        assert(M.Motel.Price.Ready());
        Press(K::E);
        APosadkaMode Next;
        Next.BeginChapters();
        auto& Fifth=Next.Chapters.Book;
        assert(Next.ChapterWarning.IsEmpty() && Fifth.Page==85 && Fifth.PortWitness==Witness);
        assert(Fifth.WharfSignal==Signal && Fifth.Choice[84]==Pick && Read().size()==119);
        assert((std::string_view(Fifth.Recall()).find("причал")!=std::string_view::npos)==Witness);
        // На пути с двумя пропущенными спасениями третий выбор даёт только свидетель.
        while (!Fifth.Finished())
        {
            const int Page=Fifth.Page;
            const int Choice=Page==87 || Page==88 ? 2:Page==89 && Witness ? 3:1;
            assert(Fifth.Record(Choice,true));
            Next.SaveChapters();
            assert(Next.ChapterWarning.IsEmpty() && Read()==Fifth.Encode());
        }
        assert(Read().size()==128);
        APosadkaMode End;
        End.BeginChapters();
        auto& Last=End.Chapters.Book;
        assert(End.ChapterWarning.IsEmpty() && Last.Result() && Last.Encode()==Fifth.Encode());
        assert(Last.Extra(89)==Witness);
        while (Last.Page>84) assert(Last.Undo());
        End.SaveChapters();
        assert(End.ChapterWarning.IsEmpty() && Read()==Entry && !Last.PortWitness);
        ++Legacy;
    }
    assert(Legacy==72);
    std::printf("Price legacy: %d routes through 127-byte checkpoint, chapter 5 and 128-byte ending\n",Legacy);
    Csv.close();assert(Csv.good());
    assert(Runs==648 && Loads==1620 && Matched==216 && Failed==18);
    std::printf("Price: %d runs, %d restores, %d matches, %d rejected, %d failed moves\n",
                Runs,Loads,Matched,Bad,Failed);
}
