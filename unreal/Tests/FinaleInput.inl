// №92–93. После протокола №91 читка доступна обоим водителям.
// Одновременные действия нельзя передавать дальше как отдельный выбор или Tab.
void FinaleInputRuns(const fs::path& Root)
{
    FPaths::Root=(Root/"finale-input").string();
    assert(fs::create_directories(Root/"finale-input"/"SaveGames"));
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Digit=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    const auto Append=[](const std::string& S,int I){return S.substr(0,S.size()-1)+char('0'+I)+'.';};
    auto Book=DeskReview::Book(24);
    assert(Book.Record(3,false) && Book.Page==92 && Book.Extra(91) && !Book.Answered);
    const auto Start=Book.Encode();
    std::ofstream Csv(Root/"finale-input.csv");
    Csv<<"hz,utug,page,choice92,chords,options,bytes\n";
    int Mixed=0,Pages=0,Ends=0;
    for (int Hz:{30,60,120}) for (Hero Lead:{Hero::Tsarev,Hero::Utyug})
    {
        const bool Partner=Lead==Hero::Utyug;
        const auto Tick=[&](APosadkaMode& M,K A,K B=K::None)
        {
            M.User.Key=A;M.User.Chord=B;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=M.User.Chord=K::None;
            assert(M.ChapterWarning.IsEmpty());
        };
        const auto Check=[&](APosadkaMode& M,int Page,const std::string& Disk,bool Open=true)
        {
            const auto& R=M.Chapters.Book;
            assert(R.Page==Page && R.Extra(91) && R.HasLawyerCall() && !R.Answered);
            assert(M.Chapters.Open==Open && !M.Chapters.Reply.Active() && M.Chapters.Tape<0.);
            assert(M.Story.Lead==Lead && M.Auto.DriverSeat.Partner==Partner && M.ChapterRole());
            assert(!M.DeskOrder.Active() && !M.Motel.Active() && !M.PipeSound);
            assert(R.Encode()==Disk && M.ChapterDisk==Disk && Read()==Disk);
            assert(bool(R.Result())==(Page==94));
        };
        const auto Open=[&](APosadkaMode& M,int Page,const std::string& Disk)
        {
            M.Story.Lead=Lead;
            M.BeginChapters();
            M.Auto.DriverSeat.Partner=Partner;
            Check(M,Page,Disk,false);
            Tick(M,K::I);
            Check(M,Page,Disk);
        };
        const auto Probe=[&](APosadkaMode& M,int Page,const std::string& Disk)
        {
            const auto& R=M.Chapters.Book;
            const auto Before=R.Choice;
            const int Count=R.OptionsNow().Count();
            constexpr K Keys[]={K::One,K::Two,K::Three,K::Tab,K::I,K::Enter,K::E,K::BackSpace};
            const int Initial=Mixed;
            for (size_t I=0;I<std::size(Keys);++I) for (size_t J=I+1;J<std::size(Keys);++J)
            {
                Tick(M,Keys[I],Keys[J]);
                Check(M,Page,Disk);
                assert(R.Choice==Before && R.OptionsNow().Count()==Count && !M.Chapters.Bend.Active());
                ++Mixed;
            }
            // Одиночные клавиши сохраняют прежний смысл. Возвращаем того же водителя.
            Tick(M,K::Tab);
            assert(M.Story.Lead!=Lead && M.Auto.DriverSeat.Partner!=Partner);
            assert(M.Chapters.Open && R.Encode()==Disk && Read()==Disk);
            Tick(M,K::Tab);Check(M,Page,Disk);
            Tick(M,K::I);Check(M,Page,Disk,false);
            Tick(M,K::I);Check(M,Page,Disk);
            for (K Single:{K::Enter,K::E,K::None}) {Tick(M,Single);Check(M,Page,Disk);}
            if (Page==92)
            {
                assert(M.Chapters.Bend.Active());
                Tick(M,K::BackSpace);Check(M,Page,Disk);
                assert(!M.Chapters.Bend.Active());
            }
            if (Count==2) {Tick(M,K::Three);Check(M,Page,Disk);}
            assert(Mixed-Initial==28);
            Csv<<Hz<<','<<Partner<<','<<Page<<','<<int(R.Choice[92])<<','<<Mixed-Initial<<','
               <<Count<<','<<Disk.size()<<'\n';
            ++Pages;
        };
        for (int Captain:{1,2})
        {
            const auto AtFinal=Append(Start,Captain);
            const int Choices=Captain==1 ? 3:2;
            for (int Last=1;Last<=Choices;++Last)
            {
                std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Start;
                {
                    APosadkaMode M;
                    Open(M,92,Start);
                    assert(M.Chapters.Book.OptionsNow().Count()==2);
                    if (Captain==1 && Last==1) Probe(M,92,Start);
                    Tick(M,Digit(Captain));Check(M,93,AtFinal);
                }
                const auto End=Append(AtFinal,Last);
                auto Reference=Book;
                assert(Reference.Record(Captain,false) && Reference.Record(Last,false) && Reference.Result());
                const auto Fate=Reference.Result()->Id;
                {
                    APosadkaMode M;
                    Open(M,93,AtFinal);
                    assert(M.Chapters.Book.OptionsNow().Count()==Choices);
                    if (Last==1) Probe(M,93,AtFinal);
                    Tick(M,Digit(Last));Check(M,94,End);
                    assert(M.Chapters.Book.Result()->Id==Fate);
                }
                // Эпилог нельзя заменить клавишей ответа. Явный откат возвращает
                // сначала прежнюю развилку, затем исходную страницу конвоя.
                APosadkaMode Cold;
                Open(Cold,94,End);
                for (K Key:{K::One,K::Two,K::Three})
                {
                    Tick(Cold,Key);Check(Cold,94,End);
                    assert(Cold.Chapters.Book.Result()->Id==Fate);
                }
                Tick(Cold,K::BackSpace);Check(Cold,93,AtFinal);
                Tick(Cold,K::BackSpace);Check(Cold,92,Start);
                Tick(Cold,Digit(Captain));Check(Cold,93,AtFinal);
                Tick(Cold,Digit(Last));Check(Cold,94,End);
                assert(Cold.Chapters.Book.Result()->Id==Fate);
                ++Ends;
            }
        }
    }
    Csv.close();
    assert(Csv.good() && Pages==18 && Mixed==504 && Ends==30);
    std::printf("FinaleInput: %d panels, %d mixed inputs blocked, %d endings reloaded and replayed\n",Pages,Mixed,Ends);
}
