// Команды Canvas в режиме движения и на карте. Шрифты проверяются в UE.
#define P35_BANKYARD_DIRECTIONS
#include "DawnDirections.cpp"
#include "BankYardHud.inl"

int main()
{
    namespace X=PosadkaBankYard;
    namespace R=X::Road;
    static_assert(PosadkaChapters::Cards[53].Role=='U');
    std::puts("width,height,warning,markers,draws");
    for (auto Size:{std::pair{1024,768},std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,1080}})
    for (bool Warn:{false,true})
    {
        APosadkaMode M(1);
        APosadkaHud H(Size.first,Size.second);
        auto& B=M.Chapters.Book;
        auto& V=M.BankYard;
        auto& O=M.YardOrder;
        if (Warn) M.ChapterWarning="Изменён журнал";
        const float Top=Warn ? 176.f:145.f;
        int Pins=0,Draws=0;
        const auto At=[&](X::Point P){M.Auto.Location={P.X*100.,P.Y*100.,0.};};
        const auto Draw=[&](const char* Part)
        {
            H.Reset();H.BankYardDirection(M,Top);
            if (!H.Has(Part)) std::fprintf(stderr,"Draw %d wants %s\n",Draws,Part);
            assert(H.Has(Part) && !H.Boxes.empty());
            assert(H.Has("Изменён журнал")==Warn);
            ++Draws;
        };
        const auto Map=[&](const char* Title,size_t Lines)
        {
            H.Map(M,H.W0,H.H0);
            const auto Goal=V.Target(O);
            const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
            const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
            assert(H.Messages.size()==1 && H.Has(Title));
            assert(H.Lines.size()==Lines && Near(H.Lines.back().A,P));
            assert(H.Occupied.Intersects(P,{0.,0.}));
            ++Pins;
        };
        B.Page=53;At(R::Start);
        M.RightHero=false;Draw("Передай руль Утюгу");M.RightHero=true;Draw("Выехать к банку");
        Map("Ключи Утюгу",1);
        M.Pursuit.Stars=1;Draw("без розыска");M.Pursuit.Stars=0;
        O.Step=X::Leg::Approach;
        Draw("Остановись у развилки");Map("Развилка",std::size(R::Approach));
        assert(!H.Lines.empty());
        At(R::Fork);O.Step=X::Leg::Choose;Draw("Поднять кузов");Draw("В объезд");
        M.Auto.Speed={110.,0.,0.};Draw("Остановись");M.Auto.Speed={};
        for (int I:{1,2})
        {
            At(R::Fork);V={};V.Choose(O,I);Draw(X::Line(V.Playing));
            const size_t Count=I==1 ? std::size(R::Across):std::size(R::Around);
            Map(I==1 ? "Настил":"Объезд",Count);
            At(I==1 ? R::Repair:R::Detour);V.Say(X::Event::None);
            Draw(I==1 ? "15 км/ч":"Октябрьской");
            V.Gate.Retry=X::Miss::Line;Draw("Повтори");assert(H.Lines.size()==3);
            V.Gate={};O.Step=I==1 ? X::Leg::Passed:X::Leg::Called;
            At(R::Finish);Map("Банк",Count);Draw("Припаркуй");
            V.Arrived=true;Draw("Закончить поездку");
            for (int K=1;K<=int(X::Event::Arrive);++K)
            {
                V.Say(X::Event(K));Draw(X::Line(V.Playing));
            }
        }
        B.Page=54;H.Reset();H.BankYardDirection(M,Top);assert(H.Messages.empty());
        std::printf("%d,%d,%d,%d,%d\n",Size.first,Size.second,Warn,Pins,Draws);
    }
}
