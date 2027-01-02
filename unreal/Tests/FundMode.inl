// №59. Файлы журнала настоящие, заглушки только для движка и вывода сцены.
void FundRuns(const fs::path& Root)
{
    namespace X=PosadkaFund;
    using P=X::Phase;
    using Hero=PosadkaStory::Hero;
    FPaths::Root=(Root/"box59").string();
    assert(fs::create_directories(Root/"box59"/"SaveGames"));
    const auto Store=[](const std::string& Text){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Text;};
    const auto Read=[](){std::string Text;assert(ReadChapters(Text));return Text;};
    const auto Number=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    std::ofstream Csv(Root/"fund-runs.csv");
    Csv<<"hz,charges,first,pick,dollars,restores,replies,bytes\n";
    int Runs=0,Bad=0,Resumes=0,Conflicts=0,Tails=0;
    for (int Charges=0;Charges<8;++Charges)
    {
        auto B=AdvanceReview::Book(1);
        if (Charges&2) B.Choice[36]=2;
        while (B.Page<59)
        {
            const int N=B.Page;
            const bool Transfer=(N==53 || N==54) && !(Charges&1);
            assert(B.Record(Transfer || (N==56 && (Charges&2)) || (N==57 && (Charges&4)) ? 2:1,true));
            if (N==58) B.ExchangeYard=Charges%3;
        }
        const auto Original=B.Encode();
        PosadkaChapters::Reading Copy;
        assert(Copy.Decode(Original) && Copy.Choice==B.Choice);
        const int Loss=((Charges&1)+((Charges>>1)&1)+(Charges>>2)*2)*50000;
        const auto Protect=[&](const std::string& Entry)
        {
            Store(Entry);APosadkaMode Fail;Fail.BeginChapters();
            assert(!Fail.ChapterWarning.IsEmpty() && !Fail.FundOrder.Active() && !Fail.Chapters.Book.Page);
            Fail.SaveChapters();assert(Read()==Entry);++Bad;
        };
        for (const auto* Prefix:{"F59/","F59/0100/","F59/1102/","F59/3130/","F59/3233/","F59/3205/",
            "F59/3010/","F59/3311/","F59/3141/","F59/310A/","F59/3111-","F59/3100/?"})
            Protect(Prefix+Original);
        auto Prev=B;assert(Prev.Undo());
        auto Next=B;assert(Next.Record(1,true));
        Protect("F59/3100/"+Prev.Encode());Protect("F59/3100/"+Next.Encode());
        for (int First:{1,2}) for (int Pick:{1,2,3})
        {
            std::string Expected;
            for (int Hz:{30,60,120})
            {
                Store(Original);APosadkaMode M;M.BeginChapters();
                auto& V=M.Motel.Pool;
                auto& Book=M.Chapters.Book;
                auto& O=M.FundOrder;
                auto& S=M.FundSignal;
                const auto Key=[&](K Input){M.Key(Input,Hz);};
                const auto Wait=[&](int Frames){for (int I=0;I<Frames;++I) Key(K::None);};
                const auto Pairs=[&]()
                {
                    const auto Lead=M.Story.Lead;
                    const auto Disk=Read();
                    const auto Saved=O;
                    const auto State=V.Now;
                    const int Item=V.Item;
                    constexpr K Edges[]={K::Tab,K::E,K::BackSpace,K::R,K::One,K::Two,K::Three,K::Enter};
                    for (K A:Edges) for (K D:Edges) if (A<D)
                    {
                        const double Before=S.Time;
                        const bool Playing=S.Live;
                        M.User.Key=A;M.User.Chord=D;
                        assert(M.TickChapters(1.f/Hz));
                        M.User.Key=M.User.Chord=K::None;
                        assert(M.Story.Lead==Lead && O==Saved && V.Now==State && V.Item==Item && !V.Reconsider);
                        assert(S.Live==Playing && (!Playing || S.Time>Before));
                        ++Conflicts;
                    }
                    assert(Read()==Disk);
                };
                int Restarts=0;
                const auto Restore=[&]()
                {
                    const auto Saved=O;
                    const auto Disk=Read();
                    assert(O.Active() && Disk==Saved.Save(Book,"") && Disk.size()<=128);
                    O={};S={};Book={};M.BeginChapters();
                    assert(Book.Encode()==Original && O==Saved && !M.EscapeOrder.Active() && !S.Live);
                    assert(M.Story.Lead==(O.Trip ? Hero::Utyug:Hero::Tsarev));
                    Key(K::I);assert(!M.Chapters.Open);++Restarts;
                };
                const auto Resume=[&](K Stop,P Phase)
                {
                    assert(V.Progress()==O);
                    Key(Stop);assert(!V.Active() && Book.Page==59 && M.FundCues.empty());
                    Restore();Key(K::E);assert(V.Now==Phase && !V.T && V.Progress()==O);
                };
                const auto Garage=[&](){M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};};
                Garage();Pairs();
                assert(M.ChapterRole());Key(K::Tab);Key(K::E);assert(!V.Active() && !M.ChapterRole());Key(K::Tab);
                M.Steady=false;Key(K::E);assert(!V.Active());M.Steady=true;
                M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;assert(!V.Active());
                M.Auto.At.X+=(X::Radius+.01)*100.;Key(K::E);assert(!V.Active());Garage();
                M.Stage=false;Key(K::E);M.Stage=true;assert(!V.Active() && M.bFundMissing && Read()==Original);
                Key(K::E);assert(V.Now==P::Entry && !M.bFundMissing && V.Yard==B.ExchangeYard);
                Key(K::Tab);Wait(36*Hz/5-1);assert(V.Now==P::Bench && !O.Active());
                Pairs();Key(Number(First));Key(K::E);Wait(24*Hz/5-1);
                assert(V.Now==P::Inspect && !O.Active() && Read()==Original);
                Wait(1);assert(V.Now==P::Bench && V.Seen==First && V.Item!=First);
                Resume(K::M,P::Bench);Key(K::E);Wait(Hz);
                Resume(K::BackSpace,P::Bench);Key(K::E);Wait(24*Hz/5);
                assert(V.Now==P::Choose && V.Seen==3);Resume(K::I,P::Choose);
                Key(K::Tab);assert(V.Now==P::Bench);Key(K::E);Wait(24*Hz/5);
                assert(V.Now==P::Choose && V.Amount(1)==2100000-Loss && V.Amount(2)==1500000-Loss &&
                    V.Amount(3)==1950000-Loss);
                Pairs();Key(K::Three);assert(O.Trip && !V.Active() && M.ChapterRole());
                Key(K::E);assert(!V.Active() && !S.Live);
                if (Pick!=3)
                {
                    Key(K::BackSpace);assert(O.Seen==3 && !O.Trip && !O.Rally);
                    Key(K::E);assert(V.Now==P::Choose);
                }
                else
                {
                    Key(K::Tab);assert(!M.ChapterRole());Key(K::E);assert(!S.Live);
                    M.Auto.At={100.*X::Stadium.X,100.*X::Stadium.Y,0.};
                    M.Steady=false;Key(K::E);M.Steady=true;assert(!S.Live);
                    Key(K::E);Wait(Hz);Key(K::M);assert(!S.Live && !S.Miss);
                    Key(K::E);Key(K::Two);assert(S.Miss && !O.Signals);
                    Key(K::E);Wait(2*Hz);assert(S.Miss && !O.Signals);
                    Key(K::E);Wait(Hz);M.Pursuit.Stars=1;Key(K::One);M.Pursuit.Stars=0;assert(!S.Live);
                    for (int J=0;J<3;++J)
                    {
                        Restore();assert(O.Trip && O.Signals==J);
                        Key(K::E);assert(S.Live);
                        Pairs();
                        for (int F=0;F<2*Hz && !S.OnBeat(J);++F) Wait(1);
                        assert(S.Live && S.OnBeat(J));
                        Key(Number(X::Signal::Button(J)));
                        assert(M.HornReplies.back()==J+1 && S.Live==(J!=2));
                    }
                    assert((M.HornReplies==std::vector<int>{0,0,1,2,3}));
                    assert(O.Rally && !O.Trip && !O.Signals && !M.ChapterRole());
                    Garage();Key(K::E);assert(!V.Active());Key(K::Tab);
                    Key(K::E);assert(V.Now==P::Choose && V.Rally);
                    Key(K::R);assert(V.Now==P::Entry && O.Rally && !O.Seen);
                    Resume(K::F,P::Entry);Wait(36*Hz/5);
                    for (int J=0;J<2;++J) {Key(K::E);Wait(24*Hz/5);}
                }
                Key(Number(Pick));assert(V.Now==P::Answer && O.Pick==Pick);
                if (Pick==2) assert(std::string_view(V.Say(1).Id)=="m59_stage");
                Resume(K::G,P::Answer);Wait(36*Hz/5);
                assert(V.Now==P::Review && !V.Ready());Key(K::E);assert(Book.Page==59);
                const auto Prior=Read();
                Key(K::One);assert(V.Now==P::Review && V.Reconsider && O.Pick==Pick);
                Wait(24*Hz/5-3);
                assert(V.Audible() && V.Reconsider && V.Part()==1 && Read()==Prior);
                Wait(1);assert(V.Now==P::Choose && !V.Reconsider && !O.Pick);
                if (First==1)
                {
                    // Во время резерва звуковой очереди Dt может быть нулём.
                    M.WithOutput=true;Key(Number(Pick));
                    for (int I=0;I<13*Hz && !(V.Now==P::Review && M.VoiceTail.Held>0.);++I)
                        Wait(1);
                    assert(V.Now==P::Review && M.VoiceTail.Held>0. && !V.Reconsider);
                    Wait(1); // После округления Lead до float следующий шаг строго нулевой.
                    const double Before=V.T;
                    Key(K::One);
                    assert(V.Reconsider && V.Audible() && V.T==Before && Read()==Prior);
                    Wait(Hz/5);
                    assert(V.Now==P::Choose && !O.Pick && !V.Reconsider && !M.VoiceTail.End);
                    ++Tails;M.WithOutput=false;
                }
                Key(Number(Pick));Wait(12*Hz);assert(V.Ready());Pairs();
                const int Amount=(Pick==1 ? 2100000:Pick==2 ? 1500000:1950000)-Loss;
                assert(V.Amount()==Amount && Book.History().GarageDollars==0);
                Key(K::E);assert(!V.Active() && !O.Active() && Book.Page==60 && Read()==Book.Encode());
                assert(Book.History().GarageDollars==Amount && Book.Choice[59]==Pick);
                if (Expected.empty()) Expected=Read();
                assert(Read()==Expected);assert(Copy.Decode(Expected) && Copy.History().GarageDollars==Amount);
                assert(Copy.Undo() && Copy.Encode()==Original);
                Csv<<Hz<<','<<Charges<<','<<First<<','<<Pick<<','<<Amount<<','<<Restarts<<','
                   <<M.HornReplies.size()<<','<<Read().size()<<'\n';
                ++Runs;Resumes+=Restarts;
            }
        }
    }
    assert(Runs==144 && Bad==112 && Conflicts==20160 && Tails==72);
    std::printf("Fund: %d routes, %d resumes, %d malformed saves protected, %d chords, %d tails\n",
        Runs,Resumes,Bad,Conflicts,Tails);
}
