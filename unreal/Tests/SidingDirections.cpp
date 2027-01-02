// №46. Геометрия видимых команд у переезда и звук перед решением.
#define P35_SIDING_DIRECTIONS
#include "DawnDirections.cpp"
#include "SidingHud.inl"

namespace
{
namespace X=PosadkaSiding;
using P=X::Phase;
void Run(int Hz,bool Edit,int Pick,int W,int H)
{
    APosadkaMode M(1);
    APosadkaHud Hud(W,H);
    auto& B=M.Chapters.Book;
    auto& V=M.Siding;
    B={};
    while (B.Page<46) assert(B.Record(1,true));
    B.ShortCut=Edit;
    constexpr auto Stop=X::Road::Stop;
    Hud.Map(M,W,H);
    const double Scale=std::min((W-438.)/356080.,(H-192.)/291230.);
    const FVector2D Point{(W-314.)*.5+(19200.-100.*Stop.Y)*Scale,(H+8.)*.5+(12115.+100.*Stop.X)*Scale};
    assert(Hud.Messages.size()==1 && Hud.Has("Дюша у переезда") && Hud.Lines.size()==1);
    assert(Near(Hud.Lines[0].A,Point) && Hud.Occupied.Intersects(Point,{0.,0.}));
    int Draws=0;
    if (Hz==60) M.ChapterWarning="Журнал недоступен";
    const auto Draw=[&](const char* Text)
    {
        Hud.Reset();Hud.SidingDirection(M,Hz==60 ? 176.f:145.f);
        assert(Hud.Has(Text) && Hud.Has("СТАРАЯ СМЕНА"));
        assert(Hud.Has("Журнал недоступен")==(Hz==60));
        if (V.Active())
        {
            assert(Hud.Has(V.Who()) && Hud.Has(V.Line()) && Hud.Has("Прервать") && Hud.Lines.empty());
            assert(Hud.Has("Остановить до ответа")==V.CanStop());
            assert(Hud.Has("Только голос")== (V.Now==P::Choose && Edit));
            assert(Hud.Has("К Антону")==V.Ready());
            assert(Hud.Boxes.size()==(V.Tape() ? 4u:1u));
            if (V.Tape())
            {
                const auto& Cursor=Hud.Boxes.back();
                assert(std::abs(Cursor.X-44.-V.T*111.)<.001 && Cursor.X<490.);
                assert(Hud.Has("Пауза")==V.Muted());
            }
        }
        ++Draws;
    };
    M.Auto.Location={100.*X::Road::Start.X,100.*X::Road::Start.Y,0.};
    M.RightHero=false;Draw("Передай руль Царёву");assert(Hud.Lines.size()==3);
    M.RightHero=true;Draw("Стрелка");assert(Hud.Lines.size()==3);
    M.Auto.Location={100.*Stop.X,100.*Stop.Y,0.};
    M.Auto.Speed.X=29.;Draw("Останови");M.Auto.Speed.X=0.;Draw("Опустить стекло");
    assert(Hud.Lines.empty());
    V.Begin(B,{});
    const auto Wait=[&](P Phase,int Frames)
    {
        for (int I=0;I<Frames;++I)
        {
            assert(V.Now==Phase);Draw(V.Line());V.Advance(1./Hz,0,false);
        }
    };
    Wait(P::Call,6*Hz);Wait(P::Hold,4*Hz);
    Draw("Оригинал");V.Advance(1./Hz,0,true);
    if (Edit)
    {
        Draw("Сверить с картой");V.Advance(1./Hz,1,false);Draw("Отменить сравнение");
        Wait(P::Preview,4*Hz-1);Draw("Сверить с копией");
    }
    Wait(P::Preview,4*Hz);
    Draw("Оригинал");V.Advance(1./Hz,Pick,false);
    if (Pick!=2) Wait(P::Play,4*Hz);
    Wait(P::Answer,6*Hz);Wait(P::Review,4*Hz/5);Draw("К Антону");
    V={};M.SidingOrder={true,Pick};Draw("Продолжить разговор");
    assert(B.Record(Pick,true));Hud.Reset();Hud.SidingDirection(M,145.f);
    assert(Hud.Messages.empty());
    std::printf("%d,%d,%d,%d,%d,%d\n",Hz,int(Edit),Pick,W,H,Draws);
}
}
int main()
{
    std::puts("hz,edit,pick,width,height,draws");
    for (int Hz:{30,60,120}) for (bool Edit:{false,true}) for (int Pick=1;Pick<=2+Edit;++Pick)
        for (auto Size:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
            Run(Hz,Edit,Pick,int(Size.X),int(Size.Y));
}
