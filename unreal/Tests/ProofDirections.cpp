// №40. Настоящие команды HUD и проекция карты, без Canvas и шрифтов UE.
#define P35_PROOF_DIRECTIONS
#include "DawnDirections.cpp"
#include "ProofHud.inl"

namespace
{
namespace X=PosadkaProof;
using Phase=X::Phase;
void Run(int Hz,int Offer,int Shop,bool Mark,int Pick,int Edit,int Width,int Height)
{
    APosadkaMode M(1);
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    auto& V=M.Motel.Proof;
    auto& C=M.Auto;
    B={};
    while (B.Page<37)
        assert(B.Record(1,true));
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Pins=0,Views=0,Frames=0,Signals=0,Help=0;
    const auto Pin=[&](X::Road::Point Goal,const char* Name)
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has(Name) && H.Lines.size()==1 && Near(H.Lines[0].A,P));
        assert(H.Occupied.Intersects(P,{0.,0.}));
        ++Pins;
    };
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.ProofDirection(M,V.Active() ? 0.f:Top,H.W0,H.H0);
        assert(B.Page==40 && !H.Boxes.empty() && H.Has(Word));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        const auto& Panel=H.Boxes[0];
        if (V.Active())
        {
            assert((V.Now==Phase::Deck || H.Lines.empty()) && H.Has("Сначала") && H.Has("К машине") && H.Has(V.Line()));
            if (*V.Who()) assert(H.Has(V.Who()));
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && !H.Has("Читка"));
        }
        else assert(Panel.Y==Top && Panel.Y+Panel.H<Height-100. && H.Has("ЭКСПЕРТ НА ЧАС"));
        ++Frames;
        assert(Frames<95*Hz);
    };
    constexpr auto Station=PosadkaAppraisal::Road::Bay;
    assert(B.Record(Offer==3 ? 3:Shop==3 ? 1:2,true) && B.Record(Offer,true) && B.Page==39);
    Pin(Station,"Лавка");
    H.Reset();H.ProofDirection(M,Top,H.W0,H.H0);
    assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Record(Shop,true) && B.Page==40);
    B.ScaleMark=Mark;
    constexpr auto Bay=X::Road::Bay;
    Pin(Bay,"Вокзал · Зал ожидания");
    assert(!H.Has("Лавка"));
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    C.Location={100.*Station.X,100.*Station.Y,0.};
    Draw(Shop==1 ? "адрес оценщика":Shop==2 ? "за билет":"Каспер");
    assert(H.Has(FString::Printf("%.1f м",std::hypot(Station.X-Bay.X,Station.Y-Bay.Y)).c_str()));
    for (double Yaw:{0.,1.7,-.42,3.1}) for (int I=0;I<8;++I)
    {
        const double Angle=I*std::numbers::pi/4.;
        C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
        C.Location={100.*Bay.X-2680.*std::cos(Yaw+Angle),100.*Bay.Y-2680.*std::sin(Yaw+Angle),0.};
        Draw("Стрелка");
        assert(H.Has("26.8 м") && H.Has("Карта") && !H.Has("Войти в зал ожидания"));
        const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
        assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
        ++Views;
    }
    C.Location={100.*(Bay.X+X::Road::Radius)+.01,100.*Bay.Y,0.};
    Draw("Стрелка");C.Location.X-=.02;
    C.Speed.X=29.;Draw("Останови");C.Speed.X=0.;
    C.bGrounded=false;Draw("Останови");C.bGrounded=true;
    M.RightHero=false;Draw("Передай руль Утюгу");M.RightHero=true;
    M.bProofMissing=true;Draw("недоступна");M.bProofMissing=false;
    Draw("Войти в зал ожидания");assert(H.Lines.empty() && H.Has("Читка") && !H.Has("Передай руль"));

    const auto Step=[&](int Choice=0,bool Act=false)
    {
        V.Advance(1./Hz,Choice,Act);
        M.ProofOrder=V.Progress();
    };
    const auto Wait=[&](Phase Part)
    {
        assert(V.Now==Part);
        for (int I=0;I<Hz*4 && V.Now==Part;++I) {Draw(V.Line());Step();}
        assert(V.Now!=Part);
    };
    V.Begin(B,{});
    assert(V.Now==Phase::Hall && V.Shop==Shop && V.Mark==Mark && V.Source==Offer);
    Wait(Phase::Hall);
    const auto Deck=[&](int Count)
    {
        assert(V.Now==Phase::Deck);
        Draw(FString::Printf("%d / 3",Count).c_str());
        assert(H.Has("К вопросу")==V.HeardAll() && H.Lines.size()==size_t(2*Count));
        int Tick=0;
        for (int I=1;I<=3;++I)
        {
            assert(H.Has(V.Item(I)));
            if (!V.Has(I)) continue;
            const auto& Option=H.Boxes[1+I];
            const auto& Left=H.Lines[Tick++];
            const auto& Right=H.Lines[Tick++];
            assert(Near(Left.B,Right.A) && Left.A.X>Option.X && Right.B.X<Option.X+Option.W);
            assert(Left.A.Y<Left.B.Y && Right.A.Y>Right.B.Y);
        }
    };
    int Clicks=0;
    const auto Listen=[&](int Index)
    {
        const int Before=V.Heard;
        Step(Index);
        const int Cue=(Index*6+2)*Hz/10;
        for (int Frame=0;Frame<32*Hz/10;++Frame)
        {
            assert(V.Clip==Index && V.Now==Phase::Play && V.Heard==Before);
            Draw(V.Item(Index));assert(H.Has("ХАЛИФАКС"));
            const bool Pulse=Frame>=Cue && Frame<Cue+Hz/5;
            assert(H.Has("ЩЕЛЧОК")==Pulse && H.Has("Идёт запись")==!Pulse);
            Clicks+=Pulse;
            assert(H.Boxes.size()==(Frame>=Cue ? 5U:4U));
            const auto& Track=H.Boxes[2];
            const auto& Head=H.Boxes[3];
            assert(std::abs((Head.X-Track.X+Head.W*.5)/Track.W*3.2-V.T)<1.e-5);
            if (Frame>=Cue)
            {
                const auto& MarkBox=H.Boxes[4];
                assert(std::abs((MarkBox.X-Track.X+MarkBox.W*.5)/Track.W*3.2*Hz-Cue)<.001);
                assert((MarkBox.H>20)==Pulse);
            }
            Step();
        }
        assert(V.Now==Phase::Deck && V.Has(Index));
    };
    Deck(0);Step(0,true);Deck(0);
    Listen(3);Deck(1);Listen(3);Deck(1);
    M.StopStarlet();Draw("Продолжить сверку");assert(H.Has("1 / 3") && H.Has("Сбросить выбор") && !H.Has("Читка"));
    Pin(Bay,"Вокзал · Зал ожидания");
    V.Begin(B,M.ProofOrder);Deck(1);
    Listen(1);Deck(2);Step(0,true);Deck(2);
    Listen(2);Deck(3);assert(Clicks==4*Hz/5);
    Step(0,true);Draw("Переслушать записи");
    for (int I=1;I<=3;++I) assert(H.Has(FString::Printf("%d    %s",I,V.Phrase(I)).c_str()));
    Step(0,true);Deck(3);Step(0,true);Step(Shop%3+1);Wait(Phase::Wrong);
    Deck(3);Step(0,true);Step(Shop);
    assert(V.Now==Phase::Sync);
    M.StopStarlet();Draw("Фраза найдена");V.Begin(B,M.ProofOrder);
    const auto Meter=[&]()
    {
        assert(V.Now==Phase::Sync);
        Draw("Свести записи");
        if (V.Assist)
        {
            ++Help;
            assert(H.Boxes.size()==2 && H.Has("Без таймера") && H.Has("Когда готов"));
            assert(!H.Has("СЕЙЧАС") && !H.Has("цветной зоне"));
            return;
        }
        assert(H.Boxes.size()==5);
        const auto& Bar=H.Boxes[2];
        const auto& Zone=H.Boxes[3];
        const auto& Cursor=H.Boxes[4];
        assert(std::abs((Zone.X-Bar.X)/Bar.W*2.2-1.4)<1.e-5);
        assert(std::abs(Zone.W/Bar.W*2.2-.8)<1.e-5);
        assert(std::abs((Cursor.X-Bar.X+.5*Cursor.W)/Bar.W*2.2-V.T)<1.e-5);
        assert(H.Has("СЕЙЧАС")==V.Window());
        if (H.Has("СЕЙЧАС")) ++Signals;
    };
    while (V.Now==Phase::Sync) {Meter();Step();}
    assert(V.Now==Phase::Retry && Signals==4*Hz/5);
    Draw("С Царёвым без таймера");assert(H.Has("Повторить"));
    Step(0,true);
    while (V.Now==Phase::Sync) {Meter();Step(0,V.T+1./Hz+1.e-6>=2.2);}
    assert(V.Now==Phase::Lock && Signals==8*Hz/5);Wait(Phase::Lock);
    // Перезагрузка сохранённой загадки. Второй вариант после промаха
    // позволяет дать сигнал в любое время без обратного отсчёта.
    V.Begin(B,{7,1,0,0});Step(0,true);Draw("Повторить");Step(2);
    for (int T=0;T<5*Hz;++T) {Meter();Step();}
    assert(V.Window());Step(0,true);Wait(Phase::Lock);
    M.StopStarlet();Draw("Записи сведены");V.Begin(B,M.ProofOrder);
    const auto Choose=[&]()
    {
        assert(V.Now==Phase::Choose && V.Methods==1+(Offer!=1)+Mark);
        Draw(V.Method(1));
        assert(H.Has("Оттиск с весов")==Mark);
        for (int I=1;I<=V.Methods;++I)
            assert(H.Has(FString::Printf("%d    %s",I,V.Method(I)).c_str()));
        assert(!H.Has(FString::Printf("%d    ",V.Methods+1).c_str()));
        Step(V.Methods+1);assert(!V.Pick && V.Now==Phase::Choose);
    };
    Choose();Step(Pick);M.StopStarlet();Draw("Улика выбрана");
    M.bProofMissing=true;Draw("Сбрось выбор");M.bProofMissing=false;
    V.Begin(B,M.ProofOrder);Wait(Phase::Show);
    Draw("К выбору улики");assert(H.Has("Оставить голоса") && H.Has("Скрыть голоса"));
    Step(0,true);Choose();
    const auto Cut=[&](int Voices)
    {
        Step(Pick);Wait(Phase::Show);Step(Voices);
        M.StopStarlet();Draw("Решение об эфире принято");
        V.Begin(B,M.ProofOrder);Wait(Phase::Close);
        while (!V.Ready()) {Draw("Другой метод");assert(!H.Has("Завершить сверку"));Step();}
        Draw("Завершить сверку");assert(H.Has(Voices==2 ? "Голоса скрыты":"Голоса сохранены"));
    };
    Cut(3-Edit);Step(1);Choose();Cut(Edit);
    assert(B.Record(V.Pick,true) && B.Page==41);
    B.MaskedVoices=V.Edit==2;
    M.StopStarlet();M.ProofOrder={};
    H.Map(M,H.W0,H.H0);assert(!H.Has("Вокзал · Зал ожидания") && !H.Has("Лавка"));
    H.Reset();H.ProofDirection(M,Top,H.W0,H.H0);assert(H.Messages.empty() && H.Boxes.empty());
    assert(B.Undo() && B.Page==40 && B.ScaleMark==Mark && !B.MaskedVoices);
    Pin(Bay,"Вокзал · Зал ожидания");Draw("Войти в зал ожидания");
    assert(B.Undo() && B.Page==39);Pin(Station,"Лавка");
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        Hz,Offer,Shop,Mark,Pick,Edit,Width,Height,Pins,Views,Frames,Signals,Help,Clicks);
}
}

int main()
{
    std::puts("hz,offer,shop,scale_mark,pick,edit,width,height,pins,bearings,frames,lit,assisted_frames,click_frames");
    for (int Hz:{30,60,120}) for (int Offer:{1,2,3}) for (int Shop=1;Shop<=(Offer==3 ? 2:3);++Shop)
        for (bool Mark:{false,true}) for (int Pick=1;Pick<=1+(Offer!=1)+Mark;++Pick)
            for (int Edit:{1,2}) for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Run(Hz,Offer,Shop,Mark,Pick,Edit,int(View.X),int(View.Y));
}
