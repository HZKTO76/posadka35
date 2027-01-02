// Проходим №46–48 без читки, подстановки истории и прямой установки роли.
void ThroughOpenAir(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                    const auto& Park,const auto& Wait,const auto& Together)
{
    using Tape=PosadkaSiding::Phase;
    using Stage=PosadkaOpenAir::Phase;
    const auto& B=M.Chapters.Book;
    const auto& S=M.Siding;
    const auto& Concert=M.Motel.Concert;
    const bool Tow=Path==0,Solo=Path==1;
    Park(PosadkaSiding::Road::Stop);
    Together(K::Tab,K::E);Together(K::E,K::R);
    assert(!S.Active());
    Step(K::E);Wait([&]{return S.Now==Tape::Choose;});
    Together(K::One,K::Two);
    Step(K::E);assert(S.Now==Tape::Preview && S.Edited==!Solo);
    if (S.Edited)
    {
        Step(K::One);Wait([&]{return S.Original;});
        assert(!S.Muted() && !S.Pick && S.Now==Tape::Preview);
        Stop(46,"сверка с картой");
    }
    Wait([&]{return S.Now==Tape::Choose;});
    Step(Tow ? K::Three:K::One);
    if (Solo)
    {
        Step(K::Two);assert(S.Withhold && !S.Part() && M.SidingOrder.Pick==2);
        Stop(46,"ответ скрыт");
        Wait([&]{return S.Now==Tape::Answer;});assert(S.Pick==2);
    }
    Wait([&]{return S.Ready();});
    Together(K::One,K::E);Step(K::E);
    assert(B.Page==47 && B.Choice[46]==3-Path && !M.SidingOrder.Active());
    {
        namespace C=PosadkaConvoy;
        using L=C::Leg;
        using E=C::Event;
        using Cue=C::Cue;
        const auto& V=M.Convoy;
        const auto& O=M.ConvoyOrder;
        int Frames=0;
        const auto Key=[&](K Input){Step(Input);++Frames;assert(Frames<230*Hz);};
        const auto Heard=[&](E Event){assert(!M.Radio.empty() && M.Radio.back()==Event);};
#include "ConvoyDrive.inl"
        Position();
        Together(K::Tab,K::E);Together(K::E,K::R);
        if (Solo) Step(K::Tab);
        const auto Lead=M.Story.Lead;
        assert((Lead==Hero::Utyug)==Solo && !O.Active());
        Key(K::E);assert(O.Step==L::First && O.First==1+int(Solo));
        Stop(47,"звукач впереди");
        Wait([&]{return !V.Busy();});
        Follow(L::First);
        assert(V.Phase==L::Change && V.Called);
        Together(K::Tab,K::E);assert(M.Story.Lead==Lead);
        Key(K::Tab);assert(O.Step==L::Second && M.Story.Lead!=Lead);
        Stop(47,"смена водителя");
        Wait([&]{return !V.Busy();});
        Follow(L::Second);assert(V.Phase==L::Pass);
        StopAt(C::Road::Failure+32.,8.,true);
        assert(O.Step==L::Decide && !O.Pick);
        Together(K::One,K::Two);assert(!O.Pick);
        if (Solo) {Key(K::Three);assert(!O.Pick);}
        Key(Tow ? K::Three:Solo ? K::Two:K::One);
        assert(O.Pick==3-Path);
        Stop(47,Tow ? "за стропой":Solo ? "без второго микрофона":"за звукачом");
        if (!Solo)
        {
            StopAt(C::Road::Failure+(Tow ? 9.:-9.),3.5,!Tow);
            Key(K::E);
            assert(O.Step==(Tow ? L::Haul:L::Finish));
        }
        Wait([&]{return !V.Busy();});
        StopAt(C::End(),Tow ? 4.2:9.,Path==2);
        assert(V.Phase==L::Review && (!Tow || (MaxTow>4. && MinGap>7. && MaxGap<11.)));
        Wait([&]{return !V.Busy();});
        Together(K::E,K::R);Key(K::E);
        assert(B.Page==48 && B.Choice[47]==3-Path && !O.Active());
    }
    assert(PosadkaOpenAir::Distance(.01*M.Auto.At.X,.01*M.Auto.At.Y)<PosadkaOpenAir::Radius);
    if (!M.ChapterRole()) Step(K::Tab);
    assert(M.Story.Lead==Hero::Tsarev);
    Together(K::Tab,K::E);assert(!Concert.Active());
    Step(K::E);Wait([&]{return Concert.Now==Stage::Choose;});
    assert(Concert.Single==Solo && Concert.Tow==Tow && Concert.Coin==!Solo);
    Together(K::One,K::Two);assert(!Concert.Pick);
    Step(Solo ? K::One:K::Two);
    Stop(48,Solo ? "хлопок зала":"на звон пятака");
    const auto Verse=[&](bool Help)
    {
        Wait([&]{return Concert.Now==Stage::Answer;});
        if (Help)
        {
            Step(K::E);assert(Concert.Now==Stage::Miss);
            Step(K::One);Wait([&]{return Concert.Now==Stage::Drop;});
            assert(Concert.Assist);
        }
        else for (int I=0;I<3;++I)
        {
            Wait([&]{return Concert.Window();});Step(K::E);
            assert(Concert.Hits==I+1);
        }
        Wait([&]{return Concert.Passed;});
        Wait([&]{return Concert.Now==Stage::Offer;});
        Wait([&]{return Concert.Decision();});
        Together(K::Two,K::One);assert(!Concert.Deal);
    };
    Verse(Solo);
    if (Path==2)
    {
        Step(K::Two);Step(K::Two);assert(Concert.Now==Stage::Review && Concert.Deal==2);
        Wait([&]{return Concert.Now==Stage::Check;});
        assert(Concert.Pick==1 && !Concert.Deal && !Concert.Passed && !Concert.Assist && !Concert.Hits);
        Stop(48,"смена куплета");
        Step(K::BackSpace);Step(K::E);
        assert(Concert.Now==Stage::Check && Concert.Pick==1 && !Concert.Hits);
        Verse(false);
    }
    Step(Solo ? K::Two:K::One);
    if (Solo) {Step(K::Two);assert(Concert.Pending==PosadkaOpenAir::Take::Action::None);}
    Wait([&]{return Concert.Ready();});
    Stop(48,Solo ? "за кулисами":"назвали обоих");
    Together(K::One,K::E);Step(K::E);
    assert(B.Page==49 && !M.ConcertOrder.Active() && B.BothNamed==!Solo && B.CoinMix()==Tow);
    assert(B.OptionsNow().Count()==(Solo ? 2:3));
    Step(K::Tab);assert(M.Story.Lead==Hero::Utyug && M.ChapterRole());
    Stop(49,Solo ? "наедине с Антоном":"две подписи");
}
