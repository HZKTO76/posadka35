// От площади к двери. Сохранение уже содержит решение на дороге.
#include "CrossMode.inl"
static void SummitRuns(const fs::path& Root)
{
    using P=PosadkaSummit::Phase;
    FPaths::Root=(Root/"summit").string();
    assert(fs::create_directories(Root/"summit"/"SaveGames"));
    std::ofstream Csv(Root/"summit.csv");
    Csv<<"hz,plan,deal,attempts,touch_ms,offset_cm,speed_cm_s,misses,code,total_ms\n";
    std::ofstream Office(Root/"disc.csv");
    Office<<"hz,plan,deal,code,phone,protocol,tries,signal,distract,cue,elapsed_ms\n";
    std::ofstream Trip(Root/"cross-trip.csv");
    Trip<<"hz,plan,deal,detour,choice,arrival_ms,finished_ms,ending\n";
    int Done=0,Codes=0,Interruptions=0;
    unsigned Outcomes[3]{};
    for (int Hz:{30,60,120}) for (int Plan=1;Plan<=DeskReview::Plans;++Plan)
    for (int Pick:{1,2}) for (int Trial:{0,1})
    {
        auto B=DeskReview::Book(Plan);
        // Сами 24 траектории №91 меняют условия допроса, но оставляют
        // один профиль. Включаем также ветки со спорами, долгом и насилием.
        if (Plan>=21) for (int Page:{4,12,22,24,45,49,66,76}) B.Choice[Page]=2;
        if (Plan>=17 && Plan<=20) B.Choice[26]=2;
        if (Plan>=13 && Plan<=16) B.Choice[59]=2;
        const auto D=DeskReview::Path(Plan);
        assert(B.Record(D.Pick,true));B.Answered=D.Matched;
        assert(B.Record(Pick,false) && B.Page==93);
        const auto Disk=B.Encode();
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Disk;
        APosadkaMode M;
        M.Story.Lead=Hero::Tsarev;
        M.BeginChapters();M.Auto.DriverSeat.Partner=false;
        M.Auto.At={PosadkaPardon::Venue.X*100.,PosadkaPardon::Venue.Y*100.,0.};
        auto& V=M.Motel.Summit;
        int Frames=0;
        const auto Key=[&](K Press=K::None,K Other=K::None)
        {
            const bool Before=V.Active();
            M.User.Key=Press;M.User.Chord=Other;
            const bool Taken=M.TickChapters(1.f/Hz);
            assert(!Before || Taken);
            if (Press==K::Tab && Other!=K::None) assert(Taken);
            M.User.Key=M.User.Chord=K::None;
            assert((M.Chapters.Book.Page==93 || (!V.Active() && M.Chapters.Book.Finished())) && M.Auto.DriverSeat.Partner==(M.Story.Lead==Hero::Utyug));
            if (V.Active())
            {
                assert(M.Motel.Number==93 && !M.Chapters.Open && V.WantsFriend()==M.Auto.DriverSeat.Partner);
                assert(V.Cue()==M.AirCue);
            }
            else assert(!M.AirCue);
            assert(++Frames<Hz*150);
        };
        const auto Preserved=[&]()
        {
            std::string S;assert(ReadChapters(S));
            assert(!V.Active() && !M.Motel.Active() && M.Chapters.Book.Encode()==Disk && Disk==S);
        };
        const auto Wait=[&](P Goal){while (V.Now!=Goal) {assert(V.Active());Key();}};
        if (Plan==1)
        {
            M.Auto.At.Y+=234.;Key(K::E);Preserved();M.Auto.At.Y-=234.;
            Key(K::E,K::Tab);Preserved();
            for (auto Other:{K::M,K::G,K::F,K::F6,K::PageDown,K::E,K::Enter})
            {
                Key(K::Tab,Other);Preserved();
                assert(M.Story.Lead==Hero::Tsarev);
            }
            M.Chapters.Open=true;
            Key(K::Tab,K::M);Key(K::Tab,K::G);assert(M.Chapters.Open);Preserved();
            M.Chapters.Open=false;
            M.Stage=false;Key(K::E);Preserved();assert(M.bSummitMissing);M.Stage=true;
            for (auto Out:{K::BackSpace,K::F6,K::M,K::PageDown,K::G,K::F})
            {
                Key(K::E);assert(V.Active());Key(Out);Preserved();++Interruptions;
            }
            Key(K::E);M.Camera=false;Key();Preserved();M.Camera=true;
            Key(K::E);M.Pursuit.Stars=1;Key();Preserved();M.Pursuit.Stars=0;
        }
        Frames=0;
        const auto Land=[&](bool Miss)
        {
            Wait(P::Hold);
            assert(!V.Ready() && V.DealMade==(Pick==1));
            if (Miss)
            {
                Key(K::E,K::One);assert(!V.Attempts);
                Key(K::E);assert(V.Now==P::Abort);Wait(P::Hold);
            }
            while (!V.Ready())
            {
                const double E=V.Offset+.31*V.Speed;
                Key(E>16. ? K::One:E< -16. ? K::Two:K::None);
            }
            Key(K::E);
            assert(V.Now==P::Land && V.Attempts==int(Miss));
        };
        Key(K::E);assert(V.Active());
        if (Plan==2 && Trial)
        {
            Land(false);Wait(P::Relay);
            Key(K::Tab);assert(V.Pass);
            Key(K::R);assert(V.Now==P::Approach && !V.Pass && !V.Misses);
            Key(K::BackSpace);Preserved();
            Frames=0;Key(K::E);
        }
        Land(Trial);
        const int Touch=Frames;
        const double At=V.StartOffset,Speed=V.StartSpeed;
        Wait(P::Relay);
        Key(K::E,K::Tab);assert(!V.Pass);
        const auto Denied=[&](K Action)
        {
            const auto Step=V.Now;
            const bool Was=V.Pass;
            M.User.Authority=false;Key(Action);M.User.Authority=true;
            assert(V.Now==Step && V.Pass==Was);
            M.Auto.bGrounded=false;Key(Action);M.Auto.bGrounded=true;
            assert(V.Now==Step && V.Pass==Was);
            M.Auto.Speed.X=50.;Key(Action);M.Auto.Speed.X=0.;
            assert(V.Now==Step && V.Pass==Was);
            M.User.Key=Action;
            M.Auto.DriverSeat.Partner=!Was;
            assert(M.TickChapters(1.f/Hz) && V.Now==Step && V.Pass==Was && M.Auto.DriverSeat.Partner!=Was);
            M.Auto.DriverSeat.Partner=Was;
            assert(M.TickChapters(0.f) && V.Now==Step && V.Pass==Was);
            M.User.Key=K::None;
        };
        Denied(K::Tab);
        M.Auto.DriverSeat.Ready=false;Key(K::Tab);assert(!V.Pass && V.Blocked);
        M.Auto.DriverSeat.Ready=true;Key(K::Tab);assert(V.Pass && !V.Blocked && V.Now==P::Listen);
        Denied(K::R);
        if (Trial)
        {
            Key(K::E);assert(V.Misses==1);
            while (V.Misses==1) Key();
            assert(V.Taps==0 && V.Misses==2);
            Key(K::Three);
            assert(V.CodeUsed==B.Extra(86));
        }
        const bool Code=V.CodeUsed;
        if (Code) ++Codes;
        else
        {
            for (int I=0;I<2;++I)
            {
                while (V.T<V.BeatAt()) Key();
                Key(K::E);
                assert(V.Taps==I+1);
            }
        }
        assert(V.Now==P::Unlock);
        const int Misses=V.Misses;
        Wait(P::Choice);
        assert(V.Interior() && V.WantsFriend() && V.Phone==B.HasLawyerCall() && V.Protocol==B.Extra(91));
        Key(K::One,K::Two);assert(V.Now==P::Choice);
        if (Plan==1)
        {
            // Повтор не должен оставить старый микс, флаг сигнала или второго пилота.
            Key(K::One);Key(K::E);assert(V.Pressed && !V.Signal);
            Key(K::R);
            assert(V.Now==P::Approach && !V.WantsFriend() && !V.Interior() && !V.Pressed && !V.Tries);
            Land(false);Wait(P::Relay);Key(K::Tab);
            for (int Tap=0;Tap<2;++Tap)
            {
                while (V.T<V.BeatAt()) Key();
                Key(K::E);
            }
            Wait(P::Choice);
            assert(!V.Signal && !V.Distract);
        }
        if (Trial && !V.CanDistract())
        {
            Key(K::Two);assert(V.Now==P::Choice);
            Key(K::One);Key(K::E);
            while (V.Now==P::Chime) Key(K::E);
            assert(!V.Signal && V.Tries==1 && V.Now==P::Choice);
            Key(K::One);Wait(P::Choice);assert(V.Tries==2 && V.CanDistract());
        }
        if (Trial)
        {
            Key(K::Two);assert(V.Now==P::Grab && V.Distract);
        }
        else
        {
            Key(K::One);
            while (V.T<1.65) Key();
            Key(K::E);assert(V.Signal && !V.Distract);
            Wait(P::Grab);
        }
        Wait(P::Leave);assert(V.Cue()==(Pick==1 ? 13:14));
        Office<<Hz<<','<<Plan<<','<<int(Pick==1)<<','<<Code<<','<<V.Phone<<','<<V.Protocol<<','
              <<V.Tries<<','<<V.Signal<<','<<V.Distract<<','<<V.Cue()<<','<<1000.*Frames/Hz<<'\n';
        Wait(P::Arrival);
        assert(!M.Chapters.Open && M.Auto.DriverSeat.Partner && V.DealMade==(Pick==1));
        const int Arrived=Frames;
        Wait(P::Select);
        if (V.SwitchBack()) Key(K::Tab);
        auto Expected=B;
        const int Decision=1+(Plan+Trial)%B.OptionsNow().Count();
        assert(Expected.Record(Decision,false) && Expected.Result());
        Key(Decision==1 ? K::One:Decision==2 ? K::Two:K::Three);
        assert(V.Now==P::Confirm && V.Pick==Decision);
        while (!V.CanAgree()) Key();
        Key(K::Enter);
        assert(V.Now==P::Answer && M.ChapterDisk==Disk);
        while (V.Active())
        {
            if (V.AtApart()) assert(!V.Pass && V.Pick+7==int(Expected.Result()->Id));
            if (V.AtShore()) assert(V.Pass && V.Pick==2 && V.Cue()==(V.Now==P::Shore ? 38:39) && int(Expected.Result()->Id)==6);
            if (V.AtLegacy()) assert(Expected.Result()->MoneyForCar && V.Cue()==52 && V.Pass && !V.AtWave());
            if (V.AtYears()) assert(V.Pass && V.Pick==2 && V.Cue()==37 && int(Expected.Result()->Id)==7);
            if (V.AtWave()) assert(V.WaveEnding==int(Expected.Result()->Id));
            Key(V.OnWaveBeat() && !V.TriedBeat && Trial%2 ? K::E:K::None);
        }
        std::string Saved;
        assert(M.Chapters.Open && ReadChapters(Saved) && Saved==Expected.Encode());
        assert(M.Chapters.Book.Encode()==Saved && M.ChapterDisk==Saved);
        const int EndingId=int(Expected.Result()->Id);
        Outcomes[Hz/60]|=1u<<(EndingId-1);
        Trip<<Hz<<','<<Plan<<','<<int(Pick==1)<<','<<Trial<<','<<Decision<<','<<1000.*Arrived/Hz
            <<','<<1000.*Frames/Hz<<','<<EndingId<<'\n';
        Key(K::BackSpace);
        Preserved();
        Csv<<Hz<<','<<Plan<<','<<int(Pick==1)<<','<<Trial<<','<<1000.*Touch/Hz<<','<<At<<','
            <<Speed<<','<<Misses<<','<<Code<<','<<1000.*Arrived/Hz<<'\n';
        if (Plan==1)
        {
            // Прерванный дубль можно возобновить с 93-й страницы без записи исхода.
            Frames=0;
            M.Chapters.Open=false;
            M.Story.Lead=Hero::Tsarev;M.Auto.DriverSeat.Partner=false;
            Key(K::E);Land(false);Wait(P::Relay);Key(K::Tab);
            for (int Tap=0;Tap<2;++Tap)
            {
                while (V.T<V.BeatAt()) Key();
                Key(K::E);
            }
            Wait(P::Choice);Key(K::One);
            while (V.T<1.65) Key();
            Key(K::E);Wait(P::Grab);
            if (Trial) {M.Camera=false;Key();M.Camera=true;}
            else Key(K::I);
            Preserved();
            assert(M.Auto.DriverSeat.Partner && M.Chapters.Open==!Trial);
        }
        ++Done;
    }
    std::printf("CrossTrip: %d continuous visits with save and undo, mask %x\n",Done,Outcomes[0]);
    assert(Trip.good());
    for (const auto Mask:Outcomes) assert(Mask==0x3ff);
    CrossRuns(Root);
    assert(Done==288 && Codes>0 && Codes<144 && Interruptions==72);
    std::printf("Summit: %d visits, %d codes, %d cancels, journal unchanged\n",Done,Codes,Interruptions);
}
