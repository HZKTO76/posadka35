// Читка и живая сцена используют одно окно нажатия. Пока журнал
// открыт, одновременные команды не меняют ни главу, ни пилота.
void CheckAirfieldReader()
{
    constexpr K Keys[]={K::One,K::Two,K::Three,K::E,K::Enter,K::I,K::BackSpace,K::Tab};
    int Checks=0,Deadlines=0;
    for (int Page=69;Page<=76;++Page) for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        auto& Reader=M.Chapters;
        auto& B=Reader.Book;
        while (B.Page<Page) assert(B.Record(1,true));
        M.bChapterProbe=true;
        Reader.Open=true;
        if (!M.ChapterRole()) {M.Story.Lead=Hero::Utyug;M.Auto.DriverSeat.Partner=true;}
        const auto Lead=M.Story.Lead;
        const auto File=B.Encode();
        const auto Press=[&](K A,K C)
        {
            M.User.Key=A;M.User.Chord=C;
            assert(M.TickChapters(1.f/Hz));
            M.User.Key=M.User.Chord=K::None;
            assert(Reader.Open && Lead==M.Story.Lead && M.Auto.DriverSeat.Partner==(Lead==Hero::Utyug));
        };
        for (K A:Keys) for (K C:Keys) if (A!=C)
        {
            Press(A,C);
            assert(File==B.Encode() && !Reader.Running());++Checks;
            if (!B.BeatTest()) continue;
            Reader.Elapsed=1.;
            assert(Reader.Window());Press(A,C);
            assert(B.Encode()==File && std::abs(Reader.Elapsed-1.-1./Hz)<1.e-6);
            Reader.Elapsed=-1.;++Checks;
        }
        if (B.BeatTest())
        {
            Reader.Elapsed=PosadkaChapters::CueEnd-.5/Hz;
            Press(K::E,K::Tab);
            assert(B.Page==Page+1 && B.Choice[Page]==2 && !Reader.Running());++Deadlines;
        }
    }
    assert(Checks==1680 && Deadlines==6);
    std::printf("Airfield reader: %d chords, %d expired timers, no accidental choice or swap\n",Checks,Deadlines);
}
