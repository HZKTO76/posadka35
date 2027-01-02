// От номера на бумажке у Михи до живого ответа зала. Реальный TickChapters.
void CheckBoxes(const fs::path& Root)
{
    using namespace PosadkaBox;
    int Cases=0,Checks=0;
    for (int Hz:{30,60,120}) for (bool Friend:{false,true}) for (bool Helped:{false,true})
    for (bool Tow:{false,true}) for (int Material:{0,1,2}) for (int Pick:{1,2,3})
    {
        if (Material==0 && Pick==3) continue;
        FPaths::Root=(Root/("yard-"+std::to_string(++Cases))).string();
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto& C=M.BoxRun;
        const auto Key=[&](K Input,K Chord=K::None)
        {
            M.User.Chord=Chord;
            M.Key(Input,Hz);
            M.User.Chord=K::None;
        };
        const auto Reload=[&]()
        {
            APosadkaMode Copy;
            Copy.BeginChapters();
            assert(Copy.ChapterWarning.IsEmpty() && Copy.Chapters.Book.Encode()==B.Encode());
            assert(!Copy.bBoxMenu && !Copy.CheckSet.Active && !Copy.BoxRun.Running());
        };
        for (int N:{3,Helped ? 1:2,1,1,3,3,Material==1 ? 3:1,Material==2 ? 3:1,3,1})
            assert(B.Record(N,true));
        M.Story.Lead=Friend ? Hero::Utyug:Hero::Tsarev;
        M.SaveChapters();
        assert(B.Page==10 && std::string_view(M.ChapterPoint())=="гараж");
        Key(K::E);
        assert(!C.Running());
        C.Ready=true;
        M.Stage=false;
        Key(K::E);
        assert(!C.Running());
        M.Stage=true;
        M.Here.B=1.61;
        Key(K::E);
        assert(!C.Running());
        M.Here.B=0.;
        M.Here.Ahead=-1.;
        Key(K::E);
        assert(!C.Running());
        M.Here.Ahead=1.;
        Key(K::E,K::One);
        assert(!C.Running() && !M.Spotters);
        for (K Abort:{K::F,K::PageDown,K::G,K::F6,K::M,K::R,K::BackSpace,K::None})
        {
            Key(K::E);
            assert(C.Running() && M.Spotters);
            if (Abort==K::None) M.Pursuit.Stars=2;
            Key(Abort); M.Pursuit.Stars=0;
            assert(!C.Running() && !M.Spotters && B.Page==10);
        }
        Key(K::E);
        M.Here.S=24.; Key(K::E);
        assert(C.Now==Phase::Miss && B.Page==10);
        Key(K::BackSpace);
        M.Here.S=0.;
        M.Here.B=Tow ? 0.:-.68;
        Key(K::E);
        assert(C.Running());
        M.User.Key=K::Tab;
        assert(M.TickChapters(1.f/Hz));
        M.Steady=false;
        for (int I=1;I<=12*Hz;++I)
        {
            const double S=2.*I/Hz;
            M.Here={S,Tow ? 0.:1.36*Smooth((S-10.)/5.)-.68,1.,0.,7.2,108.};
            Key(I>=Hz && I<2*Hz ? K::Tab:K::None);
            assert(C.Here.S==M.Here.S);
            if (I==Hz*4) Reload();
            if (C.Now==Phase::Scrape) break;
        }
        assert(C.Now==(Tow ? Phase::Scrape:Phase::Finish));
        Key(K::E);
        assert(B.Page==10);
        M.Steady=true;
        M.Here.Kmh=0.;
        Key(K::E,K::Two);
        assert(B.Page==10 && C.Running() && M.Spotters);
        Key(K::E);
        assert(M.Scrapes==int(Tow));
        assert(B.Page==11 && B.First(10)==!Tow && B.FullFare()==(Tow && !Helped));
        assert(!M.Spotters && !C.Running());
        Reload();
        M.Car->At.X=4500.1;
        Key(K::E);
        assert(!M.bBoxMenu);
        if (Material)
        {
            Key(K::I);
            Key(K::Three);
            assert(B.Page==11 && M.Chapters.Open && !M.bBoxMenu);
            M.Car->At.X=4500.;
            Key(K::Three);
            assert(B.Page==11 && !M.Chapters.Open && M.bBoxMenu && M.CheckSet.Active);
            Key(K::BackSpace);
            assert(!M.bBoxMenu && B.Page==11);
        }
        M.Car->At.X=4500.;
        Key(K::E,K::Three);
        assert(!M.bBoxMenu);
        Key(K::E);
        Key(K::One,K::Two);
        Key(K::Two,K::Three);
        Key(K::Three,K::E);
        assert(M.bBoxMenu && B.Page==11 && !M.CheckSet.Active);
        Key(K::Three);
        if (!Material) assert(!M.CheckSet.Active && B.Page==11);
        else
        {
            assert(M.CheckSet.Active && M.CheckSet.Tape==(Material==1));
            Key(K::M);
            assert(!M.bBoxMenu && !M.CheckSet.Active);
            Key(K::E); Key(K::Three);
            M.Steady=false; Key(K::None); M.Steady=true;
            assert(!M.bBoxMenu && B.Page==11);
            Key(K::E);
        }
        if (Pick!=3) Key(Pick==1 ? K::One:K::Two);
        else
        {
            Key(K::Three);
            const auto Play=[&](int Mask)
            {
                const int Before=M.Responses;
                for (int I=0;I<10*Hz;++I)
                {
                    const int Cue=M.CheckSet.Window();
                    // Смешанные нажатия до конца пропущенного окна не ставят сет на паузу.
                    if (Cue && !(Cue&Mask)) Key(K::E,K::One);
                    else Key(Cue ? K::E:K::None);
                    assert(B.Page==11);
                }
                assert(M.CheckSet.Hits==Mask && M.Responses==Before+3);
                assert(!M.CheckSet.Active && M.CheckSet.Success()==(Mask==7));
                ++Checks;
            };
            Play(5);
            Key(K::E);
            assert(M.bBoxMenu && M.CheckSet.T==0.);
            Key(K::Three);
            Play(0);
            Key(K::R);
            Play(7);
            Reload();
            Key(K::E,K::Three);
            assert(B.Page==11 && M.bBoxMenu && M.CheckSet.Success());
            Key(K::E);
        }
        assert(B.Page==12 && B.Choice[11]==Pick && !M.bBoxMenu && !M.CheckSet.Active);
        assert(M.Story.Lead==(Friend ? Hero::Utyug:Hero::Tsarev));
        Reload();
        for (int Release:{1,2,3})
        {
            auto Copy=B;
            assert(Copy.Record(Release,true));
            const bool Duet=Pick==3 && Release!=2;
            assert(Copy.OptionsNow().Count()==(Duet ? 3:2));
            assert(Copy.Record(3,true)==Duet);
            if (Duet)
            {
                assert(std::string_view(Copy.Recall()).find("Бати")!=std::string_view::npos);
                assert(Copy.Undo() && Copy.Undo() && Copy.Encode()==B.Encode());
            }
        }
    }
    std::printf("Boxes: %d drives, %d sets, retries, leader, costs, save and crowd OK\n",Cases,Checks);
}
