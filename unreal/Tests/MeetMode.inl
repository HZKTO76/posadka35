// №67. В живую сцену за Утюга, из неё — к записи ответа за Царёва.
#include "MeetReview.h"
void MeetRuns(const fs::path& Root)
{
    namespace X=PosadkaMeet;
    using P=X::Phase;
    FPaths::Root=(Root/"meet67").string();
    assert(fs::create_directories(Root/"meet67"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"meet-runs.csv");
    Csv<<"hz,told66,lift,drop_mm,assist,choice67,loads,choices68,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0,Failed=0;
    for (int Plan:{1,2,3})
    {
        const auto Book=MeetReview::Book(Plan);
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.MeetOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Prefix:{"M67/","M67/0001/","M67/1002/","M67/1010/","M67/2010/","M67/3110/",
            "M67/2200/","M67/2120/","M67/2004/","M67/4000/","M67/2002-","M67/1x00/"}) Reject(Prefix+Disk);
        if (!Book.CrewLift()) Reject("M67/2003/"+Disk);
        auto Old=Book;assert(Old.Undo());Reject("M67/0000/"+Old.Encode());
        // 0 — снялся с конкурса, 45 и 50 — вручную, -45 — подсказка.
        for (int Setting:{0,45,50,-45}) for (int Pick:{1,2,3})
        {
            const int Height=std::abs(Setting);
            const bool Auto=Setting<0;
            if ((Pick==2 && !Height) || (Pick==3 && !Book.CrewLift())) continue;
            auto After=Book;
            assert(After.Record(Pick,true));
            for (int Hz:{30,60,120})
            {
                Store(Disk);
                APosadkaMode M;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Meet;
                auto& O=M.MeetOrder;
                const int Start=Restores,Beat=12*Hz/5;
                const auto Key=[&](K Press,K Chord=K::None)
                {
                    M.User.Chord=Chord;M.Key(Press,Hz);M.User.Chord=K::None;
                };
                const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
                const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};
                const auto Restore=[&](P Phase,K Stop)
                {
                    const auto OldOrder=O;
                    const auto File=Read();
                    assert(O.Valid(B) && File==O.Save(B,"") && File.size()<=128 && File.ends_with(Disk));
                    Key(Stop);assert(!V.Active() && M.MeetCues.empty() && Read()==File);
                    O={};B={};M.Story.Lead=Hero::Tsarev;M.BeginChapters();
                    assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && O==OldOrder && !M.ScoreOrder.Active());
                    assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                    BankChords(M,Hz,V,O);
                    Key(K::Tab);assert(!M.ChapterRole());
                    Key(K::BackSpace);assert(O.Active() && Read()==File && !M.Chapters.Open);
                    Key(K::Tab);assert(M.ChapterRole());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O && M.Motel.Number==67);
                    ++Restores;
                };
                M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
                assert(!M.ChapterRole());Key(K::E);assert(!V.Active());
                Key(K::Tab,K::E);assert(!M.ChapterRole() && !V.Active());
                Key(K::Tab);assert(M.ChapterRole());
                M.Walker=true;Key(K::E);M.Walker=false;
                M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
                M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
                M.Steady=false;Key(K::E);M.Steady=true;
                M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
                M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
                BankChords(M,Hz,V,O);
                Key(K::E,K::R);Key(K::E,K::One);
                assert(!M.MotelStarts && !V.Active() && Read()==Disk);
                M.Stage=false;Key(K::E);M.Stage=true;
                assert(!V.Active() && M.bMeetMissing && M.MeetCues.empty());
                Key(K::E);assert(V.Now==P::Entry && !M.bMeetMissing && V.Told==Book.First(66));
                assert(std::string_view(V.Say().Id)==(V.Told ? "m67_told":"m67_quiet"));
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.MeetCues.empty() && Read()==Disk);
                Key(K::E);Watch();
                assert(V.Now==P::Dial && O.Active() && M.MeetCues.empty());
                BankChords(M,Hz,V,O);
                Key(K::Three);Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::One);Key(K::Two);
                assert(!V.Target && !V.AutoValve && M.MeetCues.empty() && V.Now==P::Dial);
                Key(K::One);assert(V.Target==5 && M.MeetCues.size()==1 && M.MeetCues.back()==P::Dial);
                Key(K::E);assert(V.Now==P::Miss && V.Error==3 && V.Hasty && O.Missed);
                Restore(P::Dial,K::M);
                assert(!V.Target && O.Missed);
                Key(K::R);assert(!O.Active() && Read()==Disk && V.Now==P::Entry);Watch();
                Key(K::E);assert(V.Now==P::Miss && V.Error==1 && !V.Hasty);Watch();
                const auto Entered=Read();
                for (int I=0;I<12;++I) Key(K::One);
                assert(V.Target==55 && M.MeetCues.size()==11 && Read()==Entered);
                Wait(2*Hz);Key(K::E);assert(V.Now==P::Miss && V.Error==2);Watch();
                Key(K::Two);assert(V.Target==50 && M.MeetCues.size()==1);
                // Снятие с конкурса не открывает кубок. Tab крутит сцену назад, руль остаётся у Утюга.
                Key(K::Tab);assert(V.Now==P::Mark && !V.Target && !O.Measured);Watch();
                const auto Skip=Read();
                Key(K::Two);assert(V.Now==P::Choose && !O.Pick && Read()==Skip && M.ChapterRole());
                Key(K::Tab);assert(V.Now==P::Dial && !O.Marked && Read()==Entered);
                Restore(P::Dial,K::F6);
                if (Height && !Auto)
                {
                    Key(K::R);Watch();assert(V.Now==P::Dial && !O.Missed);
                }
                if (!Height) Key(K::Tab);
                else
                {
                    if (Auto) Key(K::Three);
                    else for (int I=0;I<Height/5;++I) Key(K::One);
                    assert(V.Target==Height && V.AutoValve==Auto && !V.Window());
                    Wait(2*Hz);assert(V.Window());Key(K::E);
                }
                assert(V.Now==P::Mark && O.Height==Height && O.Measured==(Height>0) && O.Assist==Auto);
                assert(O.Missed==(!Height || Auto));
                Restore(P::Mark,K::I);
                assert(V.DropMm()==Height && V.Still());
                assert(std::string_view(V.Say().Id)==(!Height ? "m67_skip":Auto ? "m67_help":"m67_clean"));
                assert(std::string_view(V.Say(2).Id)==(Book.CrewLift() ? "m67_lift":"m67_stock"));
                Watch();assert(V.Now==P::Choose && M.MeetCues.empty());
                BankChords(M,Hz,V,O);
                const auto Mark=Read();
                if (!Book.CrewLift()) Key(K::Three);
                if (!Height) Key(K::Two);
                Key(K::One,K::Two);Key(K::One,K::E);Key(K::R,K::One);
                assert(V.Now==P::Choose && !O.Pick && Read()==Mark);
                Key(K::One);Watch();Watch();assert(V.Ready() && O.Pick==1);
                Key(K::Tab);assert(V.Now==P::Choose && !O.Pick && Read()==Mark);
                Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
                assert(V.Now==P::Answer && O.Pick==Pick);
                Restore(P::Answer,K::PageDown);
                assert(std::string_view(V.Say().Id)==(Pick==1 ? "m67_spare":Pick==2 ? "m67_win":"m67_gate"));
                Watch();assert(V.Now==P::Kin && std::string_view(V.Say(1).Id)=="m67_cousin");
                Restore(P::Answer,K::BackSpace);
                Watch();Watch();Key(K::E,K::Tab);Key(K::E,K::R);
                BankChords(M,Hz,V,O);
                assert(V.Ready() && M.MeetCues.empty() && O.Pick==Pick && B.Page==67 && M.ChapterRole());
                if (Hz==60)
                {
                    const auto File=Read();
                    IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                    assert(!M.ChapterWarning.IsEmpty() && B.Page==68 && Read()==File);
                    M.SaveChapters();assert(Read()==File);
                    M.ChapterWarning.clear();B={};M.BeginChapters();
                    assert(B.Page==67 && M.ChapterRole() && O.Pick==Pick && O.Valid(B));
                    Key(K::E);assert(V.Now==P::Answer);Watch();Watch();assert(V.Ready());
                    ++Failed;
                }
                Key(K::E);
                assert(!V.Active() && !O.Active() && M.MeetCues.empty() && M.ChapterWarning.IsEmpty());
                assert(B.Page==68 && !M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
                assert(B.OptionsNow().Count()==(Pick==3 ? 3:2) && B.Extra(67)==(Pick==3));
                // В №68 передача ключа идёт через TickDuo вне игрового режима глав.
                assert(M.Story.Lead==Hero::Utyug && M.PassKey());
                assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
                Csv<<Hz<<','<<Book.First(66)<<','<<Book.CrewLift()<<','<<Height<<','<<Auto<<','<<Pick
                   <<','<<Restores-Start<<','<<B.OptionsNow().Count()<<','<<Read().size()<<'\n';
                Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
                assert(B.Page==67 && !O.Active() && Read()==Disk);
                assert(M.PassKey() && M.ChapterRole());
                Key(K::Two);assert(M.Chapters.Open && B.Page==67 && Read()==Disk);
                Key(K::I);Key(K::E);Watch();
                Key(K::BackSpace);assert(!V.Active() && O.Active());
                Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                ++Runs;
            }
        }
    }
    assert(Runs==75 && Restores==375 && Bad==41 && Failed==25 && Csv.good());
    std::printf("Meet: %d runs, %d restores, %d malformed journals, %d save failures\n",Runs,Restores,Bad,Failed);
}
