// Play-Cinema. Проверка без профиля, рядом с начатой кампанией и
// рядом с нечитаемым журналом. Решения пробной поездки остаются в памяти.
void CheckCinemaTrial(const fs::path& Root)
{
    const auto Old=FPaths::Root;
    FPaths::Root=(Root/"cinema-preview").string();
    fs::create_directories(Root/"cinema-preview"/"SaveGames");
    PosadkaChapters::Reading Existing;
    assert(Existing.Record(1,true));
    for (const auto& File:{std::string{},Existing.Encode(),std::string{"C64/bad"}})
    {
        if (!File.empty()) std::ofstream(ChapterFile().c_str(),std::ios::binary)<<File;
        for (int Hz:{30,60,120}) for (int Path:{1,2,3})
        {
            APosadkaMode Trial;
            Trial.CinemaTrial=Path;
            Trial.BeginChapters();
            const auto& B=Trial.Chapters.Book;
            const auto& V=Trial.Motel.Cinema;
            const auto Original=B.Encode();
            assert(B.Page==64 && Trial.ChapterRole() && Trial.Story.Lead==Hero::Tsarev);
            assert(Trial.ChapterDisk.empty() && !Trial.ChapterWarning.IsEmpty());
            assert(B.Choice[63]==Path && B.SharedMic==(Path!=2) && B.TicketStub==(Path!=2));
            assert(B.History().GarageDollars==(Path==1 ? 2200000:Path==2 ? 1200000:1950000));
            Trial.Auto.At={100.*PosadkaCinema::Venue.X,100.*PosadkaCinema::Venue.Y,0.};
            Trial.Key(K::E,Hz);
            assert(V.Now==PosadkaCinema::Phase::Entry && V.Shared==B.SharedMic);
            const auto Wait=[&](auto P)
            {
                for (int I=0;I<10*Hz && V.Now!=P;++I) Trial.Key(K::None,Hz);
                assert(V.Now==P);
            };
            using P=PosadkaCinema::Phase;
            Wait(P::Desk);
            for (int I=0;I<2;++I)
            {
                if (I) Trial.Key(K::Tab,Hz);
                Trial.Key(K::E,Hz);
                for (int F=0;F<4*Hz && !V.Window();++F) Trial.Key(K::None,Hz);
                assert(V.Window());
                Trial.Key(K::E,Hz);
                assert(V.Hit);
                Wait(P::Desk);
            }
            assert(Trial.CinemaOrder.Clean==3);
            Trial.Key(K::Three,Hz);
            Wait(P::Review);
            Trial.Key(K::E,Hz);
            assert(B.Page==65 && B.CinemaCopy==3 && Trial.ChapterDisk.empty());
            APosadkaMode Again;
            Again.CinemaTrial=Path;Again.BeginChapters();
            assert(Again.Chapters.Book.Encode()==Original && !Again.CinemaOrder.Active());
            if (File.empty()) assert(!fs::exists(ChapterFile().c_str()));
            else
            {
                std::string After;
                assert(ReadChapters(After) && After==File);
            }
        }
    }
    FPaths::Root=Old;
    std::puts("Cinema trial: 27 exports and restarts, absent / existing / malformed journals untouched");
}
