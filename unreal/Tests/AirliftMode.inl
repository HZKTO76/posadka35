// №69. Полный путь от передачи ключа у ДК до решения о переносе показа.
#include "AirliftReview.h"
void AirliftRuns(const fs::path& Root)
{
    namespace X=PosadkaAirlift;
    using P=X::Phase;
    FPaths::Root=(Root/"airlift69").string();
    assert(fs::create_directories(Root/"airlift69"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"airlift-runs.csv");
    Csv<<"hz,plan,code,copy,assist,told66,warn69,loads,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0,Failed=0;
    for (int Plan:{1,2,3,4})
    {
        const auto Book=AirliftReview::Book(Plan);
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.AirliftOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Prefix:{"A69/","A69/0100000/","A69/1000100/","A69/1100001/","A69/1010000/",
            "A69/1101111/","A69/1111011/","A69/1101003/","A69/1a00000/","A69/1101102-"}) Reject(Prefix+Disk);
        Reject("A69/0000000/"+LeftReview::Book(1).Encode());
        for (int Pick:{1,2}) for (int Method:{1,2,3}) for (int Hz:{30,60,120})
        {
            auto After=Book;
            assert(After.Record(Pick,true));
            After.FlightStub=Method!=3;
            Store(Disk);
            APosadkaMode M;M.Story.Lead=Hero::Tsarev;M.BeginChapters();
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Airlift;
            auto& O=M.AirliftOrder;
            const int Start=Restores,Beat=12*Hz/5;
            const auto Key=[&](K Press,K Chord=K::None)
            {
                const bool Road=V.Road();
                M.User.Chord=Chord;M.User.Key=Press;
                const bool Handled=M.TickChapters(1.f/Hz);
                M.User.Chord=M.User.Key=K::None;
                if (Road || V.Road()) assert(Handled==(Press==K::Tab || Chord==K::Tab));
            };
            const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
            const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};
            const auto Restore=[&]()
            {
                const auto File=Read();
                const auto OldOrder=O;
                assert(O.Valid(B) && File==O.Save(B,"") && File.size()<=128 && File.ends_with(Disk));
                assert(!V.Active() && M.AirliftCues.empty());
                O={};B={};M.Story.Lead=Hero::Tsarev;M.BeginChapters();
                assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && O==OldOrder && !M.LeftOrder.Active());
                assert(M.ChapterRole() && M.Story.Lead==Hero::Utyug);
                ++Restores;
            };
            M.Auto.At={100.*X::Yard.X,100.*X::Yard.Y,0.};
            assert(!M.ChapterRole());Key(K::E);Key(K::E,K::Tab);assert(!M.ChapterRole() && !V.Active());
            Key(K::Tab);assert(M.ChapterRole());
            M.Walker=true;Key(K::E);M.Walker=false;
            M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
            M.Pursuit.Stars=2;Key(K::E);M.Pursuit.Stars=0;
            M.Steady=false;Key(K::E);M.Steady=true;
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
            M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
            BankChords(M,Hz,V,O);
            for (K Leave:{K::F,K::G,K::M,K::F6,K::PageDown,K::I})
                for (K Other:{K::E,K::Tab,K::BackSpace,K::R})
                    BankChord(M,Hz,V,O,Leave,Other);
            assert(!M.MotelStarts && !V.Active() && Read()==Disk);
            Key(K::E);assert(V.Now==P::Board && V.Memory==(Plan<3 ? Plan-1:Plan==3 ? 3:2));
            Wait(Beat*3-1);M.Steady=false;Key(K::None);M.Steady=true;
            assert(!O.Aboard && !V.Active() && M.AirliftCues.empty() && Read()==Disk);
            Key(K::E);Watch();assert(!M.MotelStarts && O.Aboard && !O.Heard);
            Restore();
            Key(K::I);assert(!M.Chapters.Open);
            M.Auto.At.X+=1499.;Key(K::None);assert(!V.Active());
            M.Auto.At.X+=2.;Key(K::None);assert(V.Now==P::Ride);
            Key(K::Tab);assert(M.ChapterRole() && V.Now==P::Ride);
            // R/M/F в одиночку идут в дорожный код. Второе нажатие не должно
            // заодно сбросить автомобиль и сорвать разговор с Бпанчиком.
            for (K Other:{K::E,K::Tab,K::Enter,K::One,K::BackSpace})
                for (K RoadKey:{K::R,K::M,K::F})
                    BankChord(M,Hz,V,O,RoadKey,Other);
            Wait(Beat*3-17);Key(K::M);assert(!O.Heard);Restore();
            Key(K::None);Key(K::R);assert(!V.Active() && !O.Heard && M.AirliftCues.empty());
            M.Pursuit.Stars=3;Key(K::None);assert(!V.Active());M.Pursuit.Stars=0;
            Key(K::None);assert(V.Now==P::Ride && !M.Motel.Active());Watch();
            assert(O.Heard && !V.Active());Restore();
            Key(K::E);assert(!V.Active());
            M.Auto.At={100.*X::Field.X,100.*X::Field.Y,0.};
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bAirliftMissing && M.AirliftCues.empty());Restore();
            Key(K::E);assert(V.Now==P::Entry && !M.bAirliftMissing && V.Told==Book.First(66));
            M.Camera=false;Key(K::None);M.Camera=true;Restore();
            Key(K::E);Watch();assert(V.Now==P::Sweep && V.Code==Book.Choice[67]);
            Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Sweep);
            Key(K::E);assert(V.Missed && V.Now==P::Miss);
            Key(K::Three);Wait(Beat-1);assert(!V.Audible() && V.Now==P::Miss);
            Key(K::I);Restore();Key(K::E);assert(V.Now==P::Miss);Watch();
            Key(K::E,K::Three);assert(V.Now==P::Miss);
            BankChords(M,Hz,V,O);
            if (Method==1)
            {
                Key(K::E);Wait(V.Code*Hz-Hz/2-1);assert(V.Window());Key(K::E);
            }
            else if (Method==2)
            {
                Key(K::Three);assert(V.Auto);Wait(V.Code*Hz-Hz/2);
            }
            else Key(K::Tab);
            assert(V.Now==P::Proof && V.Copy==(Method!=3) && V.Assist==(Method==2));
            Wait(Beat);Key(K::M);Restore();Key(K::E);assert(V.Now==P::Proof);
            Watch();assert(V.Now==P::Choose);
            BankChords(M,Hz,V,O);Key(K::Three);assert(V.Now==P::Choose);
            Key(K::Two);Watch();Key(K::Tab);assert(V.Now==P::Choose && !O.Pick);
            Key(Pick==1 ? K::One:K::Two);Wait(Beat*5-1);
            Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Answer && V.Pick==Pick);
            Watch();Key(K::E,K::Tab);assert(V.Ready() && M.AirliftCues.empty() && B.Page==69);
            BankChords(M,Hz,V,O);
            if (Hz==60)
            {
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(!M.ChapterWarning.IsEmpty() && B.Page==70);
                const auto File=Read();
                assert(File.starts_with("A69/") && File.ends_with(Disk));
                M.SaveChapters();assert(Read()==File);
                M.ChapterWarning.clear();B={};M.BeginChapters();
                assert(B.Page==69 && M.ChapterRole() && O.Pick==Pick && O.Valid(B));
                Key(K::E);assert(V.Now==P::Answer);Watch();assert(V.Ready());++Failed;
            }
            Key(K::E);
            assert(!V.Active() && !O.Active() && M.AirliftCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.Page==70 && M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
            Csv<<Hz<<','<<Plan<<','<<int(Book.Choice[67])<<','<<(Method!=3)<<','<<(Method==2)
               <<','<<Book.First(66)<<','<<(Pick==1)<<','<<Restores-Start<<','<<Read().size()<<'\n';
            Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
            assert(B.Page==69 && !O.Active() && !B.FlightStub && Read()==Disk);
            Key(K::I);M.Auto.At={100.*X::Yard.X,100.*X::Yard.Y,0.};Key(K::E);Watch();
            assert(O.Aboard);
            Key(K::Tab);assert(!M.ChapterRole());
            Key(K::BackSpace);assert(O.Aboard && Read()==O.Save(B,""));
            Key(K::Tab);Key(K::BackSpace);assert(!O.Active() && Read()==Disk);
            ++Runs;
        }
    }
    assert(Runs==72 && Restores==648 && Bad==44 && Failed==24 && Csv.good());
    std::printf("Airlift: %d runs, %d restores, %d malformed journals, %d save failures\n",Runs,Restores,Bad,Failed);
}
