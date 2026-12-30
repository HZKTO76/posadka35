// Команды DrawMap и подсказок №35, без рендеринга шрифта Canvas.
#define P35_DELIVERY_DIRECTIONS
#include "DawnDirections.cpp"
#include "DeliveryHud.inl"
#include "CheckoutReview.h"

namespace
{
namespace X=PosadkaDelivery;
using Phase=X::Phase;
void Run(int Hz,int Plan,int Width,int Height)
{
    APosadkaMode M(1);
    auto& B=M.Chapters.Book;
    B=CheckoutReview::Book();
    assert(B.Record(Plan==3 ? 3:1,true) && B.Record(2,true));
    APosadkaHud H(Width,Height);
    auto& V=M.Delivery;
    auto& C=M.Auto;
    const float Top=Hz==120 ? 176.f:145.f;
    if (Hz==120) M.ChapterWarning="Журнал недоступен";
    int Frames=0,Pins=0,Views=0,Signals=0;
    const auto Draw=[&](const char* Word)
    {
        H.Reset();H.DeliveryDirection(M,Top);
        assert(H.Has(Word) && H.Has("ДО ПЕРВОЙ ПОЛУЧКИ") && !H.Boxes.empty());
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        assert(H.Boxes.front().Y==Top && H.Boxes.front().Y+H.Boxes.front().H<Height-100.);
        ++Frames;
    };
    const auto Approach=[&](X::Road::Point Goal,const char* Stop,const char* Action)
    {
        H.Map(M,H.W0,H.H0);
        const double Scale=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D Pin{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Scale,
                            (H.H0+8.)*.5+(12115.+100.*Goal.X)*Scale};
        assert(H.Messages.size()==1 && H.Has(Stop) && H.Lines.size()==1 && Near(H.Lines.front().A,Pin));
        ++Pins;
        for (double Yaw:{0.,1.4,-.8,3.1}) for (int I=0;I<8;++I)
        {
            const double Angle=I*std::numbers::pi/4.;
            C.Forward={std::cos(Yaw),std::sin(Yaw),0.};
            C.Location={100.*Goal.X-3170.*std::cos(Yaw+Angle),100.*Goal.Y-3170.*std::sin(Yaw+Angle),0.};
            Draw(Stop);
            assert(H.Has("31.7 м") && H.Has("Стрелка") && !H.Has(Action));
            const FVector2D Dir{std::sin(Angle),-std::cos(Angle)},O{480.,Top+23.};
            assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
            ++Views;
        }
        C.Location={100.*(Goal.X+X::Road::Radius)+.01,100.*Goal.Y,0.};
        Draw("Стрелка");C.Location.X-=.02;
        C.Speed.X=35.;Draw("Останови Читырку");C.Speed.X=0.;
        M.RightHero=false;Draw("нужен Царёв");M.RightHero=true;
        Draw(Action);assert(H.Lines.empty());
    };
    M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
    M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Draw("В гараже");M.Car=&C;
    C.Overturned=true;Draw("колёса");C.Overturned=false;
    Approach(X::Road::Start,"Двор Ромы","Забрать последний");
    V.Cut(Phase::Offer);
    Draw("Бпанчик");assert(H.Has("стойками Данка")==(Plan==3));
    V.Plan=Plan;
    for (bool Loose:{false,true})
    {
        V.Loose=Loose;
        const auto Start=Loose ? Phase::Repair:Phase::Strap;
        for (bool Miss:{true,false})
        {
            V.Cut(Start);
            while (V.Timing())
            {
                Draw(Loose ? "Перевяжи":"два ремня");
                assert(H.Has("СЕЙЧАС")==V.Lit());
                Signals+=V.Lit();
                V.Belt(1./Hz,!Miss && V.T+1.e-6>=V.Mark());
                assert(Frames<20*Hz);
            }
            assert(V.Now==(Miss ? Phase::Miss:Phase::Drive));
            if (Miss) Draw("Повторить");
        }
        if (!Loose)
        {
            V.Loose=true;
            C.Speed.X=80.;Draw("Найди место");C.Speed.X=0.;Draw("Подтянуть");
        }
    }
    for (int I=0;I<(Plan==3 ? 2:1);++I)
    {
        V.Second=I==1;V.Cut(Phase::Drive);
        V.StrapLoad.AX=6.;
        Draw(V.Talk());V.T=4.;Draw(V.Talk());V.T=6.;
        Draw(I ? "Рейс 2":"нагрузкой");
        const bool Shop=!I && Plan!=1;
        Approach(Shop ? X::Road::Shop:X::Road::Garage,Shop ? "Запчасти":"Гараж БПАН","Сверить заказ");
        V.Cut(Phase::Receipt);
        Draw(V.ReceiptLine());
        assert(!H.Has("E    "));
        V.T=1.;Draw(Shop && Plan==3 ? "Взять чек":"Передать стойки");
    }
    assert(B.Record(Plan,true) && B.Page==36);
    V={};H.Map(M,H.W0,H.H0);
    assert(H.Messages.size()==1 && H.Has("ДК · Показ") && H.Lines.size()==1);
    const auto Target=PosadkaSpot::Road::DK;
    const double Z=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
    const FVector2D Next{(H.W0-314.)*.5+(19200.-100.*Target.Y)*Z,
                         (H.H0+8.)*.5+(12115.+100.*Target.X)*Z};
    assert(Near(H.Lines.front().A,Next));
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Plan,Width,Height,Pins,Views,Frames,Signals);
}
}
int main()
{
    std::puts("hz,plan,width,height,pins,bearings,frames,lit");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3})
        for (auto View:{FVector2D{1024,768},FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
            Run(Hz,Plan,int(View.X),int(View.Y));
}
