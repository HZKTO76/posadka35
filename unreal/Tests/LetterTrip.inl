// От трёх оценок на вокзале до ключей у Мамы. Идём из пролога тем же
// профилем. Стенд ставит машину на стоянку, остальное решает TickChapters.
void ThroughLetter(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                   const auto& Park,const auto& Wait,const auto& Together)
{
    using Deck=PosadkaProof::Phase;
    using Club=PosadkaDuet::Phase;
    using Yard=PosadkaMothersYard::Phase;
    using Action=PosadkaChapters::RetryLine::Action;
    const auto& B=M.Chapters.Book;
    const auto& D=M.Motel.Proof;
    const auto& C=M.Motel.Showcase;
    const auto& Y=M.Motel.Visit;
    const bool Tea=Path==0,Refund=Path==1,Remix=Path==2;
    const auto Number=[](int I){return I==1 ? K::One:I==2 ? K::Two:K::Three;};
    const auto Entry=[&]()
    {
        const auto Disk=M.ChapterDisk;
        M.Key(K::I,Hz);
        assert(M.Chapters.Open);
        for (auto Extra:{K::Two,K::E,K::Enter})
        {
            M.User.Chord=Extra;
            M.Key(K::One,Hz);
            M.User.Chord=K::None;
            assert(M.Chapters.Open && M.ChapterDisk==Disk);
        }
        M.Key(K::I,Hz);
        assert(!M.Chapters.Open);
        Together(K::Tab,K::E);Together(K::R,K::E);
        assert(!M.Motel.Active());
        Step(K::E);
    };
    const auto Tap=[&](const auto& V)
    {
        Wait([&]{return V.Window();});
        const double Before=V.T;
        Together(K::E,K::R);
        assert(V.Window() && V.T>Before);
        Step(K::E);
    };
    assert(B.Page==40 && M.Story.Lead==Hero::Utyug);
    Park(PosadkaProof::Road::Bay);
    Entry();
    assert(D.Now==Deck::Hall && D.Shop==3-Path && D.Source==Path+1 && D.Mark==!Refund);
    Wait([&]{return D.Now==Deck::Deck;});
    Together(K::One,K::Two);
    assert(D.Now==Deck::Deck && !D.Heard && M.ProofCues.empty());
    for (int I=0;I<3;++I)
    {
        const int Clip=(I+Path)%3+1;
        Step(Number(Clip));
        if (I==1)
        {
            for (int J=0;J<Hz;++J) Step(K::None);
            Stop(40,"недослушанная запись");
            Step(K::BackSpace);Step(K::E);
            assert(D.Now==Deck::Deck && !D.Has(Clip));
            Step(Number(Clip));
        }
        Wait([&]{return D.Now==Deck::Deck;});
        assert(D.Has(Clip) && M.ProofCues.empty());
    }
    assert(D.HeardAll());
    Step(K::E);
    Together(K::One,K::Three);
    assert(D.Now==Deck::Quiz);
    Step(Number(D.Shop));
    if (Refund)
    {
        Step(K::E);assert(D.Now==Deck::Retry);
        Step(K::Two);assert(D.Assist);
    }
    Tap(D);
    Wait([&]{return D.Now==Deck::Choose;});
    Step(Number(Path+1));
    Wait([&]{return D.Now==Deck::Consent;});
    Together(K::One,K::Two);
    assert(!D.Edit);
    Step(Refund ? K::One:K::Two);
    Wait([&]{return D.Ready();});
    assert(D.ExtraAtClub(B) && !B.MaskedVoices);
    Step(K::Two);
    assert(D.Now==Deck::Consent && D.Pick==Path+1 && D.HeardAll() && !D.Edit);
    Stop(40,"повторный монтаж");
    Step(Refund ? K::Two:K::One);
    Wait([&]{return D.Ready();});
    assert(bool(D.ExtraAtClub(B))==!Tea);
    Together(K::E,K::One);Step(K::E);
    assert(B.Page==41 && B.MaskedVoices==Refund && !M.ProofOrder.Active());
    Stop(41,Refund ? "без имён":"к ДК");

    Park(PosadkaDuet::Road::DK);
    if (!Refund) Step(K::Tab);
    Entry();
    assert(C.Now==Club::Arrival && C.Partner==Refund && C.Masked==Refund);
    Wait([&]{return C.Now==Club::Choose;});
    Together(K::One,K::Two);
    assert(!C.Pick && C.Methods==(Tea ? 2:3));
    Step(Tea ? K::One:Refund ? K::Three:K::Two);
    if (!Tea)
    {
        Wait([&]{return C.Now==Club::Start;});
        Step(K::E);
        Together(K::Two,K::E);
        assert(C.Now==Club::Miss && C.Retry.Pending==Action::None);
        Step(K::Two);
        if (Remix) Step(K::E);
        assert(C.Retry.Pending==(Refund ? Action::Assist:Action::Repeat));
        Stop(41,"ответ после промаха");
        Wait([&]{return C.Now==Club::Start;});
        assert(C.Assist==Refund && !C.Hits && C.Retry.Pending==Action::None);
        for (int I=0;I<3;++I) Tap(C);
    }
    Wait([&]{return C.Now==Club::Play;});
    using Sound=PosadkaDuet::Event;
    assert(C.Ending()==(Tea ? Sound::Deal:Refund ? Sound::Refund:Sound::Remix));
    Stop(41,Tea ? "фойе":Refund ? "возврат без имён":"мешап");
    Step(K::BackSpace);Step(K::E);
    assert(C.Now==Club::Play && !C.T && C.Passed && !C.Assist);
    Wait([&]{return C.Now==Club::Call;});
    Step(K::One);
    assert(!C.Edit && C.Speaker()==PosadkaDuet::Voice::Mother);
    Wait([&]{return C.T+1.e-6>=3.2;});
    Together(K::One,K::Two);
    Step(Refund ? K::Two:K::One);
    Wait([&]{return C.Ready();});
    Together(K::E,K::R);Step(K::E);
    assert(B.Page==42 && B.JointCall==!Refund && !M.DuetOrder.Active());
    Stop(42,Refund ? "личный звонок":"обещание Царёва");

    Park(PosadkaMothersYard::Road::Yard);
    if (!Refund) Step(K::Tab);
    Entry();
    assert(Y.Now==Yard::Arrival && Y.Joint==!Refund && Y.Foyer==Tea && Y.Fire==Tea);
    Wait([&]{return Y.Now==Yard::Lift;});
    Tap(Y);
    Wait([&]{return Y.Now==Yard::Pin;});
    Stop(42,"скоба");
    Step(K::BackSpace);Step(K::E);
    assert(Y.Now==Yard::Pin && Y.Done==1 && !Y.Hit);
    Step(K::E);Step(K::Two);
    assert(Y.Now==Yard::Miss && Y.Retry.Pending==Action::Assist);
    if (Tea)
    {
        Step(K::BackSpace);Step(K::E);
        assert(!Y.Assist && Y.Retry.Pending==Action::None);
    }
    Wait([&]{return Y.Now==Yard::Pin;});
    assert(Y.Assist==!Tea);
    Tap(Y);
    Wait([&]{return Y.Now==Yard::Open;});
    Wait([&]{return Y.Now==Yard::Ask;});
    Wait([&]{return Y.Now==Yard::Choose;});
    Together(K::Two,K::Three);
    assert(Y.Methods==(Refund ? 2:3) && !Y.Pick);
    if (Refund) {Step(K::Three);assert(!Y.Pick);}
    Step(Number(3-Path));
    assert(Y.Now==Yard::Talk && Y.Pick==3-Path);
    Stop(42,Tea ? "письмо":Refund ? "вахта":"правда");
    Wait([&]{return Y.Now==Yard::Key;});
    Wait([&]{return Y.Now==Yard::Leave;});
    Wait([&]{return Y.Ready();});
    Together(K::E,K::One);Step(K::E);
    assert(B.Page==43 && B.HonestWithMom()==!Refund && B.Extra(42)==Tea);
    assert(!M.LetterOrder.Active() && M.Story.Lead==Hero::Utyug);
    Stop(43,"ключи у Вайпера");
}
