// Проверяются реальные команды HUD и меток в макетных единицах Canvas.
#define P35_HOME_DIRECTIONS
#include "DawnDirections.cpp"
#include "HomeHud.inl"
#include "HomeReview.h"

namespace
{
namespace X=PosadkaHome;
void Run(int Hz,int Plan,int Width,int Height)
{
    APosadkaMode M{1};
    APosadkaHud H(Width,Height);
    auto& B=M.Chapters.Book;
    // Пройти смену глав для всех трёх звонков. Первая метка №34
    // должна сразу заменить ЦРБ, в том числе при прямом выезде к Роме.
    B={};
    while (B.Page<34)
    {
        const int N=B.Page;
        const int Pick=N==19 ? Plan:N==7 || N==8 || N==11 || N==20 ? 3:N==18 ? 2:1;
        assert(B.Record(Pick,true));
    }
    H.Map(M,H.W0,H.H0);
    assert(H.Messages.size()==1 && H.Has(Plan==1 ? "Двор Ромы":"Пепелище"));
    const auto Goal=Plan==1 ? X::Road::Roma:X::Road::Ash;
    const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
    const FVector2D Pin{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                        (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
    assert(H.Lines.size()==1 && Near(H.Lines.front().A,Pin));
    B=HomeReview::Book();
    auto& C=M.Auto;
    auto& D=M.ReturnRide;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    const auto Draw=[&](const char* Text)
    {
        H.Reset();
        H.HomeDirection(M,Top,H.W0,H.H0);
        assert(!H.Boxes.empty() && H.Has(Text));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (M.Motel.Home.Active())
        {
            assert(H.Lines.empty() && H.Has(M.Motel.Home.Who()) && H.Has(M.Motel.Home.Line()));
            const auto& Panel=H.Boxes.front();
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-12.);
            assert(!H.Has("Стрелка") && H.Has("К машине"));
        }
    };
    int Pins=0,Views=0,Frames=0,Lit=0;
    const auto Street=[&](const char* Action)
    {
        const auto Stop=D.Target(B);
        H.Reset();M.bMap=true;H.Map(M,H.W0,H.H0);M.bMap=false;
        assert(H.Messages.size()==1 && H.Has(D.Name(B)));
        const double Z=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Stop.Y)*Z,(H.H0+8.)*.5+(12115.+100.*Stop.X)*Z};
        assert(H.Lines.size()==1 && Near(H.Lines.front().A,P));++Pins;
        for (double Yaw:{0.,1.82,-1.14,3.11}) for (int I=0;I<8;++I)
        {
            const double A=I*std::numbers::pi/4.;
            C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
            C.Location={100.*Stop.X-4850.*std::cos(Yaw+A),100.*Stop.Y-4850.*std::sin(Yaw+A),0.};
            Draw("Стрелка");
            assert(H.Has("48.5 м") && !H.Has(Action));
            const FVector2D Dir{std::sin(A),-std::cos(A)},O{465.,Top+23.};
            assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
            ++Views;
        }
        C.Location={100.*(Stop.X+X::Road::Radius)+.01,100.*Stop.Y,0.};
        Draw("Стрелка");
        C.Location.X-=.02;
        C.Speed.X=31.;Draw("Останови Читырку");C.Speed.X=0.;
        Draw(Action);assert(H.Lines.empty());
    };
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    Street("Забрать свою");
    D.Begin();
    while (D.Turning)
    {
        const bool On=X::Lit(D.T,X::Event::Start);
        Draw(On ? "СЕЙЧАС":"цветной зоне");
        Lit+=On;
        D.Turn(1./Hz,false);
    }
    Draw("Отдать руль");
    D.Begin();
    while (D.Turning) D.Turn(1./Hz,X::Lit(D.T,X::Event::Start));
    Street("Войти в подъезд");
    M.Motel=HomeReview::Start();
    auto& V=M.Motel.Home;
    while (!V.Confirm())
    {
        Draw("Сначала");
        if (V.Now==X::Phase::Plan) assert(H.Has("Сверить запись") && H.Has("Вернуть соседке"));
        if (V.Now==X::Phase::Match) assert(H.Has("035") && H.Has("350") && H.Has("053"));
        if (V.Now==X::Phase::Listen) {assert(H.Has("СЕЙЧАС")==V.Window());Lit+=V.Window();}
        HomeReview::Next(M.Motel,Plan,Frames*(120/Hz),Hz);
        ++Frames;assert(Frames<Hz*23);
    }
    Draw("Договориться");
    V.Step(1./Hz,1,false);
    V.Voice=false;Draw("Вернуть соседке");assert(!H.Has("Сверить запись"));
    V.Step(1./Hz,1,false);V.Step(1./Hz,0,true);
    Draw("Повторить");
    M.StopStarlet();D={};
    assert(B.Record(Plan,true));
    H.Reset();H.Map(M,H.W0,H.H0);
    assert(B.Page==35 && H.Messages.size()==1 && H.Has("Двор Ромы"));
    const auto Start=PosadkaDelivery::Road::Start;
    const FVector2D From{(H.W0-314.)*.5+(19200.-100.*Start.Y)*Scale,
                         (H.H0+8.)*.5+(12115.+100.*Start.X)*Scale};
    assert(H.Lines.size()==1 && Near(H.Lines.front().A,From));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Width,Height,Pins,Views,Frames,Lit);
}
}
int main()
{
    std::puts("hz,plan,width,height,pins,bearings,frames,lit");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
        for (auto View:{FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
            Run(Hz,Plan,int(View.X),int(View.Y));
}
