// bash Tests/FamiliarDirections.sh Saved/Familiar
// --draw читает по кадру (Phase T First Pick Relay Late Retry Book).
// Выводит вызовы HUD до растеризации. Последнее поле строки — весь текст.
#include <cstdio>
#include <iostream>
static int DrawIndex=-1;
static void Trace(const char* Op,double X,double Y,double W,double H,unsigned RGB,double Size,const char* Words)
{
    if (DrawIndex>=0)
        std::printf("%d,%s,%.3f,%.3f,%.3f,%.3f,%06x,%.1f,%s\n",DrawIndex,Op,X,Y,W,H,RGB,Size,Words);
}
#define P35_FAMILIAR_DIRECTIONS
#include "DawnDirections.cpp"
#include "FamiliarHud.inl"

namespace
{
using State=PosadkaFamiliar::Phase;

int Draw()
{
    APosadkaMode M{1};
    M.Weather.Reset(PosadkaWeather::Phase::Night,false);
    APosadkaHud H(1280,720);
    auto& V=M.Familiar;
    int Step;
    std::string Book;
    while (std::cin>>Step)
    {
        if (!(std::cin>>V.T>>V.First>>V.Pick>>V.Relay>>V.Late>>V.Retry>>Book) ||
            Step<0 || Step>int(State::Reply) || !std::isfinite(V.T) || V.T<0. ||
            !M.Chapters.Book.Decode(Book) || M.Chapters.Book.Page!=32) return 2;
        V.Now=State(Step);
        ++DrawIndex;
        H.Reset();
        H.FamiliarDirection(M,0);
    }
    return std::cin.eof() && DrawIndex>=0 ? 0:2;
}

void Run(int Hz,int Pilot,int Delay)
{
    APosadkaMode M{1};
    APosadkaHud H(1280,720);
    M.Weather.Reset(PosadkaWeather::Phase::Night,false);
    if (Delay) M.ChapterWarning="Журнал недоступен";
    M.Story.Lead=Pilot==1 ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
    auto& B=M.Chapters.Book;
    B={};
    while (B.Page<32) assert(B.Record(1,true));
    auto& V=M.Familiar;
    V.First=Pilot;
    V.Late=Delay ? 8:0;
    const float Top=Delay ? 176.f:145.f;
    int Frames=0,Listen=0,Answer=0,Options=0;
    const auto Paint=[&](const char* Expected)
    {
        H.Reset();
        H.FamiliarDirection(M,Top);
        assert(H.Has("ЗНАКОМЫЙ ЗВОН") && H.Has("00:30") && H.Has(Expected) && H.Has(V.Line(B)));
        assert(H.Has("Журнал недоступен")==bool(Delay) && H.Has("Backspace")==V.Active());
        assert(H.Has("СЕЙЧАС")==V.Lit());
        for (const auto& Text:H.Messages) assert(Text.Len()<=44);
        const auto& Panel=H.Boxes.front();
        assert(Panel.Y==Top && Panel.H+Top<H.H0-146.);
        for (const auto& Box:H.Boxes)
            assert(Box.X>=Panel.X && Box.Y>=Top && Box.X+Box.W<=Panel.X+Panel.W && Box.Y+Box.H<=Top+Panel.H);
        ++Frames;
    };
    Paint("Взять трубку");
    M.Auto.Speed.X=100.;Paint("Останови");M.Auto.Speed.X=0.;
    M.Walker=&M.Foot;Paint("Садись");M.Walker=nullptr;
    M.Auto.Overturned=true;Paint("колёса");M.Auto.Overturned=false;
    M.Pursuit.Stars=3;Paint("погони");M.Pursuit.Stars=0;
    M.Car=nullptr;Paint("выбери");M.Car=&M.Auto;
    V.Cut(State::Ring);Paint("Входящий");
    for (auto Q:{State::Listen,State::Answer})
    {
        V.Cut(Q);
        double Last=0.;
        for (int I=0;I<=int(std::ceil((V.Cue()+V.Radius)*Hz));++I)
        {
            V.T=double(I)/Hz;
            Paint(V.Lit() ? "СЕЙЧАС":"Нажми E");
            const auto& Tick=H.Boxes.back();
            const auto& Gate=H.Boxes[H.Boxes.size()-2];
            assert(Tick.X>=Last && (Tick.X+.5*Tick.W+.0001>=Gate.X && V.T+.000001<V.Cue()+V.Radius)==V.Lit());
            Last=Tick.X;
            if (V.Lit()) ++(Q==State::Listen ? Listen:Answer);
        }
        V.Cut(State::Miss);Paint("Повторить");
        V.Cut(State::Pass);Paint(Pilot==1 ? "руль Утюгу":"руль Царёву");
    }
    assert(Listen && Answer);
    int Exits=0;
    for (int Door:{0,1,2}) for (bool Horn:{false,true}) for (bool Laundry:{false,true})
    for (bool Relay:{false,true}) for (int Rescue:{1,2})
    {
        if (Door && Rescue==2) continue;
        B.DelightsPass=Laundry; B.FairKey=Door==1; B.WestPass=Door==2 ? 12:0;
        B.Choice[25]=Horn ? 3:1; B.Choice[31]=Rescue;
        V.Relay=Relay; V.Cut(State::Decide);
        Paint(Relay ? "Узнал":"Налёт");
        const int Count=B.OptionsNow().Count();
        for (int I=1;I<=Count;++I) assert(H.Has(V.Option(B,I)));
        for (int I=1;I<=3;++I)
            assert(std::count(H.Messages.begin(),H.Messages.end(),FString::FromInt(I))==int(I<=Count));
        for (int I=1;I<=Count;++I)
        {
            V.Pick=I;V.Cut(State::Reply);
            Exits|=1<<int(PosadkaFamiliar::Way(V.Preview(B,I)));
            V.T=V.ReplyDelay-1./Hz;Paint("Дослушай");
            V.T=V.ReplyDelay;Paint("Подтвердить");
            ++Options;
        }
    }
    assert(Exits==127);
    std::printf("%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Pilot,Delay,Frames,Listen,Answer,Options,std::popcount(unsigned(Exits)));
}
}

int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string(Argv[1])=="--draw") return Draw();
    std::puts("hz,first,late_step,frames,listen_lit,answer_lit,options,exits");
    for (int Hz:{30,60,120}) for (int Pilot:{1,2}) for (int Delay:{0,1}) Run(Hz,Pilot,Delay);
}
