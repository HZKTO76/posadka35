void GarageTakeChecks(int Width,int Height,const char* Snapshot)
{
    const float Unit=std::min(Width/1280.f,Height/720.f);
    const Rect Screen{0,0,Width/Unit,Height/Unit};
    using Part=PosadkaChapters::GarageTake::Part;
    APosadkaMode M;
    auto& V=M.GarageTake;
    auto& B=M.Chapters.Book;
    for (int Pick:{1,1,1,1,1,1,1,3,3,1,1,3}) assert(B.Record(Pick,true));
    int Runs=0;
    auto Draw=[&]()
    {
        APosadkaHud Hud{Screen,{},{},M.Remix.Open()};
        if (M.Remix.Open()) Hud.DrawEncore(M,Screen.w,Screen.h);
        else if (V.Panel()) Hud.DrawGarageTake(M,Screen.w,Screen.h);
        else Hud.TakeDirection(M,145);
        ++Runs;
        return Hud;
    };
    M.Range=45.01;
    assert(Draw().find("Подъедь"));
    M.Range=45.;
    M.Story.Lead=Hero::Utyug;
    assert(Draw().find("Tab"));
    M.Story.Lead=Hero::Tsarev;
    M.Walker=true;
    assert(Draw().find("Читырке"));
    M.Walker=false;
    M.ChapterWarning="Без записи";
    V.NoStage=true;
    assert(Draw().find("Читка") && Draw().find("Без записи"));
    APosadkaHud Reader{Screen,{},{},false};
    M.Chapters.Open=true;
    Reader.DrawChapters(M,Screen.w,Screen.h);
    assert(Reader.find("Выбрать без съёмки") && Reader.find("Повторить у гаража"));
    M.Chapters.Open=false;
    V={};
    M.ChapterWarning="";
    assert(Draw().find("Свести мешап") && Draw().find("два микрофона"));
    V.Now=Part::Offer;
    assert(Draw().find(B.Recall()) && Draw().find("1     ") && Draw().find("2     ") && Draw().find("3     "));
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Hit:{false,true})
    {
        V.Now=Part::Film;
        V.Pick=Pick;
        auto& R=M.Remix;
        R.Start(Hero::Tsarev,Pick==2 ? PosadkaStory::Job::Broken:PosadkaStory::Job::Kept,false,Pick==3);
        for (int I=0;I<16*Hz;++I)
        {
            const auto H=Draw();
            assert(H.find(R.Line()) && H.find(PosadkaStory::Name(R.Speaker())) && H.find("Выйти"));
            assert(bool(H.find("Поймать звон"))==R.Window());
            assert(!R.Window() || Pick==3);
            V.Marked=R.Sampled;
            R.Advance(1./Hz,I==8*Hz && Hit,false,false);
        }
        assert(!R.Open() && V.Marked==(Hit && Pick==3));
        V.Now=Part::Review;
        const auto H=Draw();
        assert(H.find("Переснять") && H.find("Отменить"));
        assert(bool(H.find("Отправить"))==(Pick==2));
        assert(bool(H.find("Мимо"))==(Pick==3 && !Hit));
        assert(bool(H.find("со знаком"))==V.Marked);
    }
    V={};
    M.Remix.Start(Hero::Tsarev,PosadkaStory::Job::Kept,false);
    M.Remix.Time=8.;
    assert(Draw().find("Пропустить") && Draw().find("Поймать звон"));
    M.Remix.Close();
    std::printf("Garage take HUD %dx%d %d checks\n",Width,Height,Runs);
    if (!Snapshot || Width!=1280) return;
    std::ofstream Out(Snapshot);
    Out<<R"(<svg xmlns="http://www.w3.org/2000/svg" width="980" height="1400" viewBox="0 0 980 1400">
<rect width="980" height="1400" fill="#172733"/>
<g font-family="DejaVu Sans, sans-serif" xml:space="preserve">
<text x="30" y="44" fill="#e2edf5" font-size="22">Посадка 35    /    Решение Царёва</text>
<text x="950" y="44" text-anchor="end" fill="#acc2d1" font-size="16">Команды интерфейса из C++    ·    SVG вне UE</text>
)";
    V.Now=Part::Offer;
    for (int I:{0,1,2})
    {
        if (I) {V.Now=Part::Review;V.Pick=I==1 ? 3:2;V.Marked=I==1;}
        const auto H=Draw();
        const auto Ink=[](float N){return int(std::round(255.*std::pow(double(N),1./2.2)));};
        const auto Map=[&](const APosadkaHud::Draw& D)
        {
            const auto& C=D.color;
            const auto& R=D.bounds;
            Out<<(D.text.empty() ? "<rect":"<text")<<" x=\""<<R.x-150<<"\" y=\""
               <<R.y-86+I*444+(D.text.empty() ? 0.:.84*R.h)<<"\" fill=\"rgb("
               <<Ink(C.r)<<','<<Ink(C.g)<<','<<Ink(C.b)<<")\"";
            if (D.text.empty()) Out<<" width=\""<<R.w<<"\" height=\""<<R.h<<"\"/>\n";
            else Out<<" font-size=\""<<R.h<<"\">"<<D.text<<"</text>\n";
        };
        for (const auto& D:H.boxes) Map(D);
        for (const auto& D:H.labels) Map(D);
    }
    Out<<"</g></svg>\n";
    assert(Out);
}
