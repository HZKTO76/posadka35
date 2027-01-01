// №92. Одна и та же карточка на старте, в движении и после выхода из фургона.
APosadkaMode BendStart(bool Utug,int Story)
{
    APosadkaMode M;
    M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
    M.Chapters.Open=true;
    auto& B=M.Chapters.Book;
    for (int I=0;I<92;++I)
    {
        const bool Extra=(I==29 && Story==1) || (I==79 && Story==2) ||
                         (I==86 && Story==3) || (I==91 && Story==3);
        assert(B.Record(Extra ? 3:1,true));
        if (I==28) B.DawnEcho=Story==1;
        if (I==78) B.RailMark=Story==2;
        if (I==85) B.GraceTape=Story==3;
        if (I==90) B.PardonClock=Story==3;
        if (I==91) B.Answered=Story==2;
    }
    Reading Copy;
    assert(Copy.Decode(B.Encode()) && Copy.Encode()==B.Encode());
    return M;
}

void BendChecks(int W,int H)
{
    using P=PosadkaBend::Phase;
    const float Unit=std::min(W/1280.f,H/720.f);
    for (bool Utug:{false,true}) for (int Story=0;Story<4;++Story)
    {
        auto M=BendStart(Utug,Story);
        const auto& B=M.Chapters.Book;
        auto& V=M.Chapters.Bend;
        M.ChapterWarning="Проверка записи";
        const auto CheckFrame=[&]()
        {
            APosadkaHud Hud{{0,0,W/Unit,H/Unit},{},{}};
            Hud.DrawChapters(M,Hud.screen.w,Hud.screen.h);
            const auto Choices=B.OptionsNow();
            assert(Hud.find(V.Action()) && Hud.find(B.Recall()) && Hud.find(M.ChapterWarning));
            assert(Hud.find(PosadkaStory::Name(M.Story.Lead)));
            assert(bool(Hud.find("1     Принять сделку Вити"))==!V.Active());
            assert(bool(Hud.find("2     Застрелить Витю"))==!V.Active());
            if (V.Now!=P::Idle) assert(Hud.find(V.Event()));
            if (!V.Active()) {assert(Hud.boxes.size()==4);return;}
            assert(!Hud.find(Cards[92].Action) && !Hud.find("прилетают к пентхаусу"));
            assert(!Hud.find(Choices.Label(1)) && !Hud.find(Choices.Label(2)));
            assert(Hud.find("К решению о Вите") && Hud.find("I    Закрыть"));
            assert(bool(Hud.find("Tab"))==(V.Now==P::Pass));
            if (V.Now!=P::Brace && V.Now!=P::Pull) {assert(Hud.boxes.size()==9);return;}
            assert(Hud.boxes.size()==12);
            const auto Track=Hud.boxes[9].bounds,Band=Hud.boxes[10].bounds,Mark=Hud.boxes[11].bounds;
            assert(std::abs((Band.x-Track.x)/Track.w-V.Start()/V.Span())<1.e-5);
            assert(std::abs(Band.w/Track.w-(V.End()-V.Start())/V.Span())<1.e-5);
            assert(std::abs((Mark.x+.5*Mark.w-Track.x)/Track.w-V.T/V.Span())<1.e-5);
            assert(bool(Hud.find("Нажми E сейчас"))==V.Window());
            assert((Hud.boxes[11].color==Hud.boxes[1].color)==(V.Window() || (V.Now==P::Brace && V.Caught)));
        };
        CheckFrame();
        for (int Hz:{30,60,120}) for (bool Hit:{false,true})
        {
            M.Story.Lead=Utug ? Hero::Utyug:Hero::Tsarev;
            V.Begin(Utug,B.Extra(86),B.Extra(91),B.Answered,B.Extra(29));
            const double Dt=1./Hz;
            const auto Limits=[&]()
            {
                const double Initial=V.T;
                for (double T:{V.Start()-.001,V.Start(),V.End()-.001,V.End()})
                {
                    V.T=T;assert(V.Window()==(T>=V.Start() && T<V.End()));CheckFrame();
                }
                V.T=Initial;
            };
            Limits();
            int Frames=0;
            bool Slip=false;
            while (V.Active())
            {
                assert(++Frames<Hz*16);CheckFrame();
                if (V.Now==P::Pass)
                {
                    assert(V.Caught==Hit);
                    V.PassTo(Utug);CheckFrame();assert(V.Now==P::Pass && V.Blocked);
                    V.PassTo(!Utug);M.Story.Lead=Utug ? Hero::Tsarev:Hero::Utyug;
                    assert(V.Now==P::Pull);Limits();continue;
                }
                if (V.Now==P::Jam) Slip=true;
                V.Advance(Dt,V.Now==P::Brace ? !V.Tried && (Hit ? V.Window():V.T>.55):
                    V.Now==P::Pull && (Slip ? V.Window():V.T>.5));
            }
            assert(Slip && V.Now==P::Done);CheckFrame();
        }
    }
}

void BendPanels(const char* File)
{
    using P=PosadkaBend::Phase;
    auto M=BendStart(true,3);
    auto& V=M.Chapters.Bend;
    std::ofstream Out(File);
    Out<<R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 2192 2020" width="1644" height="1515">
<rect width="2192" height="2020" fill="#0b131d"/>
<g font-family="DejaVu Sans, sans-serif" xml:space="preserve">
<text x="32" y="46" fill="#f0f3f6" font-size="29" font-weight="bold">92    /    Конвой</text>
<text x="2160" y="46" fill="#9bb4c3" font-size="21" text-anchor="end">Интерфейс из C++   ·   SVG вне UE</text>
)";
    const auto Panel=[&](int I,const char* Caption)
    {
        APosadkaHud Hud{{0,0,1280,720},{},{}};
        Hud.DrawChapters(M,1280,720);
        const int Left=28+(I%2)*1076,Top=72+(I/2)*484;
        Out<<"<g transform=\"translate("<<Left<<' '<<Top<<")\">\n";
        Out<<"<rect width=\"1060\" height=\"468\" fill=\"#152430\"/>\n";
        Out<<"<text x=\"36\" y=\"36\" fill=\"#78dfd7\" font-size=\"22\" font-weight=\"bold\">"<<Caption<<"</text>\n";
        const auto Color=[&](FLinearColor C)
        {
            const auto Byte=[](float F){return int(std::round(255.*std::pow(double(F),1./2.2)));};
            Out<<" fill=\"rgb("<<Byte(C.r)<<','<<Byte(C.g)<<','<<Byte(C.b)<<")\"";
        };
        for (const auto& D:Hud.boxes)
        {
            const auto R=D.bounds;
            if (R.y<226) continue;
            Out<<"<rect x=\""<<R.x-110<<"\" y=\""<<R.y-178<<"\" width=\""<<R.w<<"\" height=\""<<R.h<<"\"";
            Color(D.color);Out<<"/>\n";
        }
        for (const auto& D:Hud.labels)
        {
            const auto R=D.bounds;
            if (R.y<226) continue;
            assert(D.text.find_first_of("&<>")==std::string::npos);
            Out<<"<text x=\""<<R.x-110<<"\" y=\""<<R.y-178+.84*R.h<<"\" font-size=\""<<R.h<<"\"";
            Color(D.color);Out<<'>'<<D.text<<"</text>\n";
        }
        Out<<"</g>\n";
    };
    Panel(0,"01    Утюг    /    Перед выбором");
    V.Begin(true,true,true,false,false);
    V.T=.87;Panel(1,"02    Утюг    /    Предупреждение Ромы");
    V.T=1.65;Panel(2,"03    Утюг    /    Удар сбоку");
    V.Advance(1./60.,true);V.Cut(P::Pass);
    Panel(3,"04    Утюг    /    Смена героя");
    V.PassTo(false);M.Story.Lead=Hero::Tsarev;
    V.Advance(1./60.,true);Panel(4,"05    Царёв    /    Промах");
    V.Cut(P::Pull);V.T=1.42;Panel(5,"06    Царёв    /    Второй качок");
    V.Advance(1./60.,true);Panel(6,"07    Царёв    /    Дверь открыта");
    V.Cut(P::Done);Panel(7,"08    Царёв    /    Решение о Вите");
    Out<<"</g></svg>\n";Out.close();assert(Out.good());
}

// Внешняя проверка HUD. Команды рисования и стереошумы из C++.
void BendPlayback(const std::string& Root)
{
    std::ifstream In(Root+"/bend-live.txt");
    std::ofstream Out(Root+"/bend-draw.txt"),Audio(Root+"/bend.s16",std::ios::binary);
    std::string Disk;
    assert(In>>Disk);
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    M.Chapters.Open=true;
    assert(B.Decode(Disk) && B.Page==92 && B.Extra(91) && B.Extra(86));
    auto& V=M.Chapters.Bend;
    constexpr int Frames=16*60;
    std::vector<int> Mix(Frames*1600);
    int Lead=0,Key=0,Until=0;
    for (int I=0;I<Frames;++I)
    {
        int At,Phase,Cue,Pressed;
        assert(In>>At>>Lead>>Phase>>V.T>>V.Tried>>V.Caught>>V.Slipped>>Cue>>Pressed);
        assert(At==I);
        V.Now=PosadkaBend::Phase(Phase);
        V.FirstUtug=true;V.Protocol=B.Extra(91);V.Roma=B.Extra(86);
        M.Story.Lead=Lead ? Hero::Utyug:Hero::Tsarev;
        if (Pressed) {Key=Pressed;Until=I+23;}
        if (Cue)
        {
            const auto Samples=PosadkaBend::Foley::Sound(Cue);
            assert(!Samples.empty());
            for (size_t J=0;J<Samples.size();++J) Mix.at(I*1600+J)+=Samples[J];
        }
        if (I%4) continue;
        APosadkaHud Hud{{0,0,1280,720},{},{}};
        Hud.DrawChapters(M,1280,720);
        Out<<"F "<<I<<' '<<(I<Until ? Key:0)<<'\n';
        const auto DrawItem=[&](const auto& D)
        {
            const auto R=D.bounds;
            const auto Byte=[](float F){return int(std::round(255.*std::pow(double(F),1./2.2)));};
            Out<<(D.text.empty() ? "B ":"L ")<<R.x-110<<' '<<R.y-60<<' '<<R.w<<' '<<R.h<<' '
               <<Byte(D.color.r)<<' '<<Byte(D.color.g)<<' '<<Byte(D.color.b)<<' '<<D.text<<'\n';
        };
        for (const auto& D:Hud.boxes) DrawItem(D);
        for (const auto& D:Hud.labels) DrawItem(D);
    }
    for (const int S:Mix)
    {
        assert(S>=-32768 && S<=32767);
        Audio.put(char(S&255));Audio.put(char((S>>8)&255));
    }
    Out.close();Audio.close();assert(Out.good() && Audio.good());
}
