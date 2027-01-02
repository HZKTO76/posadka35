// №12 live take. Engine camera/actors are stand-ins, chapter input, scene clock
// and the on-disk journal use the same code paths as the game.
void CheckTwoMics(const fs::path& Root)
{
    using Part=PosadkaChapters::GarageTake::Part;
    const auto Old=FPaths::Root;
    int Runs=0,Stopped=0;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Hit:{false,true})
    {
        FPaths::Root=(Root/("two-mics-"+std::to_string(++Runs))).string();
        APosadkaMode M;
        auto& V=M.GarageTake;
        auto& B=M.Chapters.Book;
        auto& R=M.Remix;
        const auto Key=[&](K Button,K Other=K::None)
        {
            M.User.Chord=Other;
            M.Key(Button,Hz);
            M.User.Chord=K::None;
        };
        for (int N:{1,1,1,1,1,1,1,3,3,1,1,3}) assert(B.Record(N,true));
        M.SaveChapters();
        const auto OldDisk=M.ChapterDisk;
        const auto Reload=[&]()
        {
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.ChapterWarning.IsEmpty() && !Copy.Chapters.Open && !Copy.GarageTake.Active());
            assert(!Copy.Remix.Open() && Copy.Chapters.Book.Encode()==B.Encode() && Copy.ChapterDisk==M.ChapterDisk);
        };
        assert(B.Page==12 && std::string_view(M.ChapterPoint())=="гараж");
        M.Car->At.X=4500.1;
        Key(K::E);
        assert(!V.Active());
        M.Car->At.X=4500.;
        assert(M.PassKey() && !M.ChapterRole());
        Key(K::E);
        assert(!V.Active() && M.PassKey());
        M.Car->DriverSeat.Partner=true;
        Key(K::E);
        assert(!V.Active());
        M.Car->DriverSeat.Partner=false;
        M.Steady=false;
        Key(K::E);
        assert(!V.Active());
        M.Steady=true;
        Key(K::I);
        for (K Action:{K::One,K::Two,K::Three}) for (K Other:{K::One,K::Two,K::Three,K::E,K::Enter})
        {
            if (Action==Other) continue;
            Key(Action,Other);
            assert(M.Chapters.Open && !R.Open() && B.Page==12 && M.ChapterDisk==OldDisk);
        }
        Key(K::I);
        assert(!M.Chapters.Open);
        M.Stage=false;
        Key(K::E);
        Key(K::Three);
        assert(V.NoStage && !V.Active() && !R.Open() && B.Page==12 && !B.Choice[12]);
        M.Stage=true;
        Key(K::I);
        Key(K::Three);
        assert(R.Open() && !V.NoStage);
        Key(K::F6);
        assert(!R.Open() && B.Page==12 && M.ChapterDisk==OldDisk);
        for (int Reason=0;Reason<9;++Reason)
        {
            Key(K::E);
            Key(K::One,K::Two);
            Key(K::Three,K::E);
            Key(K::One,K::Enter);
            Key(K::Two,K::I);
            assert(V.Now==Part::Offer && !V.NoStage);
            Key(K::Three);
            assert(V.Now==Part::Film && R.Open());
            R.Time=R.Duration-.5/Hz;
            if (Reason==0) M.Camera=false;
            if (Reason==1) M.User.Pawn=nullptr;
            if (Reason==2) M.Pursuit.Stars=1;
            if (Reason==3) M.Walker=true;
            Key(Reason==4 ? K::F6:Reason==5 ? K::M:Reason==6 ? K::Tab:
                Reason==7 ? K::BackSpace:Reason==8 ? K::PageDown:K::None);
            assert(!V.Active() && !R.Open() && B.Page==12 && M.ChapterDisk==OldDisk);
            M.Walker=false;
            M.Camera=true;
            M.Pursuit.Stars=0;
            M.User.Pawn=M.Car;
            ++Stopped;
        }
        Reload();
        Key(K::E);
        Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
        assert(R.Open() && (R.Mix==PosadkaStory::Job::Broken)==(Pick==2));
        M.User.HoldingE=true;
        Key(K::R);
        for (int I=0;I<8*Hz;++I) Key(K::None);
        assert(!R.Sampled && R.Window()==(Pick==3));
        M.User.HoldingE=false;
        Key(K::None);
        Key(K::E,K::Two);
        assert(!R.Sampled);
        Key(K::None);
        Key(K::E);
        assert(R.Sampled==(Pick==3));
        Key(K::R);
        assert(!R.Sampled && R.Time==0.);
        Reload();
        for (int Trial=0;Trial<2;++Trial)
        {
            for (int I=0;I<16*Hz;++I)
            {
                assert(R.Open() && V.Now==Part::Film && R.Listen==(Pick==3));
                Key(I==8*Hz && (Trial==0 || Hit) ? K::E:K::None);
            }
            assert(!R.Open() && V.Now==Part::Review && V.Marked==(Pick==3 && (Trial==0 || Hit)));
            Key(K::E,K::Two);
            Key(K::E,K::Enter);
            Key(K::E,K::I);
            assert(B.Page==12 && M.ChapterDisk==OldDisk && V.Now==Part::Review);
            Reload();
            if (Trial==0) Key(K::R);
        }
        Key(K::E);
        assert(!V.Active() && !M.Chapters.Open && B.Page==13 && B.Choice[12]==(Pick==3 && !Hit ? 1:Pick));
        assert(B.TwoMics()==(Pick!=2));
        Reload();
        auto Later=B;
        while (Later.Page<68) assert(Later.Record(1,true));
        assert((Later.OptionsNow().Count()==3)==(Pick==3 && Hit));
    }
    FPaths::Root=Old;
    std::printf("Two mics: %d takes, %d last-frame interruptions, retries, mixed input, journal, #13 and #68 OK\n",Runs,Stopped);
}
