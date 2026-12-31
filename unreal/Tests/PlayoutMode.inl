// Настоящие TickChapters/TickSuite и очередь с известным размером.
// В ChapterTakes отдельно проверяется, что игру вооружает сам PlayChapterSignal.
void PlayoutRuns(const fs::path& Root)
{
    namespace X=PosadkaSuite;
    using Phase=X::Phase;
    const auto Old=FPaths::Root;
    FPaths::Root=(Root/"playout").string();
    assert(fs::create_directories(Root/"playout"/"SaveGames"));
    std::ofstream Log(Root/"playout.csv");
    Log<<"hz,key,pcm_ms,lag_ms,stop_before_ms,stop_after_ms,retained_before_ms,retained_after_ms\n";
    int Count=0;
    for (int Hz:{30,60,120}) for (int Club:{1,2})
    {
        auto Book=AdvanceReview::Book(1);
        while (Book.Page<60) assert(Book.Record(Book.Page==59 ? Club:1,true));
        std::ofstream(ChapterFile().c_str(),std::ios::binary)<<Book.Encode();
        const std::string_view Last=Club==1 ? "m60_stash":"m60_weld";
        const auto Finish=[&](bool Reserve,K Cancel)
        {
            APosadkaMode M;
            M.BeginChapters();
            M.Auto.At={100.*X::Venue.X,100.*X::Venue.Y,0.};
            M.Key(K::E,Hz);
            auto& V=M.Motel.Suite;
            assert(V.Now==Phase::Entry && V.Say(2).Id==Last && V.Parts()==3);
            if (Reserve) M.VoiceTail.Arm(7.2);
            int Frames=0;
            while (V.Now==Phase::Entry)
            {
                assert(Frames<8*Hz && !M.SuiteCues.empty());
                if (Frames==36*Hz/5 && Cancel!=K::None)
                {
                    assert(M.VoiceTail.Held>0. && V.Say().Id==Last);
                    M.Key(Cancel,Hz);
                    if (Cancel==K::R) assert(V.Now==Phase::Entry && V.T==0.);
                    else assert(!V.Active() && M.SuiteCues.empty());
                    return Frames;
                }
                if (Frames<36*Hz/5) assert(std::abs(V.T-Frames/double(Hz))<1.e-5);
                M.Key(K::None,Hz);
                ++Frames;
            }
            assert(V.Now==Phase::Desk && M.SuiteCues.empty() && M.VoiceTail.End==0.);
            return Frames;
        };
        const int Before=Finish(false,K::None),After=Finish(true,K::None);
        assert(Before==36*Hz/5 && After==Before+(80*Hz+999)/1000);
        for (K Stop:{K::BackSpace,K::R}) assert(Finish(true,Stop)==Before);
        for (int Lag:{0,20,50,80})
        {
            const auto Kept=[&](int Frame){return std::min(2399.,1000.*Frame/Hz-4800.-Lag);};
            assert(Kept(After)==2399. && (Kept(Before)<2399.)==(Lag>0));
            Log<<Hz<<','<<Last<<",2399,"<<Lag<<','<<1000.*Before/Hz<<','<<1000.*After/Hz
               <<','<<Kept(Before)<<','<<Kept(After)<<'\n';
            ++Count;
        }
    }
    Log.flush();
    assert(Log.good() && Count==24);
    FPaths::Root=Old;
    std::printf("Playout: %d simulated start delays, 12 explicit stops/replays\n",Count);
}
