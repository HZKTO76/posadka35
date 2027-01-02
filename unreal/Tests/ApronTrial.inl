// Play-Apron. Проверка без профиля, рядом с начатой кампанией и
// рядом с нечитаемым журналом. Решения пробной поездки остаются в памяти.
void CheckApronTrial(const fs::path& Root)
{
    const auto Old=FPaths::Root;
    FPaths::Root=(Root/"apron-preview").string();
    fs::create_directories(Root/"apron-preview"/"SaveGames");
    PosadkaChapters::Reading Existing;
    assert(Existing.Record(1,true));
    for (const auto& File:{std::string{},Existing.Encode(),std::string{"A73/bad"}})
    {
        if (!File.empty()) std::ofstream(ChapterFile().c_str(),std::ios::binary)<<File;
        for (int Hz:{30,60,120}) for (int Path:{1,2,3})
        {
            APosadkaMode Trial;
            Trial.ApronTrial=Path;
            Trial.BeginChapters();
            const auto& B=Trial.Chapters.Book;
            const auto& V=Trial.Motel.Apron;
            const auto Original=B.Encode();
            assert(B.Page==73 && Trial.ChapterRole() && Trial.Story.Lead==Hero::Tsarev);
            assert(Trial.ChapterDisk.empty() && !Trial.ChapterWarning.IsEmpty());
            assert(B.Choice[63]==Path && B.SharedMic==(Path!=2) && B.TicketStub==(Path!=2));
            assert(B.History().GarageDollars==(Path==1 ? 2200000:Path==2 ? 1200000:1950000));
            Trial.Auto.At={100.*PosadkaApron::Venue.X,100.*PosadkaApron::Venue.Y,0.};
            Trial.Key(K::E,Hz);
            assert(V.Now==PosadkaApron::Phase::Entry);
            const auto Wait=[&](auto P)
            {
                for (int I=0;I<10*Hz && V.Now!=P;++I) Trial.Key(K::None,Hz);
                assert(V.Now==P);
            };
            using P=PosadkaApron::Phase;
            Wait(P::Standby);
            assert(V.Mechanic==(Path!=2) && V.Tape==(Path!=2) && V.Convoy()==(Path!=1));
            Trial.Key(K::E,Hz);
            Wait(P::Signal);
            if (Path!=2)
            {
                for (int F=0;F<2*Hz && !V.Window();++F) Trial.Key(K::None,Hz);
                assert(V.Window());
                Trial.Key(K::E,Hz);
            }
            Wait(P::Cut);
            assert(V.Mute==(Path==2 ? 2:1));
            Wait(P::Guide);
            Trial.Key(Path==2 ? K::Two:K::One,Hz);
            Wait(P::Call);
            Wait(P::Choose);
            Trial.Key(Path==1 ? K::E:Path==2 ? K::Two:K::One,Hz);
            for (int I=0;I<13*Hz && V.Now!=P::Review;++I) Trial.Key(K::None,Hz);
            assert(V.Now==P::Review && V.Pick==(Path==2 ? 2:1));
            Trial.Key(K::E,Hz);
            assert(B.Page==74 && B.LastCall==(Path!=2) && Trial.ChapterDisk.empty());
            APosadkaMode Again;
            Again.ApronTrial=Path;Again.BeginChapters();
            assert(Again.Chapters.Book.Encode()==Original && !Again.ApronOrder.Active());
            if (File.empty()) assert(!fs::exists(ChapterFile().c_str()));
            else
            {
                std::string After;
                assert(ReadChapters(After) && After==File);
            }
        }
    }
    FPaths::Root=Old;
    std::puts("Apron trial: 27 exports and restarts, absent / existing / malformed journals untouched");
}
