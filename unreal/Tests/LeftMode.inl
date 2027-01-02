// №68. Настоящий TickChapters и файл профиля, без устройств UE.
#include "LeftReview.h"
void LeftRuns(const fs::path& Root)
{
    namespace X=PosadkaLeft;
    using P=X::Phase;
    FPaths::Root=(Root/"left68").string();
    assert(fs::create_directories(Root/"left68"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"left-runs.csv");
    Csv<<"hz,told66,choice67,bell,track,choice68,help,loads,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0,Failed=0;
    for (int Plan:{1,2,3,4})
    {
        const auto Book=LeftReview::Book(Plan);
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.LeftOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Prefix:{"L68/","L68/00001/","L68/004000/","L68/747000/","L68/710011/",
            "L68/711001/","L68/112110/","L68/000100/","L68/110000-","L68/1x0000/"}) Reject(Prefix+Disk);
        auto Old=Book;assert(Old.Undo());Reject("L68/000000/"+Old.Encode());
        for (int Pick=1;Pick<=Book.OptionsNow().Count();++Pick) for (bool Auto:{false,true})
        {
            if (Pick==2 && Auto) continue;
            auto After=Book;
            assert(After.Record(Pick,true));
            for (int Hz:{30,60,120})
            {
                Store(Disk);
                APosadkaMode M;M.Story.Lead=Hero::Utyug;M.BeginChapters();
                auto& B=M.Chapters.Book;
                auto& V=M.Motel.Left;
                auto& O=M.LeftOrder;
                const int Start=Restores,Beat=12*Hz/5;
                const auto Digit=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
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
                    Key(Stop);assert(!V.Active() && M.LeftCues.empty() && Read()==File);
                    O={};B={};M.Story.Lead=Hero::Utyug;M.BeginChapters();
                    assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && O==OldOrder && !M.MeetOrder.Active());
                    assert(M.ChapterRole() && M.Story.Lead==Hero::Tsarev);
                    BankChords(M,Hz,V,O);
                    Key(K::Tab);assert(!M.ChapterRole());
                    Key(K::BackSpace);assert(O.Active() && Read()==File && !M.Chapters.Open);
                    Key(K::Tab);assert(M.ChapterRole());
                    Key(K::I);assert(!M.Chapters.Open);
                    Key(K::E);assert(V.Now==Phase && V.Progress()==O && M.Motel.Number==68);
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
                assert(!V.Active() && M.bLeftMissing && M.LeftCues.empty());
                Key(K::E);assert(V.Now==P::Entry && !M.bLeftMissing && V.Told==Book.First(66));
                assert(std::string_view(V.Say().Id)==(V.Told ? "m68_cover":"m68_lost"));
                M.Camera=false;Key(K::None);M.Camera=true;
                assert(!V.Active() && M.LeftCues.empty() && Read()==Disk);
                Key(K::E);Watch();assert(V.Now==P::Desk && O.Active() && M.LeftCues.empty());
                BankChords(M,Hz,V,O);
                Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::One);Key(K::E);
                assert(V.Rejected && !V.Track && V.Now==P::Desk);
                const int Target=V.Match;
                const auto Wrong=Digit(Target%3+1);
                Key(Wrong);assert(V.Say().Actor==X::Voice::Engineer);
                Watch();Key(K::E);assert(!V.Found() && V.Rejected);
                Key(Digit(Target));Wait(Beat*2-1);Restore(P::Desk,K::M);
                assert(!V.Found() && V.Playing==Target%3+1);
                Key(K::R);assert(!O.Active() && Read()==Disk && V.Now==P::Entry);Watch();
                for (int I=1;I<=3;++I)
                {
                    Key(Digit(I));assert(V.Now==P::Listen && V.Playing==I);
                    assert((V.Say().Actor==X::Voice::Utug)==(Target==I));Watch();
                    assert(V.Track==I && V.Found()==(I==Target));
                }
                assert(O.Heard==7);
                if (!V.Found()) {Key(Digit(Target));Watch();}
                Restore(P::Desk,K::F6);
                assert(V.Found() && V.Heard==7);
                Key(K::E);assert(V.Now==P::Choose);Key(K::Tab);assert(V.Now==P::Desk);
                Key(K::E);Key(K::One,K::Two);Key(K::E,K::One);Key(K::Tab,K::One);
                BankChords(M,Hz,V,O);
                if (!V.Gate && !V.Bell) Key(K::Three);
                assert(V.Now==P::Choose && O.Pick==0);
                Key(Digit(Pick));assert(V.Now==P::Verse && V.Pick==Pick);
                Restore(P::Verse,K::PageDown);Watch();
                if (Pick!=2)
                {
                    assert(V.Now==P::Beat && !V.Window());
                    Key(K::Three);assert(!V.Auto);
                    Key(K::E);assert(V.Missed && V.Early && V.Rejected && !V.Sent);
                    Wait(Beat-2);assert(V.Now==P::Beat && !V.T && M.LeftCues.back()==P::Beat);
                    Restore(P::Verse,K::I);Watch();
                    assert(V.Missed);
                    Key(K::Tab);assert(V.Now==P::Choose && !V.Missed && !V.Pick);
                    Key(Digit(Pick));Watch();
                    if (Auto)
                    {
                        Wait(19*Hz/10);Key(K::E);assert(V.Missed && !V.Early);
                        Key(K::Three);assert(V.Auto);
                        for (int I=0;I<=Beat && V.Now==P::Beat;++I) Key(K::None);
                    }
                    else
                    {
                        Wait(8*Hz/5-2);Key(K::E,K::Tab);
                        assert(V.Window() && !V.Sent);
                        Key(K::E);
                    }
                    assert(V.Now==P::Reply && V.Say().Silent && V.Assist==Auto);
                }
                else assert(V.Now==P::Reply && V.Say().Actor==X::Voice::Utug && !V.Missed);
                assert(!M.LeftCues.empty() && M.LeftCues.back()==P::Reply && O.Sent);
                Restore(P::Reply,K::BackSpace);
                Watch();Key(K::E,K::Tab);Key(K::E,K::R);
                BankChords(M,Hz,V,O);
                assert(V.Ready() && M.LeftCues.empty() && O.Pick==Pick && B.Page==68 && M.ChapterRole());
                if (Hz==60)
                {
                    const auto File=Read();
                    IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                    assert(!M.ChapterWarning.IsEmpty() && B.Page==69 && Read()==File);
                    M.SaveChapters();assert(Read()==File);
                    M.ChapterWarning.clear();B={};M.BeginChapters();
                    assert(B.Page==68 && M.ChapterRole() && O.Pick==Pick && O.Valid(B));
                    Key(K::E);assert(V.Now==P::Reply);Watch();assert(V.Ready());++Failed;
                }
                Key(K::E);
                assert(!V.Active() && !O.Active() && M.LeftCues.empty() && M.ChapterWarning.IsEmpty());
                assert(B.Page==69 && !M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
                assert(M.Story.Lead==Hero::Tsarev && M.PassKey() && M.ChapterRole());
                Csv<<Hz<<','<<Book.First(66)<<','<<int(Book.Choice[67])<<','<<Book.Extra(12)<<','<<Target
                   <<','<<Pick<<','<<Auto<<','<<Restores-Start<<','<<Read().size()<<'\n';
                Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
                assert(B.Page==68 && !O.Active() && Read()==Disk);
                assert(M.PassKey() && M.ChapterRole());
                Key(K::I);Key(K::E);Watch();
                Key(K::BackSpace);assert(!V.Active() && O.Active());
                Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
                ++Runs;
            }
        }
    }
    assert(Runs==48 && Restores==228 && Bad==44 && Failed==16 && Csv.good());
    std::printf("Left: %d runs, %d restores, %d malformed journals, %d save failures\n",Runs,Restores,Bad,Failed);
}
