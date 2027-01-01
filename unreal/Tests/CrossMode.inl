// №93. Вход со стоянки за Утюга. Результат постановки и короткого
// выбора в журнале должен совпасть вплоть до последнего байта файла.
static void CrossRuns(const fs::path& Root)
{
    using P=PosadkaSummit::Phase;
    using PosadkaChapters::Trust;
    FPaths::Root=(Root/"cross").string();
    assert(fs::create_directories(Root/"cross"/"SaveGames"));
    std::ofstream Csv(Root/"cross.csv");
    Csv<<"hz,plan,score,violent,garage,deal,pick,utug,ending,money,adapted,arrival_ms,answer_ms,action_ms,bytes\n";
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    int Runs=0,Swaps=0,Chords=0,Replays=0,Lost=0;
    int Tapes[3]{};
    for (int Hz:{30,60,120})
    {
        int Ends[11]{};
        // На допросе не было звонка, записали обещание в протокол или
        // узнали ритм. Во всех случаях доверие меняют ранние решения.
        for (int Plan:{1,8,11}) for (int Disputes:{0,4,8})
        for (bool Violent:{false,true}) for (bool Funded:{false,true}) for (int Captain:{1,2})
        {
            auto B=DeskReview::Book(Plan);
            constexpr int Past[]{4,12,22,24,45,49,66,76};
            for (int I=0;I<Disputes;++I) B.Choice[Past[I]]=2;
            B.BothNamed=Plan==11;
            B.Choice[26]=Violent ? 2:1;
            B.Choice[59]=Funded ? 1:2;
            assert(B.Record(DeskReview::Choice(Plan),true));
            B.Answered=DeskReview::Path(Plan).Matched;
            assert(B.Record(Captain,false) && B.Page==93);
            const auto Disk=B.Encode();
            const auto Bond=Disputes==0 ? Trust::InSync:Disputes==4 ? Trust::Partners:Trust::Split;
            const bool Split=Bond==Trust::Split,Deal=Captain==1;
            assert(B.History().Bond==Bond && (B.History().GarageDollars>=PosadkaChapters::GarageTarget)==Funded);
            const int Count=Deal || Split ? 3:2;
            assert(B.OptionsNow().Count()==Count);
            for (int Pick=1;Pick<=Count;++Pick)
            {
                std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
                APosadkaMode M;
                M.Story.Lead=Hero::Utyug;
                M.BeginChapters();M.Auto.DriverSeat.Partner=true;
                M.Auto.At={PosadkaPardon::Venue.X*100.,PosadkaPardon::Venue.Y*100.,0.};
                auto& V=M.Motel.Summit;
                auto& R=M.Chapters.Book;
                const bool Tape=Deal && !Split && Pick==3;
                const bool Copy=Tape && Plan!=1;
                const int TapeCue=!Copy ? 49:B.BothNamed ? 51:50;
                int Frames=0;
                const auto Key=[&](K A=K::None,K Other=K::None)
                {
                    M.User.Key=A;M.User.Chord=Other;
                    const bool Active=V.Active();
                    if (!M.TickChapters(1.f/Hz)) {assert(!Active);M.TickDuo();}
                    M.User.Key=M.User.Chord=K::None;
                    assert(M.ChapterWarning.IsEmpty() && ++Frames<145*Hz);
                    assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
                    if (!V.Active()) {assert(!M.Motel.Active() && !M.AirCue);return;}
                    assert(M.Motel.Number==93 && V.LastScene() && V.Cue()==M.AirCue && !M.Chapters.Open);
                    assert(R.Page==93 && !R.Choice[93] && !R.TapeCopy && M.ChapterDisk==Disk);
                    assert(V.DuoCredit==B.BothNamed && (V.Cue()>=49 && V.Cue()<=51)==V.AtTape());
                    assert((V.Cue()==52)==V.AtLegacy());
                    assert(V.WantsFriend()==M.Auto.DriverSeat.Partner && V.Split==Split && V.Bond==Bond);
                    assert(V.Phone==B.HasLawyerCall() && V.Protocol==B.Extra(91) && V.Answered==B.Answered);
                    assert(V.DealMade==Deal && int(V.Options().size())==Count);
                };
                const auto Unchanged=[&]()
                {
                    assert(!R.Result() && R.Page==93 && R.Encode()==Disk && M.ChapterDisk==Disk && Read()==Disk);
                };
                const auto Enter=[&]()
                {
                    if (M.Chapters.Open) Key(K::I);
                    if (M.Story.Lead!=Hero::Utyug) Key(K::Tab);
                    assert(!V.Active() && M.Auto.DriverSeat.Partner);
                    Key(K::E);assert(V.Now==P::Arrival && V.Pass && !V.Pick && !V.CopyTape && V.T==0.);
                };
                const auto Select=[&]()
                {
                    assert(V.Now==P::Arrival);
                    const int Start=Frames;
                    while (V.Now==P::Arrival) Key();
                    assert(Frames-Start==9*Hz+int(std::ceil(.08*Hz)));
                    assert(V.Now==P::Select && V.Pass && V.SwitchBack()==Split);
                    if (Split)
                    {
                        for (K A:{K::One,K::Two,K::Three}) {Key(A);assert(V.SwitchBack() && !V.Pick);}
                        M.Auto.DriverSeat.Ready=false;Key(K::Tab);M.Auto.DriverSeat.Ready=true;
                        assert(V.Blocked && V.SwitchBack());
                        M.Auto.Speed.X=50.;Key(K::Tab);M.Auto.Speed.X=0.;
                        assert(V.Blocked && V.SwitchBack());
                        Key(K::Tab,Digit(Pick));assert(V.SwitchBack());
                        Key(K::Tab);assert(!V.Blocked && !V.SwitchBack());
                        ++Swaps;
                    }
                    Key(K::Tab);assert(V.Now==P::Select && V.Pass!=Split);
                    if (Count==2) {Key(K::Three);assert(V.Now==P::Select);}
                };
                const auto Mixed=[&]()
                {
                    const auto Now=V.Now;
                    const int Before=V.Pick;
                    const bool Permission=V.CopyTape;
                    constexpr K Actions[]{K::E,K::Tab,K::I,K::R,K::BackSpace,K::Enter,K::One,K::Two,K::Three};
                    for (size_t I=0;I<std::size(Actions);++I) for (size_t J=I+1;J<std::size(Actions);++J)
                    {
                        Key(Actions[I],Actions[J]);
                        assert(V.Now==Now && V.Pick==Before && V.Pass!=Split && V.CopyTape==Permission);
                        ++Chords;
                    }
                    Unchanged();
                };
                const auto Answer=[&]()
                {
                    Key(Digit(Pick));assert(V.Now==P::Confirm && V.Pick==Pick && V.CanCopy()==Tape && !V.CopyTape);
                    for (int I=0;I<Hz*2/5;++I)
                    {
                        assert(!V.CanAgree());
                        Key(I==2 && (V.CanFeed() || Tape) ? K::E:K::Enter);assert(V.Now==P::Confirm);
                        assert(V.CopyTape==(Tape && I>=2));
                    }
                    if (Tape)
                    {
                        // Переход через границу трёхсекундного цикла не должен сбросить E.
                        for (int I=2*Hz/5;I<3*Hz;++I) Key();
                        assert(V.T==0. && V.CanCopy() && V.CopyTape);
                        if (!Copy) Key(K::E);
                        assert(V.CopyTape==Copy);
                    }
                    assert(V.CanAgree());
                    Key(K::Enter);assert(V.Now==P::Answer && V.Pick==Pick && V.Pass!=Split);
                };
                const int Tail=6*Hz+int(std::ceil(.08*Hz));
                const int Action=(Split || Deal ? 9:12)*Hz+int(std::ceil(.08*Hz));
                int Attempts=0;
                auto Preview=B;
                assert(Preview.Record(Pick,false));
                const int Predicted=int(Preview.Result()->Id);
                const auto Last=[&]()
                {
                    for (int I=1;I<Tail;++I) Key();
                    assert(V.Now==P::Answer && V.Pick==Pick);
                    Unchanged();
                    const auto Scene=Split ? P::Apart:Deal ? P::Stairs:P::Wave;
                    Key();
                    assert(V.T==0. && V.Cue()==(Split && !Deal ? 26:23)+Predicted && !V.TriedBeat && !V.Rhythm);
                    assert(Split ? V.AtApart() && !V.Pass:Deal ? V.AtStairs():V.AtWave() && V.WaveEnding==Predicted);
                    ++Attempts;
                    for (int I=1;I<Action;++I)
                    {
                        assert(V.Now==Scene && V.Speak().Actor==-1 && V.Pass!=Split);
                        if (Scene==P::Wave)
                        {
                            if (I==Hz && Attempts==1) {Key(K::E);continue;}
                            if (I==Hz*8/5)
                            {
                                Key(K::E,Attempts==2 ? K::Three:K::None);
                                assert(V.Rhythm==(Attempts==3) && V.TriedBeat==(Attempts!=2));
                                continue;
                            }
                        }
                        Key(I==4*Hz ? K::Three:I==6*Hz ? K::Enter:K::None);
                    }
                    assert(V.Now==Scene && V.Pick==Pick);
                    assert(V.Rhythm==(Scene==P::Wave && Attempts==3));
                    if (Predicted==1)
                    {
                        Key();
                        assert(V.Now==P::Bog && V.Feed && V.Cue()==(!B.Extra(86) ? 42:B.Extra(91) ? 44:43));
                        for (int I=1;I<Tail;++I)
                        {
                            assert(V.AtBog() && V.Feed && V.Speak().Actor==-1);
                            Key(I==Hz ? K::E:K::None);
                        }
                        Unchanged();
                    }
                    if (Predicted==2)
                    {
                        Key();
                        assert(V.Now==P::Order && V.Pass && V.Cue()==45 && !V.ShareRun);
                        const int Span=3*Hz+int(std::ceil(.08*Hz));
                        for (int I=1;I<Span;++I)
                        {
                            if (I==Hz) Key(K::E,Attempts==1 ? K::Three:K::None);
                            else Key(I==1 || I==Span-2 ? K::E:K::None);
                        }
                        assert(V.ShareRun==(Attempts!=1));
                        Key();
                        assert(V.Now==P::Departure && V.Cue()==(Attempts==1 ? 46:V.Known ? 48:47));
                        for (int I=1;I<Tail;++I)
                        {
                            assert(V.AtStay() && V.Pass && V.Speak().Actor==-1);
                            Key(I==Hz ? K::E:K::None);
                        }
                        assert(V.ShareRun==(Attempts!=1));
                        Unchanged();
                    }
                    if (Predicted==3)
                    {
                        Key();
                        assert(Tape && V.Now==P::Tape && V.T==0. && V.Pass && !V.AtStairs());
                        for (int I=1;I<Tail;++I)
                        {
                            assert(V.AtTape() && V.Cue()==TapeCue && V.Speak().Actor<0);
                            assert(!V.CanCopy() && V.CopyTape==Copy && !V.Loop());
                            Key(I==Hz ? K::E:I==2*Hz ? K::Enter:I==3*Hz ? K::Tab:K::None);
                        }
                        assert(V.AtTape() && V.TapeTime()>5.99 && V.CopyTape==Copy);
                    }
                    if (Preview.Result()->MoneyForCar)
                    {
                        Key();assert(V.Now==P::Legacy && V.Cue()==52 && V.T==0. && V.CanLegacy() && V.MoneyForCar);
                        for (int I=1;I<Tail;++I)
                        {
                            assert(V.AtLegacy() && !V.AtWave() && V.Pass && V.Speak().Actor<0);
                            Key(I==Hz ? K::Tab:I==Hz*4 ? K::E:K::None);
                        }
                        assert(V.LegacyTime()>5.99);Unchanged();
                    }
                    if (Predicted==6)
                    {
                        const int Span=3*Hz+int(std::ceil(.08*Hz));
                        Key();
                        assert(V.Now==P::Shore && V.Answered==B.Answered && V.CanReach() && !V.Knocked && V.Cue()==38);
                        // Нажатие до подсказки и сочетание клавиш не дают сигнал.
                        for (int I=1;I<Span;++I)
                        {
                            assert(V.Now==P::Shore && V.Pass && V.Speak().Actor<0);
                            if (I==(V.Answered ? 3*Hz/10:Hz)) Key(K::E,Attempts==2 ? K::None:K::Tab);
                            else Key(I==1 || I==Span-2 ? K::E:K::None);
                        }
                        assert(V.Knocked==(Attempts==2));
                        Key();
                        assert(V.Now==P::Reply && V.Cue()==(Attempts==2 ? 40:39));
                        for (int I=1;I<Span;++I)
                        {
                            assert(V.Now==P::Reply && V.Speak().Actor<0);
                            Key(I==Hz ? K::E:K::None);
                        }
                        assert(V.AtShore() && V.Knocked==(Attempts==2) && V.Pick==2);
                    }
                    if (Predicted==7)
                    {
                        Key();
                        assert(V.Now==P::Years && V.T==0. && V.Cue()==37 && V.CanMeet());
                        for (int I=1;I<Action;++I)
                        {
                            assert(V.AtYears() && !V.AtWave() && V.Pass && V.Pick==2 && V.Speak().Actor==-1);
                            Key(I==3*Hz ? K::Tab:I==6*Hz ? K::E:K::None);
                        }
                        assert(V.Now==P::Years && V.Pick==Pick && V.Rhythm==(Attempts==3));
                    }
                    Unchanged();
                };
                Unchanged();
                M.Auto.At.Y+=234.;Key(K::E);M.Auto.At.Y-=234.;
                Key(K::E,K::Tab);assert(!V.Active() && M.Auto.DriverSeat.Partner);
                Enter();
                const int Start=Frames;
                Select();
                const int Arrival=9*Hz+int(std::ceil(.08*Hz));
                assert(Frames-Start>=Arrival);
                Mixed();
                Key(Digit(Tape ? 3:Pick==1 ? 2:1));Key(K::Enter);
                assert(V.Now==P::Confirm && (V.Pick==Pick)==Tape);
                if (Tape) {Key(K::E);assert(V.CopyTape);}
                Mixed();
                Key(K::BackSpace);assert(V.Now==P::Select && !V.Pick && V.Pass!=Split && !V.CopyTape);
                Key(Digit(Pick));
                if (Tape) {Key(K::E);assert(V.CopyTape);}
                Key(K::I);
                assert(!V.Active() && M.Chapters.Open);Unchanged();

                Enter();Select();Answer();Last();
                Key(K::R);assert(V.Now==P::Arrival && V.Pass && !V.Blocked && !V.Pick && !V.Feed && !V.ShareRun && !V.CopyTape);
                ++Replays;
                Select();Answer();Last();
                // Смена владельца камеры на последнем кадре до записи.
                M.Camera=false;Key();M.Camera=true;
                assert(!V.Active() && !M.Chapters.Open);Unchanged();
                ++Lost;
                Enter();Select();Answer();Last();
                Key(Digit(Pick==1 ? 2:1));
                assert(!V.Active() && R.Finished() && M.Chapters.Open && R.Choice[93]==Pick);
                const auto Saved=Read();
                const auto End=R.Result();
                const int Swim=Violent ? 5:Funded && Bond==Trust::InSync ? 7:6;
                const int Expected=Split ? 7+Pick:Deal ? Pick:Pick==1 ? 4:Swim;
                assert(End && int(End->Id)==Expected && M.Auto.DriverSeat.Partner!=Split);
                assert(End->MoneyForCar==((Expected==4 || Expected==5) && Funded));
                assert(End->Adapted==(Split || (Expected==6 && Funded)));
                assert(Saved==R.Encode() && Saved==M.ChapterDisk && Saved.size()==Disk.size()+1);

                // Холодное чтение результата и откат на одну страницу.
                // Прежняя короткая читка записывает в точности тот же исход.
                APosadkaMode Load;
                Load.BeginChapters();
                const auto& Book=Load.Chapters.Book;
                assert(Book.Encode()==Saved && Book.Result() && Book.Result()->Id==End->Id);
                assert(Book.HasSharedRun()==(Expected==2));
                assert(Book.TapeCopy==Copy && Book.HasTapeCopy()==Copy && Book.BothNamed==B.BothNamed);
                if (Tape)
                {
                    assert(Saved[Saved.size()-2]==(Copy ? 'd':'3'));
                    assert(bool(Book.TrackNote())==Copy);
                    if (Copy) assert((std::string_view(Book.TrackNote()).find("Утюг")!=std::string_view::npos)==B.BothNamed);
                    ++Tapes[TapeCue-49];
                }
                const auto Journal=[&](K A)
                {
                    Load.User.Key=A;
                    assert(Load.TickChapters(1.f/Hz));
                    Load.User.Key=K::None;
                    assert(Load.ChapterWarning.IsEmpty() && Load.Chapters.Open && !Load.Motel.Active());
                };
                Journal(K::I);Journal(K::BackSpace);
                assert(Book.Page==93 && !Book.TapeCopy && !Book.TrackNote() && Book.Encode()==Disk && Read()==Disk);
                Journal(Digit(Pick));
                auto ReadingOnly=Saved;
                if (Predicted==1)
                {
                    assert(ReadingOnly[Saved.size()-2]=='b');
                    ReadingOnly[Saved.size()-2]='1';
                }
                if (Predicted==2)
                {
                    assert(ReadingOnly[Saved.size()-2]=='c');
                    ReadingOnly[Saved.size()-2]='2';
                }
                if (Copy) ReadingOnly[Saved.size()-2]='3';
                assert(!Book.SharedRun && !Book.BoxFeed && !Book.TapeCopy && Book.Finished() && Book.Encode()==ReadingOnly && Read()==ReadingOnly);
                Csv<<Hz<<','<<Plan<<','<<B.Friendship()<<','<<Violent<<','<<B.History().GarageDollars<<','
                   <<Deal<<','<<Pick<<','<<M.Auto.DriverSeat.Partner<<','<<Expected<<','<<End->MoneyForCar<<','
                   <<End->Adapted<<','<<1000.*Arrival/Hz<<','<<1000.*Tail/Hz<<','<<1000.*((Predicted==1 || Predicted==3 || Preview.Result()->MoneyForCar ? Tail:Predicted==2 ? Tail+3*Hz+int(std::ceil(.08*Hz)):0)+Action*(Predicted==7 ? 2:1)+(Predicted==6 ? 2*(3*Hz+int(std::ceil(.08*Hz))):0))/Hz<<','<<Saved.size()<<'\n';
                ++Ends[Expected];++Runs;
            }
        }
        for (int I=1;I<=10;++I) assert(Ends[I]>0);
    }
    for (int N:Tapes) assert(N==24);
    Csv.close();
    assert(Csv.good() && Runs==576 && Replays==Runs && Lost==Runs && Chords==72*Runs);
    std::printf("Cross: %d endings reloaded, %d handovers, %d mixed inputs, %d replays, %d camera losses\n",
        Runs,Swaps,Chords,Replays,Lost);
}
