// Здесь проверяем владение очередью, а не содержимое PCM. В №44 можно
// включить запись из №43, в №48 — звук пятака из №45.
int QueueOwner(const APosadkaMode& M,int Page)
{
    const std::array Queues={
        M.DuetCues.size(), M.LetterCues.size(), M.WallCues.size(), M.LatchCues.size(),
        M.SpareCues.size(), M.SidingCues.size(), M.Radio.size(), M.ConcertCues.size(),
        M.ContractCues.size(), M.WindowCues.size(), M.StudioCues.size(), M.AdvanceCues.size(),
        M.YardRadio.size(), M.BusStopCues.size(), M.CourtesyCues.size(), M.BraceCues.size(),
        M.EightCues.size(), M.Radio58.size(), M.FundCues.size(), M.SuiteCues.size(),
        M.CylinderCues.size(), M.TourCues.size(), M.SoloCues.size()
    };
    int Owner=0;
    for (int I=0;I<int(Queues.size());++I)
    {
        if (!Queues[I]) continue;
        const int Source=41+I;
        assert(!Owner && (Page==Source || (Page==44 && Source==43) || (Page==48 && Source==45)));
        Owner=Source;
    }
    return Owner;
}

// Одна машина, один контроллер и один непрерывный журнал. Подставляем подъезд
// к точкам, движение в дорожных эпизодах и камеру. Нажатия идут в TickChapters.
void VoiceTrip(const fs::path& Root,bool WithOutput=false)
{
    constexpr int First=41,Last=63;
    const auto PreviousRoot=FPaths::Root;
    std::ofstream Csv(Root/(WithOutput ? "voice-playout.csv":"voice-trip.csv"));
    Csv<<"hz,chapter,started,finished,inputs,frames,queued_frames,driver_changes,vika_frames,victoria_frames,knock_frames,choice,bytes\n";
    std::array<std::string,Last-First+1> Journals;
    std::array<int,Last-First+1> Actions{},Transfers{};
    for (int Hz:{30,60,120})
    {
        const auto Dir=Root/(WithOutput ? "voice-playout":"voice-trip")/std::to_string(Hz);
        assert(fs::create_directories(Dir/"SaveGames"));
        FPaths::Root=Dir.string();
        APosadkaMode M;
        M.WithOutput=WithOutput;
        PosadkaChapters::Reading Intro;
        while (Intro.Page<First) assert(Intro.Record(1,true));
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Intro.Encode();
        M.BeginChapters();
        assert(M.Chapters.Book.Page==First);
        const auto& B=M.Chapters.Book;
        for (int Page=First;Page<=Last;++Page)
        {
            assert(B.Page==Page && !M.Chapters.Open && M.ChapterWarning.IsEmpty());
            int Frames=0,Inputs=0,Queued=0,Swaps=0;
            int Vika=0,Victoria=0,Knocks=0,UtugLine=0;
            assert(!QueueOwner(M,Page));
            const auto Key=[&](K Input)
            {
                ++Frames;
                assert(B.Page==Page && Frames<=600*Hz);
                if (Input!=K::None) ++Inputs;
                const auto Before=M.Story.Lead;
                M.User.Key=Input;
                if (!M.TickChapters(1.f/Hz)) M.TickDuo();
                M.User.Key=K::None;
                Queued+=QueueOwner(M,Page)!=0;
                Swaps+=Before!=M.Story.Lead;
                assert(M.Car->Pilot && M.Car->Pilot->HasRole(M.Story.Lead==Hero::Utyug));
                if (Page==51)
                {
                    const auto& Desk=M.Motel.Studio;
                    const std::string_view Id=Desk.Key();
                    const bool Phone=Id=="m51_offer" || Id=="m51_one";
                    const bool Monitor=Id=="m51_booth" || Id=="m51_share" || Id=="m51_stop";
                    assert(Phone==(Desk.Speaker()==PosadkaStudio::Voice::Vika));
                    assert(Monitor==(Desk.Speaker()==PosadkaStudio::Voice::Victoria));
                    if (Phone || Monitor) assert(!M.StudioCues.empty() && M.StudioCues.back()==Desk.Now);
                    Vika+=Phone;
                    Victoria+=Monitor;
                }
                const auto& Room=M.Motel.Suite;
                if (Page==60 && Room.Now==PosadkaSuite::Phase::Support && !Room.Part())
                {
                    assert(!M.SuiteCues.empty() && M.SuiteCues.back()==Room.Now);
                    assert(Room.Say().Actor==PosadkaSuite::Voice::Utug && std::string_view(Room.Say().Id)=="m60_knock");
                    const int Frame=Knocks+UtugLine;
                    assert(std::abs(Room.T*Hz-Frame)<.001);
                    assert(Room.Knocking()==(Frame<Hz*9/10));
                    if (Room.Knocking()) ++Knocks;
                    else ++UtugLine;
                }
                assert(!M.Chapters.Open && M.ChapterWarning.IsEmpty());
            };
            const auto Wait=[&](int N){assert(N>=0);while (N-- > 0) Key(K::None);};
            const auto Until=[&](auto Done)
            {
                for (int I=0;!Done();++I)
                {
                    assert(I<120*Hz);
                    Key(K::None);
                }
            };
            const auto Park=[&](const auto& P){M.Auto.At={P.X*100.,P.Y*100.,0.};};
            if (!M.ChapterRole()) Key(K::Tab);
            assert(M.ChapterRole());
            const auto Name=[&](){return M.Story.Lead==Hero::Tsarev ? "Tsarev":"Utug";};
            const auto Start=Name();
            switch (Page)
            {
#include "VoiceTripFirst.inl"
#include "VoiceTripMiddle.inl"
#include "VoiceTripLast.inl"
            default: assert(false);
            }
            assert(B.Page==Page+1 && !M.Motel.Active() && Inputs>0 && Queued>0 && !QueueOwner(M,Page));
            std::string Disk;
            assert(ReadChapters(Disk) && B.Encode()==Disk && M.ChapterDisk==Disk);
            APosadkaMode Check;
            Check.BeginChapters();
            assert(Check.ChapterWarning.IsEmpty() && Check.Chapters.Book.Encode()==Disk);
            // m51_one завершает всю очередь Mix, подпись держится до перехода.
            if (Page==51) assert(Vika==4*Hz+(WithOutput ? (80*Hz+999)/1000:0) && Victoria==6*Hz);
            if (Page==60) assert(Knocks==Hz*9/10 && UtugLine==Hz*15/10);
            const int I=Page-First;
            if (Hz==30)
            {
                Journals[I]=Disk;
                Actions[I]=Inputs;
                Transfers[I]=Swaps;
            }
            assert(Disk==Journals[I] && Inputs==Actions[I] && Swaps==Transfers[I]);
            Csv<<Hz<<','<<Page<<','<<Start<<','<<Name()<<','<<Inputs<<','<<Frames<<','<<Queued<<','<<Swaps<<','
               <<Vika<<','<<Victoria<<','<<Knocks<<','<<int(B.Choice[Page])<<','<<Disk.size()<<'\n';
        }
        assert(B.Page==Last+1 && B.SuiteKnock && B.TicketStub && B.SharedMic);
    }
    FPaths::Root=PreviousRoot;
    Csv.flush();
    assert(Csv.good());
    std::printf("VoiceTrip: chapters %d to %d, same journal at 30/60/120 Hz\n",First,Last);
}
