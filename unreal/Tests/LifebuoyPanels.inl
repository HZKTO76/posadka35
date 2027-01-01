// Сравнение команд DrawChapters до броска и после него. Вне UE.
void LifebuoyPanels(const char* File)
{
    std::ofstream Out(File);
    assert(Out);
    Out<<R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1060 1125" width="1060" height="1125">
<rect width="1060" height="1125" fill="#0c1117"/>
<g font-family="DejaVu Sans, sans-serif">
<text x="36" y="36" fill="#f0f3f6" font-size="21" font-weight="bold">75   /   Дыши, брат</text>
<text x="1024" y="36" fill="#acbdc9" font-size="17" text-anchor="end">Команды HUD из C++   ·   SVG вне UE</text>
)";
    APosadkaMode M;
    M.Story.Lead=PosadkaStory::Hero::Tsarev;
    auto& Run=M.Chapters;
    Run.Open=true;
    auto& B=Run.Book;
    while (B.Page<75) assert(B.Record(B.Page==74 ? 2:1,true));
    B.TowStrap=1;
    auto Frame=[&](int N,const char* Step)
    {
        APosadkaHud Hud{{0,0,1280,720},{},{}};
        Hud.DrawChapters(M,1280,720);
        auto Ink=[&](FLinearColor C)
        {
            auto Byte=[](float V){return int(std::round(255.*std::pow(double(V),1./2.2)));};
            Out<<" fill=\"rgb("<<Byte(C.r)<<","<<Byte(C.g)<<","<<Byte(C.b)<<")\"";
        };
        Out<<"<text x=\"36\" y=\""<<81+265*N<<"\" fill=\"#75dde9\" font-weight=\"bold\" font-size=\"19\">"<<Step<<"</text>\n";
        Out<<"<g transform=\"translate(-110 "<<100+265*N-389<<")\">\n";
        for (const auto& V:Hud.boxes)
        {
            auto R=V.bounds;
            if (R.y<389) continue;
            Out<<"<rect x=\""<<R.x<<"\" y=\""<<R.y<<"\" width=\""<<R.w<<"\" height=\""<<R.h<<"\"";
            Ink(V.color);Out<<"/>\n";
        }
        for (const auto& V:Hud.labels)
        {
            auto R=V.bounds;
            if (R.y<389 || R.y>=557) continue;
            assert(V.text.find_first_of("&<>")==std::string::npos);
            Out<<"<text x=\""<<R.x<<"\" y=\""<<R.y+.84f*R.h<<"\" font-size=\""<<R.h<<"\"";
            Ink(V.color);Out<<">"<<V.text<<"</text>\n";
        }
        Out<<"</g>\n";
    };
    const auto Next=[&](bool Press=false)
    {
        assert(!Run.Step(1./60.,true,false,false,false,Press,0,true,true));
    };
    Next(true);
    for (int I=0;I<76;++I) Next();
    assert(Run.Ring.Now==PosadkaLifebuoy::Phase::Haul);
    Frame(0,"01    Недолёт. Царёв подтягивает линь");
    while (Run.Ring.Now==PosadkaLifebuoy::Phase::Haul) Next();
    for (int I=0;I<90;++I) Next();
    Frame(1,"02    Повторный бросок");
    Next(true);
    for (int I=0;I<30;++I) Next();
    Frame(2,"03    Круг в воздухе");
    for (int I=0;I<30;++I) Next();
    assert(Run.Ring.Caught());
    Frame(3,"04    Утюг поймал круг");
    Out<<"</g></svg>\n";
    assert(Out.flush());
}
