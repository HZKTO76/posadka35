void StarletPanels(int W,int H)
{
    using PosadkaStarlet::Step;
    const float Scale=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Scale,H/Scale};
    int Runs=0;
    for (int Hz:{30,60,120}) for (int Reply:{1,2,3}) for (int Result:{1,2,3})
    {
        APosadkaMode M;
        auto& B=M.Chapters.Book;
        auto& N=M.Motel;
        const auto Paint=[&]()
        {
            APosadkaHud Hud{Screen,{},{},false};
            Hud.StarletDirection(M,N.Active() ? N.PanelTop(H/Scale,!M.ChapterWarning.IsEmpty()):145.f);
            if (PosadkaStarlet::Page(B.Page))
            {
                assert(Hud.find(B.Page==23 ? "СТАРЛЕТ":"НАХОДКА"));
                assert(bool(Hud.find("Backspace"))==N.Active());
                assert(M.ChapterWarning.empty() || Hud.find(M.ChapterWarning));
            }
            else assert(Hud.labels.empty() && Hud.boxes.empty());
            ++Runs;
            return Hud;
        };
        const auto Lines=[&](Step Current,double Length)
        {
            N.Cut(Current);
            for (int I=0;I<Length*Hz;++I)
            {
                N.T=double(I)/Hz;
                const auto Hud=Paint();
                const std::string_view Text=PosadkaStarlet::Line(N);
                assert(Hud.boxes.front().bounds.h<=129);
                if (!Text.empty())
                {
                    assert(Hud.find(Text));
                    assert(Hud.find(PosadkaStarlet::SpeakingUtug(N) ? "Утюг":"Царёв"));
                }
                else assert(!Hud.find("Утюг") && !Hud.find("Царёв"));
            }
        };
        while (B.Page<18) assert(B.Record(1,true));
        for (int Value:{2,1,1,Reply==1 ? 2:1}) assert(B.Record(Value,true));
        Paint();assert(B.Record(Reply,true));
        B.WestPass=Result==3 ? 15:12;
        assert(Paint().find("Передай руль"));
        M.Story.Lead=Hero::Utyug;
        M.Variant=0;assert(Paint().find("Нужна Читырка"));M.Variant=PosadkaLineup::Torp;
        M.MotelAccess=false;assert(Paint().find("останови"));
        M.Walker=true;assert(Paint().find("на землю"));M.MotelAccess=true;
        assert(Paint().find("или пешком") && Paint().find("Читка из машины"));
        if (Reply==2) M.ChapterWarning="Журнал изменился. Дальше без записи.";
        N.Begin(B);
        assert(Paint().find("1    Позвонить") && Paint().find("2    Помочь"));
        N.Cut(Step::Wrap);assert(Paint().find("кисть"));
        N.Cut(Step::Wire);
        for (int I=0;I<2.05*Hz;++I)
        {
            N.T=double(I)/Hz;
            const auto Hud=Paint();
            assert(Hud.boxes.size()==6 && bool(Hud.find("Жди"))==!N.InWindow());
            assert(bool(Hud.find("Нажми и держи"))==(N.InWindow() && N.T<=1.4));
            if (N.InWindow())
            {
                N.Held=.37;
                assert(Paint().find(N.T<=1.77 ? "отпускай E":"Уже поздно"));
                N.Held=0.;
            }
        }
        N.Cut(Step::Key);assert(!Paint().find("к кровати"));
        N.T=.85;assert(Paint().find("Подойти к кровати"));
        Lines(Step::Bed,2.45);Lines(Step::Guard,2.6);
        N.Cut(Step::Review);
        N.Choice=Reply==1 ? 1:2;N.Helped=N.Choice==2;
        assert(Paint().find(N.Helped ? "запомнил":"по звонку") && Paint().find("Принять исход"));
        assert(B.Record(N.Choice,true));N={};
        assert(Paint().find("подкладку"));
        N.Begin(B);assert(Paint().find("Расстегнуть"));
        N.Cut(Step::Unzip);assert(Paint().find("Молния"));
        for (int Item:{1,2})
        {
            N.Cut(Step::Search);
            assert(bool(Paint().find("Осмотрена"))==bool(N.Seen&1));
            N.Cut(Step::Study);N.Item=Item;
            assert(Paint().find(Item==1 ? "клеймо":"зашифрован") && !Paint().find("E    "));
            N.T=1.12;assert(Paint().find(Item==1 ? "Вернуться":"Обе находки"));
            N.Seen|=Item;
        }
        N.Cut(Step::Decide);
        assert(Paint().find("Разбудить") && Paint().find("Спрятать"));
        assert(bool(Paint().find("голосовое"))==(Result==3));
        assert(Paint().find("Сверить клейма"));
        N.Cut(Step::Compare);N.Item=1;
        assert(Paint().find("Клеймо") && Paint().find("Вернуться к решению"));
        N.Item=2;N.Compared=1;
        assert(Paint().find("Маркировка") && Paint().find("Проверь диск"));
        N.Compared=3;
        assert(Paint().find("На обеих пятёрках"));
        N.Cut(Step::Decide);
        assert(Paint().find("Сравнить ещё"));
        N.Choice=Result;N.First=Reply%2+1;
        Lines(Step::Word,4.4);
        N.Cut(Step::Review);
        assert(Paint().find(Result==1 ? "Царёв знает":Result==2 ? "Только Утюг":"голосовое"));
        assert(B.Record(Result,true));N={};Paint();
    }
    std::printf("Starlet HUD %dx%d %d checks\n",W,H,Runs);
}
