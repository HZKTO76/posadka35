// Стук в №91 требует метки на переезде и совместного решения в №79.
// Сравнение прямых и прерванных проходов через обе границы доверия.
void SpoolReplyRuns(const fs::path& Root)
{
    using namespace PosadkaChapters;
    FPaths::Root=(Root/"reply91").string();
    assert(fs::create_directories(Root/"reply91"/"SaveGames"));
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    std::ofstream Csv(Root/"reply-runs.csv");
    Csv<<"hz,base_trust,violent,trial,reply,restored_trust,cash,ending_mask\n";
    int Mask=0,Runs=0,Changed=0;
    for (double S:{.2799,.28,.2801,.37,.4599,.46,.4601})
    {
        WallReply Test;
        Test.Now=WallReply::State::First;Test.T=S;
        const bool On=S>=.28 && S<.46;
        assert(Test.Window()==On && Test.Step(.5,true)==(On ? 3:4) && Test.Matched()==On);
    }
    for (int Hz:{30,60,120}) for (int Base:{-3,3}) for (bool Hurt:{false,true})
    {
        Reading Book;
        for (int I=0;I<91;++I)
        {
            // Из десяти решений о дружбе три или шесть ссор и публичный спор.
            const bool Dispute=I==4 || I==12 || I==22 || (Base<0 && (I==24 || I==45 || I==49));
            assert(Book.Record(Dispute || I==50 || (I==26 && Hurt) ? 2:I==79 ? 3:1,true));
            if (I==78) Book.RailMark=true;
        }
        const auto Previous=Book.Encode();
        assert(Book.CanReply() && Book.Friendship()==Base-1);
        for (int Trial=0;Trial<6;++Trial)
        {
            Store(Previous);
            APosadkaMode M;
            auto& R=M.Chapters.Book;
            auto& Tap=M.Chapters.Reply;
            M.Story.Lead=Hero::Tsarev;M.BeginChapters();
            const auto Key=[&](K A,K B=K::None)
            {
                M.User.Key=A;M.User.Chord=B;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=M.User.Chord=K::None;
            };
            const auto Wait=[&](int Count){for (int I=0;I<Count;++I) Key(K::None);};
            const auto Example=[&]()
            {
                Key(K::E);
                assert(M.PipeSound==1 && !Tap.Matched());
                Key(K::E);assert(M.PipeSound==1);
                Wait(4*Hz/5-1);
                assert(Tap.Now==WallReply::State::Ready);
                Key(K::E);assert(M.PipeSound==2);
            };
            // После загрузки №91 на месте Утюг. Переключимся на Царёва
            // и убедимся, что он по-прежнему не может отвечать за друга.
            assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            M.Auto.DriverSeat.Partner=true;
            Key(K::I);Key(K::Tab);Key(K::E);
            assert(M.Chapters.Open && M.Story.Lead==Hero::Tsarev && !M.ChapterRole() && !Tap.Active());
            Key(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
            Key(K::E,K::One);Key(K::E,K::BackSpace);Key(K::E,K::I);
            assert(R.Page==91 && M.Chapters.Open && !Tap.Active());
            if (Trial)
            {
                Example();Wait(Hz/10);Key(K::E);
                assert(M.PipeSound==4 && !Tap.Matched() && Read()==Previous);
                Example();Wait(Hz/2);assert(Tap.Now==WallReply::State::Miss);
                Key(K::I);assert(!Tap.Active() && !M.PipeSound);
                Key(K::I,K::E);assert(M.Chapters.Open && !Tap.Active() && !M.PipeSound);
                Example();Key(K::Tab);assert(!Tap.Active() && !M.PipeSound);
                Key(K::Tab);Example();M.Pursuit.Stars=1;Key(K::None);M.Pursuit.Stars=0;
                assert(!Tap.Active() && !M.PipeSound && !M.Chapters.Open);
                Key(K::I);Example();
                if (Trial==1) Wait(Hz);
                else
                {
                    const int Frame=Trial==2 ? int(std::ceil(.28*Hz)):Trial==3 ? int(std::ceil(.46*Hz))-1:int(std::lround(.37*Hz));
                    Wait(Frame-1);
                    assert(Tap.Window());Key(K::E);
                    assert(Tap.Matched() && M.PipeSound==3 && Read()==Previous);
                    Key(K::Tab,K::One);Key(K::Tab,K::BackSpace);
                    assert(Tap.Matched() && M.PipeSound==3 && Read()==Previous && M.ChapterRole());
                    if (Trial==5)
                    {
                        Key(K::I);Key(K::I);
                        assert(!Tap.Active() && !M.PipeSound);
                    }
                }
            }
            const bool Good=Trial==2 || Trial==3;
            const int Answer=Trial==4 ? 2:1;
            Key(Answer==2 ? K::Two:K::One);
            assert(R.Page==92 && !Tap.Active() && M.PipeSound==(Good ? 3:0) && R.Answered==Good);
            assert(M.Tap==int(!Good && Answer==1));
            const auto Saved=Read();
            assert(Saved==R.Encode() && Saved[Saved.size()-2]==(Good ? 'h':'0'+Answer));
            Reading Cold;
            assert(Cold.Decode(Saved) && Cold.Answered==Good && Cold.Encode()==Saved);
            assert(Cold.Friendship()==Base+Good-(Answer==2 ? 2:0));
            assert((std::string_view(Cold.Recall()).find("второе место")!=std::string_view::npos)==Good);
            int Possible=0;
            for (int Captain:{1,2})
            {
                auto Place=Cold;
                assert(Place.Record(Captain,true));
                for (int Last=1;Last<=Place.OptionsNow().Count();++Last)
                {
                    auto End=Place;
                    assert(End.Record(Last,true) && End.Result());
                    Reading Load;
                    assert(Load.Decode(End.Encode()) && Load.Result()->Id==End.Result()->Id);
                    Possible|=1<<(int(Load.Result()->Id)-1);
                }
            }
            if (Base<0) assert((Possible==0x380)==!Good);
            if (Base>0 && !Hurt) assert(bool(Possible&64)==Good);
            Csv<<Hz<<','<<Base<<','<<Hurt<<','<<Trial<<','<<Good<<','<<Cold.Friendship()<<','
               <<Cold.History().GarageDollars<<','<<Possible<<'\n';
            Mask|=Possible;Changed+=Good;++Runs;
            Key(K::BackSpace);assert(Read()==Previous && !R.Answered && R.Page==91 && !M.PipeSound);
        }
    }
    assert(Runs==72 && Changed==24 && Mask==0x3ff);
    for (int Path:{0,1,2})
    {
        auto B=SpoolReview::Book(true,false);assert(B.Record(1,true));B.RailMark=Path>0;
        assert(B.Record(Path==2 ? 2:1,true));
        while (B.Page<91) assert(B.Record(1,true));
        const auto S=B.Encode();
        assert(!B.CanReply() && !B.Decode(S.substr(0,S.size()-1)+"h.") && B.Encode()==S);
    }
    std::printf("WallReply: %d trials, %d new answers, 7 + 3 outcomes\n",Runs,Changed);
}
