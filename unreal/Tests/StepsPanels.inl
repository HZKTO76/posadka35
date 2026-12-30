// Реальная обвязка HUD. Раскладка во время движения отдельно в StepsHud.cpp.
void StepsPanels(int W,int H)
{
    const float Scale=std::min(W/1280.f,H/720.f);
    const Rect Screen{0,0,W/Scale,H/Scale};
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    while (B.Page<29) assert(B.Record(1,true));
    const auto Paint=[&]()
    {
        APosadkaHud Hud{Screen,{},{},M.Motel.Steps.Active()};
        Hud.StepsDirection(M,145.f,Screen.w,Screen.h);
        return Hud;
    };
    using PosadkaStory::Hero;
    M.Story.Lead=Hero::Utyug;
    assert(Paint().find("Царёву"));
    M.Story.Lead=Hero::Tsarev;
    M.Variant=0;
    assert(Paint().find("Читырку"));
    M.Variant=PosadkaLineup::Torp;
    M.MotelAccess=false;
    assert(Paint().find("Остановись"));
    M.MotelAccess=true;
    M.ChapterWarning="Журнал изменился. Дальше без записи.";
    assert(Paint().find("на балкон") && Paint().find(M.ChapterWarning));
    M.Motel.Steps.Begin(B);
    assert(Paint().find("УТЮГ") && Paint().find(M.ChapterWarning));
    assert(B.Record(1,true));
    B.StepsTogether=true;
    M.Story.Lead=Hero::Utyug;
    APosadkaHud Journal{Screen,{},{},false};
    Journal.DrawChapters(M,Screen.w,Screen.h);
    assert(Journal.find("Снова послушать") && Journal.find("Дать ей соло") && Journal.find("шестой"));
}
