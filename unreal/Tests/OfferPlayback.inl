// №91. Проверяем управление копией звонка в живом TickChapters, отдельно от стука.
void OfferPlaybackRuns(const fs::path& Root)
{
    using namespace PosadkaChapters;
    FPaths::Root=(Root/"offer-replay").string();
    assert(fs::create_directories(Root/"offer-replay"/"SaveGames"));
    std::ofstream Csv(Root/"offer-replay.csv");
    Csv<<"hz,reply,clock,called,interrupt,frames,final_page\n";
    int Runs=0,Played=0;
    for (int Hz:{30,60,120}) for (bool Rhythm:{false,true})
    for (bool Heard:{false,true}) for (bool Called:{false,true})
    for (int Cancel=0;Cancel<(Heard && Called ? 8:1);++Cancel)
    {
        Reading Book;
        for (int N=0;N<91;++N)
        {
            assert(Book.Record(N==79 && Rhythm ? 3:N==90 && !Called ? 2:1,true));
            if (N==78) Book.RailMark=Rhythm;
        }
        Book.PardonClock=Heard;
        const auto File=Book.Encode();
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<File;
        APosadkaMode M;M.BeginChapters();
        M.Auto.DriverSeat.Partner=true;
        auto& C=M.Chapters;
        const auto Key=[&](K A,K B=K::None)
        {
            M.User.Key=A;M.User.Chord=B;
            if (!M.TickChapters(1.f/Hz)) M.TickDuo();
            M.User.Key=M.User.Chord=K::None;
            assert(M.ChapterWarning.IsEmpty());
        };
        const auto Quiet=[&](){assert(C.Tape<0. && M.PardonCues.empty());};
        Key(K::I);Key(K::Tab);Key(K::Enter);Quiet();
        Key(K::Tab);Key(K::Enter,K::E);Quiet();
        assert(C.Book.CanReply()==Rhythm && !C.Reply.Active());
        Key(K::Enter);
        int Frames=0;
        if (!Heard || !Called) Quiet();
        else
        {
            ++Played;
            assert(C.Tape==0. && M.PardonCues.size()==1);
            const int At=Cancel ? 2*Hz:9*Hz;
            for (int I=1;I<=At;++I)
            {
                assert(C.Tape>=0. && std::abs(C.Tape-(I-1)/double(Hz))<1.e-5 && !C.Reply.Active());
                ++Frames;
                if (I==1) Key(K::E);
                else if (I==2) Key(K::Enter,K::Three);
                else if (I==3) Key(K::Tab,K::Enter);
                else if (I!=At || !Cancel) Key(K::None);
                else if (Cancel==1) Key(K::Enter);
                else if (Cancel==2) Key(K::I);
                else if (Cancel==3) Key(K::Tab);
                else if (Cancel==4) {M.Pursuit.Stars=1;Key(K::None);}
                else if (Cancel==5) Key(K::BackSpace);
                else if (Cancel==6) Key(K::Three);
                else Key(K::Two);
            }
            Quiet();
            assert(C.Book.Page==(Cancel==5 ? 90:Cancel>=6 ? 92:91));
            if (!Cancel && Rhythm)
            {
                Key(K::E);Key(K::Enter);
                assert(C.Reply.Active() && M.PipeSound==1);
                Quiet();
            }
        }
        std::string Disk;
        assert(ReadChapters(Disk) && Disk==C.Book.Encode());
        if (Cancel<5) assert(Disk==File);
        Csv<<Hz<<','<<Rhythm<<','<<Heard<<','<<Called<<','<<Cancel<<','<<Frames<<','<<C.Book.Page<<'\n';
        ++Runs;
    }
    assert(Runs==66 && Played==48);
    std::printf("OfferPlayback: %d checks, %d excerpts, 7 interruptions, separate taps\n",Runs,Played);
}
