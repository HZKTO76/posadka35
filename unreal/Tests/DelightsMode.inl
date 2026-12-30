// Непрерывный контроллер №30, физический файл журнала и роль после №29.
void DelightsRuns(const fs::path& Root)
{
    namespace D=PosadkaDelights;
    using D::Phase;
    using D::Foley::Event;
    FPaths::Root=(Root/"club").string();
    assert(fs::create_directories(Root/"club"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    int Runs=0,Tickets=0;
    std::ofstream CSV(Root/"delights-runs.csv");
    CSV<<"hz,mix,foot,style,pick,late_mask,hits,won,solo,ticket,help31,bytes\n";
    for (int Hz:{30,60,120}) for (int Mix:{1,2,3}) for (bool Foot:{false,true})
    for (int Style=0;Style<9;++Style) for (int Pick=1;Pick<=3;++Pick)
    {
        const auto Base=DelightsReview::History(Mix);
        const auto Before=Base.Encode();
        Store(Before);
        APosadkaMode M;
        M.BeginChapters();
        const auto Key=[&](K P){M.Key(P,Hz);};
        const auto& V=M.Motel.Show;
        auto& B=M.Chapters.Book;
        const auto Until=[&](Phase P)
        {
            for (int F=0;V.Now!=P && F<10*Hz;++F) Key(K::None);
            assert(V.Now==P && B.Page==30 && Before==Read());
        };
        Key(K::E);assert(!V.Active() && M.PassKey());
        M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
        M.Stage=false;Key(K::E);M.Stage=true;assert(!M.Motel.Active());
        M.Walker=Foot;
        Key(K::E);Key(K::Tab);assert(!V.Active() && M.ChapterRole());
        Key(K::E);M.Camera=false;Key(K::None);M.Camera=true;assert(!V.Active());
        Key(K::E);Until(Phase::Ready);
        Key(K::E);Key(K::BackSpace);assert(!V.Active() && Before==Read());
        M.ClubCues.clear();
        Key(K::E);Until(Phase::Ready);
        Key(K::E);
        assert(V.Mix==Mix && M.ClubMask==Base.StepsLate);
        const auto Music=Mix==1 ? Event::Count:Mix==2 ? Event::Clean:Event::Duet;
        assert((M.ClubCues==std::vector<Event>{Event::Doors,Event::Case,Music}));
        for (int Frame=1;Frame<6*Hz;++Frame)
        {
            bool Tap=false;
            for (int I=0;I<6;++I)
            {
                const int Ms=920+760*I+((Base.StepsLate>>I)&1u)*165;
                const int A=((Ms-220)*Hz+999)/1000,Z=((Ms+220)*Hz+999)/1000;
                const int T=Style==0 ? A:Style==1 ? Z-1:Style==2 ? A-1:Style==3 ? Z:(Ms*Hz+500)/1000;
                if ((Style==4 && I==5) || (Style==5 && I<2) || (Style==6 && I<3) || Style==7) continue;
                Tap|=T==Frame || (Style==2 && A==Frame);
            }
            M.User.HoldingE=Style==7;
            Key(Tap ? K::E:K::None);
        }
        M.User.HoldingE=false;
        const unsigned Hits=Style==2 || Style==3 || Style==7 ? 0u:Style==4 ? 31u:Style==5 ? 60u:Style==6 ? 56u:63u;
        assert(V.Now==Phase::Answer && V.Hits==Hits);
        const bool Win=Style==0 || Style==1 || Style==5 || Style==8;
        assert(V.Marked()==Win && M.ClubCues.back()==(Win ? Event::Bell:Event::Miss));
        Until(Phase::Choose);
        if (Style==8)
        {
            Key(K::E);assert(V.Now==Phase::Show && V.Hits==0 && V.Tried==0);
            Until(Phase::Choose);assert(!V.Solo() && !V.Marked());
            Key(K::R);assert(V.Now==Phase::Doors && V.Clock==0.);
            Until(Phase::Ready);Key(K::E);
            for (int I=120/Hz;I<720;I+=120/Hz)
                Key(DelightsReview::Keys(I+960,Mix).Act ? K::E:K::None);
            Until(Phase::Choose);assert(V.Hits==63);
        }
        const bool Solo=Win && Mix!=2;
        assert(V.Solo()==Solo);
        Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
        if (Pick==3 && !Solo) {assert(V.Now==Phase::Choose && !V.Choice);Key(K::One);}
        const int Choice=Pick==3 && !Solo ? 1:Pick;
        assert(V.Now==Phase::Pay && V.Choice==Choice);
        assert(M.ClubCues.back()==(Choice==3 ? Event::Solo:Choice==1 ? Event::Give:Event::Keep));
        Key(K::E);Until(Phase::Review);
        assert(V.Ticket()==(Win && Choice!=2));
        if (Style==7 && Pick==3)
        {
            Store("P35C1/1.");Key(K::E);
            assert(!M.ChapterWarning.IsEmpty() && Read()=="P35C1/1.");
            continue;
        }
        Key(K::E);assert(!M.Motel.Active() && B.Page==31 && Read()==B.Encode());
        APosadkaMode Resume;
        Resume.BeginChapters();
        auto& Book=Resume.Chapters.Book;
        assert(Book.Encode()==Read() && Book.Choice[30]==Choice);
        assert(Book.DelightsPass==(Win && Choice!=2));
        CSV<<Hz<<','<<Mix<<','<<Foot<<','<<Style<<','<<Pick<<','<<Book.StepsLate<<','<<Hits<<','
           <<Win<<','<<Solo<<','<<Book.DelightsPass<<','<<(Book.OptionsNow().Count()==3)<<','<<Read().size()<<'\n';
        ++Runs;Tickets+=Book.DelightsPass;
        Resume.Key(K::I,Hz);Resume.Key(K::BackSpace,Hz);
        assert(Book.Page==30 && !Book.DelightsPass && Read()==Before);
    }
    std::printf("Delights: %d decisions, %d laundry tickets, 18 conflicts, retry and rollback OK\n",Runs,Tickets);
}
