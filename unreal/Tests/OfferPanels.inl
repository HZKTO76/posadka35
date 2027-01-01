// Шесть состояний читки. Позиции, цвет и строки из DrawChapters.
// Растеризация SVG с DejaVu Sans не заменяет проверку шрифта UE.
void OfferPanels(const char* File)
{
    std::ofstream Out(File);
    assert(Out);
    Out<<R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1060 1610" width="1060" height="1610">
<rect width="1060" height="1610" fill="#0b131d"/>
<g font-family="DejaVu Sans, sans-serif" xml:space="preserve">
<text x="36" y="40" fill="#f0f3f6" font-size="24" font-weight="bold">91    /    Одно свободное место</text>
<text x="1024" y="40" fill="#9bb4c3" font-size="17" text-anchor="end">Интерфейс из C++   ·   SVG вне UE</text>
)";
    APosadkaMode M;
    M.Story.Lead=PosadkaStory::Hero::Utyug;
    auto& Run=M.Chapters;Run.Open=true;
    auto& B=Run.Book;
    while (B.Page<91)
    {
        assert(B.Record(B.Page==79 ? 3:1,true));
        if (B.Page==79) B.RailMark=true;
    }
    const auto Panel=[&](int Index,const char* Caption)
    {
        APosadkaHud Hud{{0,0,1280,720},{},{}};
        Hud.DrawChapters(M,1280,720);
        const int Top=65+Index*256;
        Out<<"<rect y=\""<<Top<<"\" width=\"1060\" height=\"247\" fill=\"#152430\"/>\n";
        Out<<"<text x=\"36\" y=\""<<Top+31<<"\" fill=\"#78dfd7\" font-size=\"19\" font-weight=\"bold\">"<<Caption<<"</text>\n";
        for (const auto& V:Hud.labels)
        {
            const auto R=V.bounds;
            if (R.y<352 || R.y>543) continue;
            assert(V.text.find_first_of("&<>")==std::string::npos);
            const auto Byte=[](float f){return int(std::round(255.*std::pow(double(f),1./2.2)));};
            const auto C=V.color;
            Out<<"<text x=\""<<R.x-110<<"\" y=\""<<Top+R.y-307+.84*R.h<<"\" font-size=\""<<R.h<<"\" fill=\"rgb("
               <<Byte(C.r)<<","<<Byte(C.g)<<","<<Byte(C.b)<<")\">"<<V.text<<"</text>\n";
        }
    };
    Panel(0,"01    Царёв предупредил друга, но пропустил бой часов");
    B.PardonClock=true;
    Panel(1,"02    Царёв переслал запись с уликой");
    Run.Tape=3.;Panel(2,"03    Утюг переслушивает вопрос Царёва");
    Run.Tape=6.;Panel(3,"04    Ответ адвоката на записи");
    Run.Tape=-1.;assert(B.Record(3,true));
    Panel(4,"05    Утюг добился записи в протоколе");
    assert(B.Record(1,true));
    Panel(5,"06    У башни после сделки с Витей");
    Out<<"</g></svg>\n";
}
