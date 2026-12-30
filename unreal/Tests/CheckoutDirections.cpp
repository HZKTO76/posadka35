// bash Tests/DawnDirections.sh Saved/CheckoutDirections Checkout
// Команды HUD и проекция DrawMap. Переходы ключа и запись поездки
// отдельно исполняются в тесте режима. Canvas и шрифты проверяются в UE.
#define P35_CHECKOUT_DIRECTIONS
#include "DawnDirections.cpp"
#include "CheckoutHud.inl"
#include "CheckoutReview.h"

namespace
{
using Stage=PosadkaCheckout::Phase;
using Way=PosadkaFamiliar::Exit;
using PosadkaStory::Hero;

struct Trip
{
    APosadkaMode M{1};
    APosadkaHud H;
    PosadkaCheckout::Take& V=M.Motel.Escape;
    PosadkaChapters::Reading& Book=M.Chapters.Book;
    Way Exit;
    int Hz,Choice,Arrows=0,Pins=0,LitFrames=0;
    double Dt;
    float Top;

    Trip(Way Route,int Plan,int Fps,FVector2D View):
        H(float(View.X),float(View.Y)),Exit(Route),Hz(Fps),Choice(Plan),Dt(1./Hz),Top(Hz==120 ? 176.f:145.f)
    {
        Book=CheckoutReview::Book();
        if (Exit!=Way::Bus)
        {
            assert(Book.Undo() && Book.Undo());
            Book.DelightsPass=Exit==Way::Laundry;
            if (Exit==Way::Kitchen) Book.WestPass=12;
            assert(Book.Record(Exit==Way::Locked ? 2:1,true));
            Book.FairKey=Exit==Way::Wheels;
            assert(Book.Record(Exit==Way::Locked ? 2:1,true));
            Book.Relay32=Exit==Way::Ramp;
        }
        assert(PosadkaFamiliar::Way(Book)==Exit);
        assert(Book.OptionsNow().Count()==(Exit==Way::Front || Exit==Way::Locked ? 2:3));
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
    }

    void Draw(const char* Expected)
    {
        H.Reset();
        H.CheckoutDirection(M,Top,H.W0,H.H0);
        assert(H.Has(Expected) && !H.Boxes.empty());
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        if (V.Local())
        {
            assert(H.Lines.empty() && !H.Has("Карта") && H.Has("Сначала") && H.Has("К машине"));
            const auto& Panel=H.Boxes.front();
            assert(Panel.X+.5*Panel.W==H.W0*.5 && Panel.Y+Panel.H==H.H0-16.);
            assert(H.Has(V.Line()) && H.Has(V.FriendSpeaks() ? "УТЮГ":"ЦАРЁВ"));
            assert(H.Boxes.size()==(V.Timed() ? 5u:2u));
        }
        else
        {
            assert(H.Has("ВЫЕЗД ДО ПОЛУДНЯ") && H.Boxes[0].Y==Top && Top+H.Boxes[0].H<H.H0-104.);
            assert(H.Has("Tab")==M.Evac.Active() && H.Has("Читка")==!M.Evac.Active());
        }
    }

    void Pin(D::Point Goal,const char* Name,bool CountHere=true)
    {
        M.bMap=true;H.Map(M,H.W0,H.H0);M.bMap=false;
        assert(H.Messages.size()==1 && H.Messages[0]==Name && H.Lines.size()==1);
        assert(H.Boxes.size()==2 && H.Boxes[0].W==8. && H.Boxes[0].H==8.);
        const double Z=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Goal.Y)*Z,
                          (H.H0+8.)*.5+(12115.+100.*Goal.X)*Z};
        assert(Near(H.Lines[0].A,P) && Near({H.Boxes[0].X+4.,H.Boxes[0].Y+4.},P));
        assert(Near(H.Lines[0].B,{H.Boxes[1].X+71.,H.Boxes[1].Y+13.}));
        for (double X:{-4.,4.}) for (double Y:{-4.,4.})
            assert(H.Occupied.Intersects(P+FVector2D{X,Y},{0.,0.}));
        if (CountHere) ++Pins;
    }

    void Drive(D::Point Goal,const char* Name,const char* Action,const char* Context)
    {
        Pin(Goal,Name);
        auto& C=M.Auto;
        for (double Yaw:{0.,.73,-1.41,3.13}) for (int I=0;I<8;++I)
        {
            const double A=I*std::numbers::pi/4.;
            C.Forward={.94*std::cos(Yaw),.94*std::sin(Yaw),.19};
            C.Location={100.*Goal.X-6230.*std::cos(A+Yaw),100.*Goal.Y-6230.*std::sin(A+Yaw),0.};
            Draw(Name);
            assert(H.Has("62.3 м") && H.Has("Стрелка") && H.Has(Context) && !H.Has(Action));
            const FVector2D Dir{std::sin(A),-std::cos(A)},Wing{-Dir.Y,Dir.X},O{459.,Top+23.};
            assert(H.Lines.size()==3 && Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
            for (int J:{1,2})
            {
                assert(Near(H.Lines[J].A,H.Lines[0].B));
                assert(Near(H.Lines[J].B,O+Dir*3.+Wing*(J==1 ? -7.:7.)));
            }
            ++Arrows;
        }
        C.Location={100.*(Goal.X+D::Radius)+.01,100.*Goal.Y,0.};
        Draw("Стрелка");
        assert(H.Lines.size()==3 && !H.Has(Action));
        C.Location.X-=.02;
        C.Speed.X=28.;Draw("Останови Читырку");
        assert(H.Lines.empty() && !H.Has(Action));
        C.Speed.X=0.;
        M.Input.Target=nullptr;Draw("Останови Читырку");M.Input.Target=M.Car;
        for (auto Driver:{Hero::Tsarev,Hero::Utyug})
        {
            M.Story.Lead=Driver;
            Draw(Action);
            assert(H.Has(Name) && H.Has(Context) && H.Has("E    ") && H.Lines.empty());
        }
    }

    void Tick(int Pick=0,bool Act=false){V.Advance(Dt,Book,Pick,Act);}

    // Пропуск всего окна, затем ввод на первом разрешённом кадре повтора.
    void Window(int CueMs,bool Retry)
    {
        const auto State=V.Now;
        assert(State==Stage::Shutter || State==Stage::Signal);
        const int First=((CueMs-220)*Hz+999)/1000,End=((CueMs+220)*Hz+999)/1000;
        for (int I=0;I<End;++I)
        {
            assert(V.Now==State);
            Draw(State==Stage::Shutter ? "Запри роллету":V.Sign());
            const bool Ready=I>=First;
            assert(H.Has("СЕЙЧАС")==Ready && H.Has("в цветной зоне")==!Ready);
            const auto& Track=H.Boxes[2];
            const auto& Gate=H.Boxes[3];
            const auto& Mark=H.Boxes[4];
            const double Cursor=Mark.X+.5*Mark.W,Span=CueMs+220.;
            assert(std::abs(Gate.W-Track.W*440./Span)<.001);
            assert(std::abs(Gate.X+Gate.W-Track.X-Track.W)<.001);
            assert(std::abs(Cursor-Track.X-Track.W*I*1000./Hz/Span)<.001);
            assert((Cursor>=Gate.X-.001)==Ready);
            if (Ready && Retry) {Tick(0,true);return;}
            if (Ready) ++LitFrames;
            Tick();
        }
        assert(!Retry && V.Now==(State==Stage::Shutter ? Stage::Impact:Stage::Miss));
    }

    void Scene()
    {
        M.Motel=CheckoutReview::Start();
        V.Begin(Book);
        M.Input.Target=nullptr;
        for (int I=0;I<26*Hz/10;++I) {Draw("У стойки");Tick();}
        Window(1350,false);
        for (int I=0;I<(135*Hz+99)/100;++I)
        {
            Draw("Дождись");
            Tick(0,true);
            assert(V.Now==Stage::Impact);
        }
        Draw("Освободить роллету");Tick(0,true);
        assert(V.Jam);
        Window(1350,true);
        const char* Signs[]={"","","Два гудка","Прачечная","Стук колёс","Сирена","По пандусу"};
        for (int I=0;I<3*Hz/10;++I)
        {
            Draw("Унести сумку");
            assert(H.Has("Отдать сумку Роме") && H.Has("3     ")==(Book.OptionsNow().Count()==3));
            if (Book.OptionsNow().Count()==3) assert(H.Has(Signs[int(Exit)]));
            Tick(Choice);
        }
        assert(V.CanChoose());
        Tick(Book.OptionsNow().Count()+1);
        assert(V.CanChoose() && !V.Choice);
        // Ошибка на другой команде, возврат к выбору, затем повтор без смены плана.
        Tick(Choice==1 ? 2:1);Tick(0,true);Draw("Изменить план");Tick(1);
        assert(V.CanChoose() && !V.Choice);
        Draw("Унести сумку");Tick(Choice);
        assert(V.Choice==Choice);
        const int Times[]={0,0,1550,1800,1700,1400,1300};
        const int Cue=Choice==3 ? Times[int(Exit)]:1250;
        Window(Cue,false);
        Draw("Ещё попытка");Tick(0,true);
        Window(Cue,true);
        assert(V.Now==Stage::Clear && V.Choice==Choice);
        for (int I=0;I<23*Hz/10;++I) {Draw("через двор");Tick();}
        assert(V.Now==Stage::Drive);
        M.Evac.Choice=V.Choice;
        M.StopStarlet();
        M.Input.Target=M.Car;
    }

    void Run()
    {
        M.Walker=&M.Foot;Draw("Садись");M.Walker=nullptr;
        M.Variant=0;Draw("В гараже");M.Variant=PosadkaLineup::Torp;
        M.Car=nullptr;Draw("Читырку");M.Car=&M.Auto;
        M.Pursuit.Stars=1;Draw("погони");M.Pursuit.Stars=0;
        M.Auto.Overturned=true;Draw("колёса");M.Auto.Overturned=false;
        Drive(D::Motel,"Старлет","Войти в","Люди в масках");
        Scene();
        M.Evac.Talk=0.;
        Draw("ЦАРЁВ");
        M.Evac.Talk=4.;
        Draw("УТЮГ");assert(H.Has("Данк свою Читырку"));
        M.Evac.Talk=12.;
        Draw(Book.First(19) ? "Рома забрал":"Заберём вдвоём");
        M.Evac.Talk=16.;
        if (Choice>1)
        {
            Drive(D::Lift,Choice==2 ? "Рома":"Колонна",Choice==2 ? "Встретить Рому":"Проверить колонну","Место встречи");
            M.Evac.Met=true;
            M.Evac.Talk=4.;
            Draw(Choice==2 ? "пломбу":Exit==Way::Bus ? "Сэмпл":"полгорода");
            M.Evac.Talk=8.;
            assert(M.Evac.Turn()<0);
        }
        // На месте встречи ни прямая дорога, ни уже состоявшаяся встреча не дают второй команды E.
        M.Auto.Location={100.*D::Lift.X,100.*D::Lift.Y,0.};
        Draw("Харовск · ЦРБ");
        assert(!H.Has("Место встречи") && !H.Has("E    ") && H.Lines.size()==3);
        Drive(D::Start,"Харовск · ЦРБ","Позвонить Роме",Choice==1 ? "Сумка у нас":Choice==2 ? "Данк едет с нами":"гости выбрались");
        assert(Book.Record(Choice,true) && Book.Page==34);
        M.Evac={};
        // На смене главы остаётся ровно одна метка, уже из №34.
        Pin(Book.First(19) ? PosadkaHome::Road::Roma:PosadkaHome::Road::Ash,
            Book.First(19) ? "Двор Ромы":"Пепелище",false);
        assert(Pins==(Choice==1 ? 2:3) && Arrows==32*Pins);
        std::printf("%d,%d,%d,%.0f,%.0f,%d,%d,%d\n",Hz,int(Exit),Choice,H.W0,H.H0,Arrows,Pins,LitFrames);
    }
};
}

int main()
{
    std::puts("hz,exit,choice,width,height,bearings,map_pins,lit_frames");
    for (int Hz:{30,60,120}) for (auto Exit:{Way::Front,Way::Locked,Way::Bus,Way::Laundry,Way::Wheels,Way::Kitchen,Way::Ramp})
        for (int Plan=1;Plan<=(Exit==Way::Front || Exit==Way::Locked ? 2:3);++Plan)
            for (auto View:{FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
                Trip(Exit,Plan,Hz,View).Run();
}
