// Play-Signal. Все шесть точек входа идут через те же команды, что и полная
// кампания. Внутри пробной поездки не читаем и не подменяем настоящий журнал.
void CheckSignalTrial(const fs::path& Root)
{
    const auto Old=FPaths::Root;
    PosadkaChapters::Reading Existing;
    assert(Existing.Record(1,true));
    int Runs=0;
    for (const auto& File:{std::string{},Existing.Encode(),std::string{"LN81/bad"}})
    {
        const auto Profile=Root/("signal-preview-"+std::to_string(Runs));
        FPaths::Root=Profile.string();
        fs::create_directories(Profile/"SaveGames");
        if (!File.empty()) std::ofstream(ChapterFile().c_str(),std::ios::binary)<<File;
        const auto Untouched=[&]()
        {
            if (File.empty()) assert(!fs::exists(ChapterFile().c_str()));
            else
            {
                std::string After;
                assert(ReadChapters(After) && After==File);
            }
        };
        for (int Hz:{30,60,120}) for (int Id=1;Id<=6;++Id)
        {
            APosadkaMode M;
            M.Story.Lead=Hero::Utyug;
            M.SignalTrial=Id;M.BeginChapters();
            const auto& B=M.Chapters.Book;
            const auto Original=B.Encode();
            const int Path=(Id-1)%3;
            assert(B.Page==(Id<=3 ? 77:81) && B.Choice[63]==Path+1);
            assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev && M.Car->Pilot->HasRole(false));
            assert(!M.ChapterWarning.IsEmpty() && M.ChapterDisk.empty());
            const auto Step=[&](K Key)
            {
                M.User.Key=Key;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=K::None;
                assert(!M.Chapters.Open && M.ChapterDisk.empty());
                assert(M.Car->Pilot->HasRole(M.Story.Lead==Hero::Utyug));
            };
            const auto Park=[&](auto P)
            {
                M.Car->At={100.*P.X,100.*P.Y,0.};
                M.Steady=true;M.Auto.Speed={};
            };
            const auto Both=[&](K A,K Other)
            {
                const auto Lead=M.Story.Lead;
                M.User.Chord=Other;Step(A);M.User.Chord=K::None;
                assert(M.Story.Lead==Lead);
            };
            const auto Stop=[&](int Page,const char*){assert(B.Page==Page);Untouched();};
            const auto Wait=[&](const auto& Ready)
            {
                for (int I=0;I<12*Hz && !Ready();++I) Step(K::None);
                assert(Ready());
            };
            if (Id<=3) ThroughSignal(M,Path,Step,Stop,Park,Wait,Both);
            assert(B.Page==81);
            Park(PosadkaLine::Start);
            ThroughWharf(M,Hz,Path,Step,Stop,Park,Both);
            assert(B.Page==85);
            M.SaveChapters();Untouched();
            APosadkaMode Again;
            Again.SignalTrial=Id;Again.BeginChapters();
            assert(Again.Chapters.Book.Encode()==Original && !Again.LineOrder.Active() && !Again.LotOrder.Active());
            Untouched();++Runs;
        }
    }
    FPaths::Root=Old;
    assert(Runs==54);
    std::puts("Signal trial: 54 runs to #85 and restarts, absent / existing / malformed journals untouched");
}
