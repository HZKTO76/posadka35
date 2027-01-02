// №70. Реальные TickChapters и файлы журнала. Пилот и камера на стенде ChapterMode.
#include "MidnightReview.h"
void MidnightRuns(const fs::path& Root)
{
    namespace X=PosadkaMidnight;
    using P=X::Phase;
    FPaths::Root=(Root/"midnight70").string();
    assert(fs::create_directories(Root/"midnight70"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"midnight-runs.csv");
    Csv<<"hz,plan,first_item,pick,sent,notice,stub,fee,loads,slot_bytes\n";
    int Runs=0,Restores=0,Bad=0,Failed=0,Paid=0;
    for (int Plan:{1,2,3,4})
    {
        const auto Book=MidnightReview::Book(Plan);
        const int Cash=Book.History().GarageDollars;
        const auto Disk=Book.Encode();
        const auto Reject=[&](const std::string& Broken)
        {
            Store(Broken);
            APosadkaMode M;M.BeginChapters();
            assert(!M.ChapterWarning.IsEmpty() && !M.MidnightOrder.Active() && !M.Chapters.Book.Page);
            M.SaveChapters();assert(Read()==Broken);++Bad;
        };
        for (const char* Prefix:{"M70/","M70/010000/","M70/120000/","M70/110100/","M70/311000/",
            "M70/310110/","M70/310101/","M70/311102/","M70/313100/","M70/3a1101/","M70/311101-"})
            Reject(Prefix+Disk);
        Reject("M70/310000/"+AirliftReview::Book(1).Encode());
        for (int Pick:{1,2}) for (int Method:{1,2,3}) for (int Hz:{30,60,120})
        {
            auto After=Book;
            assert(After.Record(Pick,true));
            After.ShowNotice=Method==3 ? 2:1;
            const int Fee=Book.First(59) && !Book.First(69) && Pick==1 ? 50'000:0;
            const int Start=Restores,Beat=12*Hz/5;
            Store(Disk);
            APosadkaMode M;
            auto& B=M.Chapters.Book;
            auto& V=M.Motel.Midnight;
            auto& O=M.MidnightOrder;
            auto& Seat=M.Auto.DriverSeat;
            const auto Role=[&](bool Tsarev)
            {
                assert(M.Story.Lead==(Tsarev ? Hero::Tsarev:Hero::Utyug));
                assert(Seat.Partner!=Tsarev);
            };
            const auto Load=[&]()
            {
                B={};O={};M.BeginChapters();
                Seat.Partner=M.Story.Lead==Hero::Utyug; // RestoreLead в игровом режиме.
                assert(M.ChapterWarning.IsEmpty() && B.Encode()==Disk && !M.AirliftOrder.Active());
                assert(B.History().GarageDollars==Cash && B.ShowNotice==0);
                Role(O.Tsarev);
            };
            const auto Restore=[&]()
            {
                const auto Was=O;
                assert(!V.Active() && M.MidnightCues.empty());
                assert(Was.Valid(B) && Read()==Was.Save(B,"") && Read().size()<=128);
                M.Story.Lead=Was.Tsarev ? Hero::Utyug:Hero::Tsarev;
                Load();assert(O==Was);++Restores;
            };
            const auto Key=[&](K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                const bool Active=V.Active();
                const auto Where=M.Auto.At;
                const bool Handled=M.TickChapters(1.f/Hz);
                M.User.Key=M.User.Chord=K::None;
                if (Active || V.Active()) assert(Handled);
                assert(Where.X==M.Auto.At.X && Where.Y==M.Auto.At.Y && Where.Z==M.Auto.At.Z);
            };
            const auto Wait=[&](int N){for (int J=0;J<N;++J) Key(K::None);};
            const auto Watch=[&](){assert(V.Parts() && !V.T);Wait(V.Parts()*Beat);};
            Load();Role(false);
            M.Auto.At={100.*PosadkaAirlift::Field.X,100.*PosadkaAirlift::Field.Y,0.};
            Key(K::E);assert(!V.Active());
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            Key(K::Tab);Role(true);Key(K::E);Key(K::Tab,K::E);Role(true);
            Key(K::Tab);Role(false);
            M.Auto.At.X+=100.*X::Radius+1.;Key(K::E);M.Auto.At.X-=100.*X::Radius+1.;
            M.Auto.Overturned=true;Key(K::E);M.Auto.Overturned=false;
            M.Pursuit.Stars=1;Key(K::E);M.Pursuit.Stars=0;
            M.Steady=false;Key(K::E);M.Steady=true;
            M.Variant=PosadkaLineup::Troyka;Key(K::E);M.Variant=PosadkaLineup::Torp;
            M.Walker=true;Key(K::E);M.Walker=false;
            BankChords(M,Hz,V,O);
            for (K Leave:{K::F,K::G,K::M,K::F6,K::PageDown,K::I})
                for (K Other:{K::E,K::Tab,K::BackSpace,K::R})
                    BankChord(M,Hz,V,O,Leave,Other);
            assert(!M.MotelStarts && !V.Active() && Read()==Disk);
            M.Stage=false;Key(K::E);M.Stage=true;
            assert(!V.Active() && M.bMidnightMissing && M.MidnightCues.empty());
            Key(K::E);assert(V.Now==P::Entry && !M.bMidnightMissing && V.Stub==Book.FlightStub);
            Watch();assert(V.Now==P::Desk);
            const auto First=Plan%2 ? K::One:K::Two,Second=Plan%2 ? K::Two:K::One;
            BankChords(M,Hz,V,O);assert(V.Now==P::Desk);
            Key(First);Watch();assert(V.Now==P::Desk && O.Seen==(Plan%2 ? 1:2));
            const auto Initial=Read();
            Key(Second);Wait(3*Beat-2);Key(K::M);
            assert(Read()==Initial);Restore();
            M.Auto.At.Y+=1000.;Key(K::E);assert(!V.Active());M.Auto.At.Y-=1000.;
            Key(K::E);assert(V.Now==P::Desk);Key(Second);Watch();
            assert(V.Now==P::Switch && O.Seen==3 && !O.Tsarev);
            BankChords(M,Hz,V,O);Role(false);
            M.Camera=false;Key(K::Tab);M.Camera=true;Role(false);Restore();
            Key(K::E);assert(V.Now==P::Switch);
            const auto Refuse=[&](K Press)
            {
                const auto Prev=V.Now;
                const auto Before=Read();
                Key(Press);
                assert(V.Now==Prev && Read()==Before && M.bMidnightMissing);
                assert(Seat.Partner==(M.Story.Lead==Hero::Utyug) && V.Tsarev==O.Tsarev);
            };
            M.Auto.Pilot=nullptr;Refuse(K::Tab);M.Auto.Pilot=&Seat;
            M.User.Authority=false;Refuse(K::Tab);M.User.Authority=true;
            M.Auto.Speed.X=28.;Refuse(K::Tab);M.Auto.Speed.X=0.;
            M.Auto.bGrounded=false;Refuse(K::Tab);M.Auto.bGrounded=true;
            Seat.Ready=false;Refuse(K::Tab);Seat.Ready=true;
            Seat.Partner=false;Key(K::Tab);Seat.Partner=true;
            assert(V.Now==P::Switch && !O.Tsarev);Role(false);
            Key(K::Tab);Role(true);assert(V.Now==P::Debate && O.Tsarev && !M.bMidnightMissing);
            Wait(Beat);Key(K::BackSpace);Restore();
            Key(K::Tab);Role(false);Key(K::E);assert(!V.Active());
            Key(K::BackSpace);assert(O.Tsarev && Read()==O.Save(B,""));
            Key(K::Tab);Role(true);Key(K::E);assert(V.Now==P::Debate);
            Seat.Ready=false;Refuse(K::R);Seat.Ready=true;
            Key(K::R);Role(false);assert(!O.Active() && Read()==Disk && V.Now==P::Entry);
            Watch();Key(Second);Watch();Key(First);Watch();Key(K::Tab);Role(true);Watch();
            assert(V.Now==P::Choose && O.Tsarev && O.Seen==3);
            BankChords(M,Hz,V,O);assert(V.Now==P::Choose);
            Key(Pick==1 ? K::Two:K::One);Key(K::Tab);Watch();
            assert(V.Ready() && B.Page==70 && B.History().GarageDollars==Cash);
            Key(K::Tab);assert(V.Now==P::Choose && !O.Sent && !O.Pick);
            Key(Pick==1 ? K::One:K::Two);assert(V.Now==P::Count);
            Wait(Hz);Key(K::I);Restore();Key(K::E);assert(V.Now==P::Count && !V.T);
            if (Method==3) Key(K::Tab);
            else
            {
                Key(K::E);assert(V.Now==P::Miss && O.Missed);
                Key(K::Three);Wait(Beat-1);assert(V.CanRetry() && !O.Sent);
                Key(K::BackSpace);Restore();Key(K::E);assert(V.Now==P::Miss);Watch();
                if (Method==2) {Key(K::Three);Wait(Hz*3/2);}
                else {Key(K::E);Wait(Hz*3/2-1);Key(K::E);}
            }
            assert(V.Now==P::Broadcast && O.Sent==Method && O.Pick==Pick);
            Wait(Beat*5-1);Key(K::BackSpace);Restore();Key(K::E);
            assert(V.Now==P::Broadcast && !V.T);Watch();assert(V.Ready());
            BankChords(M,Hz,V,O);assert(V.Ready() && M.MidnightCues.empty());
            M.Camera=false;Key(K::E);M.Camera=true;
            Restore();Key(K::E);Watch();assert(V.Ready());
            if (Hz==60)
            {
                const auto Prev=Read();
                IFileManager::Get().FailMove=true;Key(K::E);IFileManager::Get().FailMove=false;
                assert(!M.ChapterWarning.IsEmpty() && B.Encode()==After.Encode() && !V.Active());
                M.SaveChapters();assert(Read()==Prev && B.History().GarageDollars==Cash-Fee);
                M.ChapterWarning.clear();Load();assert(O.Sent==Method && O.Pick==Pick);
                Key(K::E);Watch();assert(V.Ready());++Failed;
            }
            Key(K::E);Role(true);
            assert(!V.Active() && !O.Active() && M.MidnightCues.empty() && M.ChapterWarning.IsEmpty());
            assert(B.Page==71 && M.ChapterRole() && Read()==After.Encode() && Read()==B.Encode());
            Key(K::E);M.SaveChapters();
            assert(B.Page==71 && B.History().GarageDollars==Cash-Fee && Read()==After.Encode());
            if (Fee) ++Paid;
            Csv<<Hz<<','<<Plan<<','<<(Plan%2 ? 1:2)<<','<<Pick<<','<<Method<<','<<B.ShowNotice<<','
               <<B.FlightStub<<','<<Fee<<','<<Restores-Start<<','<<Read().size()<<'\n';
            Key(K::I);assert(M.Chapters.Open);Key(K::BackSpace);
            assert(B.Page==70 && !B.ShowNotice && B.FlightStub==Book.FlightStub && Read()==Disk);
            assert(B.History().GarageDollars==Cash);
            Key(K::I);Key(K::Tab);Role(false);Key(K::E);Watch();Key(First);Watch();
            Key(K::BackSpace);assert(O.Active() && !V.Active());Key(K::BackSpace);
            assert(!O.Active() && Read()==Disk && B.Page==70);
            ++Runs;
        }
    }
    assert(Runs==72 && Restores==480 && Bad==48 && Failed==24 && Paid==18 && Csv.good());
    std::printf("Midnight: %d runs, %d restores, %d malformed journals, %d save failures, %d fees\n",
        Runs,Restores,Bad,Failed,Paid);
}
