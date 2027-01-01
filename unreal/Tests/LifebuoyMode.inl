// №74–76. Состояние круга живёт только в текущей попытке. На диске
// проверяем прежние байты выбора лодки и перезапуск у старого причала.
#include "MidnightReview.h"

void LifebuoyRuns(const fs::path& Root)
{
    FPaths::Root=(Root/"lifebuoy75").string();
    assert(fs::create_directories(Root/"lifebuoy75"/"SaveGames"));
    const auto Store=[](const std::string& S){std::ofstream(ChapterFile().c_str(),std::ios::binary)<<S;};
    const auto Read=[](){std::string S;assert(ReadChapters(S));return S;};
    std::ofstream Csv(Root/"lifebuoy-runs.csv");
    Csv<<"hz,window74_ms,hurt,mechanic,strap,rope_available,pick75,misses,catch_frames,slot_bytes\n";
    int Runs=0,Throws=0,Ropes=0;
    for (bool Convoy:{false,true}) for (bool Mechanic:{false,true}) for (int Strap:{0,1,2})
    {
        auto Plane=MidnightReview::Book(Convoy ? 1:4);
        assert(Plane.Record(2,true));
        Plane.ShowNotice=Convoy ? 1:0;
        assert(Plane.Record(Mechanic ? 2:1,true));
        assert(Plane.Record(Mechanic ? 1:2,true));
        Plane.TowStrap=Strap; // 0 — старый цифровой слот или читка.
        assert(Plane.Record(Convoy ? 2:1,true));
        assert(Plane.Page==74);
        const bool Rope=Strap==2 || (Strap==1 && Mechanic);
        const int Cue=Convoy ? 450:650;
        for (bool Hurt:{false,true}) for (int Pick=1;Pick<=(Rope ? 2:1);++Pick) for (int Hz:{30,60,120})
        {
            auto Shore=Plane;
            assert(Shore.Record(Hurt ? 2:1,true) && Shore.Page==75 && Shore.RopeAtPier()==Rope);
            const auto Waiting=Shore.Encode();
            auto Family=Shore;
            assert(Family.Record(Pick,true) && Family.Page==76);
            const auto Complete=Family.Encode();
            assert(Complete.size()==Waiting.size()+1 && Complete[Complete.size()-2]=='0'+Pick);
            const K Choice=Rope ? (Pick==1 ? K::One:K::Two):K::Enter;
            const auto Key=[&](APosadkaMode& M,K Press,K Chord=K::None)
            {
                M.User.Key=Press;M.User.Chord=Chord;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=M.User.Chord=K::None;
                assert(M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            };
            const auto Wait=[&](APosadkaMode& M,int N)
            {
                for (int I=0;I<N;++I) Key(M,K::None);
            };
            const auto Begin=[&](APosadkaMode& M,const auto& Expected)
            {
                M.BeginChapters();
                M.Auto.DriverSeat.Partner=M.Story.Lead==Hero::Utyug;
                assert(M.ChapterWarning.IsEmpty() && M.Chapters.Book.Encode()==Expected.Encode());
                assert(M.ChapterRole() && !M.Chapters.Open);
                Key(M,K::I);assert(M.Chapters.Open);
            };
            const auto Pending=[&](const APosadkaMode& M)
            {
                assert(M.Chapters.Open && M.ChapterRole() && M.Chapters.Book.Page==75);
                assert(M.Chapters.Book.Encode()==Waiting && Read()==Waiting);
                assert(M.Chapters.NeedsRing() && !M.Chapters.Ring.Caught());
            };
            const auto Aim=[&](APosadkaMode& M)
            {
                Pending(M);
                for (int I=0;!M.Chapters.Ring.InReach(M.Chapters.Book.First(72));++I)
                {
                    assert(I<7*Hz);Key(M,K::None);
                }
                Pending(M);
            };
            const auto Throw=[&](APosadkaMode& M)
            {
                Aim(M);Key(M,K::E);Pending(M);
                Key(M,Choice); // Пока круг летит, лодку ещё нельзя выбрать.
                int Frames=2;
                while (!M.Chapters.Ring.Caught())
                {
                    assert(Frames<Hz);Key(M,K::None);++Frames;
                }
                assert(!M.Chapters.NeedsRing() && M.Chapters.Book.Encode()==Waiting && Read()==Waiting);
                ++Throws;
                return Frames;
            };

            Store(Plane.Encode());
            APosadkaMode Live;
            Begin(Live,Plane);
            auto& Chapter=Live.Chapters;
            auto& B=Chapter.Book;
            assert(Live.Story.Lead==Hero::Utyug && std::abs(Chapter.CueStart()*1000.-Cue)<1.e-6);
            Key(Live,K::Enter);assert(Chapter.Running());
            if (Hurt)
            {
                Wait(Live,(145*Hz+99)/100-1);
                assert(Chapter.Running() && B.Page==74);Key(Live,K::None);
            }
            else
            {
                // Одинаковый ввод в 500 мс различает два окна. В обычном ждём 700 мс.
                Wait(Live,Hz/2-1);Key(Live,K::E);
                if (!Convoy) {assert(B.Page==74);Wait(Live,Hz/5-1);Key(Live,K::E);}
            }
            assert(!Chapter.Running() && B.Page==75 && B.First(74)!=Hurt && Read()==Waiting);
            assert(!Live.ChapterRole() && Live.Story.Lead==Hero::Utyug);
            Key(Live,Choice);assert(B.Page==75);
            Key(Live,K::Tab);assert(Live.ChapterRole() && Live.Story.Lead==Hero::Tsarev);
            assert(B.OptionsNow().Count()==(Rope ? 2:1));
            int Flight=0;
            if (Hurt)
            {
                Pending(Live);
                assert(!Chapter.Ring.InReach(Mechanic));
                Key(Live,K::E); // Ранний бросок. После промаха должен остаться тот же слот.
                assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Air);
                Wait(Live,Hz);Pending(Live);assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Haul);
                Wait(Live,Hz);Pending(Live);assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Aim);
                // Перелёт. Повторный ввод во время вытягивания не сокращает линь.
                for (int I=0;Chapter.Ring.Distance()<8.99;++I)
                {
                    assert(I<6*Hz);Key(Live,K::None);
                }
                Key(Live,K::E);Wait(Live,2*Hz);Pending(Live);
                assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Haul);
                const double Before=Chapter.Ring.Travel();
                Key(Live,K::E);Key(Live,Choice);Pending(Live);
                assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Haul && Chapter.Ring.Travel()<Before);
                for (int I=0;Chapter.Ring.Now==PosadkaLifebuoy::Phase::Haul;++I)
                {
                    assert(I<4*Hz);Key(Live,K::None);
                }
                assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Aim);
                Aim(Live);Wait(Live,6*Hz);Pending(Live); // Пропуск целого цикла.
                for (K Input:{K::Enter,K::One,K::Two}) {Key(Live,Input);Pending(Live);}
                Aim(Live);Key(Live,K::E,K::One);
                assert(Chapter.Ring.Now==PosadkaLifebuoy::Phase::Aim);
                Wait(Live,Hz+1);Pending(Live);
                Flight=Throw(Live);
                Key(Live,K::I);assert(!Chapter.Open);Key(Live,K::I);Pending(Live);
                Throw(Live);Key(Live,K::Tab);assert(!Live.ChapterRole());
                Key(Live,K::Tab);Pending(Live);
                Throw(Live);Live.Pursuit.Stars=1;Key(Live,K::None);Live.Pursuit.Stars=0;
                assert(!Chapter.Open);Key(Live,K::I);Pending(Live);
                Throw(Live);Live.SaveChapters();assert(Read()==Waiting);
            }
            else assert(!Chapter.NeedsRing());

            // Для здорового Утюга хватит первого нажатия.
            const auto Checkpoint=Read();assert(Checkpoint==Waiting);
            Key(Live,Choice);assert(B.Page==76 && B.Encode()==Complete && Read()==Complete);
            // Холодная загрузка слота до выбора не переносит попадание.
            Store(Checkpoint);
            APosadkaMode Loaded;
            Begin(Loaded,Shore);
            assert(Loaded.Story.Lead==Hero::Tsarev && Loaded.Chapters.NeedsRing()==Hurt);
            if (Hurt)
            {
                Key(Loaded,Choice);Pending(Loaded);
                Throw(Loaded);
            }
            Key(Loaded,Choice);
            assert(Loaded.Chapters.Book.Encode()==Complete && Read()==Complete);
            assert(!Loaded.Chapters.NeedsRing() && Loaded.ChapterWarning.IsEmpty());
            assert(Loaded.Chapters.Book.OptionsNow().Count()==(Mechanic ? 3:2));
            PosadkaChapters::Reading Saved;
            assert(Saved.Decode(Read()) && Saved.Encode()==Complete && Saved.TowStrap==Strap);
            Key(Loaded,K::BackSpace);
            assert(Loaded.Chapters.Book.Encode()==Waiting && Read()==Waiting);
            if (Hurt) Pending(Loaded);
            Key(Loaded,K::BackSpace);
            assert(Loaded.Chapters.Book.Encode()==Plane.Encode() && Read()==Plane.Encode());
            assert(!Loaded.Chapters.NeedsRing() && !Loaded.ChapterRole());
            Key(Loaded,K::Tab);assert(Loaded.Story.Lead==Hero::Utyug && Loaded.ChapterRole());

            Csv<<Hz<<','<<Cue<<','<<Hurt<<','<<Mechanic<<','<<Strap<<','<<Rope<<','<<Pick<<','
               <<(Hurt ? 2:0)<<','<<Flight<<','<<Complete.size()<<'\n';
            ++Runs;if (Pick==2) ++Ropes;
        }
    }
    assert(Runs==108 && Throws==270 && Ropes==36 && Csv.good());
    std::printf("Lifebuoy: %d runs, %d catches including retries, %d tows\n",Runs,Throws,Ropes);
}
