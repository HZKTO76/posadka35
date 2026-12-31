// Разметка обоих путей, подсказка смены руля и перезапуск при активном розыске.
#define P35_ESCAPE_DIRECTIONS
#include "DawnDirections.cpp"
#include "EscapeHud.inl"
int main()
{
    namespace X=PosadkaEscape;
    namespace R=X::Road;
    std::puts("width,height,hz,warning,draws");
    for (auto Size:{std::pair{1024,768},std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,1080}})
    for (bool Warn:{false,true}) for (int Hz:{30,60,120})
    {
        APosadkaMode M(1);
        APosadkaHud H(Size.first,Size.second);
        auto& O=M.EscapeOrder;
        auto& V=M.EscapeRun;
        if (Warn) M.ChapterWarning="Изменён журнал";
        M.Chapters.Book.Page=58;
        int Draws=0;
        const auto At=[&](X::Point P){M.Auto.Location={P.X*100.,P.Y*100.,0.};};
        const auto Draw=[&](const char* Part)
        {
            H.Reset();H.EscapeDirection(M,Warn ? 176.f:145.f);
            if (!H.Has(Part)) std::fprintf(stderr,"draw %d wants %s\n",Draws,Part);
            assert(H.Has(Part) && !H.Boxes.empty() && H.Has("Изменён журнал")==Warn);
            ++Draws;
        };
        const auto CheckMap=[&](const char* Part,size_t Count)
        {
            H.Map(M,H.W0,H.H0);
            assert(H.Has(Part) && H.Lines.size()==Count);
            const auto Goal=V.Goal(O);
            const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
            const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
            assert(H.Occupied.Intersects(P,{0.,0.}));
            assert(std::any_of(H.Lines.begin(),H.Lines.end(),[&](const auto& L){return Near(L.A,P);}));
        };
        At(R::Start);Draw("Выехать из банка");CheckMap("Банк",1);
        M.Pursuit.Stars=1;Draw("уйди от погони");M.Pursuit.Stars=0;
        for (int Route:{1,2})
        {
            V={};O={Route,3,false};
            M.Story.Lead=PosadkaStory::Hero::Tsarev;
            At(R::Start);Draw("Возобновить");
            V.Live=true;M.Pursuit.Stars=3;
            Draw("Калинина");CheckMap(R::Name(Route),R::Path(Route,false).size()+1);
            assert(H.Has(R::Name(3-Route)));
            At(R::Yard(Route));
            M.Pursuit.InSight=true;Draw("видят");M.Pursuit.InSight=false;
            M.Pursuit.Lost=2.-1./Hz;Draw("вне поля");
            M.Pursuit.Lost=2.;Draw("Передай руль Утюгу");
            M.Auto.bGrounded=false;Draw("Остановись");M.Auto.bGrounded=true;
            O.Swapped=true;M.Story.Lead=PosadkaStory::Hero::Utyug;
            V.Speak(X::Event::Switch);Draw("Руль у меня");
            CheckMap("Дом Ромы",R::Path(Route,true).size());
            V={};M.Pursuit.Stars=0;Draw("Возобновить");
            CheckMap(R::Name(Route),1);
            V.Live=true;O.Stars=0;At(R::Finish);Draw("Остановись у дома");
            V.Arrived=true;Draw("Передать сумки");
        }
        M.Chapters.Book.Page=59;H.Reset();H.EscapeDirection(M,104);
        assert(H.Messages.empty());
        std::printf("%d,%d,%d,%d,%d\n",Size.first,Size.second,Hz,Warn,Draws);
    }
}
