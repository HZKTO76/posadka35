// №86. Игровой ввод через TickChapters и TickDuo, журнал на диске.
void RoofRuns(const fs::path& Root)
{
    namespace X=PosadkaRoof;
    using P=X::Phase;
    FPaths::Root=(Root/"roof86").string();
    assert(fs::create_directories(Root/"roof86"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"roof-runs.csv");
    Csv<<"hz,signal,driver,choice,interrupt,trial,press_frame,quiet,loads,bytes,trust_delta\n";
    int Runs=0,Loads=0,Bad=0,Failed=0,Matched=0,Longest=0;
    for (double T:{3.29999,3.30,3.30001,4.09999,4.10,4.10001})
    {
        X::Take V;V.Cut(P::Listen);V.T=T;
        const bool Hit=T>=3.3 && T<4.1;
        assert(V.Window()==Hit);V.Advance(.09,0,true);
        assert(V.Matched==Hit && V.Hit==T);
    }
    X::Take LongFrame;LongFrame.Cut(P::Listen);
    LongFrame.Advance(6.,0,false);assert(LongFrame.Repeated && !LongFrame.T);
    LongFrame.Advance(6.,0,false);assert(LongFrame.Now==P::After && !LongFrame.Matched);
    for (int Signal=0;Signal<4;++Signal)
    {
        const auto Book=RoofReview::Book(Signal);
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& S)
        {
            Store(S);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.RoofOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==S);++Bad;
        };
        // Все биты и неиспользуемые комбинации, включая выбор без находки в №85.
        for (int Mask=0;Mask<16;++Mask) for (int Pick=0;Pick<=3;++Pick)
        {
            const bool Complete=Mask&4;
            const bool Valid=(!Complete || (Mask&2)) && (!(Mask&8) || Complete) &&
                (!Pick || Complete) && (Pick!=3 || Book.GraceTape);
            if (!Valid) Reject(std::string("RF86/")+char('A'+Mask)+char('0'+Pick)+"/"+Disk);
        }
        for (const char* Part:{"RF86/","RF86/@0/","RF86/Q0/","RF86/A4/","RF86/L0:","RF86/Mx/"}) Reject(Part+Disk);
        Reject("RF86/A0/"+Disk.substr(0,Disk.size()-2)+".");
        const bool Partner=Signal>=2;
        for (int Pick=1;Pick<=Book.OptionsNow().Count();++Pick)
        for (int Hz:{30,60,120}) for (bool Pause:{false,true})
        for (int Trial=0;Trial<10;++Trial)
        {
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;auto& O=M.RoofOrder;auto& V=M.Motel.Roof;
            const int Before=Loads,Span=54*Hz/10,Start=33*Hz/10,End=41*Hz/10;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const auto At=M.Auto.At;
                const bool Active=V.Active();
                if (!M.TickChapters(1.f/Hz)) {assert(!Active && !V.Active());M.TickDuo();}
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.At.X==At.X && M.Auto.At.Y==At.Y && M.Auto.At.Z==At.Z);
            };
            const auto Wait=[&](int Count){while (Count-->0) Key(K::None);};
            const auto Park=[&](double D){M.Auto.At={100.*(PosadkaGrace::Venue.X+D),100.*PosadkaGrace::Venue.Y,0.};};
            const auto Resume=[&](P Expected)
            {
                Key(K::BackSpace);assert(!V.Active() && M.RoofCues.empty() && Read()==O.Save(B,Disk));
                const auto Was=O;
                M.Story.Lead=Partner ? Hero::Tsarev:Hero::Utyug;
                O={};B={};M.BeginChapters();
                assert(O==Was && O.Active() && B.Encode()==Disk && !M.GraceOrder.Active());
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterRole() && M.Auto.DriverSeat.Partner==Partner);
                Key(K::E);
                assert(V.Now==Expected && V.Progress()==O && V.Signal==Signal && !V.T);
                ++Loads;
            };
            M.BeginChapters();assert(B.Page==86 && !O.Active());
            Park(.1);M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
            if (M.Auto.DriverSeat.Partner!=Partner) Key(K::Tab);
            const auto Seat=M.Story.Lead;
            assert((Seat==Hero::Utyug)==Partner && M.ChapterRole());
            for (K Other:{K::M,K::I,K::G,K::F,K::F6,K::R,K::One,K::E})
            {
                Key(K::Tab,Other);assert(M.Story.Lead==Seat && !V.Active());
            }
            Park(PosadkaGrace::Radius+.01);Key(K::E);assert(!V.Active());
            M.Steady=false;Park(.1);Key(K::E);assert(!V.Active());M.Steady=true;
            M.Pursuit.Stars=1;Key(K::E);assert(!V.Active());M.Pursuit.Stars=0;
            M.Walker=true;Key(K::E);assert(!V.Active());M.Walker=false;
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bRoofMissing && !O.Active() && Read()==Disk);
            Key(K::E);
            assert(V.Now==P::Entry && V.Signal==Signal && V.Partner==Partner && O.Active());
            assert(Read()==O.Save(B,Disk) && !M.bRoofMissing);
            if (Pause)
            {
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.RoofCues.empty() && O.Active());
                Key(K::Tab);assert(O.Partner!=Partner && Read()==O.Save(B,Disk));
                M.Walker=true;Key(K::Tab);M.Walker=false;
                assert(O.Partner==Partner && M.Story.Lead==Seat && Read()==O.Save(B,Disk));
                Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                Key(K::E);Wait(10*Hz);Key(K::R);assert(V.Now==P::Entry && !V.T);
                Wait(9*Hz+3);Resume(P::Entry);
            }
            Wait(18*Hz);assert(V.Now==P::Listen && O.Chosen && !O.Heard);
            if (Pause)
            {
                Wait(Start);Key(K::E);assert(V.Matched && !O.Matched);
                Resume(P::Listen);assert(!V.Matched);
            }
            const int Clicks=M.RoofClicks;
            if (Trial>=6)
            {
                Wait(Start-1);Key(K::E);assert(!V.Matched && V.CanRetry() && V.Hit>=0.);
                Wait(3);Key(K::Tab);assert(V.Retried && !V.CanRetry() && !V.T && V.Hit<0.);
                if (Trial==9) {Wait(Hz);Key(K::E);assert(V.Early>0. && V.Hit<0.);}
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
            assert(M.Story.Lead==Seat && V.Now==P::After && V.Matched==Hit && M.RoofClicks==Clicks+Hit);
            if (Trial==0)
            {
                const auto Checkpoint=Read();
                M.Pursuit.Stars=1;Key(K::E);
                assert(!V.Active() && M.RoofCues.empty() && !B.RoofSignal && M.Story.Lead==Seat);
                Key(K::E);assert(!V.Active() && Checkpoint==Read());
                M.Pursuit.Stars=0;Key(K::E);
                assert(V.Now==P::After && !V.T && !V.Matched);
            }
            if (Pause) Resume(P::After);
            Wait(12*Hz);assert(V.Now==P::Choice && !O.Pick && O.Heard && O.Matched==Hit);
            if (!B.GraceTape) {Key(K::Three);assert(V.Now==P::Choice);}
            Key(K::One,K::Two);Key(K::E,K::One);assert(V.Now==P::Choice);
            Key(Digit(Pick));assert(V.Now==P::Source && O.Pick==Pick && V.Matched==Hit);
            if (Pause) {Wait(7*Hz);Resume(P::Source);}
            Wait(15*Hz);assert(V.Ready());
            Key(K::Tab);assert(V.Now==P::Choice && O.Heard && !O.Pick && O.Matched==Hit);
            Key(Digit(Pick));Wait(15*Hz);
            if (Pause) {Resume(P::Source);Wait(15*Hz);}
            assert(V.Ready() && V.Partner==Partner && V.Pick==Pick);
            const auto Old=Read();
            const bool Fail=Pause && Hz==60 && Trial==1;
            IFileManager::Get().FailMove=Fail;
            Key(K::E);IFileManager::Get().FailMove=false;
            if (Fail)
            {
                assert(Read()==Old && !M.ChapterWarning.IsEmpty());++Failed;
                M.SaveChapters();assert(Read()==Old);M.ChapterWarning.clear();
                O={};B={};M.BeginChapters();Key(K::E);assert(V.Now==P::Source);
                Wait(15*Hz);Key(K::E);
            }
            assert(!V.Active() && !O.Active() && B.Page==87 && B.RoofSignal==Hit);
            assert(M.RoofCues.empty() && B.Friendship()==Book.Friendship()+(Pick==3) && B.OptionsNow().Count()==2+Hit);
            const auto Saved=Read();assert(Saved==B.Encode() && Saved.size()<=128);
            assert(Saved[Saved.size()-2]==(Hit ? 'a':'1')+Pick-1);
            B={};M.BeginChapters();
            assert(B.Encode()==Saved && B.RoofSignal==Hit && B.Choice[86]==Pick && B.GraceTape==Book.GraceTape);
            Csv<<Hz<<','<<Signal<<','<<Partner<<','<<Pick<<','<<Pause<<','<<Trial<<','<<Press
               <<','<<Hit<<','<<Loads-Before<<','<<Saved.size()<<','<<B.Friendship()-Book.Friendship()<<'\n';
            Key(K::I);assert(M.Chapters.Open && M.ChapterRole()==Partner);
            if (!Partner) {Key(K::One);assert(B.Page==87);Key(K::Tab);}
            Key(Hit ? K::Three:K::One);assert(B.Page==88 && B.Extra(87)==Hit);
            Key(K::BackSpace);Key(K::BackSpace);
            assert(B.Page==86 && !B.RoofSignal && B.GraceTape==Book.GraceTape && Read()==Disk);
            ++Runs;Matched+=Hit;
        }
    }
    // С обоими вариантами старого префикса дойти от крыши до титров, затем вернуть исходные 120 байт.
    for (int Hz:{30,60,120}) for (char Family:std::string("CA"))
    for (bool Witness:{false,true}) for (bool Tape:{false,true})
    for (bool Partner:{false,true}) for (bool Quiet:{false,true})
    for (int Pick=1;Pick<=2+int(Tape);++Pick)
    {
        const auto Base=std::string("R/K/E30/B29/L20/D28/S26/P35")+Family+"3/0E/"+
            "111133133113211111211112133233332"+std::string(51,'1')+
            (Witness ? 'a':'1')+(Tape ? 'b':'2')+'.';
        PosadkaChapters::Reading B;
        assert(Base.size()==120 && B.Decode(Base) && B.Page==86 && B.Encode()==Base);
        assert(B.PortWitness==Witness && B.GraceTape==Tape);
        for (const auto& O:{X::Order{true,Partner},X::Order{true,Partner,true},
                           X::Order{true,Partner,true,true,Quiet},X::Order{true,Partner,true,true,Quiet,Pick}})
        {
            Store(Base);
            APosadkaMode M;M.BeginChapters();M.RoofOrder=O;M.SaveChapters();
            assert(Read().size()==128 && M.ChapterWarning.IsEmpty());
            APosadkaMode Check;Check.BeginChapters();
            assert(Check.ChapterWarning.IsEmpty() && Check.RoofOrder==O);
            assert((Check.Story.Lead==Hero::Utyug)==Partner && Check.Chapters.Book.Encode()==Base);
        }
        APosadkaMode M;M.BeginChapters();
        M.Auto.DriverSeat.Partner=Partner;
        M.Auto.At={100.*PosadkaGrace::Venue.X,100.*PosadkaGrace::Venue.Y,0.};
        const auto Press=[&](K Key){M.User.Key=Key;assert(M.TickChapters(1.f/Hz));M.User.Key=K::None;};
        Press(K::E);
        assert(M.Motel.Roof.Now==P::Source && M.Motel.Roof.Partner==Partner);
        for (int I=0;I<15*Hz;++I) Press(K::None);
        Press(K::E);assert(M.Chapters.Book.Page==87 && Read().size()==121);
        for (int Page=87;Page<=94;++Page)
        {
            APosadkaMode Next;Next.BeginChapters();
            auto& R=Next.Chapters.Book;
            assert(R.Page==Page && R.RoofSignal==Quiet && R.PortWitness==Witness && R.GraceTape==Tape);
            assert(Read()==R.Encode() && Read().size()==std::size_t(Page+34));
            if (Page==94)
            {
                assert(R.Result() && R.Extra(89)==(Quiet || Witness));
                while (R.Page>86) assert(R.Undo());
                Next.SaveChapters();assert(!R.RoofSignal && Read()==Base);
                break;
            }
            const int Act=Page==87 ? (Quiet ? 3:2):Page==88 ? 2:Page==89 && (Quiet || Witness) ? 3:1;
            assert(R.Record(Act,true));Next.SaveChapters();assert(Next.ChapterWarning.IsEmpty());
        }
        ++Longest;
    }
    assert(Longest==240 && Bad==212);
    Csv.close();assert(Csv.good());
    std::printf("Roof: %d runs, %d restores, %d quiet, %d rejected, %d failed moves, %d longest\n",
                Runs,Loads,Matched,Bad,Failed,Longest);
    assert(Runs==600 && Loads==1500 && Matched==240 && Failed==10);
}
