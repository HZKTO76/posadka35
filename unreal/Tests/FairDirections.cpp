// bash Tests/FairDirections.sh Saved/FairDirections
// Один стенд с №28. Рисуем настоящий HUD и фрагмент DrawMap, проверяем
// команды отрисовки. Canvas и внешний вид игрового шрифта остаются для UE.
#define P35_FAIR_DIRECTIONS
#include "DawnDirections.cpp"
#include "FairHud.inl"

namespace
{
using State=PosadkaFair::Phase;
using PosadkaStory::Hero;
using Trip=PosadkaFair::Trip;

struct Play
{
    APosadkaMode M{1};
    APosadkaHud H;
    Trip& V=M.Fair;
    int Hz,Pilot,Route,Arrows=0,Pins=0,LitFrames=0;
    float Top;
    double Dt;
    Play(int Fps,int Who,int Choice,float Width,float Height):
        H(Width,Height),Hz(Fps),Pilot(Who),Route(Choice),Top(Hz==120 ? 176.f:145.f),Dt(1./Fps)
    {
        M.Chapters.Book.Page=31;
        M.Chapters.Book.Choice[26]=1;
        M.Chapters.Book.Choice[30]=Route>=3 ? 1:2;
        M.Story.Lead=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        if (Hz==120) M.ChapterWarning="Журнал недоступен";
    }

    void Paint(const char* Expect)
    {
        H.Reset();
        H.FairDirection(M,Top);
        assert(H.Has("КАССА НА КОЛЁСАХ") && H.Has(Expect));
        assert(H.Has("Журнал недоступен")==!M.ChapterWarning.IsEmpty());
        assert(!H.Boxes.empty() && H.Boxes[0].Y==Top);
        assert(H.Boxes[0].H+Top<H.H0-104.);
        for (const auto& S:H.Messages) assert(S.Len()<=52);
        if (V.Now!=State::Out && V.Now!=State::Run) assert(H.Lines.empty());
    }

    void Pin()
    {
        M.bMap=true;
        H.Map(M,H.W0,H.H0);
        M.bMap=false;
        if (!V.Active())
        {
            assert(H.Messages.empty() && H.Lines.empty() && H.Boxes.empty());
            return;
        }
        const auto End=V.Now==State::Run || V.Now==State::Review;
        const bool Person=Route==1 || Route==3;
        const auto Target=End ? (Person ? D::Start:D::Motel):D::Lift;
        const auto Name=End ? (Person ? "ЦРБ":"Старлет"):"Ярмарка";
        assert(H.Messages.size()==1 && H.Messages[0]==Name && H.Lines.size()==1);
        assert(H.Boxes.size()==2 && H.Boxes[0].W==8. && H.Boxes[0].H==8.);
        const double Z=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
        const FVector2D P{(H.W0-314.)*.5+(19200.-100.*Target.Y)*Z,
                          (H.H0+8.)*.5+(12115.+100.*Target.X)*Z};
        assert(Near(H.Lines[0].A,P) && Near({H.Boxes[0].X+4.,H.Boxes[0].Y+4.},P));
        for (double X:{-4.,4.}) for (double Y:{-4.,4.})
            assert(H.Occupied.Intersects(P+FVector2D{X,Y},{0.,0.}));
        ++Pins;
    }

    void Drive()
    {
        auto& C=M.Auto;
        const auto Goal=V.Target();
        Pin();
        for (double Yaw:{0.,.73,-1.41,3.13}) for (int K=0;K<8;++K)
        {
            const double A=K*std::numbers::pi/4.;
            C.Forward={.94*std::cos(Yaw),.94*std::sin(Yaw),.19};
            C.Location={100.*Goal.X-6230.*std::cos(A+Yaw),100.*Goal.Y-6230.*std::sin(A+Yaw),0.};
            Paint(V.Name());
            assert(H.Has("62.3 м") && H.Has("Карта") && H.Has("Tab") && H.Has("Backspace"));
            assert(H.Has(Pilot==1 ? "Царёв":"Утюг") && H.Lines.size()==3);
            const FVector2D Dir{std::sin(A),-std::cos(A)},Wing{-Dir.Y,Dir.X},O{459.,Top+23.};
            assert(Near(H.Lines[0].A,O-Dir*12.) && Near(H.Lines[0].B,O+Dir*14.));
            for (int J:{1,2})
            {
                assert(Near(H.Lines[J].A,H.Lines[0].B));
                assert(Near(H.Lines[J].B,O+Dir*3.+Wing*(J==1 ? -7.:7.)));
            }
            ++Arrows;
        }
        C.Location={100.*(Goal.X+D::Radius)+.01,100.*Goal.Y,0.};
        Paint("Подъедь ближе");
        assert(H.Lines.size()==3);
        C.Location.X-=.02;
        C.Speed.X=28.;
        Paint("Остановись");
        assert(H.Lines.empty());
        M.Story.Lead=Pilot==1 ? Hero::Utyug:Hero::Tsarev;
        Paint("Остановись для передачи");
        C.Speed.X=0.;
        Paint(Pilot==1 ? "Передать руль Царёву":"Передать руль Утюгу");
        assert(H.Lines.empty() && !H.Has("Tab"));
        M.Story.Lead=Pilot==1 ? Hero::Tsarev:Hero::Utyug;
        Paint(!V.Away() ? "Подойти к прилавку":V.Patient() ? "Передать кассира врачу":"Занести сумку");
        assert(H.Lines.empty() && H.Has("E    "));
    }

    void Call()
    {
        const double Cue=(Pilot==1 ? 1.62:1.25)+(Route>=3 ? .23:0.);
        assert(V.Now==State::Call && V.Route==Route);
        double Last=0.;
        while (V.Now==State::Call)
        {
            const bool Ready=V.T>=Cue-.25-1.e-7 && V.T<Cue+.25-1.e-7;
            Paint(Pilot==1 ? "Утюг подаёт длинный":"Царёв подаёт два");
            assert(H.Has("СЕЙЧАС")==Ready && H.Has("Нажми E")==!Ready);
            assert(H.Boxes.size()==4);
            const auto& Gate=H.Boxes[2];
            const auto& Mark=H.Boxes[3];
            const double Center=Mark.X+Mark.W*.5;
            assert(std::abs(Gate.X+Gate.W-480.)<.001 && std::abs(Gate.W-218./(Cue+.25))<.001);
            assert(Center>Last && Center<480. && (Center>=Gate.X-.001)==Ready);
            Last=Center;
            if (Ready) ++LitFrames;
            V.Advance(Dt,false);
            assert(V.T<2.3);
        }
        assert(LitFrames==Hz/2 && V.Now==State::Miss);
        Paint("Ещё попытка");
        assert(H.Has("Сменить план"));
        V.Advance(Dt,true);
        while (!V.Lit()) {assert(V.Now==State::Call);V.Advance(Dt,false);}
        Paint("СЕЙЧАС");
        V.Advance(Dt,true);
        assert(V.Now==State::Loaded);
        Paint(V.Patient() ? "Кассира пристегнули":"Сумка в салоне");
        assert(H.Has("Вики")==(Route>=3));
        Pin();
        for (int I=0;I<Hz*11/10;++I)
        {
            assert(V.Now==State::Loaded);
            V.Advance(Dt,false);
        }
        assert(V.Now==State::Run);
    }

    void Run()
    {
        Paint("Выбрать водителя");
        Pin();
        M.Walker=&M.Foot;Paint("Садись");M.Walker=nullptr;
        M.Variant=0;Paint("Читырку");M.Variant=PosadkaLineup::Torp;
        M.Pursuit.Stars=1;Paint("погони");M.Pursuit.Stars=0;
        M.Car=nullptr;Paint("Читырку");M.Car=&M.Auto;
        M.Auto.Overturned=true;Paint("колёса");M.Auto.Overturned=false;
        M.Auto.Speed.X=28.;Paint("Останови");M.Auto.Speed.X=0.;
        V.Cut(State::Driver);
        Paint("Кто поведёт");
        assert(H.Has("Царёв") && H.Has("Утюг"));
        Pin();
        V.Pilot=Pilot;
        V.Cut(State::Out);
        Drive();
        M.Input.Target=nullptr; // За крупным планом следит отдельная камера.
        V.Cut(State::Arrival);
        Pin();
        for (int I=0;I<Hz*22/10;++I)
        {
            assert(V.Now==State::Arrival);
            Paint("ранен кассир");
            V.Advance(Dt,false);
        }
        assert(V.Now==State::Decide);
        Paint("Везти кассира");
        assert(H.Has("Взять деньги") && H.Has("Позвать Вики")==(Route>=3));
        if (Route<3) assert(!V.Choose(M.Chapters.Book,3));
        assert(V.Choose(M.Chapters.Book,std::min(Route,3)));
        if (Route>=3)
        {
            assert(V.Now==State::Split);
            Paint("Вики берёт деньги");
            assert(H.Has("Вики везёт кассира"));
            assert(V.Choose(M.Chapters.Book,Route-2));
        }
        Call();
        M.Input.Target=M.Car;
        Drive();
        if (V.Patient())
        {
            Paint("Ключ от аппаратной");
            V.Cut(State::Review);
            Paint("Куплет под стук колёс");
            assert(H.Has("Backspace"));
            V.Cut(State::Run);
            assert(!V.Drive(Dt,0.,0.,false));
            for (int I=1;I<=Hz/5;++I)
            {
                const bool Lost=V.Drive(Dt,0.,6.*Dt*I,false);
                assert(Lost==(I==Hz/5));
                Paint(Lost ? "Шанс на ключ потерян":"Плавнее");
            }
        }
        else
        {
            assert(H.Has(Route==4 ? "Кассир у Вики":"Доставь выручку"));
            assert(!H.Has("аппаратной"));
        }
        V.Cut(State::Review);
        Pin();
        Paint("Записать итог");
        assert(H.Has("Backspace") && !H.Has("Куплет"));
        assert(H.Has("Выручка у Вики")==(Route==3));
        assert(H.Has(V.Patient() ? "Ключ остался":Route==4 ? "Вики отвезла":"Кассир остался"));
        V={};
        Pin();
        assert(Arrows==64);
        std::printf("%d,%d,%d,%.0f,%.0f,%d,%d,%d\n",Hz,Pilot,Route,H.W0,H.H0,Arrows,Pins,LitFrames);
    }
};
}

int main()
{
    std::puts("hz,driver,route,width,height,bearings,map_pins,lit_frames");
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (int Route:{1,2,3,4})
        for (auto View:{FVector2D{1280,720},FVector2D{1720,720},FVector2D{1280,960}})
            Play(Hz,Pilot,Route,float(View.X),float(View.Y)).Run();
}
