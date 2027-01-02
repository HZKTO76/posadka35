// №43–45 на одном профиле с прологом. Положения стоянок задаёт стенд.
// Игра сама определяет роль, доступные улики, сохранение и смену фаз.
void ThroughLatch(APosadkaMode& M,int Hz,int Path,const auto& Step,const auto& Stop,
                  const auto& Park,const auto& Wait,const auto& Together)
{
    using Wall=PosadkaWall::Phase;
    using Gate=PosadkaLatch::Phase;
    using Table=PosadkaSpare::Phase;
    using Action=PosadkaChapters::RetryLine::Action;
    const auto& B=M.Chapters.Book;
    const auto& W=M.Motel.Dub;
    const auto& L=M.Motel.Knock;
    const auto& S=M.Motel.Change;
    const bool Fire=Path==0,Fight=Path==1,Knocks=Path==2,Edited=!Fight;
    const auto Number=[](int N){return N==1 ? K::One:N==2 ? K::Two:K::Three;};
    const auto Entry=[&]()
    {
        Together(K::Tab,K::E);Together(K::R,K::E);
        assert(!M.Motel.Active() && M.ChapterRole());
        Step(K::E);
    };
    const auto Resume=[&](){Step(K::BackSpace);Step(K::E);};
    assert(B.Page==43 && M.Story.Lead==Hero::Utyug && !M.ChapterRole());
    Park(PosadkaWall::Road::Yard);
    Step(K::Tab);Entry();
    assert(W.Now==Wall::Arrival && W.Read==Fire && W.Truth==!Fight);
    Wait([&]{return W.Now==Wall::Select;});
    const int First=Fight ? 2:1;
    for (int Channel:{First,3-First,3})
    {
        Together(K::One,K::Two);
        assert(W.Now==Wall::Select && !W.Marked(Channel));
        Step(Number(Channel));
        if (Channel==3)
        {
            Step(K::E);Together(K::Two,K::E);
            assert(W.Now==Wall::Miss && W.Retry.Pending==Action::None);
            Step(K::Two);Stop(43,"помощь у пульта");
            for (int I=1;I<Hz;++I) Step(K::None);
            assert(W.Now==Wall::Miss && W.Retry.Pending==Action::Assist);
            if (Fire)
            {
                Resume();
                assert(W.Now==Wall::Select && W.Mask==3 && W.Retry.Pending==Action::None);
                Step(K::Three);
            }
            else
            {
                if (Fight) Step(K::E);
                Wait([&]{return W.Listening();});
                assert(W.Assist==Knocks);
                if (Knocks) Wait([&]{return W.T>=6.;});
            }
        }
        Wait([&]{return W.Window();});
        Together(K::E,K::R);Step(K::E);
        Wait([&]{return W.Marked(Channel);});
        if (Channel!=3)
        {
            Stop(43,Channel==1 ? "стена":"труба");Resume();
            assert(W.Marked(Channel) && W.Now==Wall::Select);
        }
    }
    Wait([&]{return W.Now==Wall::Choose;});
    for (bool Short:{!Edited,Edited})
    {
        Step(Short ? K::Two:K::One);
        Wait([&]{return W.Ready();});
        Together(K::E,K::Two);assert(W.Ready());
        Step(K::Two);assert(W.Now==Wall::Preview && !B.ShortCut);
        Stop(43,Short ? "выслушать паузу":"с ответом Дюши");
        Wait([&]{return W.Part()==1;});
        assert(W.Speaker()==(Short ? PosadkaWall::Voice::None:PosadkaWall::Voice::Dyusha));
        Wait([&]{return W.Ready();});
        Step(Short==Edited ? K::E:K::One);
    }
    assert(!W.Active() && B.Page==44 && B.ShortCut==Edited);
    Stop(44,"копия на телефоне");
    Step(K::Tab);Entry();
    Wait([&]{return L.Now==Gate::Choose;});
    Together(K::One,K::Two);Step(K::E);
    assert(L.Now==Gate::Replay && L.Edited==Edited);
    Wait([&]{return L.Part()==1;});
    assert(L.Speaker()==(Edited ? PosadkaLatch::Voice::None:PosadkaLatch::Voice::Dyusha));
    Wait([&]{return L.Now==Gate::Choose;});
    Step(K::Two);assert(L.Now==Gate::Warn && !M.LatchOrder.Active());
    Wait([&]{return L.T>=1.;});
    Together(K::One,K::E);assert(L.Now==Gate::Warn);
    if (Fight) Step(K::E);
    else
    {
        Step(K::One);assert(L.Now==Gate::Choose);
        if (Fire) {assert(L.Fire);Step(K::Three);}
        else
        {
            Step(K::One);Step(K::E);Step(K::E);
            Wait([&]{return L.Now==Gate::Miss;});
            Step(K::Two);Stop(44,"ранний второй удар");
            Wait([&]{return L.Now==Gate::Wait;});
            assert(L.Assist && !L.Called);
            Step(K::E);Wait([&]{return L.Called;});
            Stop(44,"два коротких");Resume();
        }
    }
    assert(L.Now==Gate::Answer && L.Pick==3-Path);
    Stop(44,Fight ? "драка":Knocks ? "соседи":"запись с пожара");
    Wait([&]{return L.Now==Gate::Tray;});
    Wait([&]{return L.Now==Gate::Exit;});
    Wait([&]{return L.Ready();});
    Step(K::E);
    assert(!L.Active() && B.Page==45 && B.MayShareKey()==!Fight);
    Stop(45,"связка у Утюга");
    Entry();
    assert(S.Jammed==Fight && S.Share==!Fight);
    Wait([&]{return S.Now==Table::Table;});
    Together(K::E,K::Two);assert(!S.Item);
    Step(K::One);Wait([&]{return S.Now==Table::Table;});
    Step(K::E);assert(S.Wrong && S.Item==1);
    Step(K::Two);Stop(45,"красная бирка");Resume();
    assert(S.Now==Table::Table && S.Item==2 && !S.Wrong);
    Step(K::E);Wait([&]{return S.Now==Table::Offer;});
    Stop(45,"связка у Мамы");
    Step(K::One);Step(K::E);
    assert(S.Now==Table::Miss);Step(K::One);
    if (!Fight) Step(Fire ? K::Two:K::E);
    assert(!S.Recorded() && S.Retry.Pending==(Fight ? Action::Change:Fire ? Action::Assist:Action::Repeat));
    if (!Fight)
    {
        Wait([&]{return S.Now==Table::Roll;});
        assert(S.Assist==Fire);
        if (!Fire) {Wait([&]{return S.Window();});Step(K::E);}
        Wait([&]{return S.Now==Table::Listen;});
        Stop(45,"запись пятака");Resume();
    }
    Wait([&]{return S.Now==Table::Choose;});
    assert(S.Recorded()==!Fight);
    Together(K::One,K::Two);assert(S.Now==Table::Choose);
    if (Fight) {Step(K::Three);assert(!S.Pick);}
    Step(Number(3-Path));
    assert(S.Now==Table::Hand && S.Pick==3-Path);
    Stop(45,Fire ? "дежурный БПАН":Fight ? "бардачок":"ключ Царёву");
    Wait([&]{return S.Ready();});
    Together(K::One,K::E);Step(K::E);
    assert(!S.Active() && B.Page==46 && B.Choice[45]==3-Path && B.CoinTake==!Fight);
    assert(B.ShortCut==Edited && B.OptionsNow().Count()==2+int(Edited));
    assert(M.Story.Lead==Hero::Utyug && !M.ChapterRole());
    Step(K::Tab);assert(M.Story.Lead==Hero::Tsarev && M.ChapterRole());
    Stop(46,Edited ? "две версии для Дюши":"оригинал для Дюши");
}
